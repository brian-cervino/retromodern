#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Can it be read? Every colour set of colours.h: letters 7:1 or more, tracks and marks 4.5:1 or more, grounds black. Exits 1 if not."""
import pathlib, re, sys
t = (pathlib.Path(__file__).parent / "colours.h").read_text()
m = dict(re.findall(r"#define (LK_\w+) (PX.*)", t))
hexes = lambda s: [int(x, 16) for x in re.findall(r"PX\(0x(\w+)\)", s)]
lum = lambda c: sum(k * ((v / 12.92) if v <= .04045 else ((v + .055) / 1.055) ** 2.4) for k, v in zip((.2126, .7152, .0722), ((c >> 16) / 255, (c >> 8 & 255) / 255, (c & 255) / 255)))
con = lambda a, b: (max(lum(a), lum(b)) + .05) / (min(lum(a), lum(b)) + .05)
mix = lambda a, b, p: sum((((a >> s & 255) * (100 - p) + (b >> s & 255) * p) // 100) << s for s in (0, 8, 16))
names = re.search(r"enum \{ (PIC_.*?), PIC_COUNT", t).group(1).split(", ")
idx = re.search(r"enum \{ (PG, .*?) \}", t).group(1).split(", ")
cols = [hexes(l) for l in re.search(r"PC_COL\[.*?= \{\n(.*?)\};", t, re.S).group(1).split("\n") if "PX" in l]
trk = [[idx.index(x) for x in g.split(", ")] for g in re.findall(r"\{(P\w, P\w, P\w, P\w)\}", re.search(r"PG_T\[.*?\n(.*?);", t, re.S).group(1))]
x = re.search(r"LK_X\[.*?= \{\n(.*?)\};", t, re.S).group(1)
for k, v in m.items():
    x = re.sub(rf"\b{k}\b", v, x)
x = hexes(x)
bad = 0
for i, n in enumerate(names):
    bar, ink2, acc, rec, on = x[5 * i:5 * i + 5]
    g, ink = cols[i][0], cols[i][1]
    sel = mix(g, acc, 26)
    text = min(con(ink, g), con(ink, bar), con(ink, sel), con(ink2, g), con(ink2, bar), con(ink2, sel))
    track = min(con(cols[i][k], g) for k in trk[i])
    letters = min(con(cols[i][k], 0x120c08) for k in trk[i])
    ok = text >= 7 and track >= 4.5 and letters >= 4.5 and con(rec, on) >= 4.5 and g == 0
    bad += not ok
    print(f"{n[4:]:6} letters {text:4.1f}  tracks {track:4.1f}  letters on a track {letters:4.1f}  warning {con(rec, on):4.1f}  {'ok' if ok else 'TOO LOW'}")
sys.exit(bad > 0)
