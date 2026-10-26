#!/usr/bin/env bash
set -e

cd $(dirname $0)

rm -f frogger.o
rm -f frogger.nes
rm -f frogger.map.txt
rm -f frogger.labels.txt
rm -f frogger.nes.*
rm -f frogger.dbg

echo Compiling...
ca65 frogger.s -g -o frogger.o

echo Linking...
ld65 -o frogger.nes -C frogger.cfg frogger.o -m frogger.map.txt -Ln frogger.labels.txt --dbgfile frogger.dbg
echo Success!
