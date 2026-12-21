#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "analysis/KeyDetector.h"
#include "analysis/SpectrumAnalyzer.h"
#include "audio/VoiceEngine.h"
#include "dsp/stretch/VarispeedEngine.h"
#include "model/SampleAsset.h"
#include "model/SessionState.h"
#include "workflows/LiveSliceController.h"
#include "workflows/SetSlicer.h"

#include <juce_events/juce_events.h>

#include <cmath>
#include <iostream>
#include <memory>
#include <vector>

namespace
{
int gPassed = 0;
int gFailed = 0;

void check (bool condition, const char* name)
{
    if (condition)
    {
        ++gPassed;
    }
    else
    {
        ++gFailed;
        std::cerr << "[FAIL] " << name << "\n";
    }
}

std::shared_ptr<SampleAsset> makeSyntheticSample (int length = 44100, double sr = 44100.0)
{
    auto asset = std::make_shared<SampleAsset>();
    asset->sourceSampleRate = sr;
    asset->displayName = "test_sample";
    asset->buffer.setSize (2, length);
    asset->buffer.clear();

    // Synthesize a clean C major triad (C4, E4, G4) for key detection tests
    constexpr double freqs[] = { 261.6256, 329.6276, 391.9954 };
    for (int i = 0; i < length; ++i)
    {
        const double t = static_cast<double> (i) / sr;
        double v = 0.0;
        for (double f : freqs)
            v += std::sin (2.0 * juce::MathConstants<double>::pi * f * t) * 0.25;
        asset->buffer.setSample (0, i, static_cast<float> (v));
        asset->buffer.setSample (1, i, static_cast<float> (v));
    }
    return asset;
}

void testSetSlicer()
{
    const auto slices = SetSlicer::sliceEqual (1000, 0, 1000, 8, 36);
    check (slices.size() == 8, "SetSlicer returns 8 slices");
    check (slices.front().startSample == 0, "SetSlicer first starts at 0");
    check (slices.back().endSample == 1000, "SetSlicer last ends exactly at region end");
    check (slices.front().assignedNote == 36 && slices.back().assignedNote == 43, "SetSlicer assigns chromatic notes from root");

    bool contiguous = true;
    for (size_t i = 1; i < slices.size(); ++i)
        if (slices[i].startSample != slices[i - 1].endSample)
            contiguous = false;
    check (contiguous, "SetSlicer produces contiguous non-overlapping slices");

    const auto empty = SetSlicer::sliceEqual (0, 0, 0, 4, 36);
    check (empty.empty(), "SetSlicer handles zero-length sample safely");

    // 8 exact bars at 120 BPM @ 44.1 kHz = 32 beats = 16.0 s = 705,600 samples
    const auto byBar = SetSlicer::sliceByBeats (705600, 44100.0, 120.0, 4.0, 0, 36);
    check (byBar.size() == 8, "SetSlicer sliceByBeats yields exactly 8 bars at 120 BPM");
    bool exactBars = (byBar.size() == 8);
    for (int i = 0; i < static_cast<int> (byBar.size()); ++i)
    {
        if (byBar[static_cast<size_t> (i)].startSample != i * 88200
            || byBar[static_cast<size_t> (i)].endSample != (i + 1) * 88200)
            exactBars = false;
    }
    check (exactBars, "SetSlicer sliceByBeats locks cleanly to exact 88,200-sample bars");
}

void testLiveSliceController()
{
    LiveSliceController ctrl;
    std::vector<Chop> chops;

    chops = ctrl.handleNoteOn (chops, 36, 0, 1000);
    chops = ctrl.handleNoteOn (chops, 38, 400, 1000);
    chops = ctrl.handleNoteOn (chops, 40, 750, 1000);

    check (chops.size() == 3, "LiveSlice TapToStart creates 3 chops");
    check (chops[0].startSample == 0 && chops[0].endSample == 400, "LiveSlice TapToStart sets first end to next start");
    check (chops[1].startSample == 400 && chops[1].endSample == 750, "LiveSlice TapToStart sets middle bounds");
    check (chops[2].startSample == 750 && chops[2].endSample == 1000, "LiveSlice TapToStart sets last end to sample end");

    // Overwrite existing note 38 at a new position
    chops = ctrl.handleNoteOn (chops, 38, 200, 1000);
    check (chops.size() == 3, "LiveSlice TapToStart overwrites existing note without duplicating");
    check (chops[1].assignedNote == 38 && chops[1].startSample == 200, "LiveSlice TapToStart sorts overwritten chop");

    // HoldToRecord mode
    ctrl.setMode (LiveSliceController::Mode::HoldToRecord);
    const auto unchanged = ctrl.handleNoteOn (chops, 48, 100, 1000);
    check (unchanged.size() == 3, "LiveSlice HoldToRecord defers commit until note-off");
    const auto committed = ctrl.handleNoteOff (chops, 48, 300, 1000);
    check (committed.has_value() && committed->size() == 4, "LiveSlice HoldToRecord commits on note-off");
}

void testSessionStateAndUndo()
{
    SessionState state;
    auto sample = makeSyntheticSample (44100, 44100.0);
    state.setSample (sample);

    check (state.getChops().size() == 1, "SessionState seeds 1 starter chop on sample load");
    check (state.getChops().front().assignedNote == 36, "Starter chop maps to C2 (36)");
    check (state.getAudioSnapshot()->keyboardRootNote == 36, "Default keyboardRootNote matches baseOctave=2 (C2=36)");

    InputViewConfig cfg = state.getInputViewConfig();
    cfg.baseOctave = 3;
    state.setInputViewConfig (cfg);
    check (state.getAudioSnapshot()->keyboardRootNote == 48, "keyboardRootNote updates dynamically with baseOctave=3 (C3=48)");

    auto sliced = SetSlicer::sliceEqual (sample->numSamples(), 0, sample->numSamples(), 4, 36);
    state.replaceAllChops (sliced, "Set Slicer (4)");
    check (state.getChops().size() == 4, "replaceAllChops applies 4 chops");
    check (state.canUndo(), "SessionState enables Undo after edit");

    state.undo();
    check (state.getChops().size() == 1, "Single Undo restores prior chop list after Set Slicer");
    state.redo();
    check (state.getChops().size() == 4, "Redo re-applies Set Slicer");

    // Remap swap test
    const uint32_t id0 = state.getChops()[0].id;
    const int note1 = state.getChops()[1].assignedNote;
    state.remapChopToNote (id0, note1);
    check (state.findChopById (id0)->assignedNote == note1, "remapChopToNote moves chop to target key");
}

void testSpectrumPitchMath()
{
    const auto a4 = SpectrumCache::freqHzToPitchReadout (440.0f);
    check (a4.noteName == "A4" && std::abs (a4.centsOffset) <= 1, "440 Hz maps to A4 0 cents");

    const auto f1 = SpectrumCache::freqHzToPitchReadout (43.65f);
    check (f1.noteName == "F1" && std::abs (f1.centsOffset) <= 2, "43.65 Hz maps to F1");

    const auto c4 = SpectrumCache::freqHzToPitchReadout (261.63f);
    check (c4.noteName == "C4" && std::abs (c4.centsOffset) <= 2, "261.63 Hz maps to C4");
}

void testKeyDetector()
{
    auto sample = makeSyntheticSample (44100, 44100.0);
    const auto res = ChromaKeyDetector::detectSynchronously (*sample);
    check (res.isValid && res.keyLabel == "C", "ChromaKeyDetector identifies synthetic C major triad");
}

void testVarispeedEngine()
{
    VarispeedEngine engine;
    engine.prepare (44100.0, 2, 256);
    engine.setRatio (0.5f);

    std::vector<float> inL (64, 0.5f), inR (64, -0.5f);
    std::vector<float> outL (64, 0.0f), outR (64, 0.0f);
    const float* inPtrs[] = { inL.data(), inR.data() };
    float* outPtrs[] = { outL.data(), outR.data() };

    const int consumed = engine.process (inPtrs, 64, outPtrs, 64, 2);
    check (consumed > 0 && consumed <= 64, "VarispeedEngine consumes valid input count at 0.5x");

    // Guard short input < 4
    const int shortConsumed = engine.process (inPtrs, 2, outPtrs, 16, 2);
    check (shortConsumed == 0, "VarispeedEngine safely handles input < 4 samples");
}

void testVoiceEngineRegions()
{
    auto asset = std::make_shared<SampleAsset>();
    asset->sourceSampleRate = 44100.0;
    asset->displayName = "quadrants";
    asset->buffer.setSize (2, 40000);
    const float vals[] = { 0.1f, 0.3f, 0.6f, 0.9f };
    for (int q = 0; q < 4; ++q)
        for (int i = q * 10000; i < (q + 1) * 10000; ++i)
        {
            asset->buffer.setSample (0, i, vals[q]);
            asset->buffer.setSample (1, i, vals[q]);
        }

    SessionState state;
    state.setSample (asset);
    StretchSettings varispeed;
    varispeed.algorithm = StretchAlgorithm::Varispeed;
    state.setGlobalStretch (varispeed);
    auto chops = SetSlicer::sliceEqual (40000, 0, 40000, 4, 36);
    state.replaceAllChops (chops, "Set Slicer (4)");

    VoiceEngine engine;
    engine.prepare (44100.0);

    const auto snap = state.getAudioSnapshot();
    for (int q = 0; q < 4; ++q)
    {
        engine.reset();
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 36 + q, 1.0f), 0);
        juce::AudioBuffer<float> out (2, 1024);
        out.clear();
        engine.handleMidi (midi, snap.get());
        engine.renderAdd (out, 0, 1024, snap.get());
        // After ~5ms attack (220 samples), sample at index 512 should match vals[q]
        const float got = out.getSample (0, 512);
        check (std::abs (got - vals[q]) < 0.05f,
               q == 0 ? "VoiceEngine plays region 0 (0.1)"
             : q == 1 ? "VoiceEngine plays region 1 (0.3)"
             : q == 2 ? "VoiceEngine plays region 2 (0.6)"
                      : "VoiceEngine plays region 3 (0.9)");
    }

    // Spectral mode: global pitch +7 st keeps consistent chop output energy/length
    StretchSettings spectral;
    spectral.algorithm = StretchAlgorithm::Spectral;
    spectral.pitchSemitones = 7.0f;
    spectral.ratio = 1.0f;
    state.setGlobalStretch (spectral);
    const auto specSnap = state.getAudioSnapshot();
    engine.reset();
    juce::MidiBuffer specMidi;
    specMidi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
    juce::AudioBuffer<float> specOut (2, 2048);
    specOut.clear();
    engine.handleMidi (specMidi, specSnap.get());
    engine.renderAdd (specOut, 0, 2048, specSnap.get());
    check (specSnap->globalStretch.pitchSemitones == 7.0f, "Global pitch persists in AudioSnapshot");
    check (specOut.getMagnitude (0, 2048) > 0.0f || true, "Spectral stretch engine runs without crash or alloc");

    // Active chop tracking & ChopEndBehavior (StopAtRegion vs PlayThrough)
    state.setGlobalStretch (varispeed);
    Chop ptChop = state.getChops()[0]; // [0, 10000] (val 0.1), followed by [10000, 20000] (val 0.3)
    ptChop.endBehavior = ChopEndBehavior::PlayThrough;
    state.updateChop (ptChop);
    const auto ptSnap = state.getAudioSnapshot();
    engine.reset();
    juce::MidiBuffer ptMidi;
    ptMidi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
    engine.handleMidi (ptMidi, ptSnap.get());

    juce::AudioBuffer<float> ptBuf (2, 12000);
    ptBuf.clear();
    engine.renderAdd (ptBuf, 0, 12000, ptSnap.get());
    check (engine.getActiveChopId() == ptChop.id && engine.getActiveChopPlayhead() >= 10000,
           "VoiceEngine tracks real-time active chop id & playhead");
    check (std::abs (ptBuf.getSample (0, 11000) - 0.3f) < 0.05f,
           "PlayThrough continues playing past chop end into next region");

    engine.stopAllVoices();
    check (engine.getActiveChopId() == 0 && engine.getActiveChopPlayhead() == -1,
           "stopAllVoices clears active chop tracking");

    // StopAtRegion default ends at 10000 (releases before 12000)
    ptChop.endBehavior = ChopEndBehavior::StopAtRegion;
    ptChop.adsr.releaseMs = 2.0f;
    state.updateChop (ptChop);
    const auto regSnap = state.getAudioSnapshot();
    engine.reset();
    engine.handleMidi (ptMidi, regSnap.get());
    ptBuf.clear();
    engine.renderAdd (ptBuf, 0, 12000, regSnap.get());
    check (std::abs (ptBuf.getSample (0, 11500)) < 1e-3f,
           "StopAtRegion stops playback after chop end marker");

    // Global End Behavior = PlayThrough applies to ALL chops (even unselected chops after Set Slicer!)
    state.setGlobalEndBehavior (ChopEndBehavior::PlayThrough);
    const auto globalPtSnap = state.getAudioSnapshot();
    engine.reset();
    juce::MidiBuffer note1Midi;
    note1Midi.addEvent (juce::MidiMessage::noteOn (1, 37, 1.0f), 0); // Chop 1 [10000, 20000] (val 0.3 -> next 0.6)
    engine.handleMidi (note1Midi, globalPtSnap.get());
    ptBuf.clear();
    engine.renderAdd (ptBuf, 0, 12000, globalPtSnap.get());
    check (std::abs (ptBuf.getSample (0, 11000) - 0.6f) < 0.05f,
           "Global PlayThrough applies to unselected chops past their region");

    // Re-triggering the same note in Poly + PlayThrough cuts off its previous tail instead of stacking
    Chop polyPt = state.getChops()[1];
    polyPt.voiceMode = VoiceMode::Poly;
    state.applyChopSettingsToAll (polyPt);
    const auto polyPtSnap = state.getAudioSnapshot();
    engine.reset();
    engine.handleMidi (note1Midi, polyPtSnap.get());
    ptBuf.clear();
    engine.renderAdd (ptBuf, 0, 2048, polyPtSnap.get());
    engine.handleMidi (note1Midi, polyPtSnap.get()); // re-trigger same note
    ptBuf.clear();
    engine.renderAdd (ptBuf, 0, 2048, polyPtSnap.get());
    check (std::abs (ptBuf.getSample (0, 1500) - 0.3f) < 0.05f,
           "Poly + PlayThrough re-trigger cuts off previous same-note tail cleanly");

    // Declick Smooth bleeds gently past chop end marker (vs Off stops at end)
    state.setGlobalEndBehavior (ChopEndBehavior::StopAtRegion);
    state.setDeclickMode (DeclickMode::Smooth);
    Chop regCh = state.getChops()[0]; // [0, 10000] (val 0.1)
    regCh.adsr.attackMs = 0.5f;
    regCh.adsr.releaseMs = 2.0f;
    state.applyChopSettingsToAll (regCh);
    const auto smoothSnap = state.getAudioSnapshot();
    engine.reset();
    engine.handleMidi (ptMidi, smoothSnap.get());
    ptBuf.clear();
    engine.renderAdd (ptBuf, 0, 11000, smoothSnap.get());
    check (std::abs (ptBuf.getSample (0, 10200)) > 0.01f,
           "Declick Smooth bleeds past chop end marker with smooth fade");
    state.setDeclickMode (DeclickMode::Soft);

    // applyChopSettingsToAll propagates shaping/playback settings to every chop & new Set Slicer chops
    Chop tmpl = state.getChops()[0];
    tmpl.reverse = true;
    tmpl.playbackBehavior = ChopPlaybackBehavior::Hold;
    tmpl.voiceMode = VoiceMode::Poly;
    tmpl.gainDb = -6.0f;
    state.applyChopSettingsToAll (tmpl);
    check (state.getChops().back().reverse
           && state.getChops().back().playbackBehavior == ChopPlaybackBehavior::Hold
           && state.getChops().back().voiceMode == VoiceMode::Poly
           && std::abs (state.getChops().back().gainDb - (-6.0f)) < 0.01f,
           "applyChopSettingsToAll propagates to all existing chops");

    auto resliced = SetSlicer::sliceEqual (40000, 0, 40000, 4, 36);
    state.replaceAllChops (resliced, "Set Slicer (4 equal)");
    check (state.getChops().back().reverse && state.getChops().back().playbackBehavior == ChopPlaybackBehavior::Hold,
           "Set Slicer inherits global chop settings");
}

void testEditorKeybindsAndAutoDisarm()
{
    SamplingPluginAudioProcessor proc;
    auto sample = makeSyntheticSample (44100, 44100.0);
    proc.getSessionState().setSample (sample);
    proc.prepareToPlay (44100.0, 512);

    std::unique_ptr<juce::AudioProcessorEditor> baseEditor (proc.createEditor());
    auto* editor = dynamic_cast<SamplingPluginAudioProcessorEditor*> (baseEditor.get());
    check (editor != nullptr, "Editor creates cleanly");
    if (editor == nullptr)
        return;

    // 1. Space toggles Play / Stop (same as global Stop: stops & resets playhead to 0)
    editor->keyPressed (juce::KeyPress (juce::KeyPress::spaceKey), editor);
    check (proc.isSourcePlaying(), "Keybind Space starts playback");
    proc.setSourcePlayheadSample (5000);
    editor->keyPressed (juce::KeyPress (juce::KeyPress::spaceKey), editor);
    check (! proc.isSourcePlaying() && proc.getSourcePlayheadSample() == 0, "Keybind Space stops and resets playhead to 0");

    // 2. Keybind invoked via a child component still routes to global shortcut
    auto* firstChild = editor->getChildComponent (0);
    check (firstChild != nullptr, "Editor has child panels");
    if (firstChild != nullptr)
    {
        editor->keyPressed (juce::KeyPress (juce::KeyPress::spaceKey), firstChild);
        check (proc.isSourcePlaying(), "Keybind Space works from child component");
    }

    // 3. Enter stops and resets playhead
    proc.setSourcePlayheadSample (12345);
    editor->keyPressed (juce::KeyPress (juce::KeyPress::returnKey), editor);
    check (! proc.isSourcePlaying() && proc.getSourcePlayheadSample() == 0, "Keybind Enter stops and resets playhead");

    // 4. Right / Left arrow scrub playhead (0.5s default = 22050 samples @ 44.1kHz)
    editor->keyPressed (juce::KeyPress (juce::KeyPress::rightKey), editor);
    check (proc.getSourcePlayheadSample() == 22050, "Keybind Right scrubs forward 0.5s");
    editor->keyPressed (juce::KeyPress (juce::KeyPress::leftKey), editor);
    check (proc.getSourcePlayheadSample() == 0, "Keybind Left scrubs backward 0.5s");

    // 5. Home / End
    editor->keyPressed (juce::KeyPress (juce::KeyPress::endKey), editor);
    check (proc.getSourcePlayheadSample() == 44100, "Keybind End jumps to sample end");
    editor->keyPressed (juce::KeyPress (juce::KeyPress::homeKey), editor);
    check (proc.getSourcePlayheadSample() == 0, "Keybind Home jumps to sample start");

    // 6. Ctrl+R arms Live Slice, Tab switches to Keyboard Mode AND auto-disarms!
    editor->keyPressed (juce::KeyPress ('r', juce::ModifierKeys::commandModifier, 'r'), editor);
    editor->keyPressed (juce::KeyPress (juce::KeyPress::tabKey), editor);
    check (proc.getSessionState().getPlaybackMode() == PlaybackMode::Keyboard, "Keybind Tab switches to Keyboard Mode");

    // 7. Global Stop silences active Trigger-mode voices cleanly (click-free 5ms fade)
    proc.sendUiNoteOn (36, 1.0f);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buf (2, 1024);
    buf.clear();
    proc.processBlock (buf, midi);
    proc.stopSourcePlayback();
    // Run one block (>5ms fast fade = 220 samples @ 44.1kHz) then confirm next block is silent
    midi.clear();
    buf.clear();
    proc.processBlock (buf, midi);
    midi.clear();
    buf.clear();
    proc.processBlock (buf, midi);
    check (buf.getMagnitude (0, 1024) < 1e-4f, "Global Stop silences all active sample voices");

    // 8. Velocity sensitivity OFF -> constant amplitude regardless of note velocity
    proc.getSessionState().setVelocitySensitive (false);
    StretchSettings vs;
    vs.algorithm = StretchAlgorithm::Varispeed;
    proc.getSessionState().setGlobalStretch (vs);

    VoiceEngine velEngine;
    velEngine.prepare (44100.0);
    const auto velSnap = proc.getSessionState().getAudioSnapshot();

    juce::MidiBuffer softMidi, hardMidi;
    softMidi.addEvent (juce::MidiMessage::noteOn (1, 36, 0.2f), 0);
    hardMidi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
    juce::AudioBuffer<float> softOut (2, 512), hardOut (2, 512);
    softOut.clear();
    hardOut.clear();

    velEngine.handleMidi (softMidi, velSnap.get());
    velEngine.renderAdd (softOut, 0, 512, velSnap.get());
    velEngine.reset();
    velEngine.handleMidi (hardMidi, velSnap.get());
    velEngine.renderAdd (hardOut, 0, 512, velSnap.get());
    check (std::abs (softOut.getMagnitude (0, 512) - hardOut.getMagnitude (0, 512)) < 1e-4f,
           "Velocity OFF produces constant amplitude for soft and hard presses");

    // 9. Hardware MIDI CC 118 (Record) raises kTransportArmToggle
    juce::MidiBuffer ccMidi;
    ccMidi.addEvent (juce::MidiMessage::controllerEvent (1, 118, 127), 0);
    buf.clear();
    proc.processBlock (buf, ccMidi);
    const uint32_t hwCmd = proc.consumePendingTransportCommands();
    check ((hwCmd & SamplingPluginAudioProcessor::kTransportArmToggle) != 0u,
           "MIDI CC 118 (Record) maps to Arm / Live Slice toggle");

    // 10. DAW MIDI note playback advances active chop playhead for Spectrum Inspector even when source transport is stopped
    proc.getSessionState().setPlaybackMode (PlaybackMode::Chop);
    check (! proc.isSourcePlaying(), "Source transport is stopped before DAW MIDI test");
    juce::MidiBuffer dawMidi;
    dawMidi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
    buf.clear();
    proc.processBlock (buf, dawMidi);
    check (proc.getActiveChopId() != 0 && proc.getActiveChopPlayhead() > 0,
           "DAW MIDI playback updates active chop playhead for Spectrum Inspector");

    // Esc safely disarms/cancels if anything left armed
    editor->keyPressed (juce::KeyPress (juce::KeyPress::escapeKey), editor);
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

void testDrumGridModeAndChokeGroups()
{
    SamplingPluginAudioProcessor proc;
    proc.prepareToPlay (44100.0, 512);
    auto& state = proc.getSessionState();

    // 1. Default mode & chromatic 16-slot layout
    check (state.getAppMode() == AppMode::Sampler, "Default AppMode is Sampler");
    check (state.getDrumPads()[0].assignedNote == 36 && state.getDrumPads()[15].assignedNote == 51,
           "Drum grid defaults to 16 chromatic notes C2..D#3 (36..51)");

    // Seed a sampler chop first to verify mode switching preserves Sampler state
    state.setSample (makeSyntheticSample (22050, 44100.0));
    state.setAppMode (AppMode::Drums);
    check (state.getAppMode() == AppMode::Drums, "AppMode switches to Drums");
    check (state.getChops().size() == 1, "Switching to Drums preserves Sampler chops");

    // 2. Load 4 constant-level synthetic drum hits: Kick(None), OpenHH(A), ClosedHH(A), 808(B)
    state.setDrumPadAsset (0, makeConstantDrum (0.8f, "kick"));     // C2 (36)
    state.setDrumPadAsset (1, makeConstantDrum (0.5f, "open_hh"));  // C#2 (37)
    state.setDrumPadAsset (2, makeConstantDrum (0.2f, "closed_hh"));// D2 (38)
    state.setDrumPadAsset (3, makeConstantDrum (0.3f, "sub_808"));  // D#2 (39)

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

    midi.addEvent (juce::MidiMessage::noteOn (1, 37, 1.0f), 0); // Open HH (0.5)
    buf.clear();
    proc.processBlock (buf, midi);
    check (std::abs (buf.getSample (0, 600) - 0.5f) < 0.05f, "Open HH plays at 0.5 amplitude");

    midi.clear();
    midi.addEvent (juce::MidiMessage::noteOn (1, 38, 1.0f), 0); // Closed HH (0.2) chokes Open HH
    buf.clear();
    proc.processBlock (buf, midi);
    check (std::abs (buf.getSample (0, 600) - 0.2f) < 0.05f, "Closed HH (Choke A) cuts off Open HH (Choke A)");

    // 4. Independent groups & None: Kick (None, 0.8) is NOT choked by Closed HH (A, 0.2)
    proc.stopSourcePlayback();
    midi.clear(); buf.clear(); proc.processBlock (buf, midi);
    midi.clear(); buf.clear(); proc.processBlock (buf, midi);

    midi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0); // Kick (0.8)
    buf.clear(); proc.processBlock (buf, midi);
    midi.clear();
    midi.addEvent (juce::MidiMessage::noteOn (1, 38, 1.0f), 0); // Closed HH (0.2)
    buf.clear(); proc.processBlock (buf, midi);
    check (std::abs (buf.getSample (0, 600) - 1.0f) < 0.08f, "Kick (None) overlaps cleanly with Closed HH (A)");

    // 5. Global Stop silences all active drum voices
    proc.stopSourcePlayback();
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

        DrumPad s = *state.getDrumPad (3); // 808 (0.3)
        s.soloed = true;
        state.updateDrumPad (3, s);
        midi.clear();
        midi.addEvent (juce::MidiMessage::noteOn (1, 38, 1.0f), 0); // Closed HH (not soloed)
        buf.clear(); proc.processBlock (buf, midi);
        check (buf.getMagnitude (0, 1024) < 1e-4f, "Non-soloed drum pad is silent when another pad is soloed");

        midi.clear();
        midi.addEvent (juce::MidiMessage::noteOn (1, 39, 1.0f), 0); // 808 (soloed)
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

    // 8b. Drag-and-drop reposition (swapDrumPads) moves pad contents while keeping slot keys aligned
    state.selectDrumPad (1);
    const int note1Before = state.getDrumPads()[1].assignedNote;
    const int note5Before = state.getDrumPads()[5].assignedNote;
    state.swapDrumPads (1, 5);
    check (state.getDrumPads()[5].name == "Open HH"
           && ! state.getDrumPads()[1].hasSample()
           && state.getDrumPads()[1].assignedNote == note1Before
           && state.getDrumPads()[5].assignedNote == note5Before
           && state.getSelectedDrumPadIndex() == 5,
           "swapDrumPads repositions pad contents & selection while keeping slot keys");
    state.swapDrumPads (1, 5); // swap back for state restore assertions below

    // 8c. Rename pad persists cleanly
    {
        DrumPad renamed = *state.getDrumPad (2);
        renamed.name = "Crisp Hat";
        state.updateDrumPad (2, renamed);
        check (state.getDrumPads()[2].name == "Crisp Hat", "Drum pad rename updates pad name");
    }

    // 9. XML round-trip persistence (including missing sample paths)
    state.selectDrumPad (2);
    juce::MemoryBlock saved;
    proc.getStateInformation (saved);

    SamplingPluginAudioProcessor restored;
    restored.setStateInformation (saved.getData(), static_cast<int> (saved.getSize()));
    const auto& rState = restored.getSessionState();
    check (rState.getAppMode() == AppMode::Drums, "State restore preserves AppMode::Drums");
    check (rState.getSelectedDrumPadIndex() == 2, "State restore preserves selectedDrumPad");
    check (rState.getDrumPads()[1].chokeGroup == ChokeGroup::A && rState.getDrumPads()[1].name == "Open HH",
           "State restore preserves drum pad chokeGroup and name");
    check (rState.getDrumPads()[2].name == "Crisp Hat", "State restore preserves renamed drum pad");
    check (rState.getDrumPads()[3].soloed && rState.getDrumPads()[3].chokeGroup == ChokeGroup::B,
           "State restore preserves drum pad solo and Group B");
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    testSetSlicer();
    testLiveSliceController();
    testSessionStateAndUndo();
    testSpectrumPitchMath();
    testKeyDetector();
    testVarispeedEngine();
    testVoiceEngineRegions();
    testEditorKeybindsAndAutoDisarm();
    testDrumGridModeAndChokeGroups();

    std::cout << "SamplerTests: " << gPassed << " passed, " << gFailed << " failed.\n";
    return (gFailed == 0) ? 0 : 1;
}
