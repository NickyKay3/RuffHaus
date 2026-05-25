cmake_minimum_required(VERSION 3.24)

project(RuffHausPedal VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)

FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
)

FetchContent_MakeAvailable(juce)

juce_add_plugin(RuffHausPedal
    COMPANY_NAME "RuffHaus"
    PRODUCT_NAME "RuffHaus Pedal"
    PLUGIN_NAME "RuffHaus Pedal"
    BUNDLE_ID com.ruffhaus.pedal
    PLUGIN_MANUFACTURER_CODE RfHs
    PLUGIN_CODE RhPd
    FORMATS VST3
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx PitchShift
)

target_sources(RuffHausPedal
    PRIVATE
        src/PluginEditor.cpp
        src/PluginEditor.h
        src/PluginProcessor.cpp
        src/PluginProcessor.h
        src/PedalLookAndFeel.h
)

target_compile_definitions(RuffHausPedal
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(RuffHausPedal
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
