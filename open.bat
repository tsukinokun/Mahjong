@echo off
rem ---------------------------------------------------------------------------
rem Regenerate the project files and open the solution in Visual Studio.
rem Run this after adding or removing source files, too.
rem (This file is kept ASCII-only so that its encoding does not matter to cmd.)
rem ---------------------------------------------------------------------------
setlocal
cd /d "%~dp0"

set "PREMAKE=External\TsukinoEngine\vendor\premake5.exe"
if not exist "%PREMAKE%" (
    echo open.bat: TsukinoEngine not found. Run: git submodule update --init --recursive
    pause
    exit /b 1
)

"%PREMAKE%" vs2022
if errorlevel 1 (
    echo open.bat: premake failed.
    pause
    exit /b 1
)

start "" ".build\Mahjong.sln"
