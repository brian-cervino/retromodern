#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The home page's songs, written as notes (songs.py OUTDIR: one file a song, which clips.c plays; or only the songs named; make_songs.sh balances and records them).
Tracks: 0 bass, 1 chords, 2 the tune, 3 drums. A bar is 16 steps; the last bar is one held chord, so each song ends."""
import base64
import json
import sys
from pathlib import Path

K, S, CP, CH, OH, TM, RM, CB = range(8)            # the drum lanes (eng_drum.c DRUM_LANE_NOTE)


class Song:
    def __init__(self, name, title, bpm, swing, visual, sounds, bars):
        self.name, self.title, self.bars = name, title, bars
        self.out = [f"B {bpm} {swing} {visual} {(bars + 1) * 16}"] + [f"S {i} {s}" for i, s in enumerate(sounds)]
        self.drum = {}

    def set(self, k, p, v):
        self.out.append(f"P {k} {p} {v}")

    def note(self, k, bar, at, notes, n, vel=100, slide=0, ratch=1):
        notes = [notes] if isinstance(notes, int) else notes
        assert at + n <= 16 and len(notes) <= 4, (self.name, k, bar, at)
        self.out.append(f"N {k} {bar * 16 + at} {n} {vel} {(2 if slide else 0) | (ratch - 1) << 3} {' '.join(map(str, notes))}")

    def line(self, k, bar, notes, vel=100):
        """(step, note, length[, "s" to slide into the next])"""
        for x in notes:
            self.note(k, bar, x[0], x[1], x[2], vel - (8 if x[0] % 4 else 0), slide=len(x) > 3)

    def hit(self, bar, at, lane, vel=100, ratch=1):
        s = self.drum.setdefault(bar * 16 + at, [0, 0, 1])
        s[0] |= 1 << lane
        s[1], s[2] = max(s[1], vel), max(s[2], ratch)

    def end(self, bass, chord, top):
        b = self.bars
        self.note(0, b, 0, bass, 12, 104)
        self.note(1, b, 0, chord, 12, 96)
        self.note(2, b, 0, top, 12, 96)
        self.hit(b, 0, K, 112)
        self.hit(b, 0, OH, 100)

    def text(self):
        return "\n".join(self.out + [f"H 3 {s} {v[0]} {v[1]} {(v[2] - 1) << 3}" for s, v in sorted(self.drum.items())]) + "\n"


def pocket():
    """a head-nod beat: electric piano, upright bass, vibes"""
    s = Song("pocket", "Laid back", 92, 34, 9, ["FM UPRIGHT", "SUITCASE", "VIBES", "DEAD ROOM"], 8)
    s.set(1, "SLCR", 3); s.set(1, "SLDEPTH", 56)                      # DRIFT, a little
    ch = [[60, 64, 67, 71], [60, 64, 66, 71], [59, 62, 66, 69], [56, 62, 67, 72]]
    bass = [[(0, 33, 5), (7, 33, 2), (10, 36, 2), (13, 40, 1), (14, 37, 2)], [(0, 38, 5), (7, 38, 2), (10, 42, 2), (13, 45, 1), (14, 32, 2)],
            [(0, 31, 5), (7, 31, 2), (10, 35, 2), (13, 38, 1), (14, 29, 2)], [(0, 28, 5), (7, 28, 2), (10, 32, 2), (13, 35, 1), (14, 32, 2)]]
    top = [[(4, 76, 2), (6, 79, 2), (9, 76, 1), (10, 74, 2), (12, 71, 4)], [(2, 69, 2), (4, 71, 2), (7, 74, 3), (12, 78, 4)],
           [(0, 76, 3), (4, 74, 2), (7, 71, 2), (10, 69, 5)], [(4, 67, 2), (6, 72, 2), (8, 71, 2), (10, 68, 5)],
           [(0, 83, 3), (3, 81, 1), (4, 79, 2), (6, 76, 2), (10, 79, 2), (12, 76, 3)], [(2, 81, 2), (4, 78, 2), (7, 76, 3), (12, 74, 4)],
           [(0, 71, 2), (2, 74, 2), (4, 78, 3), (8, 81, 2), (10, 78, 4)], [(2, 79, 2), (4, 76, 2), (6, 74, 2), (8, 72, 2), (10, 71, 2), (12, 68, 4)]]
    for b in range(8):
        c = ch[b % 4]
        for at, n, v in ([(0, 6, 98), (7, 1, 70), (10, 5, 88)] if b % 2 == 0 else [(0, 3, 98), (3, 1, 66), (6, 4, 90), (11, 1, 62), (14, 2, 82)]):
            s.note(1, b, at, c, n, v)
        s.line(0, b, bass[b % 4], 108)
        s.line(2, b, top[b], 100)
        for at in range(0, 16, 2):
            s.hit(b, at, CH, 92 if at % 4 == 0 else 64)
        s.hit(b, 0, K, 118); s.hit(b, 7, K, 84); s.hit(b, 10, K, 110); s.hit(b, 4, S, 116); s.hit(b, 12, S, 116)
        s.hit(b, 9, S, 34); s.hit(b, 15, CH, 56)
        if b % 2:
            s.hit(b, 14, OH, 80); s.hit(b, 15, S, 44)
        if b % 4 == 3:
            s.hit(b, 13, CH, 70, ratch=3)
    s.end(33, [60, 64, 67, 71], 76)
    return s


def motor():
    """a driving beat that never lets up: combo organ, picked bass, melodica"""
    s = Song("motor", "Driving", 138, 0, 6, ["PICKED BASS", "COMBO ORGAN", "MELODICA", "DEAD ROOM"], 12)
    C, A, F, G = (36, [59, 64, 67, 72]), (33, [60, 64, 67, 69]), (41, [60, 64, 65, 69]), (43, [59, 62, 64, 67])
    top = [[(0, 76, 6), (6, 74, 2), (8, 76, 4), (12, 79, 4)], [(0, 71, 10), (12, 72, 4)], [(0, 76, 6), (6, 74, 2), (8, 72, 4), (12, 69, 4)], [(0, 71, 4), (4, 72, 10)],
           [(0, 81, 6), (6, 79, 2), (8, 76, 4), (12, 72, 4)], [(0, 74, 4), (4, 76, 10)], [(0, 74, 6), (6, 76, 2), (8, 79, 4), (12, 76, 4)], [(0, 74, 12)],
           [(0, 76, 6), (6, 74, 2), (8, 76, 4), (12, 79, 4)], [(0, 83, 6), (6, 81, 2), (8, 79, 8)], [(0, 81, 4), (4, 79, 4), (8, 76, 4), (12, 72, 4)], [(0, 74, 4), (4, 76, 4), (8, 74, 4), (12, 71, 4)]]
    for b, (r, c) in enumerate([C, C, A, A, F, F, G, G, C, C, F, G]):
        for i, o in enumerate([0, 0, 12, 0, 0, 7, 12, 7]):
            s.note(0, b, i * 2, r + o, 2 if o == 0 else 1, 112 if i % 4 == 0 else 94)
        for at in (0, 2, 3, 6, 8, 10, 11, 14):
            s.note(1, b, at, c, 1, 104 if at in (0, 8) else 84)
        s.line(2, b, top[b], 102)
        for at in range(0, 16, 2):
            s.hit(b, at, CH, 98 if at % 4 == 0 else 74)
        for at, v in ((0, 118), (2, 92), (8, 116), (10, 96)):
            s.hit(b, at, K, v)
        s.hit(b, 4, S, 116); s.hit(b, 12, S, 116)
        if b % 4 == 3:
            s.hit(b, 13, S, 70); s.hit(b, 14, S, 92); s.hit(b, 15, S, 104)
        elif b % 2:
            s.hit(b, 14, OH, 88)
    s.end(36, [59, 64, 67, 72], 72)
    return s


def glitch():
    """busy little drum machine, bouncing bass, a hook of plucks"""
    s = Song("glitch", "Glitchy", 122, 0, 25, ["RUBBER", "HALF LIGHT", "POP PLUCK", "POSTCARD"], 8)
    ch = [(43, [62, 66, 69, 71]), (42, [62, 66, 69, 73]), (35, [59, 62, 66, 69]), (45, [61, 64, 66, 69])]
    hook = [[78, 74, 81, 78, 74, 73], [78, 74, 81, 85, 81, 78], [78, 74, 83, 81, 78, 74], [76, 73, 81, 76, 73, 71]]
    for b in range(8):
        r, c = ch[b % 4]
        for at, o in ((0, 0), (2, 12), (3, 0), (6, 12), (8, 0), (10, 12), (11, 0), (14, 12), (15, 7)):
            s.note(0, b, at, r + o, 1, 112 if at % 8 == 0 else 92)
        for at, n in ((0, 3), (3, 3), (6, 3), (10, 5)):
            s.note(1, b, at, c, n, 98 if at == 0 else 84)
        h = hook[b % 4]
        for i, at in enumerate((0, 3, 6, 8, 10, 13)):
            s.note(2, b, at, h[i], 2, 106 if i % 2 == 0 else 90)
        if b >= 4:                                                     # an answer an octave up, some of it stuttering
            for at, i, x in ((2, 2, 1), (5, 0, 1), (12, 3, 1), (15, 5, 3 if b % 2 else 1)):
                s.note(2, b, at, h[i] + 12, 1, 74, ratch=x)
        for at in range(16):
            s.hit(b, at, CH, 94 if at % 4 == 2 else 70 if at % 2 == 0 else 48, ratch=3 if at == 7 and b % 2 else 1)
        for at in ((0, 6, 10) if b % 2 == 0 else (0, 3, 10, 14)):
            s.hit(b, at, K, 114)
        s.hit(b, 4, S, 112); s.hit(b, 12, S, 112); s.hit(b, 12, CP, 112)
        s.hit(b, 9, RM, 80); s.hit(b, 11, RM, 62)
        if b % 4 == 3:
            s.hit(b, 14, S, 96, ratch=2); s.hit(b, 15, S, 100, ratch=4)
    s.end(43, [62, 66, 69, 71], 78)
    return s


def night():
    """a dance floor at 114: chords that breathe with the kick, a gliding lead"""
    s = Song("night", "Night out", 114, 12, 24, ["TIGHT SAW", "JUNO GLOW", "TWIN SINE", "ELECTRO 09"], 8)
    for p, v in (("ITYPE", 12), ("IA", 70), ("IB", 96), ("IC", 96), ("IMIX", 118)):
        s.set(1, p, v)                                                 # DUCK: the chords dip at every kick
    ch = [(38, [60, 64, 65, 69], 10), (34, [57, 60, 62, 65], 9), (41, [57, 60, 64, 67], 9), (36, [57, 62, 64, 67], 9)]
    top = [[(0, 81, 2, "s"), (3, 79, 1), (4, 77, 2), (7, 76, 1), (8, 74, 3), (12, 72, 2), (14, 74, 2)], [(2, 77, 2), (6, 74, 2), (10, 72, 1, "s"), (11, 74, 4)],
           [(0, 81, 2), (3, 84, 1, "s"), (4, 81, 2), (7, 79, 1), (8, 77, 3), (12, 76, 2), (14, 79, 2)], [(2, 76, 2), (6, 74, 2), (10, 72, 1, "s"), (11, 74, 5)],
           [(0, 81, 2, "s"), (3, 79, 1), (4, 77, 2), (7, 76, 1), (8, 74, 3), (12, 77, 2), (14, 79, 2)], [(0, 81, 6, "s"), (6, 82, 2), (8, 81, 3), (12, 77, 4)],
           [(0, 84, 3), (3, 81, 1), (4, 84, 2, "s"), (6, 86, 2), (8, 84, 3), (12, 81, 2), (14, 79, 2)], [(0, 76, 4, "s"), (4, 79, 4), (8, 74, 6)]]
    for b in range(8):
        r, c, v7 = ch[b % 4]
        s.note(1, b, 0, c, 16, 98)
        for at, o, n in ((0, 0, 2), (3, 0, 1), (6, 12, 1), (7, 0, 1), (10, 0, 2), (12, 12, 1), (13, 7, 1), (14, v7, 2)):
            s.note(0, b, at, r + o, n, 112 if at % 4 == 0 else 96)
        s.line(2, b, top[b], 102)
        for at in range(16):
            if at % 4 == 0:
                s.hit(b, at, K, 118)
            elif at % 4 == 2:
                s.hit(b, at, OH, 92)
            else:
                s.hit(b, at, CH, 58)
        for at in (4, 12):
            s.hit(b, at, CP, 118)
        if b >= 4:
            for at in (3, 11):
                s.hit(b, at, CB, 72)
        if b % 4 == 3:
            s.hit(b, 13, S, 84); s.hit(b, 15, S, 104, ratch=2)
    s.end(38, [60, 64, 65, 69], 74)
    return s


def noir():
    """a slow, heavy break: fuzz bass, strings and brass, a theremin"""
    s = Song("noir", "Cinematic", 86, 26, 6, ["FUZZY BASS", "STRINGS & BRASS", "THEREMIN", "BIG ROOM"], 8)
    ch = [[60, 63, 67, 74], [60, 63, 67, 74], [60, 63, 67, 68], [59, 62, 65, 68]]
    bass = [[(0, 36, 3), (3, 36, 1), (6, 39, 2), (8, 41, 2), (10, 42, 1, "s"), (11, 41, 1), (12, 39, 2), (14, 34, 2)], [(0, 36, 3), (6, 34, 2), (8, 36, 4), (14, 34, 1), (15, 33, 1)],
            [(0, 32, 3), (3, 32, 1), (6, 36, 2), (8, 39, 3), (12, 36, 2), (14, 34, 2)], [(0, 31, 3), (3, 31, 1), (6, 35, 2), (8, 38, 3), (12, 41, 2), (14, 35, 2)]]
    top = [[(4, 79, 8, "s"), (12, 77, 2, "s"), (14, 75, 2, "s")], [(0, 74, 6, "s"), (6, 75, 2, "s"), (8, 72, 8)], [(0, 75, 4, "s"), (4, 79, 4, "s"), (8, 84, 8, "s")], [(0, 83, 6, "s"), (6, 80, 2, "s"), (8, 79, 8)],
           [(0, 79, 6, "s"), (6, 80, 2, "s"), (8, 79, 4, "s"), (12, 74, 4, "s")], [(0, 75, 8, "s"), (8, 77, 4, "s"), (12, 79, 4, "s")], [(0, 84, 6, "s"), (6, 86, 2, "s"), (8, 87, 8, "s")], [(0, 86, 6, "s"), (6, 84, 2, "s"), (8, 83, 8)]]
    for b in range(8):
        c = ch[b % 4]
        for at, n, v in ([(0, 3, 104), (3, 1, 76), (10, 6, 96)] if b % 4 < 2 else [(0, 8, 100), (8, 8, 92)]):
            s.note(1, b, at, c, n, v)
        s.line(0, b, bass[b % 4], 108)
        s.line(2, b, top[b], 98)
        for at in range(0, 16, 2):
            s.hit(b, at, CH, 90 if at % 4 == 0 else 62)
        for at, v in ((0, 120), (3, 78), (10, 112)) if b % 2 == 0 else ((0, 120), (7, 84), (10, 112), (11, 90)):
            s.hit(b, at, K, v)
        s.hit(b, 4, S, 118); s.hit(b, 12, S, 118); s.hit(b, 9, S, 38); s.hit(b, 15, S, 46)
        if b % 2:
            s.hit(b, 14, OH, 84)
        if b % 4 == 3:
            s.hit(b, 13, TM, 96); s.hit(b, 14, TM, 104); s.hit(b, 15, S, 108)
    s.end(36, [60, 63, 67, 74], 79)
    return s


def wide():
    """a funky break under phased chords and a lead that soars"""
    s = Song("wide", "Psychedelic", 104, 18, 24, ["WOOL BASS", "SLOW PHASER", "WIDE GLIDE", "BIG ROOM"], 8)
    ch = [[59, 62, 66, 67], [61, 64, 66, 71], [59, 64, 66, 67], [57, 62, 66, 69]]
    rt = [40, 45, 36, 35]
    top = [[(0, 71, 4, "s"), (4, 74, 2, "s"), (6, 76, 10)], [(0, 76, 4, "s"), (4, 78, 2, "s"), (6, 76, 4, "s"), (10, 73, 6)], [(0, 71, 4, "s"), (4, 76, 2, "s"), (6, 79, 6, "s"), (12, 78, 4)], [(0, 74, 6, "s"), (6, 71, 9)],
           [(0, 83, 4, "s"), (4, 86, 2, "s"), (6, 88, 8, "s"), (14, 86, 2, "s")], [(0, 85, 6, "s"), (6, 83, 2, "s"), (8, 81, 8)], [(0, 83, 4, "s"), (4, 79, 4, "s"), (8, 78, 4, "s"), (12, 76, 4)], [(0, 78, 8, "s"), (8, 74, 7)]]
    for b in range(8):
        q, r = b % 4, rt[b % 4]
        s.note(1, b, 0, ch[q], 10, 98); s.note(1, b, 11, ch[q], 5, 84)
        s7 = 11 if q == 2 else 10
        for at, o, n in ((0, 0, 3), (3, 0, 1), (6, 7, 1), (7, s7, 2), (10, 12, 2), (13, s7, 1), (14, 7 if q < 3 else 4, 2)):
            s.note(0, b, at, r + o, n, 112 if at in (0, 10) else 94)
        s.line(2, b, top[b], 100)
        for at in range(16):
            s.hit(b, at, CH, 92 if at % 4 == 0 else 72 if at % 2 == 0 else 46)
        for at, v in ((0, 120), (2, 92), (10, 114)) if b % 2 == 0 else ((0, 120), (2, 90), (8, 88), (10, 112)):
            s.hit(b, at, K, v)
        s.hit(b, 4, S, 118); s.hit(b, 12, S, 118); s.hit(b, 7, S, 44); s.hit(b, 9, S, 38); s.hit(b, 6, OH, 74)
        if b % 4 == 3:
            s.hit(b, 13, S, 88); s.hit(b, 14, TM, 100); s.hit(b, 15, TM, 108)
    s.end(40, [59, 62, 66, 67], 83)
    return s


class Built(Song):
    """a song with sections; own: the file it is built on (home/songs/), kept as it is"""

    def __init__(self, name, title, bars, own=None, **start):
        if own:
            self.name, self.title, self.bars, self.drum, self.own = name, title, bars, {}, own
            self.out = ["R", f"E {bars * 16}"]
        else:
            super().__init__(name, title, sounds=start["sounds"], bpm=start["bpm"], swing=start["swing"], visual=start["visual"], bars=bars - 1)
            self.own = None
        self.out.append("T " + name.upper())

    def copy(self, k, to, frm, n):
        self.out.append(f"X {k} {to * 16} {frm * 16} {n * 16}")

    def section(self, name, start, n, mute=()):
        self.out.append(f"A {start} {n} {NAMES.index(name)} {sum(1 << k for k in mute)}")


NAMES = ["INTRO", "VERSE", "PRE", "CHORUS", "BRIDGE", "BREAK", "DROP", "BUILD", "SOLO", "HOOK", "INSTR", "OUTRO"]


def plucker():
    """the four bars it began with (bars 0-3, untouched), then a chorus that lifts, the loop again with answers, and an ending"""
    s = Built("plucker", "Plucker", 13, own="plucker-4-bars.hlsong")
    for k in range(4):
        s.copy(k, 8, 0, 4)
    s.copy(3, 4, 0, 4)
    # the chorus: G A Bm A7/C#
    for b, r in enumerate((55, 57, 59, 57)):
        for i in range(8):
            n = 61 if b == 3 and i > 3 else r
            s.note(0, 4 + b, i * 2, n - 12 if i in (3, 6) else n, 2, 0)
    for b, at, c, n in ((4, 0, [66, 71, 74], 16), (5, 0, [64, 69, 73], 16), (6, 0, [66, 69, 74], 16), (7, 0, [64, 69, 73], 8), (7, 8, [61, 67, 76], 8)):
        s.note(1, b, at, c, n, 0)
    for b, line in enumerate((((0, 71), (1, 74), (2, 78), (4, 78), (6, 78, 4), (10, 79), (12, 78), (14, 74)),
                              ((0, 76), (2, 78), (4, 81, 4), (6, 85), (7, 81), (12, 76), (14, 78, 4)),
                              ((0, 78), (1, 81), (2, 83), (4, 83), (6, 83, 4), (10, 86), (12, 83), (14, 81)),
                              ((0, 81), (2, 78), (4, 76), (6, 78), (8, 76, 4), (10, 73), (12, 76), (14, 78, 4)))):
        for x in line:
            s.note(2, 4 + b, x[0], x[1], 1, 0, ratch=x[2] if len(x) > 2 else 1)
    for b in range(4, 12):                                             # the same beat, with sixteenths between
        for at in (1, 5, 9, 13):
            s.hit(b, at, CH, 58)
        s.hit(b, 7, CH, 72, ratch=2)
    for b in (7, 11):
        s.hit(b, 13, S, 84); s.hit(b, 15, S, 104, ratch=3)
    # the loop once more: a third voice in the chords, quiet answers where the tune rests
    for b, at, c, n in ((8, 0, [62, 66, 74], 16), (9, 0, [64, 69, 73], 16), (10, 0, [61, 66, 73], 16), (11, 0, [64, 67, 71], 8), (11, 8, [61, 69, 76], 8)):
        s.note(1, b, at, c, n, 0)
    for b, at, n, r in ((8, 9, 81, 1), (8, 11, 85, 1), (8, 13, 78, 3), (9, 12, 81, 1), (9, 14, 85, 3), (10, 10, 76, 1), (10, 12, 79, 3), (10, 14, 78, 1), (11, 10, 73, 1), (11, 12, 76, 3)):
        s.note(2, b, at, n, 1, 66, ratch=r)
    s.note(0, 12, 0, 50, 12, 0); s.note(1, 12, 0, [62, 66, 69, 74], 12, 0)
    for at, n, r in ((0, 69, 1), (1, 73, 1), (2, 66, 1), (4, 78, 4), (6, 81, 1)):
        s.note(2, 12, at, n, 1, 0, ratch=r)
    s.hit(12, 0, K, 110); s.hit(12, 0, OH, 92)
    s.section("INTRO", 0, 2, mute=(0, 3))
    s.section("VERSE", 0, 4); s.section("CHORUS", 4, 4); s.section("HOOK", 8, 4); s.section("OUTRO", 12, 1)
    return s


def tiptoe():
    """C minor, almost nothing in it: pizzicato hits that hop round each other, clicks, and a small voice that stutters back"""
    s = Built("tiptoe", "Tiptoe", 13, bpm=104, swing=14, visual=9, sounds=["LOW PLUCK", "PIZZICATO", "DOT DOT", "CLICKS"])
    s.set(2, "SLCR", 10); s.set(2, "SLDEPTH", 50)                      # SLAP on the small voice
    ch = [(60, 63, 67, 74), (60, 63, 68, 75), (56, 63, 67, 72), (59, 65, 68, 74)]        # Cm9, Ab, Fm9, G7b9
    root = [36, 44, 41, 43]
    P = [[(0, "ac"), (3, "b"), (4, "c"), (6, "bd"), (9, "c"), (10, "b"), (12, "ac"), (14, "d", 2)],
         [(0, "ac"), (3, "b"), (4, "c"), (6, "bd"), (8, "d"), (11, "c"), (12, "b"), (14, "abc")]]
    B = [[(0, 0, 1), (6, 12, 1), (10, 7, 1)], [(0, 0, 1), (3, 0, 1), (7, 12, 1), (14, 7, 1)]]
    for b in range(12):
        c, r = dict(zip("abcd", ch[b % 4])), root[b % 4]
        hole = b == 7
        for x in P[b % 2]:
            if hole and x[0] > 9:
                continue
            up = 12 if b >= 8 and x[0] in (3, 9, 11) else 0            # the last time round, some hits jump an octave
            s.note(1, b, x[0], [c[i] + up for i in x[1]], 1, 112 if x[0] in (0, 6) else 88, ratch=x[2] if len(x) > 2 else 1)
        if b >= 2:
            for at, o, n in B[b % 2]:
                if not (hole and at > 9):
                    s.note(0, b, at, r + o, n, 112 if at == 0 else 92)
        ticks = (2, 6, 10, 14) if b < 2 else (2, 5, 6, 10, 13, 14) if b < 4 else (1, 2, 5, 6, 9, 10, 13, 14)
        for at in ticks:
            if not (hole and at > 9):
                s.hit(b, at, CH, 92 if at % 4 == 2 else 58, ratch=3 if at == 13 and b % 2 and b > 2 else 1)
        if b >= 2:
            for at in ((0, 7, 10) if b % 2 == 0 else (0, 10)):
                if not (hole and at > 9):
                    s.hit(b, at, K, 116 if at == 0 else 98)
        if b >= 4:
            s.hit(b, 4, S, 104)
            if not hole:
                s.hit(b, 12, S, 108)
            if b % 2 == 0:
                s.hit(b, 11, RM, 84); s.hit(b, 15, TM, 72)
            elif not hole:
                s.hit(b, 11, CB, 70); s.hit(b, 15, RM, 84, ratch=4)
        elif b >= 2:
            s.hit(b, 12, S, 96)
    top = [[(7, 87, 1), (8, 86, 1), (10, 82, 1), (13, 79, 3)], [(5, 84, 1), (7, 82, 1), (9, 80, 1), (13, 75, 2)],
           [(7, 84, 1), (8, 82, 1), (10, 80, 1), (11, 79, 1), (15, 77, 4)], [(2, 83, 1), (4, 86, 1), (7, 83, 1), (9, 80, 4)],
           [(2, 91, 1), (5, 87, 2), (7, 86, 1), (8, 82, 1), (10, 79, 1), (13, 79, 3)], [(1, 80, 1), (2, 84, 1), (5, 87, 1), (7, 84, 1), (9, 82, 3), (13, 80, 1)],
           [(2, 79, 1), (5, 84, 2), (7, 87, 1), (8, 84, 1), (10, 80, 1), (13, 79, 4)], [(2, 83, 1), (4, 86, 1), (7, 89, 1), (9, 86, 2), (11, 83, 1), (13, 80, 1), (15, 79, 4)]]
    for i, line in enumerate(top):
        for at, n, r in line:
            s.note(2, 4 + i, at, n, 1, 104 if r == 1 else 88, ratch=r)
    s.note(1, 12, 0, [60, 63, 67, 74], 1, 116); s.note(0, 12, 0, 36, 1, 116); s.hit(12, 0, K, 118)
    s.note(2, 12, 3, 87, 1, 96); s.note(2, 12, 6, 84, 1, 84, ratch=4)
    s.section("INTRO", 0, 2); s.section("VERSE", 2, 2); s.section("HOOK", 4, 4); s.section("CHORUS", 8, 4); s.section("OUTRO", 12, 1)
    return s


SONGS = [pocket, motor, glitch, night, noir, wide, plucker, tiptoe]
if __name__ == "__main__":
    for f in SONGS:
        if sys.argv[2:] and f.__name__ not in sys.argv[2:]:
            continue
        s = f()
        if getattr(s, "own", None):
            Path(sys.argv[1], s.name + ".in").write_bytes(base64.b64decode(json.loads((Path(__file__).parent / "songs" / s.own).read_text())["data"]))
        Path(sys.argv[1], s.name + ".txt").write_text(s.text())
        print(s.name)
