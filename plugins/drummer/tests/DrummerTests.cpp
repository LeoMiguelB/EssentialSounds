#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <juce_events/juce_events.h>

#include <cmath>
#include <iostream>
#include <memory>

namespace
{
int gPassed = 0;
int gFailed = 0;

void check (bool condition, const char* name)
{
    if (condition)
        ++gPassed;
    else
    {
        ++gFailed;
        std::cerr << "[FAIL] " << name << "\n";
    }
}

std::shared_ptr<SampleAsset> makeConstantDrum (float amplitude, const char* name, int length = 22050)
{
    auto asset = std::make_shared<SampleAsset>();
    asset->sourceSampleRate = 44100.0;
    asset->displayName = name;
    asset->file = juce::File ("/nonexistent/" + juce::String (name) + ".wav");
    asset->buffer.setSize (2, length);
    for (int i = 0; i < length; ++i)
    {
        asset->buffer.setSample (0, i, amplitude);
        asset->buffer.setSample (1, i, amplitude);
    }
    return asset;
}

void testDrummerEndToEnd()
{
    DrummerAudioProcessor proc;
    proc.prepareToPlay (44100.0, 512);
    auto& state = proc.getState();

    // 1. Default 16-slot chromatic layout C2..D#3 (36..51)
    check (state.getDrumPads()[0].assignedNote == 36 && state.getDrumPads()[15].assignedNote == 51,
           "Drummer defaults to 16 chromatic notes C2..D#3 (36..51)");

    // 2. Load 4 constant-level synthetic drum hits: Kick(None), OpenHH(A), ClosedHH(A), 808(B)
    state.setDrumPadAsset (0, makeConstantDrum (0.8f, "kick"));
    state.setDrumPadAsset (1, makeConstantDrum (0.5f, "open_hh"));
    state.setDrumPadAsset (2, makeConstantDrum (0.2f, "closed_hh"));
    state.setDrumPadAsset (3, makeConstantDrum (0.3f, "sub_808"));

    auto setChoke = [&state] (int slot, ChokeGroup g, const char* name)
    {
        DrumPad p = *state.getDrumPad (slot);
        p.chokeGroup = g;
        p.name = name;
        state.updateDrumPad (slot, p);
    };
    setChoke (0, ChokeGroup::None, "Kick");
    setChoke (1, ChokeGroup::A, "Open HH");
    setChoke (2, ChokeGroup::A, "Closed HH");
    setChoke (3, ChokeGroup::B, "808");

    // 3. Choke Group A: Closed HH cuts off playing Open HH after ~5ms fade
    state.setVelocitySensitive (false);
    juce::AudioBuffer<float> buf (2, 1024);
    juce::MidiBuffer midi;

    midi.addEvent (juce::MidiMessage::noteOn (1, 37, 1.0f), 0);
    buf.clear();
    proc.processBlock (buf, midi);
    check (std::abs (buf.getSample (0, 600) - 0.5f) < 0.05f, "Open HH plays at 0.5 amplitude");

    midi.clear();
    midi.addEvent (juce::MidiMessage::noteOn (1, 38, 1.0f), 0);
    buf.clear();
    proc.processBlock (buf, midi);
    check (std::abs (buf.getSample (0, 600) - 0.2f) < 0.05f, "Closed HH (Choke A) cuts off Open HH (Choke A)");

    // 4. Independent groups & None: Kick (None, 0.8) overlaps cleanly with Closed HH (A, 0.2)
    proc.stopAllVoices();
    midi.clear(); buf.clear(); proc.processBlock (buf, midi);
    midi.clear(); buf.clear(); proc.processBlock (buf, midi);

    midi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
    buf.clear(); proc.processBlock (buf, midi);
    midi.clear();
    midi.addEvent (juce::MidiMessage::noteOn (1, 38, 1.0f), 0);
    buf.clear(); proc.processBlock (buf, midi);
    check (std::abs (buf.getSample (0, 600) - 1.0f) < 0.08f, "Kick (None) overlaps cleanly with Closed HH (A)");

    // 5. Global Stop silences all active drum voices
    proc.stopAllVoices();
    midi.clear(); buf.clear(); proc.processBlock (buf, midi);
    midi.clear(); buf.clear(); proc.processBlock (buf, midi);
    check (buf.getMagnitude (0, 1024) < 1e-4f, "Global Stop silences all active drum voices");

    // 6. Mute & Solo
    {
        DrumPad k = *state.getDrumPad (0);
        k.muted = true;
        state.updateDrumPad (0, k);
        midi.clear();
        midi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
        buf.clear(); proc.processBlock (buf, midi);
        check (buf.getMagnitude (0, 1024) < 1e-4f, "Muted drum pad produces silence");
        k.muted = false;
        state.updateDrumPad (0, k);

        DrumPad s = *state.getDrumPad (3);
        s.soloed = true;
        state.updateDrumPad (3, s);
        midi.clear();
        midi.addEvent (juce::MidiMessage::noteOn (1, 38, 1.0f), 0);
        buf.clear(); proc.processBlock (buf, midi);
        check (buf.getMagnitude (0, 1024) < 1e-4f, "Non-soloed drum pad is silent when another pad is soloed");

        midi.clear();
        midi.addEvent (juce::MidiMessage::noteOn (1, 39, 1.0f), 0);
        buf.clear(); proc.processBlock (buf, midi);
        check (std::abs (buf.getSample (0, 600) - 0.3f) < 0.05f, "Soloed drum pad plays normally");
    }

    // 7. Learn Key remap swaps notes cleanly
    state.remapDrumPadToNote (0, 37);
    check (state.getDrumPads()[0].assignedNote == 37 && state.getDrumPads()[1].assignedNote == 36,
           "remapDrumPadToNote swaps keys cleanly");

    // 8. Clear Slot preserves key assignment & clears asset
    state.clearDrumPad (0);
    check (! state.getDrumPads()[0].hasSample() && state.getDrumPads()[0].assignedNote == 37,
           "clearDrumPad clears asset while preserving assigned key");

    // 9. Drag-and-drop reposition (swapDrumPads)
    state.selectDrumPad (1);
    const int note1 = state.getDrumPads()[1].assignedNote;
    const int note5 = state.getDrumPads()[5].assignedNote;
    state.swapDrumPads (1, 5);
    check (state.getDrumPads()[5].name == "Open HH"
           && ! state.getDrumPads()[1].hasSample()
           && state.getDrumPads()[1].assignedNote == note1
           && state.getDrumPads()[5].assignedNote == note5
           && state.getSelectedDrumPadIndex() == 5,
           "swapDrumPads repositions pad contents & selection while keeping slot keys");
    state.swapDrumPads (1, 5);

    // 10. Pad rename & XML round-trip persistence (including missing sample paths)
    {
        DrumPad r = *state.getDrumPad (2);
        r.name = "Crisp Hat";
        state.updateDrumPad (2, r);
    }
    state.setLastFolder ("E:\\Samples\\Drums");
    state.selectDrumPad (2);
    juce::MemoryBlock saved;
    proc.getStateInformation (saved);

    DrummerAudioProcessor restored;
    restored.setStateInformation (saved.getData(), static_cast<int> (saved.getSize()));
    const auto& rState = restored.getState();
    check (rState.getSelectedDrumPadIndex() == 2, "State restore preserves selectedDrumPad");
    check (rState.getLastFolder() == "E:\\Samples\\Drums", "State restore preserves lastFolder");
    check (rState.getDrumPads()[1].chokeGroup == ChokeGroup::A && rState.getDrumPads()[1].name == "Open HH",
           "State restore preserves chokeGroup and name");
    check (rState.getDrumPads()[2].name == "Crisp Hat", "State restore preserves renamed pad");
    check (rState.getDrumPads()[3].soloed && rState.getDrumPads()[3].chokeGroup == ChokeGroup::B,
           "State restore preserves solo and Group B");

    // 11. Editor creation smoke test & Space = Stop
    std::unique_ptr<juce::AudioProcessorEditor> baseEditor (proc.createEditor());
    auto* editor = dynamic_cast<DrummerAudioProcessorEditor*> (baseEditor.get());
    check (editor != nullptr, "Drummer editor creates cleanly");
    if (editor != nullptr)
        check (editor->keyPressed (juce::KeyPress (juce::KeyPress::spaceKey), editor), "Space triggers global stop in Drummer");
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    testDrummerEndToEnd();
    std::cout << "DrummerTests: " << gPassed << " passed, " << gFailed << " failed.\n";
    return (gFailed == 0) ? 0 : 1;
}
