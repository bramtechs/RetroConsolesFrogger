@echo off

call compile.bat
if errorlevel 1 exit /b %errorlevel%

pushd "%~dp0"
Mesen.exe out/frogger.nes
popd