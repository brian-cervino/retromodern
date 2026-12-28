#!/bin/sh
# the manual's screen pictures, drawn by the firmware: sh styles/retromodern/guide/screens.sh OUTDIR   (after tests/style_test.sh retromodern)
H="$(cd "$(dirname "$0")" && pwd)"; cd "$H/../../.." || exit 1
I="-Ifirmware/hal -Ifirmware/bsp/chip -Ifirmware/bsp/boards/fm1 -Ifirmware/src -Ibuild/style_retromodern/gen -Itests"
mkdir -p "$1"; cc -O1 -w $I '-DSTYLE_H="../../styles/retromodern/style.h"' -o "$1/screens" "$H/screens.c" -lm || exit 1
for v in 15 6 9 16 24 25; do mkdir -p "$1/v$v"; ALL=1 SONG=${SONG:-3} "$1/screens" "$1/v$v" $v stills >/dev/null 2>&1 & done
wait
