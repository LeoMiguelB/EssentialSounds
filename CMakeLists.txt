cmake_minimum_required(VERSION 3.22)

project(Chopper VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.18-security
    GIT_SHALLOW TRUE
)

# Pin GIT_TAG to the exact commit SHA after the first successful configure.
FetchContent_Declare(
    clap_juce_extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG main
    GIT_SHALLOW TRUE
)

FetchContent_Declare(
    signalsmith_stretch
    GIT_REPOSITORY https://github.com/Signalsmith-Audio/signalsmith-stretch.git
    GIT_TAG 1.4.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(JUCE clap_juce_extensions signalsmith_stretch)

set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
endif()

juce_add_plugin(SamplingPlugin
    COMPANY_NAME "ChopperAudio"
    BUNDLE_ID "com.chopperaudio.chopper"
    PLUGIN_MANUFACTURER_CODE Chpr
    PLUGIN_CODE Chp1
    PRODUCT_NAME "Chopper"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/assets/chopper-icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/assets/chopper-icon.png"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS ${PLUGIN_FORMATS}
)

target_include_directories(SamplingPlugin
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_sources(SamplingPlugin
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginProcessor.h
        src/PluginEditor.cpp
        src/PluginEditor.h
        src/model/SampleAsset.h
        src/model/SessionTypes.h
        src/model/SessionState.cpp
        src/model/SessionState.h
        src/util/DiagnosticsLog.cpp
        src/util/DiagnosticsLog.h
        src/io/AudioFileLoader.cpp
        src/io/AudioFileLoader.h
        src/audio/VoiceEngine.cpp
        src/audio/VoiceEngine.h
        src/audio/ReferenceSine.cpp
        src/audio/ReferenceSine.h
        src/dsp/stretch/TimeStretchEngine.h
        src/dsp/stretch/VarispeedEngine.cpp
        src/dsp/stretch/VarispeedEngine.h
        src/dsp/stretch/SpectralStretchEngine.cpp
        src/dsp/stretch/SpectralStretchEngine.h
        src/workflows/SetSlicer.cpp
        src/workflows/SetSlicer.h
        src/workflows/LiveSliceController.cpp
        src/workflows/LiveSliceController.h
        src/analysis/KeyDetector.cpp
        src/analysis/KeyDetector.h
        src/analysis/SpectrumAnalyzer.cpp
        src/analysis/SpectrumAnalyzer.h
        src/ui/HeaderBar.cpp
        src/ui/HeaderBar.h
        src/ui/Toolbar.cpp
        src/ui/Toolbar.h
        src/ui/EmptyStateView.cpp
        src/ui/EmptyStateView.h
        src/ui/TimelineView.cpp
        src/ui/TimelineView.h
        src/ui/RotaryKnob.cpp
        src/ui/RotaryKnob.h
        src/ui/ChopInspectorStrip.cpp
        src/ui/ChopInspectorStrip.h
        src/ui/MidiPianoView.cpp
        src/ui/MidiPianoView.h
        src/ui/QwertyKeyboardView.cpp
        src/ui/QwertyKeyboardView.h
        src/ui/SpectrumInspectorView.cpp
        src/ui/SpectrumInspectorView.h
        src/ui/DrumGridView.cpp
        src/ui/DrumGridView.h
        src/ui/DrumPadInspectorStrip.cpp
        src/ui/DrumPadInspectorStrip.h
)

clap_juce_extensions_plugin(
    TARGET SamplingPlugin
    CLAP_ID "com.chopperaudio.chopper"
    CLAP_FEATURES instrument sampler stereo
)

target_compile_definitions(SamplingPlugin
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_USE_MP3AUDIOFORMAT=1
)

target_link_libraries(SamplingPlugin
    PRIVATE
        signalsmith-stretch
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

enable_testing()

add_executable(SamplerTests
    tests/SamplerTests.cpp
)

target_include_directories(SamplerTests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(SamplerTests
    PRIVATE
        SamplingPlugin
        signalsmith-stretch
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_audio_devices
        juce::juce_audio_processors
        juce::juce_gui_basics
        juce::juce_events
)

add_test(NAME SamplerTests COMMAND SamplerTests)
