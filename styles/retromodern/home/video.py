#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The overview video from what video.c recorded (home/make_video.sh runs it in Docker): video.py TAKE SEQ OUT.mp4 [--stills SECONDS,.. DIR | --poster DIR]
Four cables are the song's four tracks, in DOTS' colors. A dash is a note: it reaches the FM-1's screen as the note sounds. A cable is dim until its track joins.
TAKE: a.wav, screen.rgb, events.tsv. SEQ: pictures of the web sequencer playing (NNN.jpg and t.json, their seconds). The screen is shown in exact pixels."""
import json, math, subprocess, sys
from multiprocessing import Pool
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, str(Path(__file__).parent))
import encode as E

ROOT = Path("/r") if Path("/r").exists() else Path(__file__).resolve().parents[3]
W, H, FPS, BAR = 1920, 1080, 30, 2.0
BG, CREAM, MUT, TOM, MARI, TEAL, DARK, CARD = (11, 9, 7), (251, 240, 220), (201, 189, 169), (240, 89, 47), (245, 179, 56), (63, 176, 164), (18, 12, 8), (42, 33, 26)
URL = "brian-cervino.github.io/retromodern"
LW, LG = 32, 8                                           # a cable, the gap between two
SPEED = 760.0                                            # dashes, pixels a second
take, seqd = Path(sys.argv[1]), Path(sys.argv[2])
ev = [l.split("\t") for l in (take / "events.tsv").read_text().splitlines()]
NOTES = [[float(t) for t, n in ev if n == f"n{k}"] for k in range(4)]
AT = {n: float(t) for t, n in reversed(ev) if n[0] != "n"}
T0 = AT["play"]
raw = np.memmap(take / "screen.rgb", np.uint8, "r").reshape(-1, 240, 240, 3)
N = len(raw)
SEQ_T = json.loads((seqd / "t.json").read_text())
B = lambda b: T0 + b * BAR
_f, _p = {}, {}


def font(size, wt=800):
    if (size, wt) not in _f:
        f = ImageFont.truetype(str(ROOT / "assets/fonts/InterTight[wght].ttf"), size)
        f.set_variation_by_axes([wt])
        _f[size, wt] = f
    return _f[size, wt]


def ease(x):
    x = min(max(x, 0.0), 1.0)
    return x * x * (3 - 2 * x)


def mix(a, b, k):
    return tuple(int(round(a[i] + (b[i] - a[i]) * k)) for i in range(3))


# ------------------------------------------------------------------ the cables' way: corners rounded, then 320 even points
def way(pts, r=150):
    key = (tuple(pts), r)
    if key in _p:
        return _p[key]
    out = [np.array(pts[0], float)]
    for a, b, c in zip(pts, pts[1:], pts[2:]):
        a, b, c = (np.array(v, float) for v in (a, b, c))
        u, v = (a - b) / np.linalg.norm(a - b), (c - b) / np.linalg.norm(c - b)
        o = b + (u + v) * r
        s, e = b + u * r - o, b + v * r - o
        out += [o + s * math.cos(q) + e * math.sin(q) for q in np.linspace(0, math.pi / 2, 40)]
    out = np.array(out + [np.array(pts[-1], float)])
    d = np.r_[0, np.cumsum(np.hypot(*np.diff(out, axis=0).T))]
    g = np.linspace(0, d[-1], 320)
    _p[key] = np.c_[np.interp(g, d, out[:, 0]), np.interp(g, d, out[:, 1])]
    return _p[key]


OPEN = way([(-80, 960), (1640, 960), (1640, -80)], 240)
SPLIT = way([(-80, 985), (1440, 985), (1440, 780)], 150)
WIDE = way([(-80, 985), (1700, 985), (2000, 985)], 1)
DESK = way([(650, 700), (650, 925), (1570, 925), (1570, 700)], 110)
# (from bar, the cables' way, the screen: x, y, size), the ground, what is on it
SCENES = [(-9, OPEN, (1920, 150, 720)), (1.75, SPLIT, (1080, 130, 720)), (19.8, WIDE, (880, 60, 960)), (23.6, SPLIT, (1080, 130, 720)),
          (27.8, DESK, (1330, 290, 480)), (29.8, SPLIT, (1080, 130, 720)), (31.8, OPEN, (1920, 150, 720))]
MOVE = 0.5


def layout(t):
    b = (t - T0) / BAR
    i = max(j for j, s in enumerate(SCENES) if s[0] <= b)
    _, w, s = SCENES[i]
    k = ease((b - SCENES[i][0]) * BAR / MOVE) if i else 1
    if k < 1:
        w0, s0 = SCENES[i - 1][1:]
        w, s = w0 + (w - w0) * k, tuple(s0[j] + (s[j] - s0[j]) * k for j in range(3))
    return w, s


def fi(t):                                               # 0..1: how much of RETROFI's red ground is in
    a, b = B(11.8), B(17.8)
    return ease((t - a) / .4) * (1 - ease((t - b) / .4))


def effect(t):
    return next((n for n, a, b in (("worn", 12, 14), ("dusty", 14, 16), ("skip", 16, 18)) if B(a) <= t < B(b)), None)


# ------------------------------------------------------------------ the cables
def cables(img, t, w, red):
    d = ImageDraw.Draw(img)
    p = w.copy()
    fx = effect(t)
    seg = np.hypot(*np.diff(p, axis=0).T)
    s = np.r_[0, np.cumsum(seg)]
    L = s[-1]
    tan = np.gradient(p, axis=0)
    nrm = np.c_[-tan[:, 1], tan[:, 0]] / np.maximum(np.hypot(*tan.T), 1e-6)[:, None]
    if fx == "worn":                                     # the tape wanders and flutters
        a = min(1, (t - B(12)) / .6) * min(1, (B(14) - t) / .3) * np.clip((L - s) / 260, 0, 1)
        p = p + nrm * ((13 * np.sin(s / 210 + t * 2.1) + 5 * np.sin(s / 61 - t * 5.3)) * a)[:, None]
    tan = np.gradient(p, axis=0)
    nrm = np.c_[-tan[:, 1], tan[:, 0]] / np.maximum(np.hypot(*tan.T), 1e-6)[:, None]
    base = [mix(TOM, DARK, red), MARI, mix(TEAL, (28, 92, 86), red), CREAM]
    dim = mix(CARD, (196, 66, 30), red)
    ink = mix(BG, TOM, red)
    for k in range(4):
        q = (p + nrm * (k - 1.5) * (LW + LG)) * 2
        nt = NOTES[k]
        last = max((x for x in nt if x <= t), default=-9)
        nxt = min((x for x in nt if x > t), default=1e9)
        on = nt and t >= nt[0] - L / SPEED
        rest = k == 3 and last < B(24.02) and B(24) < t < B(27)
        col = dim if rest else base[k]
        front = L if not on or t >= nt[0] or nt[0] < T0 + .1 else L - (nt[0] - t) * SPEED     # the light comes in with the first note
        flash = max(0, 1 - (t - last) / .22)

        def line(a, b, c, wd):
            i = (s > a) & (s < b)
            ends = [[np.interp(v, s, q[:, 0]), np.interp(v, s, q[:, 1])] for v in (a, b)]
            pts = [tuple(ends[0])] + [tuple(v) for v in q[i]] + [tuple(ends[1])]
            v = np.array(pts)                            # (its two edges as one shape: a wide line leaves nicks in a bend)
            m = np.array([[np.interp(z, s, nrm[:, 0]), np.interp(z, s, nrm[:, 1])] for z in (a, b)])
            m = np.vstack([m[:1], nrm[i], m[1:]]) * wd / 2
            d.polygon([tuple(z) for z in np.vstack([v + m, (v - m)[::-1]])], fill=c)
            return ends

        def cable(a, b, c, wd):
            if fx == "skip" and b - a > 60:              # the disc jumps: short pieces, out of line, a new way each 16th
                n16 = int((t - T0) / (BAR / 16))
                rng = np.random.default_rng(n16 // 2 * 7 + k)
                x = a
                while x < b:
                    e = min(b, x + rng.uniform(90, 380))
                    if rng.random() < .82:
                        line(x + 5, max(x + 6, e - 5), c, wd)
                    x = e
            else:
                line(a, b, c, wd)
        if not on or front < L:
            cable(0 if not on else max(front, 0), L, dim, LW * 2)
        if on and front > 0:
            cable(0, front, mix(col, (255, 255, 255) if red < .5 else col, .35 * flash), LW * 2)
        for x in nt:                                     # its notes: each reaches the end as it sounds
            a = L - (x - t) * SPEED
            if 0 < a < L + 40:
                ends = line(max(0, a - 34), min(a, L - 1), ink, 20)
                for ex, ey in ends:
                    d.ellipse((ex - 10, ey - 10, ex + 10, ey + 10), fill=ink)


def dust(img, t):
    if effect(t) != "dusty":
        return
    d = ImageDraw.Draw(img)
    i = int(t * 15)
    for j in range(5):                                   # (a speck stays two pictures, never in a pattern)
        r = np.random.default_rng(i * 31 + j)
        x, y, s = r.uniform(0, W * 2), r.uniform(0, H * 2), r.uniform(5, 15)
        d.ellipse((x - s, y - s, x + s, y + s), fill=DARK if r.random() < .7 else CREAM)
        if j == 0 and r.random() < .5:
            d.line([(x, y), (x + r.uniform(-60, 60), y + r.uniform(60, 180))], fill=DARK, width=4)


# ------------------------------------------------------------------ the words: (in, out, x, y, lines (text, size, weight, color, extra space above))
SUB = ("sub", 40, 500)
CUES = [                                                 # (the title is there from the first picture on: it is the thumbnail wherever the video goes)
    (-1, 1.75, 116, 300, [("RetroModern", 218, 800, CREAM, 0)]), (-1, 1.75, 128, 580, [("Indietronica and glitch pop", 62, 700, MARI, 0), ("for the FM-1", 62, 700, MARI, 4)]),
    (2.0, 5.6, 120, 250, [("Dial in the", 104, 800, CREAM, 0), ("perfect sound", 104, 800, CREAM, 0), ("Choose from 235 sounds and 13 drum kits.", 40, 500, MUT, 26)]),
    (2.0, 3.0, 120, 610, [("Tape strings", 76, 700, MARI, 0)]), (3.0, 4.0, 120, 610, [("Four singers", 76, 700, MARI, 0)]), (4.0, 5.0, 120, 610, [("Strings and brass", 76, 700, MARI, 0)]),
    (5.75, 9.75, 120, 300, [("Get your", 104, 800, CREAM, 0), ("idea down", 104, 800, CREAM, 0), ("Tap SEQ and play along.", 40, 500, MUT, 26), ("RetroModern records you.", 40, 500, MUT, 8)]),
    (9.9, 11.8, 120, 300, [("Give it", 104, 800, CREAM, 0), ("a beat", 104, 800, CREAM, 0), ("Build it up one drum at a time.", 40, 500, MUT, 26)]),
    (12.0, 17.8, 120, 250, [("Wear it in", 104, 800, DARK, 0), ("with RetroFi", 104, 800, DARK, 0), ("Pick from 16 effects with one knob.", 40, 600, DARK, 26)]),
    (12.0, 14.0, 120, 610, [("Worn tape", 92, 800, CREAM, 0)]), (14.0, 16.0, 120, 610, [("A dusty record", 92, 800, CREAM, 0)]), (16.0, 17.8, 120, 610, [("A skipping CD", 92, 800, CREAM, 0)]),
    (18.05, 19.8, 120, 300, [("Build the", 104, 800, CREAM, 0), ("whole song", 104, 800, CREAM, 0), ("Name your verse and chorus,", 40, 500, MUT, 26), ("then put them in order.", 40, 500, MUT, 8)]),
    (20.1, 23.6, 120, 280, [("Give your song", 88, 800, CREAM, 0), ("its own visual", 88, 800, CREAM, 0), ("It moves with the music and with", 40, 500, MUT, 26), ("every key you press.", 40, 500, MUT, 8)]),
    (23.8, 27.8, 120, 300, [("Play it live", 104, 800, CREAM, 0)]), (24.0, 25.0, 120, 450, [("Drop the drums", 76, 700, TOM, 0)]), (25.0, 27.0, 120, 450, [("Sweep a filter", 76, 700, MARI, 0)]), (27.0, 27.8, 120, 450, [("Bring the beat back", 76, 700, TEAL, 0)]),
    (28.0, 29.8, 100, 64, [("Work on a bigger screen", 88, 800, CREAM, 0), ("Write on your computer, then put the song on your FM-1.", 40, 500, MUT, 14)]),
    (30.0, 31.8, 120, 270, [("Install it from", 104, 800, CREAM, 0), ("your browser", 104, 800, CREAM, 0), ("It's free, and you can go back to", 40, 500, MUT, 26), ("M-VAVE's own firmware.", 40, 500, MUT, 8)]),
    (32.0, 99, 116, 260, [("RetroModern", 218, 800, CREAM, 0)]), (32.4, 99, 128, 536, [("Free firmware for the M-VAVE FM-1", 54, 600, CREAM, 0), (URL, 54, 700, MARI, 22)]),
]


def words(img, t, red):
    d = ImageDraw.Draw(img)
    ground = mix(BG, TOM, red)
    for a, z, x, y, lines in CUES:
        k = min(ease((t - B(a) + .06) / .26), ease((B(z) - t) / .14))
        if k <= 0:
            continue
        dy = (1 - ease((t - B(a) + .06) / .3)) * 26
        for text, size, wt, col, gap in lines:
            y += gap
            d.text((x, y + dy), text, font=font(size, wt), fill=mix(ground, col, k))
            y += size * 1.06


def picture(t):
    img = Image.new("RGB", (W * 2, H * 2), mix(BG, TOM, fi(t)))
    red = fi(t)
    w, (x, y, s) = layout(t)
    cables(img, t, w, red)
    dust(img, t)
    img = img.reduce(2)
    d = ImageDraw.Draw(img)
    k = ease((t - B(27.8)) / MOVE) * (1 - ease((t - B(29.8)) / (MOVE * .7)))       # the web sequencer's window
    if k > 0:
        i = min(range(len(SEQ_T)), key=lambda j: abs(SEQ_T[j] - max(0, t - B(28))))
        v = Image.open(seqd / f"{i:03d}.jpg").convert("RGB").resize((1100, 461), Image.LANCZOS)
        X = int(100 - (1 - k) * 1300)
        d.rounded_rectangle((X - 12, 288, X + 1112, 773), 18, fill=(17, 13, 10), outline=(70, 57, 45), width=2)
        img.paste(v, (X, 300))
    if x < W:
        s2, X, Y = int(round(s)), int(round(x)), int(round(y))
        d.rounded_rectangle((X - 16, Y - 16, X + s2 + 15, Y + s2 + 15), 20, fill=DARK, outline=mix((70, 57, 45), DARK, red), width=2)
        scr = Image.fromarray(np.array(raw[min(int(t * FPS + .5), N - 1)]))
        img.paste(scr.resize((s2, s2), Image.NEAREST if s2 % 240 == 0 else Image.LANCZOS), (X, Y))
    words(img, t, red)
    return img                                           # (no fade from or to black: a player shows the first picture before, the last one after)


def job(i):
    return picture(i / FPS).tobytes()


if __name__ == "__main__":
    out = sys.argv[3]
    if sys.argv[4:5] == ["--poster"]:                    # what stands for it: on the site, and with a play button on GitHub
        im = picture(2.0)
        im.save(f"{sys.argv[5]}/overview.jpg", quality=92)
        im = im.resize((W * 2, H * 2))
        d = ImageDraw.Draw(im)
        d.ellipse((2350, 1130, 2670, 1450), fill=TOM)
        d.polygon([(2464, 1205), (2464, 1375), (2606, 1290)], fill=DARK)
        im.resize((1280, 720), Image.LANCZOS).save(f"{sys.argv[5]}/overview-play.jpg", quality=90)
        sys.exit()
    if len(sys.argv) > 4:
        with Pool(5) as p:
            for s, im in zip(sys.argv[5].split(","), p.imap(picture, [float(v) for v in sys.argv[5].split(",")])):
                im.save(f"{sys.argv[6]}/{float(s):05.2f}.jpg", quality=90)
        sys.exit()
    x = E.fade(E.wav(str(take / "a.wav")), .7)
    g, l, p_ = E.gain(x, -14.0)                          # (level only: no limiter; the peak stays 1 dB under)
    y = np.clip(x * 10 ** (g / 20), -1, 1).astype("<f4")
    picture(2.0).resize((1280, 720), Image.LANCZOS).save("/tmp/cover.jpg", quality=90)   # (its cover, for file managers)
    Path("/tmp/a.f32").write_bytes(y.tobytes())
    ff = subprocess.Popen(["ffmpeg", "-y", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", str(FPS), "-i", "-", "-f", "f32le", "-ar", str(E.FS), "-ac", "2", "-i", "/tmp/a.f32", "-i", "/tmp/cover.jpg", "-map", "0:v", "-map", "1:a", "-map", "2:v", "-c:v:1", "copy", "-disposition:v:1", "attached_pic",
                           "-filter:v:0", "scale=out_color_matrix=bt709:out_range=tv", "-c:v:0", "libx264", "-preset", "medium", "-crf", "17", "-pix_fmt", "yuv420p", "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709", "-tune", "animation",
                           "-c:a", "aac", "-b:a", "320k", "-movflags", "+faststart", out], stdin=subprocess.PIPE)
    with Pool(6) as p:
        for b in p.imap(job, range(N), 8):
            ff.stdin.write(b)
    ff.stdin.close()
    sys.exit(ff.wait() or print(f"{out}: {N / FPS:.1f} s, sound {l:.1f} LUFS {g:+.1f} dB, peak {p_ + g:.1f} dB"))
