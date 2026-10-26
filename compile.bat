
@echo off
setlocal

set "game_name=frogger"

if exist last_build rmdir /s /q last_build

if exist out (
    move out last_build
)

mkdir out

ca65 %game_name%.s -g -o out/%game_name%.o
if errorlevel 1 exit /b %errorlevel%

ld65 -o out/%game_name%.nes -C %game_name%.cfg out/%game_name%.o -m out/%game_name%.map.txt -Ln out/%game_name%.labels.txt --dbgfile out/%game_name%.dbg
if errorlevel 1 exit /b %errorlevel%

if not "%~1"=="" (
    "%~1" out/%game_name%.nes
)

endlocal