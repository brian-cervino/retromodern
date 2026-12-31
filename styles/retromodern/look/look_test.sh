#!/bin/sh
# RetroModern's pages tested: look/look_test.sh   (after tests/style_test.sh retromodern, which makes the tables); about half a minute
cd "$(dirname "$0")/../../.." || exit 1
O=build/style_retromodern
sed -e 's/^int main(/int shots_main(/' -e 's|../../../tests/zz_ebm.c|zz_ebm.c|' styles/retromodern/look/shots.c > $O/zz_sh.c
rm -f $O/look_test
cc -O1 -w -g -fsanitize=address,undefined -fno-sanitize=shift,alignment,signed-integer-overflow -fno-sanitize-recover=all -I$O -I$O/gen -Ifirmware/hal -Ifirmware/bsp/chip \
    -Ifirmware/bsp/boards/fm1 -Ifirmware/src -Itests '-DSTYLE_H="../../styles/retromodern/style.h"' -o $O/look_test styles/retromodern/look/look_test.c -lm || exit 1
for i in 0 1 2 3 4 5; do ($O/look_test $i > $O/look$i.txt 2>&1 || echo "$i" >> $O/look$i.bad) & done
($O/look_test 0 bw > $O/look6.txt 2>&1 || echo 6 >> $O/look6.bad) &
wait
cat $O/look[0-6].txt
ls $O/look*.bad >/dev/null 2>&1 && { rm -f $O/look*.bad; echo "look_test: FAILED"; exit 1; }
echo "look_test: passed"
