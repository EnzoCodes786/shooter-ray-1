@echo off
rem Builds Carillon.exe next to this file. Needs CMake 3.20+, Ninja and a C++20 MinGW-w64 GCC on PATH.
cd /d "%~dp0"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build || exit /b 1
echo Done. Start Carillon.exe to play.
