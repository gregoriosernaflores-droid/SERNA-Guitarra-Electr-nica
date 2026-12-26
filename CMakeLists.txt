cmake_minimum_required(VERSION 3.22)
project(SernaGuitarra VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Serna
    COMPANY_NAME "SERNA"
    PLUGIN_MANUFACTURER_CODE Srna
    PLUGIN_CODE Sgtr
    FORMATS VST3 Standalone
    PRODUCT_NAME "SERNA Guitarra Electronica"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(SernaAssets SOURCES Assets/arte.png)

target_sources(Serna PRIVATE Source/plugin/PluginProcessor.cpp Source/plugin/PluginEditor.cpp)
target_compile_definitions(Serna PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
if(MSVC)
    target_compile_options(Serna PUBLIC /utf-8)
endif()
target_link_libraries(Serna
    PRIVATE SernaAssets juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
