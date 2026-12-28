#!/bin/sh
# songs.py's songs, balanced and recorded: home/make_songs.sh WORKDIR [SONG..] -> WORKDIR/songs/NAME.flac and .webp (after style_test.sh; Docker's hl-video)
cd "$(dirname "$0")/../../.." || exit 1
W=${1:?a work folder}/songs; shift; mkdir -p "$W"; W=$(cd "$W" && pwd)
I="-Ifirmware/hal -Ifirmware/bsp/chip -Ifirmware/bsp/boards/fm1 -Ifirmware/src -Ibuild/style_retromodern/gen -Itests"
cc -O2 -w $I '-DSTYLE_H="../../styles/retromodern/style.h"' -o "$W/clips" styles/retromodern/home/clips.c -lm || exit 1
cp build/style_retromodern/gen/felucca_tables.h "$W/tables.h"
N=$(python3 styles/retromodern/home/songs.py "$W" "$@") || exit 1
mix() { docker run --rm -v "$W":/w -v "$W":/o -v "$PWD/styles/retromodern/home":/h:ro hl-video python3 /h/mix.py "$@"; }
for n in $N; do
  mkdir -p "$W/$n"; rm -f "${W:?}/${n:?}"/?_???.ppm              # (a shorter song: none of the last one's pictures)
  for m in 1 2 4 8; do "$W/clips" play "$W/$n" "$W/$n.txt" 104,104,104,104 $m 0 & done; wait
done
mix levels $N || exit 1
for n in $N; do "$W/clips" play "$W/$n" "$W/$n.txt" "$(cat "$W/$n.lv")" 15 1 & done; wait
mix encode $N
