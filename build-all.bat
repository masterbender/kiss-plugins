@echo off
rem SPDX-License-Identifier: AGPL-3.0-or-later
rem Copyright (C) 2026 masterbender
rem Double-click or run from a terminal: builds everything and copies the VST3 plugins to artifacts\
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build-all.ps1" %*
