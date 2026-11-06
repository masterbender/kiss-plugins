# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 masterbender
# Windows: build every plugin in the suite (VST3, Standalone) into .\build,
# then copy the VST3 plugins (*.vst3) into .\artifacts for easy transfer to a DAW machine.
# Requires CMake >= 3.22 and Visual Studio 2022 (or Build Tools) with the "Desktop development with C++" workload.
#   powershell -ExecutionPolicy Bypass -File .\build-all.ps1
$ErrorActionPreference = 'Stop'

$root      = $PSScriptRoot
$build     = Join-Path $root 'build'
$artifacts = Join-Path $root 'artifacts'

cmake -S $root -B $build
if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }

cmake --build $build --config Release --parallel
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }

$plugins = Get-ChildItem -Path $build -Directory -Recurse -Filter '*.vst3' |
           Where-Object { $_.FullName -match '[\\/]Release[\\/]VST3[\\/]' }

if ($plugins) {
    New-Item -ItemType Directory -Force -Path $artifacts | Out-Null
    foreach ($p in $plugins) {
        $dest = Join-Path $artifacts $p.Name
        if (Test-Path $dest) { Remove-Item -Recurse -Force $dest }
        Copy-Item -Recurse -Path $p.FullName -Destination $dest
    }
    Write-Host "Copied $(@($plugins).Count) VST3 plugin(s) to ${artifacts}:"
    Get-ChildItem $artifacts | ForEach-Object { Write-Host "  $($_.Name)" }
}
else {
    Write-Warning 'No VST3 plugins found in the build output.'
}
