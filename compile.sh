#!/usr/bin/env bash
set -e

game_name="frogger"

rm -rf last_build

if [ -d out ]; then
    mv out last_build
fi

mkdir out

ca65 $game_name.s -g -o out/$game_name.o
ld65 -o out/$game_name.nes -C $game_name.cfg out/$game_name.o -m out/$game_name.map.txt -Ln out/$game_name.labels.txt --dbgfile out/$game_name.dbg && echo "Success!"

if [[ -n "$1" ]]; then
    "$1" out/$game_name.nes
fi
