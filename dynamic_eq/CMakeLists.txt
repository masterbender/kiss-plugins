# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 masterbender
rack_add_plugin(RackDynamicEQ
    PRODUCT_NAME "Rack Dynamic EQ"
    PLUGIN_CODE Rde1
    SOURCES
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
