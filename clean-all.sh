#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 masterbender
# Remove build output for the whole suite.
#   ./clean-all.sh         delete compiled output but keep the downloaded JUCE sources (build/_deps/juce-src),
#                          so the next build does not need the network
#   ./clean-all.sh --all   delete the entire build/ folder, including JUCE
# Also removes the per-plugin */build folders left over from before the suite had a single top-level build.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
build="$root/build"

rm -rf "$root"/compressor/build "$root"/multi_compressor/build "$root"/eq/build "$root"/dynamic_eq/build "$root"/reverb/build "$root"/delay/build

if [[ "${1:-}" == "--all" ]]; then
    rm -rf "$build"
    echo "Removed $build"
elif [[ -d "$build" ]]; then
    find "$build" -mindepth 1 -maxdepth 1 ! -name _deps -exec rm -rf {} +
    [[ -d "$build/_deps" ]] && find "$build/_deps" -mindepth 1 -maxdepth 1 ! -name juce-src -exec rm -rf {} +
    echo "Cleaned $build (kept JUCE sources; use --all to remove them too)"
else
    echo "Nothing to clean"
fi
