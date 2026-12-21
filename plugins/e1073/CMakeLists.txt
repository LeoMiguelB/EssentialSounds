set(E1073_VERSION "0.1.0" CACHE STRING "E1073 plugin version")

set(E1073_PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND E1073_PLUGIN_FORMATS AU)
endif()

juce_add_plugin(E1073
    COMPANY_NAME "EssentialSounds"
    BUNDLE_ID "com.essentialsounds.e1073"
    PLUGIN_MANUFACTURER_CODE EsSn
    PLUGIN_CODE E073
    PRODUCT_NAME "E1073"
    VERSION "${E1073_VERSION}"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS ${E1073_PLUGIN_FORMATS}
)

target_include_directories(E1073
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_sources(E1073
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginProcessor.h
        src/PluginEditor.cpp
        src/PluginEditor.h
        src/dsp/DspStage.h
        src/dsp/E1073Params.h
        src/dsp/InputTransformerStage.h
        src/dsp/PreampStage.h
        src/dsp/HighPassStage.h
        src/dsp/ShelfStage.h
        src/dsp/MidInductorStage.h
        src/dsp/OutputIronStage.h
        src/dsp/E1073Engine.h
        src/ui/NeveControls.h
        src/util/DiagnosticsLog.h
        src/util/DiagnosticsLog.cpp
)

clap_juce_extensions_plugin(
    TARGET E1073
    CLAP_ID "com.essentialsounds.e1073"
    CLAP_FEATURES audio-effect equalizer preamp stereo
)

target_compile_definitions(E1073
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(E1073
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

add_executable(E1073Tests
    tests/E1073Tests.cpp
)

target_include_directories(E1073Tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(E1073Tests
    PRIVATE
        juce::juce_dsp
        juce::juce_audio_basics
        juce::juce_core
)

target_compile_definitions(E1073Tests
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)

add_test(NAME E1073Tests COMMAND E1073Tests)
