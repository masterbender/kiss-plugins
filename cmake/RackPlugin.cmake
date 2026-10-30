# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 masterbender
# rack_add_plugin(<target> PRODUCT_NAME <name> PLUGIN_CODE <4 chars> SOURCES <files...>)
# Defines one JUCE plugin (VST3, AU on macOS, Standalone) that links the shared code in common/.
function(rack_add_plugin target)
    cmake_parse_arguments(ARG "" "PRODUCT_NAME;PLUGIN_CODE" "SOURCES" ${ARGN})

    juce_add_plugin(${target}
        COMPANY_NAME "pad"
        PLUGIN_MANUFACTURER_CODE Padd
        PLUGIN_CODE ${ARG_PLUGIN_CODE}
        FORMATS ${RACK_FORMATS}
        PRODUCT_NAME "${ARG_PRODUCT_NAME}"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE)

    target_sources(${target} PRIVATE ${ARG_SOURCES})
    target_link_libraries(${target} PRIVATE RackCommon)
endfunction()
