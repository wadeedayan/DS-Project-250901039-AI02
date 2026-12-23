@echo off
cd /d "%~dp0"
g++ -O2 -std=c++11 -Isrc gui/desktop.cpp -o playlist_gui.exe -lgdi32 -lwinmm -lshell32
if errorlevel 1 (pause & exit /b 1)
start "" playlist_gui.exe
