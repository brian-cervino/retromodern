#!/bin/sh
# The home page's sounds and moving screens -> docs/retromodern/ : home/make_media.sh WORKDIR
# (after tests/style_test.sh retromodern, which makes the tables; the encoding needs Docker's hl-video: ffmpeg, numpy, Pillow)
cd "$(dirname "$0")/../../.." || exit 1
W=${1:?a work folder}; mkdir -p "$W"; W=$(cd "$W" && pwd)
I="-Ifirmware/hal -Ifirmware/bsp/chip -Ifirmware/bsp/boards/fm1 -Ifirmware/src -Ibuild/style_retromodern/gen -Itests"
cc -O2 -w $I '-DSTYLE_H="../../styles/retromodern/style.h"' -o "$W/clips" styles/retromodern/home/clips.c -lm || exit 1
mkdir -p "$W/s0" "$W/fx" "$W/one"
"$W/clips" song "$W/s0" 0 16 &
for v in 6 9 16 24 25 15; do mkdir -p "$W/v$v"; "$W/clips" vis "$W/v$v" $v & done; wait
for e in 0 1 2 3 4 5 6 7 8; do "$W/clips" fx "$W/fx/$e.wav" $e & done; wait
for e in 9 10 11 12 13 14 15 16; do "$W/clips" fx "$W/fx/$e.wav" $e & done; wait
while IFS='|' read -r s p; do "$W/clips" one "$W/one/$(echo "$s" | tr 'A-Z &' 'a-z--' | tr -s '-').wav" "$s" "$p" & done <<L
TAPE STRINGS|0
FOUR SINGERS|0
STRINGS & BRASS|0
BIG ROOM|4
SUITCASE|0
VELVET GLIDE|1
WOOL BASS|3
RHYTHM BOX|4
TOY PIANO|1
WIND-UP BOX|2
SKIPPER|2
PAPER|4
L
wait
docker run --rm -v "$W":/w -v "$PWD/docs/retromodern":/o -v "$PWD/styles/retromodern/home":/h:ro hl-video python3 /h/encode.py
sh styles/retromodern/home/make_songs.sh "$W" plucker tiptoe || exit 1             # the other two songs: chosen from songs.py
for s in plucker tiptoe; do for x in flac webp; do cp "$W/songs/$s.$x" "docs/retromodern/song-$s.$x"; done; done
for s in seq drums arrange perform; do cp "styles/retromodern/guide/shots/$s.png" "docs/retromodern/screen-$s.png"; done
