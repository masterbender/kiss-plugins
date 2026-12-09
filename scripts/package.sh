#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 masterbender
# Package the Release build into one archive for this platform, as attached to GitHub releases:
#   dist/kiss-plugins-<label>-<platform>.zip (.tar.gz on Linux) with VST3/, AU/ (macOS), Standalone/, LICENSE, INSTALL.txt
# Usage: scripts/package.sh <label> <platform>     e.g. scripts/package.sh 0.2.0 macos-universal
# Archives are made on the build machine so executable bits and bundle layout survive.
set -euo pipefail

label=${1:?usage: $0 <label> <platform>}
platform=${2:?usage: $0 <label> <platform>}
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
name="kiss-plugins-$label-$platform"
stage="$root/dist/$name"

rm -rf "$stage" && mkdir -p "$stage"
shopt -s nullglob
copied=0
for format in VST3 AU Standalone; do
    items=("$root"/build/*/*_artefacts/Release/"$format"/*)
    (( ${#items[@]} )) || continue
    mkdir -p "$stage/$format"
    for item in "${items[@]}"; do
        case "$item" in *.pdb|*.exp|*.lib|*.ilk) continue ;; esac   # Windows linker by-products
        cp -R "$item" "$stage/$format/"
        copied=$((copied + 1))
    done
done
(( copied )) || { echo "no plugins in build/*/*_artefacts/Release: build first" >&2; exit 1; }
cp "$root/LICENSE" "$stage/"

case "$platform" in
    macos*) cat > "$stage/INSTALL.txt" <<'EOF'
KISS Plugins for macOS (Apple Silicon and Intel, macOS 11 or later)

1. Copy the plugins:
     VST3/*.vst3       ->  ~/Library/Audio/Plug-Ins/VST3/
     AU/*.component    ->  ~/Library/Audio/Plug-Ins/Components/
   Standalone/*.app run without a DAW (Options: pick the audio device).
2. The builds are not notarized. Remove the download quarantine once, in Terminal:
     xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Rack*.vst3 ~/Library/Audio/Plug-Ins/Components/Rack*.component
3. Rescan plugins in your DAW. Logic: if a plugin is missing, run  killall -9 AudioComponentRegistrar  and restart Logic.

Source, help and licence (AGPL-3.0-or-later): https://github.com/masterbender/kiss-plugins
EOF
    ;;
    windows*) cat > "$stage/INSTALL.txt" <<'EOF'
KISS Plugins for Windows (64-bit)

1. Copy VST3\*.vst3 to  C:\Program Files\Common Files\VST3\
   Standalone\*.exe run without a DAW (Options: pick the audio device).
2. Rescan plugins in your DAW.
   Windows SmartScreen may warn about the unsigned standalone apps: More info -> Run anyway.

Source, help and licence (AGPL-3.0-or-later): https://github.com/masterbender/kiss-plugins
EOF
    ;;
    linux*) cat > "$stage/INSTALL.txt" <<'EOF'
KISS Plugins for Linux (x86-64)

1. Copy VST3/*.vst3 to  ~/.vst3/
   Standalone/* run without a DAW (Options: pick the audio device).
2. Rescan plugins in your DAW.
   Needs the usual desktop libraries (ALSA, FreeType, fontconfig, X11); JACK is used if installed.

Source, help and licence (AGPL-3.0-or-later): https://github.com/masterbender/kiss-plugins
EOF
    ;;
esac

if [[ "$platform" == macos* ]]; then
    # Ad-hoc signature: Apple Silicon refuses to load unsigned code. Not notarized, hence the xattr step in INSTALL.txt.
    for bundle in "$stage"/*/*.vst3 "$stage"/*/*.component "$stage"/*/*.app; do
        codesign --force --deep --sign - "$bundle"
    done
fi

cd "$root/dist"
case "$platform" in
    macos*)   ditto -c -k --norsrc --noextattr --noqtn --keepParent "$name" "$name.zip"; out="$name.zip" ;;
    windows*) 7z a -tzip -bso0 "$name.zip" "$name" ; out="$name.zip" ;;
    *)        tar -czf "$name.tar.gz" "$name"; out="$name.tar.gz" ;;
esac
rm -rf "$stage"
echo "dist/$out"
