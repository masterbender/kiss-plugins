#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 masterbender
# Shared helper: configure + build one plugin from the suite, then launch its Standalone app.
# Usage: _build_and_run.sh <plugin folder> <CMake target prefix> <product name>
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
folder="$1"
target="$2"
product="$3"
build="$root/build"

gen=()
if [[ ! -f "$build/CMakeCache.txt" ]] && command -v ninja >/dev/null; then gen=(-G Ninja); fi

cmake -S "$root" -B "$build" "${gen[@]}" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --config Release --target "${target}_Standalone"

art="$build/$folder/${target}_artefacts/Release/Standalone"
case "$(uname -s)" in
    Darwin) open "$art/$product.app" ;;
    Linux)  "$art/$product" ;;
    *)      "$art/$product.exe" ;;
esac
