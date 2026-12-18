@echo off
setlocal
if "%~1"=="" (
    echo Usage: build-plugin.cmd ^<pinned-PluginSDK-path^> [build-directory]
    exit /b 2
)
set "ROOT=%~dp0"
set "OUT=%ROOT%..\build\d2rl-melee-splash\windows-x64-release"
if not "%~2"=="" set "OUT=%~f2"
cmake --preset windows-x64-release -S "%ROOT%" -B "%OUT%" -DMELEE_SPLASH_SDK_ROOT="%~f1"
if errorlevel 1 exit /b %errorlevel%
cmake --build "%OUT%"
exit /b %errorlevel%
