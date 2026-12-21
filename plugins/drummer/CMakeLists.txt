set(DRUMMER_VERSION "0.1.0" CACHE STRING "Drummer plugin version")

set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
endif()

juce_add_plugin(Drummer
    COMPANY_NAME "EssentialSounds"
    BUNDLE_ID "com.essentialsounds.drummer"
    PLUGIN_MANUFACTURER_CODE EsSn
    PLUGIN_CODE Drm1
    PRODUCT_NAME "Drummer"
    VERSION "${DRUMMER_VERSION}"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/assets/drummer-icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/assets/drummer-icon.png"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS ${PLUGIN_FORMATS}
)

target_include_directories(Drummer
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_sources(Drummer
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginProcessor.h
        src/PluginEditor.cpp
        src/PluginEditor.h
        src/model/SampleAsset.h
        src/model/SessionTypes.h
        src/model/DrummerState.cpp
        src/model/DrummerState.h
        src/util/DiagnosticsLog.cpp
        src/util/DiagnosticsLog.h
        src/io/AudioFileLoader.cpp
        src/io/AudioFileLoader.h
        src/audio/DrumVoiceEngine.cpp
        src/audio/DrumVoiceEngine.h
        src/ui/DrummerHeaderBar.cpp
        src/ui/DrummerHeaderBar.h
        src/ui/RotaryKnob.cpp
        src/ui/RotaryKnob.h
        src/ui/MidiPianoView.cpp
        src/ui/MidiPianoView.h
        src/ui/QwertyKeyboardView.cpp
        src/ui/QwertyKeyboardView.h
        src/ui/DrumGridView.cpp
        src/ui/DrumGridView.h
        src/ui/DrumPadInspectorStrip.cpp
        src/ui/DrumPadInspectorStrip.h
)

clap_juce_extensions_plugin(
    TARGET Drummer
    CLAP_ID "com.essentialsounds.drummer"
    CLAP_FEATURES instrument drum-machine stereo
)

target_compile_definitions(Drummer
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_USE_MP3AUDIOFORMAT=1
)

target_link_libraries(Drummer
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

add_executable(DrummerTests
    tests/DrummerTests.cpp
)

target_include_directories(DrummerTests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(DrummerTests
    PRIVATE
        Drummer
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_audio_devices
        juce::juce_audio_processors
        juce::juce_gui_basics
        juce::juce_events
)

add_test(NAME DrummerTests COMMAND DrummerTests)
