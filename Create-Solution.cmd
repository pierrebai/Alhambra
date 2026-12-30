@echo off
setlocal
cd %~dp0
mkdir build
cd build
rem set QT6_DIR to where the Qt6 visual-studio 2022 64-bit files are installed,
rem for example C:\Outils\Qt\6.12.1\msvc2022_64
set Qt6_DIR=C:\Outils\Qt\6.12.1\msvc2022_64
set CMAKE_PREFIX_PATH=%QT6_DIR%
git submodule update
cmake .. -G "Visual Studio 17 2022" -DCMAKE_GENERATOR_TOOLSET=v143

