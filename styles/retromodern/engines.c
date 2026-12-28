/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern's own engines (style.h STYLE_ENGINES): 21 TAPES, 22 ETHER, 23 SHINE, 24 PIANO. Append only, once songs exist. */
#include "sounds/bank.h"
#include "eng_tapes.c"
#include "eng_strings.c"
#include "eng_piano.c"
#include "sounds/bank_ex.h"

/* what a sound sets beyond its engine's preset (sounds/bank_ex.h RM_EX, from library.py): its level, width, LFO, effect slot ..:
 * engine, place, how many, then (parameter, value) pairs; 255 ends the list */
static void rm_preset(uint32_t e, int16_t *p, uint32_t pi)
{
    const uint8_t *x;
    uint32_t i;
    for (x = RM_EX; x[0] != 255u; x += 3u + 2u * x[2])
        if (x[0] == e && x[1] == pi)
            for (i = 0; i < x[2]; i++)
                p[x[3u + 2u * i]] = (int8_t)x[4u + 2u * i];
}
