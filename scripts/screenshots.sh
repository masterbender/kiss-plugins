#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 masterbender
# Regenerate the README screenshots in docs/img/: renders every plugin editor offscreen (no window, no screen-recording
# permission) with a drum-like test signal running, then stacks the slim units into docs/img/rack.png (python3 + Pillow).
# Uses its own build folder (build-screenshots/, native architecture) and reuses JUCE from build/ if it is there.
# On Linux without a display, run it under xvfb-run.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build="$root/build-screenshots"
out="$root/docs/img"

args=(-DCMAKE_BUILD_TYPE=Release -DRACK_BUILD_SCREENSHOTS=ON)
[[ ! -f "$build/CMakeCache.txt" ]] && command -v ninja >/dev/null && args+=(-G Ninja)
[[ -d "$root/build/_deps/juce-src" ]] && args+=("-DFETCHCONTENT_SOURCE_DIR_JUCE=$root/build/_deps/juce-src")

cmake -S "$root" -B "$build" "${args[@]}"
cmake --build "$build" --config Release --parallel --target \
    RackCompressor_Screenshot RackMultiCompressor_Screenshot RackEQ_Screenshot \
    RackDynamicEQ_Screenshot RackReverb_Screenshot RackDelay_Screenshot

mkdir -p "$out"
shoot() {   # shoot <target> <png name> [paramId=value ...]
    local target="$1" name="$2"; shift 2
    local exe
    exe="$(find "$build" -type f -perm -u+x \( -name "$target" -o -name "$target.exe" \) | head -n1)"
    echo "$name.png"
    "$exe" "$out/$name.png" "$@"
}

# Settings chosen to show what each plugin does; everything else stays at its default.
shoot RackCompressor_Screenshot      compressor       threshold=-24 ratio=4 attack=5 release=120 makeup=6
shoot RackMultiCompressor_Screenshot multi_compressor b1_thr=-24 b2_thr=-20 b3_thr=-26 b4_thr=-30 b1_ratio=4 b2_ratio=3 b3_ratio=3 b4_ratio=2.5
shoot RackEQ_Screenshot              eq               b1_gain=4 b2_gain=-5 b2_q=2.5 b3_gain=3 b3_q=1.2 b4_gain=-3
shoot RackDynamicEQ_Screenshot       dynamic_eq       b1_gain=-6 b1_thr=-30 b2_gain=-8 b2_thr=-36 b2_q=2.5 b3_gain=4 b3_thr=-40 b4_gain=-6 b4_thr=-42
shoot RackReverb_Screenshot          reverb           predelay=20 size=0.7 decay=3.2 mix=0.35
shoot RackDelay_Screenshot           delay            time=375 feedback=0.45 mix=0.35 pingpong=1

if python3 -c 'import PIL' 2>/dev/null; then
    python3 - "$out" <<'EOF'
import sys
from pathlib import Path
from PIL import Image
out = Path(sys.argv[1])
names = ["eq", "compressor", "delay", "reverb"]
units = [Image.open(out / f"{n}.png").convert("RGB") for n in names]
gap = 6
w = max(u.width for u in units)
rack = Image.new("RGB", (w, sum(u.height for u in units) + gap * (len(units) - 1)), (10, 10, 11))
y = 0
for u in units:
    rack.paste(u, ((w - u.width) // 2, y))
    y += u.height + gap
rack.save(out / "rack.png", optimize=True)
print("rack.png")
EOF
else
    echo "python3 with Pillow not found: skipped docs/img/rack.png" >&2
fi
