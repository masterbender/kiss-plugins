# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 masterbender
cmake_minimum_required(VERSION 3.22)
project(RackPlugins VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(RACK_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND RACK_FORMATS AU)
endif()

# Shared GUI / processor code (header-only): look and feel, panel editor, LED meter, bypass, formatting.
add_library(RackCommon INTERFACE)
target_include_directories(RackCommon INTERFACE common)
target_compile_definitions(RackCommon INTERFACE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(RackCommon INTERFACE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

include(cmake/RackPlugin.cmake)

enable_testing()
add_subdirectory(tests)

add_subdirectory(compressor)
add_subdirectory(multi_compressor)
add_subdirectory(eq)
add_subdirectory(dynamic_eq)
add_subdirectory(reverb)
add_subdirectory(delay)
