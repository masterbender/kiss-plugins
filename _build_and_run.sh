#!/usr/bin/env bash
# Shared helper: configure + build one plugin, then launch its Standalone app.
# Usage: _build_and_run.sh <folder> <CMake target prefix> <product name>
set -euo pipefail

dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/$1"
target="$2"
product="$3"
build="$dir/build"

gen=()
if [[ ! -f "$build/CMakeCache.txt" ]] && command -v ninja >/dev/null; then gen=(-G Ninja); fi

cmake -S "$dir" -B "$build" "${gen[@]}" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --config Release --target "${target}_Standalone"

art="$build/${target}_artefacts/Release/Standalone"
case "$(uname -s)" in
    Darwin) open "$art/$product.app" ;;
    Linux)  "$art/$product" ;;
    *)      "$art/$product.exe" ;;
esac
