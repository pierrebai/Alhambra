@echo off
setlocal
cd %~dp0
mkdir build
cd build
rem set QT6_DIR to where the Qt6 visual-studio 2019 64-bit files are installed,
rem for example C:\Outils\Qt\5.15.1\msvc2019_64
set Qt6_DIR=M:\Dev\Qt\6.8.3\msvc2022_64
set CMAKE_PREFIX_PATH=%QT6_DIR%
git submodule update
cmake .. -G "Visual Studio 18 2026" -DCMAKE_GENERATOR_TOOLSET=v145

