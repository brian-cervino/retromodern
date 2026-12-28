#!/usr/bin/env python3
"""RetroModern: the PIANO engine's tables (styles/retromodern/sounds/piano_bank.h).

A string instrument is kept as eleven groups of overtones (GROUPS), at five keys an octave apart: how loud each group is,
how it fades (fast, then slowly) and how far the overtones run sharp. GRAND is learned from five notes of a Kawai grand
(assets/samples-cc0/PIANO: VCSL, Versilian Studios, CC0 1.0; the files' names are an octave low). HARPSI and CLAV are worked
out from where a string is plucked and picked up. No recording is in the firmware.

Needs numpy: docker run --rm --network none -v "$PWD:/w" -w /w hl-video python3 -I styles/retromodern/piano/gen_piano.py"""
import glob, math, wave
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
GROUPS = [(1, 1), (2, 2), (3, 3), (4, 4), (5, 6), (7, 9), (10, 13), (14, 19), (20, 28), (29, 42), (43, 64)]
KEYS = [36, 48, 60, 72, 84]
MID = [math.sqrt(a * b) for a, b in GROUPS]
FLOOR = -74.0


def load(f):
    w = wave.open(str(f))
    return np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, 2).mean(1) / 32768, w.getframerate()


def stretch(k, B):
    return np.sqrt((1 + B * k * k) / (1 + B))


def tune(x, sr, on, f0):                # the pitch and the sharpness B together: the overtones' places that hold the most
    n = 1 << 18
    s = x[on + 1500:on + 1500 + 44100]
    X = np.abs(np.fft.rfft(s * np.hanning(len(s)), n))
    lx = np.log(X + 1e-4 * X.max())
    B, c = np.meshgrid(np.geomspace(3e-5, 6e-3, 60), np.linspace(-25, 25, 51), indexing="ij")
    g, v = f0 * 2 ** (c / 1200), 0
    k = np.arange(1, max(4, min(20, int(5000 / f0))) + 1)
    for q in k:
        v = v + lx[(q * g * stretch(q, B) * n / sr).astype(int)]
    i = np.unravel_index(np.argmax(v), v.shape)
    return float(g[i]), float(B[i])


def fade(e):                            # an envelope in dB (100 a second) as two straight fades added: (level, fast, slow, slow's level)
    t = np.arange(len(e)) / 100
    ok = e > FLOOR
    ok[:3] = False
    if ok.sum() < 12:
        return None
    n = int(np.argmin(ok[3:])) + 3 if not ok[3:].all() else len(e)
    n = max(n, 15)
    t, y, best = t[3:n], e[3:n], None
    for d1 in np.geomspace(8, 500, 26):
        for d2 in np.geomspace(3, 60, 16):
            if d2 > d1:
                continue
            for m in (0, -4, -8, -12, -16, -20, -26, -32):
                h = 20 * np.log10(10 ** (-d1 * t / 20) + 10 ** ((m - d2 * t) / 20))
                L = float(np.mean(y - h))
                r = float(np.mean(np.abs(y - h - L)))
                if best is None or r < best[0]:
                    best = (r, L, d1, d2, m)
    return best[1:]


def learn():
    rows = []
    for i, f in enumerate(sorted(glob.glob(str(HERE.parent.parent.parent / "assets/samples-cc0/PIANO/0*.wav")))):
        x, sr = load(f)
        on = int(np.argmax(np.abs(x) > .05 * np.abs(x).max()))
        g, B = tune(x, sr, on, 440 * 2 ** ((KEYS[i] - 69) / 12))
        t, E = np.arange(len(x)) / sr, []
        n = int(sr / min(40, g * .45)) | 1
        w = np.hanning(n + 2)[1:-1]
        w /= w.sum()
        for a, b in GROUPS:
            e = 0
            for k in range(a, b + 1):
                fk = k * g * stretch(k, B)
                if fk < 14000:
                    z = x * np.exp(-2j * np.pi * fk * t)
                    m = 1 << int(np.ceil(np.log2(len(z) + n)))
                    y = np.fft.ifft(np.fft.fft(z, m) * np.fft.fft(w, m))[n // 2:n // 2 + len(z)]
                    e = e + np.abs(y[on::441][:230] * 2) ** 2
            E.append(10 * np.log10(e + 1e-14) if not np.isscalar(e) else None)
        top = max(e[2:].max() for e in E if e is not None)
        R = [fade(e - top) if e is not None else None for e in E]
        rows.append((KEYS[i], B, R))
    return rows


def smooth(rows):                       # GRAND: what was heard, its gaps filled, no fade faster or slower than a string's
    out = []
    x = np.log2(MID)
    for key, B, R in rows:
        seen = [g for g, r in enumerate(R) if r is not None]
        L = np.array([R[g][0] for g in seen])
        q = np.polyfit(x[seen], L, 2 if len(seen) > 5 else 1)
        o = []
        for g in range(len(GROUPS)):
            fit = np.polyval(q, x[g]) if g <= seen[-1] else None
            if R[g] is None:
                o.append([o[-1][0] - 11, o[-1][1] * 1.15, o[-1][2] * 1.1, o[-1][3]])
                continue
            l, d1, d2, m = R[g]
            l = fit + max(-9, min(9, l - fit))
            lo = 10 * 2 ** ((key - 48) / 24) * (1 + .12 * MID[g] ** .7)     # (about what a string of this length does)
            o.append([l, min(max(d1, lo), lo * 5), min(max(d2, lo * .25), lo * .7), min(-4, max(-18, m))])
        out.append((key, B, np.array(o)))
    return out


def mf(rows, tilt):                     # the notes were struck softly: a firmer hand, dB an octave of overtones
    return [(k, B, np.column_stack([o[:, 0] + tilt * np.log2(MID), o[:, 1:]])) for k, B, o in rows]


def upright(rows):                      # a small soundboard: little below 110 Hz, a woody middle; shorter strings
    out = []
    for k, B, o in rows:
        f = 440 * 2 ** ((k - 69) / 12) * np.array(MID)
        o = o.copy()
        o[:, 0] += -10 / (1 + (f / 85) ** 2) + 6 * np.exp(-(np.log2(f / 850) / 1.1) ** 2) - 5 / (1 + (5200 / f) ** 3)
        o[:, 1] *= 1.35
        o[:, 2] *= 1.45
        out.append((k, B * 1.7, o))
    return out


def concert(rows):                      # a nine-foot grand: long strings, a floor of low notes, more shine, a slower fade
    out = []
    for k, B, o in rows:
        f = 440 * 2 ** ((k - 69) / 12) * np.array(MID)
        o = o.copy()
        o[:, 0] += 9 / (1 + (f / 170) ** 3) + 4 * np.exp(-(np.log2(f / 2600) / 1.0) ** 2) - 2.5 * np.exp(-(np.log2(f / 600) / .7) ** 2)
        if k < 60:
            o[0, 0] = max(o[0, 0], o[1, 0] - 6)
        o[:, 1] *= .75
        o[:, 2] *= .68
        out.append((k, B * .7, o))
    return out


def plucked(kind):
    out = []
    for key in KEYS:
        f0, o = 440 * 2 ** ((key - 69) / 12), []
        for a, b in GROUPS:
            k = np.arange(a, b + 1)
            f = k * f0
            if kind == "HARPSI":        # a quill at an eighth of the string; a wooden case
                beta = .11 + .06 * (key - 36) / 48
                amp = np.abs(np.sin(np.pi * k * beta)) / k ** .8 / (1 + (f / 5000) ** 2) / (1 + (95 / f) ** 2)
                amp = amp * (1 + 1.3 * np.exp(-(np.log2(f / 330) / .9) ** 2)) * np.where(k % 2 == 0, 1.5, 1)   # the wood; the 4-foot stop
                t60 = 7.5 * 2 ** (-(key - 48) / 24) / (1 + (f / 5200) ** 1.3)
            else:                       # CLAV: struck near its end, two pickups across the string, a muted feel
                amp = np.abs(np.sin(np.pi * k * .07)) / k ** .55 * np.abs(np.sin(np.pi * k * .19) + .35) / (1 + (f / 3600) ** 2.2) / (1 + (160 / f) ** 2)
                t60 = 2.6 * 2 ** (-(key - 48) / 30) / (1 + (f / 1900) ** 1.1)
            d = 60 / max(.09, float((t60 * amp ** 2).sum() / (amp ** 2).sum()))
            o.append([10 * math.log10(float((amp ** 2).sum()) + 1e-12), d * (1.5 if kind == "CLAV" else 1.15), d * .8, -5])
        out.append((key, (2e-5 if kind == "HARPSI" else 9e-5) * 2 ** ((key - 36) / 13), np.array(o)))
    return out


def main():
    base = smooth(learn())
    T = [("GRAND", mf(base, 3.2)), ("UPRITE", upright(mf(base, 4.6))), ("CONCRT", concert(mf(base, 4.2))), ("HARPSI", plucked("HARPSI")), ("CLAV", plucked("CLAV"))]
    L = ["/* SPDX-License-Identifier: GPL-3.0-only", " * Generated by styles/retromodern/piano/gen_piano.py (do not edit). GRAND and UPRITE: learned from five notes of VCSL's",
         " * grand piano (Versilian Studios, CC0 1.0). A row: five keys x eleven groups x (level -dB, fast fade, slow fade dB/s,",
         " * the slow one's level -dB). */"]
    L += [f"#define PN_G {len(GROUPS)}u", f"#define PN_KEYS {len(KEYS)}u",
          "static const float PN_MID[PN_G] = {" + ", ".join(f"{v:.3f}f" for v in MID) + "};",
          "static const uint8_t PN_TOP[PN_G] = {" + ", ".join(str(b) for _, b in GROUPS) + "};",
          "typedef struct { uint16_t b[PN_KEYS]; uint8_t r[PN_KEYS][PN_G][4]; } piano_t;   /* b: the sharpness B x 1e6 */",
          "static const piano_t PIANO[] = {"]
    for nm, rows in T:
        L.append("    {{" + ", ".join(str(round(B * 1e6)) for _, B, _ in rows) + "}, {   /* " + nm + " */")
        for key, B, o in rows:
            lv = o[:, 0] - 10 * math.log10((10 ** (o[:, 0] / 10)).sum())          # the key's whole at 0 dB
            L.append("        {" + ", ".join("{%d, %d, %d, %d}" % (min(120, round(-v)), min(250, round(a)), min(250, round(b)), round(-m)) for v, (a, b, m) in zip(lv, o[:, 1:])) + "},")
            print(nm, key, "B %.0f" % (B * 1e6), " ".join("%.0f/%.0f/%.0f/%.0f" % (v, a, b, m) for v, (a, b, m) in zip(lv, o[:, 1:])))
        L.append("    }},")
    L.append("};")
    rng, off, pts, sc = np.random.default_rng(7), 0, [], []
    W = []
    for a, b in GROUPS[4:]:             # a group's wave: its overtones equally loud, scattered in phase; the flattest of 400 tries
        n, k = 512 if b < 20 else 1024, np.arange(a, b + 1)
        S = np.exp(2j * np.pi * np.outer(k, np.arange(n)) / n)
        w = min((np.real(np.exp(2j * np.pi * rng.random(len(k))) @ S) for _ in range(400)), key=lambda w: np.abs(w).max())
        w /= np.sqrt((w ** 2).mean() * 2)
        pk = np.abs(w).max()
        W.append(np.append(np.round(w / pk * 127), round(w[0] / pk * 127)).astype(int))
        pts.append(n)
        sc.append(pk / 127 * 256)       # (the wave << 8 .. a sine of the same strength: 32767)
    L.append(f"#define PN_WAVES {sum(len(w) for w in W)}u")
    L.append("static const int8_t PN_WAVE[PN_WAVES] = {")
    L += ["    " + ",".join(map(str, w)) + "," for w in W] + ["};"]
    L.append("static const uint16_t PN_WAT[PN_G - 4u] = {" + ", ".join(str(sum(len(w) for w in W[:i])) for i in range(len(W))) + "};")
    L.append("static const float PN_WSC[PN_G - 4u] = {" + ", ".join(f"{v * 127 / 128:.4f}f" for v in sc) + "};")
    (HERE.parent / "sounds" / "piano_bank.h").write_text("\n".join(L) + "\n")
    print("tables:", len(T) * (10 + 5 * 44) + sum(len(w) for w in W) + 100, "B")


if __name__ == "__main__":
    main()
