cmake_minimum_required(VERSION 3.22)
project(VoixClip VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(VoixClip
    PRODUCT_NAME "VoixClip"
    COMPANY_NAME "MonStudio"
    PLUGIN_MANUFACTURER_CODE Mstu
    PLUGIN_CODE Vclp
    FORMATS AU
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(VoixClip PRIVATE Plugin.cpp)
target_compile_definitions(VoixClip PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(VoixClip PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
