# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 masterbender
cmake_minimum_required(VERSION 3.22)

# Release builds pass -DRACK_VERSION=x.y.z (from the git tag); it becomes the version the hosts show.
set(RACK_VERSION 0.1.0 CACHE STRING "Version of the plugin suite (x.y.z)")
# Binaries that run on macOS 11+ (the first with Apple Silicon), not just on the build machine's macOS.
# FORCE only when unset, so an older build folder's empty cache entry is replaced but a -D value is kept.
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "Minimum macOS version" FORCE)
endif()
# Windows: link the C++ runtime statically, so users do not need the Visual C++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(RackPlugins VERSION ${RACK_VERSION})

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

option(RACK_BUILD_SCREENSHOTS "Build <Plugin>_Screenshot tools that render each editor to a PNG" OFF)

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
