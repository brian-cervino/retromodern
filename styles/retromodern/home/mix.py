#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""make_songs.sh's helper, in Docker: "levels" sets each track's LEVEL from how loud it is alone, "encode" writes the songs and their screens."""
import re
import sys
from concurrent.futures import ThreadPoolExecutor
import numpy as np
import encode as E

T = [-2.5, -4.5, -2, 0]                                # bass, chords, tune against the drums, LU
OWN = {"noir": [-2.5, -4, -4.5, 0], "night": [-2, -3.5, -3.5, 0], "glitch": [-2.5, -4.5, -1.5, 0], "tiptoe": [-3, -1, -3, 2]}
KEEP = {"plucker"}                                       # its author's own levels


def levels(n):
    Q = [int(x) for x in re.findall(r"\d+", re.search(r"LEVEL_Q12\[128\] = \{([^}]*)", open("/w/tables.h").read()).group(1))]
    l = [E.lufs(E.wav(f"/w/{n}/a{1 << k}.wav")) for k in range(4)]
    want = [t - x for t, x in zip(OWN.get(n, T), l)]
    top = max(want)                                    # the quietest track plays at 112
    lv = [0] * 4 if n in KEEP else [min(range(1, 128), key=lambda v: abs(20 * np.log10(max(Q[v], 1) / Q[112]) - (w - top))) for w in want]
    open(f"/w/{n}.lv", "w").write(",".join(map(str, lv)))
    return f"{n}: alone {[round(x, 1) for x in l]} -> LEVEL {lv}"


def write(n):
    x = E.wav(f"/w/{n}/a15.wav")
    x = E.fade(x[:np.nonzero(abs(x).max(1) > .001)[0][-1] + E.FS // 5].copy(), .8)       # (no silence after the last note)
    g, l, p = E.gain(x, -16)
    E.flac(x, n, g)
    m = x.mean(1)
    f = np.abs(np.fft.rfft(m)) ** 2
    q = np.fft.rfftfreq(len(m), 1 / E.FS)
    b = [10 * np.log10(f[(q >= a) & (q < c)].sum() / f.sum()) for a, c in ((20, 120), (120, 500), (500, 2000), (2000, 6000), (6000, 16000))]
    return f"{n}: {len(x) / E.FS:.1f} s, {l:.1f} LUFS {g:+.1f} dB, peak {p:.1f}, bands {[round(v) for v in b]}; {E.sheet('/w/' + n, n)}"


if __name__ == "__main__":
    with ThreadPoolExecutor(6) as ex:
        print(*ex.map(levels if sys.argv[1] == "levels" else write, sys.argv[2:]), sep="\n")
