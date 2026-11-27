cmake_minimum_required(VERSION 3.22)
project(VioletFX VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Staticki CRT: plugin radi bez instalacije VC++ redistributable-a
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(VioletFX
    COMPANY_NAME "Violet"
    PLUGIN_MANUFACTURER_CODE Vlet
    PLUGIN_CODE VfX1
    FORMATS VST3
    PRODUCT_NAME "VioletFX"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(VioletFX)

# Tvoja pozadina i logo: zameni Assets/background.png i Assets/logo.png
juce_add_binary_data(VioletFXAssets SOURCES Assets/background.png Assets/logo.png)

target_sources(VioletFX PRIVATE
    Source/PluginProcessor.cpp Source/PluginProcessor.h
    Source/PluginEditor.cpp Source/PluginEditor.h)

target_compile_definitions(VioletFX PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(VioletFX
    PRIVATE VioletFXAssets juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
