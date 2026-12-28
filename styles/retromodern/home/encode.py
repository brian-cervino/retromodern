#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The home page's media from what clips.c recorded (make_media.sh runs it in Docker): sounds as FLAC (AAC puts noise into the sides),
the screens as lossless sheets of 240 x 240 frames, 12 a row, 12.53 a second. Prints the loudness of each and what each effect changes."""
import glob, re, subprocess
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from PIL import Image

FS, LOOP = 44100, 64 * 15 * 44100 // 96


def wav(p):
    return np.frombuffer(open(p, "rb").read()[44:], "<f4").reshape(-1, 2).copy()


def lufs(x):
    e = subprocess.run(["ffmpeg", "-nostdin", "-nostats", "-f", "f32le", "-ar", str(FS), "-ac", "2", "-i", "-", "-af", "ebur128", "-f", "null", "-"],
                       input=x.astype("<f4").tobytes(), capture_output=True).stderr.decode()
    return float(re.findall(r"I:\s+(-?[\d.]+) LUFS", e)[-1])


def flac(x, name, db):
    y = np.clip(x * 10 ** (db / 20), -1, 1)
    d = np.random.default_rng(1).random((2,) + y.shape)
    s = np.clip(np.round(y * 32767 + d[0] - d[1]), -32768, 32767).astype("<i2")
    subprocess.run(["ffmpeg", "-nostdin", "-y", "-v", "error", "-f", "s16le", "-ar", str(FS), "-ac", "2", "-i", "-", "-compression_level", "12", f"/o/{name}.flac"], input=s.tobytes(), check=True)


def gain(x, to):
    l, p = lufs(x), 20 * np.log10(abs(x).max())
    return min(to - l, -1 - p), l, p


def fade(x, t):
    n = int(t * FS)
    x[-n:] *= np.linspace(1, 0, n)[:, None] ** 2
    return x


def sheet(d, name):
    F = sorted(glob.glob(f"{d}/f_*.ppm")) + sorted(glob.glob(f"{d}/g_*.ppm"))
    W = Image.new("RGB", (2880, (len(F) + 11) // 12 * 240))
    for i, f in enumerate(F):
        W.paste(Image.open(f).convert("RGB"), (i % 12 * 240, i // 12 * 240))
    W.save(f"/o/{name}.webp", lossless=True, quality=60, method=4)
    return f"{name}: {len(F)} frames"


def song(a):
    d, name, to = a
    x = fade(wav(f"/w/{d}/a.wav"), 1.0 if d[0] == "s" else .25)
    g, l, p = gain(x, to)
    flac(x, name, g)
    return f"{name}: {len(x) / FS:.2f} s, {l:.1f} LUFS, {g:+.1f} dB"


def loop(e):
    x = wav(f"/w/fx/{e}.wav")
    n = int(.06 * FS)
    y = x[:LOOP].copy()                                   # its end runs into its start
    r = np.linspace(0, 1, n)[:, None]
    y[:n] = y[:n] * r + x[LOOP:LOOP + n] * (1 - r)
    return y


def one(p):
    x = fade(wav(p), .5)
    g, l, _ = gain(x, -19)
    flac(x, "one-" + p.split("/")[-1][:-4], g)
    return f"{p.split('/')[-1]}: {len(x) / FS:.1f} s, {l:.1f} LUFS, {g:+.1f} dB"


if __name__ == "__main__":
    with ThreadPoolExecutor(5) as ex:
        a = [ex.submit(song, x) for x in (("s0", "song-quiet", -18), ("v6", "visual", -18))]
        a += [ex.submit(sheet, d, n) for d, n in (("/w/s0", "song-quiet"), *((f"/w/v{v}", f"visual-{n}") for v, n in
              ((6, "lanes"), (9, "pivot"), (16, "dots"), (24, "arcs"), (25, "fold"), (15, "tracks"))))]
        a += [ex.submit(one, p) for p in sorted(glob.glob("/w/one/*.wav"))]
        L = list(ex.map(loop, range(17)))
        G = min(-18 - lufs(L[0]), -1 - max(20 * np.log10(abs(x).max()) for x in L))      # one gain for all: a switch changes what the FM-1 changes
        dry = L[0]
        for e, x in enumerate(L):
            if e:                                         # (the clean one is only measured against)
                a.append(ex.submit(flac, x, f"fx-{e}", G))
            print(f"fx {e}: {lufs(x) - lufs(dry):+.1f} LU, differs {20 * np.log10(np.sqrt(((x - dry) ** 2).mean()) / np.sqrt((dry ** 2).mean())):+.1f} dB, seam {abs(x[0] - x[-1]).max():.4f}, peak {20*np.log10(abs(x).max())+G:.1f}")
        print(*[r for r in (f.result() for f in a) if r], sep="\n")
