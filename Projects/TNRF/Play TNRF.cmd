@echo off
setlocal
pushd "%~dp0..\..\Build\windows-release\Runtime" || exit /b 1
RetroModernRuntime.exe --project "%~dp0TNRF.rmproject"
set "result=%errorlevel%"
popd
exit /b %result%
