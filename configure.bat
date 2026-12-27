@echo off
rem ============================================================================
rem configure.bat -- build configuration entry (Windows; macOS/Linux: ./configure)
rem
rem Usage:
rem   configure.bat --with-qt=C:\Qt\6.12.1\msvc2022_64 [--prefix=C:\mxl2jpg]
rem                 [--lang=zh_CN^|zh_TW^|en_US] [--cc=cl] [--cxx=cl]
rem                 [--ninja=C:\path\ninja.exe] [--generator=Ninja]
rem                 [--build-dir=build] [--build-type=Release] [--verovio=DIR]
rem                 [--cjk-font=FILE] [--bravura-dir=DIR] [--jobs=8]
rem                 [--cmake-args="..."]
rem   cmake executable: from PATH, or set the CMAKE environment variable.
rem
rem Then:
rem   cmake --build build --parallel        (or: make / nmake / mingw32-make)
rem   cmake --install build                 (or: make install)
rem   ..\win-app\60-make-setup.bat          (or: make package; independent step)
rem
rem All options are forwarded verbatim to configure.cmake (shared core with
rem ./configure on macOS/Linux), which parses them -- cmd.exe splits '=' in
rem argv, so parsing must happen inside CMake, not here.
rem Keep this file pure ASCII (cmd parses .bat in the OEM codepage).
rem ============================================================================
setlocal
set "SRC_DIR=%~dp0"
if "%SRC_DIR:~-1%"=="\" set "SRC_DIR=%SRC_DIR:~0,-1%"
if not defined CMAKE set "CMAKE=cmake"
"%CMAKE%" -DSRC_DIR="%SRC_DIR%" "-DCONFIGURE_ARGS=%*" -P "%SRC_DIR%\configure.cmake"
exit /b %ERRORLEVEL%
