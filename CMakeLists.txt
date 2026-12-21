Cmake_minimum_required(VERSION 3.22)
project(MiPrimerEQ VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 7.0.12
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(MiPrimerEQ
    COMPANY_NAME "CN"
    PLUGIN_MANUFACTURER_CODE Cnmu
    PLUGIN_CODE Eq01
    FORMATS VST3 Standalone
    PRODUCT_NAME "Mi Primer EQ")

juce_generate_juce_header(MiPrimerEQ)

target_sources(MiPrimerEQ PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(MiPrimerEQ PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(MiPrimerEQ PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
