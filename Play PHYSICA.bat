@echo off
rem Double-click to play PHYSICA (the E=mc2 Mass-Energy Observatory) on this PC.
rem Controls: Documentation\HOW_TO_PLAY.md, or the video guide in Documentation\Guide.
title PHYSICA
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\Play-Physica.ps1"
if errorlevel 1 pause
