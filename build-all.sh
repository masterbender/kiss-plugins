#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 masterbender
# Build every plugin in the suite (VST3, AU on macOS, Standalone) into ./build,
# then copy the AU plugins (*.component) into ./artifacts for easy transfer to a DAW machine.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
build="$root/build"
artifacts="$root/artifacts"

gen=()
if [[ ! -f "$build/CMakeCache.txt" ]] && command -v ninja >/dev/null; then gen=(-G Ninja); fi

# macOS: universal binaries (Apple Silicon + Intel) unless OSX_ARCHS overrides, e.g. OSX_ARCHS=arm64 ./build-all.sh
arch=()
if [[ "$(uname)" == Darwin ]]; then arch=("-DCMAKE_OSX_ARCHITECTURES=${OSX_ARCHS:-arm64;x86_64}"); fi

cmake -S "$root" -B "$build" ${gen[@]+"${gen[@]}"} ${arch[@]+"${arch[@]}"} -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --config Release

shopt -s nullglob
components=("$build"/*/*_artefacts/Release/AU/*.component)
if (( ${#components[@]} )); then
    mkdir -p "$artifacts"
    for c in "${components[@]}"; do
        rsync -a --delete "$c/" "$artifacts/$(basename "$c")/"
    done
    echo "Copied ${#components[@]} AU plugin(s) to $artifacts:"
    ls -1 "$artifacts"
fi
