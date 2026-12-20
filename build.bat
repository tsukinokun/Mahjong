@echo off
rem ---------------------------------------------------------------------------
rem Mahjong build.
rem   build.bat            ... Debug
rem   build.bat Release    ... Release
rem Prints nothing on success, only error lines on failure.
rem premake runs on every build so that new source files are picked up.
rem (This file is kept ASCII-only so that its encoding does not matter to cmd.)
rem ---------------------------------------------------------------------------
setlocal

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Debug"

set "ROOT=%~dp0"
set "ENGINE=%ROOT%External\TsukinoEngine"
set "SLN=%ROOT%.build\Mahjong.sln"

call "%ENGINE%\Tools\premake\find-msbuild.cmd"

if not exist "%MSBUILD%" (
    echo build.bat: MSBuild not found. Install Visual Studio 2022 with the "Desktop development with C++" workload.
    exit /b 1
)

pushd "%ROOT%"
"%ENGINE%\vendor\premake5.exe" vs2022 >nul
set "PREMAKE_RESULT=%ERRORLEVEL%"
popd
if not "%PREMAKE_RESULT%"=="0" exit /b 1

if not exist "%ROOT%packages" (
    "%MSBUILD%" "%SLN%" -t:restore -p:RestorePackagesConfig=true -p:Configuration=%CONFIG% -p:Platform=x64 -nologo -v:q -clp:"ErrorsOnly;NoSummary"
    if errorlevel 1 exit /b 1
)

"%MSBUILD%" "%SLN%" /p:Configuration=%CONFIG% /p:Platform=x64 /m /nologo /v:q /clp:"ErrorsOnly;NoSummary"
exit /b %ERRORLEVEL%
