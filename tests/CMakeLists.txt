# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 masterbender
add_executable(RackTests DspTests.cpp)
target_include_directories(RackTests PRIVATE ${CMAKE_SOURCE_DIR}/common)
target_link_libraries(RackTests PRIVATE
    juce::juce_audio_basics
    juce::juce_recommended_config_flags)
add_test(NAME dsp COMMAND RackTests)
