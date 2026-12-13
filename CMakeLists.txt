cmake_minimum_required(VERSION 3.22)

# Статическая среда выполнения MSVC, чтобы плагину не нужен был vcredist
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
# Универсальная сборка для macOS (Intel + Apple Silicon)
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(SadPlugin VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SadPlugin
    COMPANY_NAME "4SAD"
    PRODUCT_NAME "4SAD"
    PLUGIN_MANUFACTURER_CODE Sadm
    PLUGIN_CODE Sad4
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(SadPlugin PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp)

set(SAD_RENDERED_ASSETS
    assets/rendered/noise.png
    assets/rendered/tune.png
    assets/rendered/pitch.png
    assets/rendered/eq.png
    assets/rendered/cheq.png
    assets/rendered/comp.png
    assets/rendered/sat.png
    assets/rendered/deess.png
    assets/rendered/doubler.png
    assets/rendered/delay.png
    assets/rendered/reverb.png
    assets/rendered/stereo.png
    assets/rendered/flanger.png
    assets/rendered/chorus.png
    assets/rendered/phaser.png
    assets/rendered/flangus.png
    assets/rendered/limiter.png
    assets/rendered/knob.png)
juce_add_binary_data(SadPluginAssets
    NAMESPACE PluginAssets
    SOURCES ${SAD_RENDERED_ASSETS})
target_link_libraries(SadPlugin PRIVATE SadPluginAssets)

target_compile_options(SadPlugin PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

target_compile_definitions(SadPlugin PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(SadPlugin
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

option(4SAD_BUILD_TESTS "Build focused DSP verification tests" OFF)
if (4SAD_BUILD_TESTS)
    enable_testing()
    add_executable(PitchEngineTests tests/PitchEngineTests.cpp)
    target_include_directories(PitchEngineTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(PitchEngineTests PRIVATE
        JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
        JUCE_USE_CURL=0
        JUCE_WEB_BROWSER=0)
    target_link_libraries(PitchEngineTests
        PRIVATE
            juce::juce_audio_basics
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    add_test(NAME PitchEngineTests COMMAND PitchEngineTests)
endif()
