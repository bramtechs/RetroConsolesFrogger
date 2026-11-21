@echo off

call compile.bat
pushd "%~dp0"
Mesen.exe out/frogger.nes
popd