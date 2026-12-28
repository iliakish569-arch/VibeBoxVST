cmake_minimum_required(VERSION 3.22)
project(VibeBox VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)

add_subdirectory(JUCE)

juce_add_plugin(VibeBox
    COMPANY_NAME "VibeAudio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Vibe
    PLUGIN_CODE Vbox
    FORMATS VST3
    PRODUCT_NAME "VibeBox")

target_sources(VibeBox PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(VibeBox PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(VibeBox PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
