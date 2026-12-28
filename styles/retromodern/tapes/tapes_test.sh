#!/bin/sh
# RetroModern's own engines' tests (tapes_test.c: TAPES; strings_test.c: ETHER and SHINE; replay_test.c:
# sounds played again while they ring; organ_test.c: the organs' keys together), after tests/style_test.sh has made
# build/style_retromodern/gen. macOS.   tapes_test.sh [cost]
set -e
cd "$(dirname "$0")/../../.."
G=build/style_retromodern; I="-Itests -Ifirmware/hal -Ifirmware/bsp/chip -Ifirmware/bsp/boards/fm1 -Ifirmware/src -I$G/gen"
D='-DSTYLE_H="../../styles/retromodern/style.h"'
if [ "$1" = cost ]; then F="-O2"; X=cost; COST=1; export COST; else F="-O1 -g -fsanitize=address,undefined -fno-sanitize=shift"; X=test; fi
for n in tapes strings; do cc $F -w $I "$D" -o $G/${n}_$X styles/retromodern/tapes/${n}_test.c -lm & done
[ "$X" = cost ] || cc -O2 -w $I "$D" -o $G/replay styles/retromodern/tapes/replay_test.c -lm & [ "$X" = cost ] || cc -O2 -w $I "$D" -o $G/organ styles/retromodern/tapes/organ_test.c -lm & wait
r=0; [ "$X" = cost ] || $G/replay || r=1; [ "$X" = cost ] || $G/organ || r=1
for n in tapes strings; do $G/${n}_$X > $G/$n.log 2>&1 & done
for p in $(jobs -p); do wait "$p" || r=1; done
cat $G/tapes.log $G/strings.log; exit $r
