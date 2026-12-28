#!/bin/sh
# RetroModern's screens as pictures: look/shots.sh OUTDIR   (after tests/style_test.sh retromodern, which makes the tables)
cd "$(dirname "$0")/../../.." || exit 1
I="-Ifirmware/hal -Ifirmware/bsp/chip -Ifirmware/bsp/boards/fm1 -Ifirmware/src -Ibuild/style_retromodern/gen -Itests"
cc -O1 -w $I '-DSTYLE_H="../../styles/retromodern/style.h"' -o build/style_retromodern/shots styles/retromodern/look/shots.c -lm || exit 1
[ -n "$1" ] || exit 0
for v in 15 6 9 16 24 25; do mkdir -p "$1/v$v"; ALL=1 SONG=3 build/style_retromodern/shots "$1/v$v" $v stills >/dev/null 2>&1 & done
mkdir -p "$1/in"; INTRO=1 build/style_retromodern/shots "$1/in" 16 >/dev/null 2>&1 &
wait
