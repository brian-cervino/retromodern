#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""RetroModern's manual, one page and one PDF, from guide.html:

  python3 styles/retromodern/guide/make_guide.py [--shots DIR] [--pdf]

guide.html has the words; the lists of sounds, kits, beats and RETROFI effects are filled in from the firmware's own files, so they
can't go out of date. Writes index.html (self-contained: the site's guide/, web/make_site.py) and, with --pdf, RetroModern-Manual.pdf
(phone-shaped pages; needs Google Chrome). --shots DIR: take new screen pictures from what screens.sh DIR drew.
"""
import base64
import html
import json
import math
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ST = HERE.parent
sys.path.insert(0, str(ST.parent.parent / "tools"))
sys.path.insert(0, str(ST))
import kits as K        # noqa: E402
import library as L     # noqa: E402

VERSION, DATE = "1.1.1", "December 30, 2026"
TOMATO, MARI, TEAL, CREAM, LILAC, SALMON, DARK = "#f0592f", "#f5b338", "#4fc0b2", "#fbf0dc", "#c3a9dc", "#f6a58c", "#120c08"
# the screens the page uses -> what screens.sh called them
SHOTS = {"lanes": "v6/home", "pivot": "v9/home", "dots": "v16/home", "arcs": "v24/home", "fold": "v25/home", "tracks": "v15/home",
         "seq": "v24/m_seq", "drums": "v24/m_drums", "beat": "v6/m_beat", "sections": "v24/sections", "arrange": "v24/arrange",
         "perform": "v24/perform", "fx": "v24/fx", "dfx": "v24/m_dfx", "fxsetup": "v24/fxsetup", "env": "v24/env", "denv": "v24/m_denv",
         "edit": "v24/edit", "lfo": "v24/lfo", "lfo2": "v24/m_lfo2", "notes": "v24/m_notes", "arp": "v24/arp", "chord": "v24/chord",
         "rec": "v24/m_rec", "save": "v24/m_save", "guide": "v24/m_guide", "algo": "v24/m_algo", "bank": "v6/bank", "info": "v24/glo10"}


def define(name):
    t = (ST / "style.h").read_text(encoding="utf-8")
    return re.search(r"#define " + name + r"\b((?:.*\\\n)*.*)", t).group(1)


def strings(name):
    return re.findall(r'"([^"]+)"', define(name))


def numbers(name):
    return [int(x) for x in re.findall(r"\d+", re.sub(r"/\*.*?\*/", "", define(name)))]


BANKS = {"ELECTRO": "Synth basses for tight, sequenced lines", "ROUND": "Upright, felt and picked basses that sound played by hand",
         "FUZZ": "Deep subs and basses through a broken amp", "HOOKS": "Clear leads for your main melody, and big ones for dance tracks", "GLIDE": "Leads that slide from note to note",
         "PLUCKS": "Short notes for riffs and arpeggios", "CHORDS": "Synth chords and stabs", "PADS": "Slow sounds to hold behind a song, from warm to huge",
         "STRINGS": "String machines, full ensembles and soft brass", "TAPES": "Flutes, strings, cellos, horns and a choir, all off tape",
         "ORGANS": "Drawbar, combo, church and pump organs", "PIANOS": "Grand, upright, felt and electric pianos, harpsichord, clavinet",
         "TOYS": "Toy pianos, pocket keyboards, a recorder and a melodica", "BELLS": "Vibes, celeste, glockenspiel and music boxes", "GLITCH": "Blips, skips and crushed toys for rhythm and detail",
         "WORN": "Tape hum, radio noise and warped keys to layer under a part"}
KITS = {"BIG ROOM": "A loud kit in a hall, recorded from far away", "DEAD ROOM": "A carpeted studio with a towel over every drum",
        "POSTCARD": "A small drum machine: short, bright, tidy", "SKIPPING": "A CD that won't play, cut into slices",
        "CLICKS": "Record pops and a loose cable, with a thumb on a microphone for a kick", "PAPER": "A table, a book and a bunch of keys",
        "RHYTHM BOX": "The soft little drum box on top of a home organ", "THRIFT": "A cheap toy keyboard through a bad speaker",
        "ANALOG 80": "A booming analog drum machine", "RHYTHM 78": "A preset rhythm box, soft and ticking",
        "ELECTRO 09": "Punchy kick and snare with crisp hats", "NEON 84": "Big 80s drums with a gated snare",
        "SK-ONE": "The lo-fi drums of an 80s toy sampling keyboard"}
FX = {"CLEAN": "No effect", "VINYL": "A dusty record, with soft crackles and pops", "TOY": "A small, crunchy sampler", "DRIFT": "Old tape that wanders in pitch",
      "DOUBLE": "A second player beside the first", "FLANGE": "Two tape machines sliding apart", "ROTARY": "A spinning organ speaker", "THROB": "A pulse in time with the song",
      "SWEEP": "A filter that opens and closes in time", "CHOP": "The sound cut into a rhythm", "SLAP": "A short tape echo", "DEEP": "An octave added underneath",
      "WORN": "A worn-out tape that drops out", "BACK": "Pieces of the sound played backward", "GATE": "A tight, gated pulse", "SKIP": "A CD that keeps skipping", "GRAMO": "A wind-up record player"}
VIS = {6: "LANES", 9: "PIVOT", 16: "DOTS", 24: "ARCS", 25: "FOLD", 15: "TRACKS"}
e = html.escape


def bank_colors():
    t = (ST / "look" / "colours.h").read_text(encoding="utf-8")
    return ["#" + x for x in re.findall(r"PX\(0x(\w{6})\)", t[t.index("PG_BK[PG_NBK][3] = {"):t.index("static uint16_t pg_bank")])]


def sounds():
    fam, col = strings("STYLE_BANK_FAMILIES"), bank_colors()
    assert len(fam) == len(L.LIBRARY) == 16 and set(BANKS) == {b for b, _ in L.LIBRARY} and len(col) == 18
    return "".join(f'<div class="bank" style="--c:{col[i + 1]}"><h3>{e(n)}<small>{fam[i].title()} · {len(ss)}</small></h3><p>{e(BANKS[n])}</p>'
                   f'<p class="names">{e(", ".join(s[2] for s in ss))}</p></div>' for i, (n, ss) in enumerate(L.LIBRARY))


def kit_order():
    names = re.findall(r'STYLE_KIT\("([^"]+)"', define("STYLE_KIT_PRESETS"))
    out = ["SK-ONE" if i == 4 else names[i - 5] for i in numbers("STYLE_KIT_ORDER")]
    assert set(out) == set(KITS)
    return out


def kits():
    return "".join(f"<tr><th>{n}</th><td>{e(KITS[n])}</td><td>{e(', '.join(x[0].capitalize() if x[0] not in ('MODEM',) else 'Modem' for x in K.EXTRA_DEFS[n][:6]))}</td></tr>"
                   for n in kit_order())


def beats():
    names = re.findall(r'\{"([^"]+)", \{', define("STYLE_PATTERNS"))
    kit = re.findall(r'\{"([^"]+)", (\d+)\}', define("STYLE_PATTERN_KITS"))
    snd = re.findall(r'\{"([^"]+)", "([^"]+)", "([^"]+)"\}', define("STYLE_PATTERN_SOUNDS"))
    assert len(names) == len(kit) == len(snd) == 12
    return "".join(f"<tr><th>{names[i]}</th><td>{kit[i][1]}</td><td>{kit[i][0]}</td><td>{', '.join(snd[i])}</td></tr>" for i in numbers("STYLE_PATTERN_ORDER"))


def effects():
    n = strings("STYLE_EFFECT_NAMES")
    assert n == list(FX)
    return "".join(f"<div><b>{x}</b><span>{e(FX[x])}</span></div>" for x in n[1:])


# ------------------------------------------------------------------ drawings
def lanes(w, h, u, ri, cls):
    """five lanes side by side (the LANES visual), in from the left, round two corners and out again: the cover's frame. u a lane with its gap, ri the inner corner"""
    out, col = [], [TOMATO, CREAM, TEAL, MARI, TOMATO]
    at = lambda i: u * .35 + (i + .5) * u
    for i in range(5):
        o = at(i)
        r = ri + (4.5 - i) * u
        d = f"M-20 {o:.1f}H{w - o - r:.1f}A{r:.1f} {r:.1f} 0 0 1 {w - o:.1f} {o + r:.1f}V{h - o - r:.1f}A{r:.1f} {r:.1f} 0 0 1 {w - o - r:.1f} {h - o:.1f}H-20"
        out.append(f'<path d="{d}" stroke="{col[i]}"/><path d="{d}" stroke="{DARK}" stroke-width="{u * .17:.1f}" stroke-dasharray="{u * 1.5:.1f} {u * 2.3:.1f}" stroke-dashoffset="{i * u * 1.1:.1f}" stroke-linecap="round"/>')
    k = ri + 5 * u
    eyes = [(w - k - 5.2 * u, at(1)), (w - k - 1.6 * u, at(3)), (w - at(2), h * .56), (w - k - 7.6 * u, h - at(0)), (w - k - 3 * u, h - at(3))]
    dots = "".join(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{u * .36:.1f}" fill="{CREAM}" stroke="{DARK}" stroke-width="{u * .16:.1f}"/><circle cx="{x:.1f}" cy="{y:.1f}" r="{u * .1:.1f}" fill="{DARK}"/>' for x, y in eyes)
    return f'<svg class="cover {cls}" width="{w}" height="{h}" viewBox="0 0 {w} {h}" aria-hidden="true"><g fill="none" stroke-width="{u * .86:.1f}">{"".join(out)}</g>{dots}</svg>'


def motif(kind):
    """a chapter's band: one of the visuals' shapes, cropped by its edge (240 x 120)"""
    o = ""
    if kind == "arcs":
        for i in range(6):
            o += f'<circle cx="240" cy="120" r="{18 + i * 20}" fill="none" stroke="{DARK}" stroke-width="10"/>'
    elif kind == "dots":
        r = [[5, 13, 5, 9], [13, 13, 3, 5], [9, 5, 13, 3], [3, 9, 5, 13]]
        o = "".join(f'<circle cx="{66 + 48 * i}" cy="{15 + 30 * j}" r="{r[j][i]}" fill="{DARK}"/>' for i in range(4) for j in range(4))
    elif kind == "pivot":
        s = 60
        for i, (x, y, q) in enumerate([(0, 0, 0), (1, 0, 4), (2, 0, 2), (3, 0, 1), (0, 1, 4), (1, 1, 1), (2, 1, 5), (3, 1, 3)]):
            X, Y = x * s, y * s
            if q == 4:
                o += f'<circle cx="{X + 30}" cy="{Y + 30}" r="27" fill="{DARK}"/>'
            elif q == 5:
                o += f'<circle cx="{X + 30}" cy="{Y + 30}" r="19" fill="none" stroke="{DARK}" stroke-width="16"/>'
            else:
                cx, cy = X + (3 if q in (0, 3) else 57), Y + (3 if q in (0, 1) else 57)
                a = {0: (57, 3, 3, 57, 1), 1: (57, 57, 3, 3, 1), 2: (3, 57, 57, 3, 1), 3: (3, 3, 57, 57, 1)}[q]
                o += f'<path d="M{cx} {cy}L{X + a[0]} {Y + a[1]}A54 54 0 0 {a[4]} {X + a[2]} {Y + a[3]}Z" fill="{DARK}"/>'
    elif kind == "lanes":
        for i in range(5):
            y = 10 + i * 13
            r = 62 - i * 13
            if r > 0:
                o += f'<path d="M0 {y}H170A{r} {r} 0 0 1 170 {y + 2 * r}H0" fill="none" stroke="{DARK}" stroke-width="7"/>'
    elif kind == "fold":
        for i in range(5):
            x = i * 17
            o += f'<path d="M{20 + x} -6L{95 + x} 126" stroke="{DARK}" stroke-width="9"/>' if i % 2 == 0 else f'<path d="M{20 + x} -6L{95 + x} 126" stroke="{DARK}" stroke-width="3"/>'
            o += f'<path d="M{150 + x} 126L{225 + x} -6" stroke="{DARK}" stroke-width="{3 if i % 2 == 0 else 9}"/>'
    return f'<svg viewBox="0 0 240 120" aria-hidden="true" preserveAspectRatio="xMaxYMid slice">{o}</svg>'


UP = [0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0]
DRUMS = ["Kick", "Closed hat", "Snare", "Pedal hat", "Clap", "Open hat", "Hi tom", "Low tom", "Crash", "Mid tom", "Ride", "High tom", "Snare 2", "Ride bell", "Floor tom",
         "Splash", "Cymbal", "Kit 1", "Kit 2", "Kit 3", "Kit 4", "Kit 5", "Kit 6", "Clave", "Rim", "Cowbell", "China"]
BANKCOL = [TOMATO, MARI, TEAL, LILAC]


def keys():
    low, out = 0, []
    for i in range(27):
        u = UP[i % 12]
        out.append((i, bool(u), low - .5 if u else low))
        low += not u
    return out


def panel():
    k = lambda x, y, n, c="#c9bda9": f'<circle cx="{x}" cy="{y}" r="19" fill="#2a211a" stroke="{c}" stroke-width="2.5"/><path d="M{x} {y - 6}V{y - 17}" stroke="{c}" stroke-width="3"/><text x="{x}" y="{y + 38}">{n}</text>'
    b = lambda x, y, n, c="#2a211a", t="#fbf0dc": f'<rect x="{x}" y="{y}" width="46" height="26" rx="5" fill="{c}"/><text x="{x + 23}" y="{y + 17.5}" fill="{t}">{n}</text>'
    o = '<svg viewBox="0 0 760 372" role="img" aria-label="The FM-1 seen from above: knobs and screen on top, buttons on the right, 27 keys below"><rect x="1" y="1" width="758" height="370" rx="16" fill="#17110d" stroke="#3a2e24" stroke-width="2"/><g text-anchor="middle" font-size="11.5" font-weight="600" fill="#fbf0dc">'
    o += k(62, 50, "MASTER") + k(146, 50, "SELECT", TEAL) + k(62, 130, "PRESETS", MARI) + k(146, 130, "ALGORITHM", TOMATO)
    o += b(39, 194, "OCT−") + b(123, 194, "OCT+")
    for i in range(4):
        o += k(478 + 78 * i, 50, f"KNOB {i + 1}", CREAM)
    for i, n in enumerate(["FX", "SEL", "ENV", "LFO", "EDIT", "GLO"]):
        o += b(444 + 50 * i, 124, n)
    for i, n in enumerate(["HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"]):
        o += b(444 + 50 * i, 174, n, *({"PLAY": (TEAL, DARK), "REC": (TOMATO, DARK)}.get(n, ())))
    o += '<rect x="218" y="24" width="196" height="196" rx="8" fill="#000" stroke="#3a2e24"/></g>'
    o += '<image href="{{shot:lanes}}" x="224" y="30" width="184" height="184"/>'
    w = 44.4
    for i, up, p in keys():
        if not up:
            o += f'<rect x="{25 + p * w:.1f}" y="244" width="{w - 3:.1f}" height="106" rx="4" fill="{CREAM}"/>'
    for i, up, p in keys():
        if up:
            o += f'<rect x="{25 + (p + .5) * w - 14:.1f}" y="244" width="27" height="56" rx="4" fill="#5b4a3a"/>'
    return o + "</svg>"


def drumkeys():
    w, o = 62, '<svg class="wide" viewBox="0 0 992 262" role="img" aria-label="Which drum each of the 27 keys plays"><g text-anchor="middle" font-weight="600">'
    for up in (False, True):
        for i, u, p in keys():
            if u != up:
                continue
            x, y, ww, h = ((p + .5) * w - 26, 0, 52, 112) if u else (p * w, 122, w - 4, 136)
            c = BANKCOL[min(3, i // 8)]
            o += f'<rect x="{x}" y="{y}" width="{ww}" height="{h}" rx="5" fill="{c}"/><text x="{x + ww / 2}" y="{y + 24}" font-size="15" font-weight="800" fill="{DARK}">{i + 1}</text>'
            for j, word in enumerate(DRUMS[i].split(" ")):
                o += f'<text x="{x + ww / 2}" y="{y + 52 + j * 15}" font-size="12.5" fill="{DARK}">{word}</text>'
    o += "</g></svg><ol class='tall'>"
    for i, u, p in keys():
        o += f'<li style="--c:{BANKCOL[min(3, i // 8)]}"><b>{i + 1}</b>{DRUMS[i]}<i>{"upper" if u else "lower"}</i></li>'
    return o + "</ol>"


def shot(name):
    return "data:image/png;base64," + base64.b64encode((HERE / "shots" / f"{name}.png").read_bytes()).decode()


def take_shots(d):
    from PIL import Image
    (HERE / "shots").mkdir(exist_ok=True)
    for name, src in SHOTS.items():
        im = Image.open(Path(d) / f"{src}.ppm").convert("RGB")
        im.quantize(256).save(HERE / "shots" / f"{name}.png", optimize=True) if len(im.getcolors(1 << 17)) <= 256 else im.save(HERE / "shots" / f"{name}.png", optimize=True)


def build():
    t = (HERE / "guide.html").read_text(encoding="utf-8")
    n = sum(len(ss) for _, ss in L.LIBRARY)
    words = {"version": VERSION, "date": DATE, "nsounds": str(n), "sounds": sounds(), "kits": kits(), "beats": beats(), "effects": effects(), "panel": panel(),
             "drumkeys": drumkeys(), "cover": lanes(2600, 720, 30, 100, "big") + lanes(1000, 740, 17, 40, "small")}
    t = re.sub(r"\{\{motif:(\w+)\}\}", lambda m: motif(m[1]), t)
    t = re.sub(r"\{\{(\w+)\}\}", lambda m: words[m[1]], t)
    t = re.sub(r"\{\{shot:(\w+)\}\}", lambda m: shot(m[1]), t)
    t = re.sub(r"\{\{screen:(\w+)\|([^}]*)\}\}", lambda m: f'<img class="scr" src="{shot(m[1])}" width="240" height="240" alt="{e(m[2])}">', t)
    t = re.sub(r'(<span class="k">[^<]*</span>)([.,:;)]+)', r'<span class="nb">\1\2</span>', t)
    a, b = t.split('<header', 1)                                 # names that must not break at their hyphen
    t = a + '<header' + re.sub(r'(FM-1|M-VAVE)(?![^<]*>)(?!</b>)', r'<span class="nb">\1</span>', b)
    left = re.findall(r"\{\{[^}]*\}\}", t)
    if left:
        raise SystemExit(f"not filled: {left}")
    return t


def main():
    a = sys.argv[1:]
    if "--shots" in a:
        take_shots(a[a.index("--shots") + 1])
    t = build()
    (HERE / "index.html").write_text(t, encoding="utf-8")
    print("index.html", len(t))
    if "--pdf" in a:
        # links to the site's other pages lead nowhere from a file: their words stay
        p = re.sub(r'<p class="pdf">.*?</p>', '', t)
        site = json.loads((ST / "site.json").read_text(encoding="utf-8"))["site_url"]
        p = re.sub(r'<a href="\.\./([^"]*)">(.*?)</a>', lambda m: f'<a href="{site}{m[1]}"><b>{m[2]}</b></a>', p)     # (a PDF is read away from the site)
        with tempfile.TemporaryDirectory() as d:
            f = Path(d) / "manual.html"
            f.write_text(p, encoding="utf-8")
            subprocess.run(["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "--headless=new", "--no-pdf-header-footer", "--virtual-time-budget=8000",
                            f"--user-data-dir={d}/chrome", f"--print-to-pdf={HERE / 'RetroModern-Manual.pdf'}", f.as_uri()], check=True, capture_output=True)
        print("RetroModern-Manual.pdf", (HERE / "RetroModern-Manual.pdf").stat().st_size)


if __name__ == "__main__":
    main()
