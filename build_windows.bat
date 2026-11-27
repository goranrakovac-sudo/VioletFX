@echo off
REM Potrebno: Visual Studio 2022 (Desktop C++), CMake, Git u PATH-u
cmake -B build -G "Visual Studio 17 2022" -A x64 || exit /b 1
cmake --build build --config Release --parallel || exit /b 1
echo.
echo Gotovo: build\VioletFX_artefacts\Release\VST3\VioletFX.vst3
echo Kopiraj u: C:\Program Files\Common Files\VST3\
