"""RetroModern's sounds, in 16 banks, all its own: none of Hyperlands'.

  STYLE=retromodern python3 tools/gen_obv_lib.py; STYLE=retromodern python3 tools/trim_banks.py     (then a build)

write sounds/*.h from it. A sound: engine(name, ...), in its bank's order.
- P6 PROPHET, JU JUNO, FM FMINI: a factory program's number and what is ours: e {EDIT place: value}, x / g {place in the
  program's rest: value}, env (A, D, S, R), fx (DRIVE, CHORUS, DELAY, REVERB), w WIDTH. "free": exactly these values, no
  tuning pass (the sounds kept by ear are frozen as heard).
- OB OBERVAVE: OberVave's values. F6 FM6: a patch of pairs p(carrier, modulator, index, its decay s, A, D, S, R).
- PH PHASE, LO LOFI, VO VOICE, WH WHEEL, TP TAPES, ET ETHER, SO SHINE, PN PIANO: the eight EDIT values, then env.
- p {parameter: value}: anything else of the track's sound (LFO, effect slot, glide, a matrix slot).
- kept=1: kept by ear in the first rounds. db: a level of our own, on top of the balance.
Places are append only once songs exist: a new sound goes below late(..) at the end, or gets "at" its engine's next place;
sounds/places.txt keeps them (tests/style_places.py)."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent.parent / "tools"))
from gen_fm6_patches import _pair as p  # noqa: E402
from gen_obv_lib import (BP12, DUAL, L_SH, LP12, LP24, MONO, SEM, UNISON, W_BOTH, W_OFF, W_PLS, W_SAW)  # noqa: E402,F401

TONE = "old"                      # (Hyperlands' "bigger tone" pass is off: it detuned page 1's leads)
ENGINES = {"PH": 2, "LO": 3, "VO": 5, "WH": 7, "TP": 21, "ET": 22, "SO": 23, "PN": 24}
LIBRARY, FM6_PATCHES, OBV_PROGRAMS, KEPT = [], [], [], set()
# each bank's sends (DRIVE CHORUS DELAY REVERB) and WIDTH, for a sound without its own
BANK = {"ELECTRO": ((8, 0, 0, 4), 0), "ROUND": ((0, 0, 0, 8), 0), "FUZZ": ((20, 0, 0, 5), 0), "HOOKS": ((0, 25, 34, 30), 40),
        "GLIDE": ((8, 20, 42, 34), 50), "PLUCKS": ((0, 20, 42, 32), 60), "CHORDS": ((0, 30, 24, 28), 70),
        "PADS": ((0, 45, 15, 50), 90), "STRINGS": ((0, 20, 0, 40), 50), "TAPES": ((0, 0, 0, 18), 0),
        "ORGANS": ((6, 20, 0, 34), 40), "PIANOS": ((0, 30, 12, 32), 50), "TOYS": ((0, 10, 22, 26), 20),
        "BELLS": ((0, 10, 34, 46), 50), "GLITCH": ((0, 0, 32, 24), 70), "WORN": ((0, 20, 25, 50), 60)}
SENDS = {b: v[0] for b, v in BANK.items()}
_T = {k: [] for k in ("PH", "LO", "VO", "WH", "F6", "TP", "ET", "SO", "PN")}   # the engines kept whole: their presets
_X = []                           # (engine code, place, {parameter: value})
_nth = {"P6": 0, "JU": 0, "FM": 0, "JP": 0}
_cat, _in, _late = None, None, 0


def bank(name):
    global _cat, _in
    _cat, _in = name, []
    LIBRARY.append([name, _in])


def late(name):
    """more sounds for a bank written above, once songs exist"""
    global _cat, _in, _late
    _cat, _in, _late = name, next(l for b, l in LIBRARY if b == name), 1


def _add(code, place, name, o):
    if _late:
        o["late"] = 1
    _in.append((code, place, name, o))
    if o.get("kept"):
        KEPT.add(name)
    if o.get("p"):
        _X.append((code, _nth[code] if code in _nth else place, o["p"], name))


def _prog(code):
    def f(name, i, **o):
        o.setdefault("fx", BANK[_cat][0])
        o.setdefault("w", BANK[_cat][1])
        _add(code, i, name, o)
        _nth[code] += 1
    return f


def OB(name, fx=None, w=None, p=None, kept=0, **v):
    v.setdefault("SPREAD", BANK[_cat][1] if w is None else w)
    OBV_PROGRAMS.append((name, 0, v, fx or BANK[_cat][0]))
    _add("OB", len(OBV_PROGRAMS) - 1, name, {"p": p, "kept": kept})


def _whole(code):
    def f(name, e, env=(0, 0, 127, 0), mono=0, fx=None, w=None, p=None, kept=0, db=0, at=None):   # at: its stored place (new sounds go last)
        q = {"P_SPRD": BANK[_cat][1] if w is None else w}
        q.update(p or {})
        T = _T[code]
        at = (T.index(None) if None in T else len(T)) if at is None else at
        T.extend([None] * (at + 1 - len(T)))
        assert T[at] is None, name
        T[at] = (name, e, env, mono, fx or BANK[_cat][0])
        _add(code, at, name, {"p": q, "kept": kept, "db": db})
    return f


P6, JU, FM = _prog("P6"), _prog("JU"), _prog("FM")
JP = _prog("JP")
PH, LO, VO, WH, TP, ET, SO, PN, _f6 = (_whole(c) for c in ("PH", "LO", "VO", "WH", "TP", "ET", "SO", "PN", "F6"))


def F6(name, *pairs, fb=0, lfo=None, mlvl=0, dtun=0, **o):
    FM6_PATCHES.append((name, (list(pairs),), dict(fb=fb, lfo=lfo)))
    _f6(name, (0, 0, mlvl, 0, 0, 0, dtun, len(FM6_PATCHES) - 1), **o)


def warm(warmth, vint, rate, fb):                       # SHINE's hidden values
    return {"SO_WARM": warmth, "SO_VINT": vint, "SO_PRATE": rate, "SO_PFB": fb}


def ins(kind, a=64, b=96, c=96, mix=127):               # the track's effect slot
    k = {"SOFT": 1, "HARD": 2, "FOLD": 3, "FUZZ": 4, "CRUSH": 5, "PHASER": 6, "FLANGER": 7, "RING": 9, "TREM": 10, "APAN": 11}[kind]
    return {"P_ITYPE": k, "P_IA": a, "P_IB": b, "P_IC": c, "P_IMIX": mix}


def lfo(rate, wave=0, **d):                             # d: pit flt shp amp; wave 0 SIN 1 TRI 2 SAW 3 SQR 4 S&H
    return {"P_LRATE": rate, "P_LWAVE": wave, **{"P_LD_" + k.upper(): v for k, v in d.items()}}


# ------------------------------------------------------------------------------------------------ basses (28)
bank("ELECTRO")
FM("OCTAVE PUMP", 34, e={0: 63}, fx=(30, 50, 25, 20), free=1, kept=1)
FM("RUBBER", 37, e={0: 55}, fx=(25, 50, 18, 20), free=1, kept=1)
FM("STEP BASS", 135, e={0: 53}, g={20: 251, 21: 255}, fx=(15, 50, 15, 20), free=1, kept=1)
P6("FULL BASS", 27, e={4: 33}, x={6: 14}, fx=(0, 50, 15, 20), free=1, kept=1)
P6("FAT OCTAVE", 77, e={4: 24, 5: 14, 7: 84}, x={6: 4, 14: 0}, fx=(0, 18, 8, 10), free=1, kept=1)
OB("HEADPHONE BASS", (6, 50, 15, 20), 0, kept=1, MODE=MONO, O1_WAVE=W_SAW, O2_WAVE=W_PLS, O2_PW=64, O2_SEMI=12, O2_FINE=67,
   O2_LVL=112, CUTOFF=56, RESO=18, FENV_AMT=94, FA=0, FD=50, FS=14, AA=2, AD=72, AS=84, AR=26, GLIDE=4, DRIVE=18, VINTAGE=30)
F6("GLASS BASS", p(1, 1, 3.2, .22, .001, 1.2, .5, .12), p(0.5, 1, 1.4, .3, .001, 1.4, .6, .12, cl=94),
   p(1, 3, .9, .07, .001, .3, 0, .1, cl=84), fb=2, mono=1, fx=(0, 50, 15, 20), w=0, kept=1)
LO("WAVE BASS", (1, 1, 0, 0, 0, 0, 0, 90), (0, 50, 70, 20), 1, (0, 0, 10, 0), 0, kept=1)
JU("JUNO BOUNCE", 35, e={0: 2, 1: 44, 2: 110, 3: 0, 4: 40, 5: 26, 6: 60, 7: 0}, env=(0, 40, 26, 10), x={0: 60, 2: 0, 3: 1},
   fx=(8, 30, 0, 6), p={"P_VOICE": 2})
P6("DRY PULSE", 130, e={0: 4, 1: 12, 2: 4, 3: 24, 4: 50, 5: 26, 6: 44, 7: 78}, env=(0, 80, 40, 38),
   x={0: 0, 1: 74, 2: 6, 3: 58, 4: 40, 5: 64, 6: 4, 11: 1, 14: 0, 15: 0, 16: 0, 20: 24}, p={"P_VOICE": 2}, sub=80)
PH("PHASE BASS", (0, 5, 22, 82, 0, 0, 70, 0), (0, 66, 60, 30), 1)
OB("SQUARE BASS", MODE=MONO, O1_WAVE=W_PLS, O1_PW=64, O2_WAVE=W_PLS, O2_PW=64, O2_SEMI=12, O2_FINE=64, O2_LVL=104, CUTOFF=58,
   RESO=30, FENV_AMT=98, FA=0, FD=44, FS=0, AA=1, AD=64, AS=92, AR=22, DRIVE=10, VINTAGE=20, KEYTRK=60)
FM("TIGHT SAW", 63, e={0: 40, 1: 40, 2: 58, 3: 0, 4: 62, 5: 0, 6: 0}, g={0: 2, 1: 2, 2: 1, 3: 2, 4: 2, 5: 3, 8: 110, 9: 80, 10: 70, 12: 7,
   16: 50, 18: 3, 19: 0, 20: 0, 21: 0}, env=(0, 66, 50, 46), p={"P_VOICE": 2})
F6("HARD CANDY", p(1, 1, 3.0, .30, .001, 1.0, .5, .10), p(1, 0.5, 1.8, .10, .001, .5, .2, .10, cl=90),
   p(1, 4, 1.2, .12, .001, .3, 0, .1, cl=82), fb=4, mono=1)

bank("ROUND")
P6("DOUBLE BASS", 142, e={1: 12, 3: 12}, x={6: 10, 10: 0, 14: 0}, fx=(0, 0, 0, 0), free=1, kept=1)
OB("WOOL BASS", (0, 0, 0, 6), 0, kept=1, MODE=MONO, O1_WAVE=W_PLS, O1_PW=64, O1_LVL=127, O2_WAVE=W_SAW, O2_LVL=40, O2_SEMI=24,
   CUTOFF=42, RESO=6, FENV_AMT=84, FA=0, FD=52, FS=20, KEYTRK=90, AA=4, AD=90, AS=96, AR=34, GLIDE=18, VINTAGE=45)
F6("FM UPRIGHT", p(1, 1, 1.0, .5, .003, 1.6, .12, .14), p(1, 3, .8, .06, .001, .25, 0, .1, cl=86),
   p(0.5, 1, .6, .4, .003, 1.6, .15, .14, cl=88), mono=1, fx=(0, 0, 0, 0), kept=1)
OB("FELT BASS", MODE=MONO, O1_WAVE=W_SAW, O2_WAVE=W_PLS, O2_PW=64, O2_SEMI=12, O2_FINE=65, O2_LVL=90, CUTOFF=44, RESO=4, FENV_AMT=88,
   FA=0, FD=40, FS=6, KEYTRK=80, AA=6, AD=76, AS=70, AR=30, GLIDE=10, VINTAGE=55)
F6("PICKED BASS", p(1, 1, 2.2, .22, .001, 1.5, .10, .12), p(1, 5, 2.4, .05, .001, .12, 0, .06, cl=92),
   p(1, 0.5, .9, .2, .001, .8, 0, .1, cl=84), fb=1, mono=1)
JU("WARM ROUND", 24, e={0: 0, 1: 0, 2: 60, 3: 0, 4: 42, 5: 22, 6: 34, 7: 0}, env=(2, 62, 58, 18), x={0: 70, 2: 0, 3: 0, 6: 0, 7: 0},
   p={"P_VOICE": 2, "P_GLIDE": 28})
FM("SLEEPY BASS", 132, e={0: 42, 1: 24, 2: 40, 3: 0, 4: 74, 5: 20, 6: 0}, g={0: 2, 1: 2, 2: 1, 3: 2, 4: 1, 5: 0, 8: 120, 9: 60, 10: 40, 12: 7,
   16: 60, 18: 2, 19: 0, 20: 0, 21: 0}, env=(18, 84, 70, 58), p={"P_GLIDE": 46})
P6("HOLLOW BASS", 142, e={0: 2, 1: 24, 2: 2, 3: 43, 4: 48, 5: 6, 6: 30, 7: 30}, env=(6, 92, 60, 52), x={6: 2, 10: 0, 14: 0, 15: 0, 16: 0},
   p={"P_VOICE": 2, "P_GLIDE": 24}, sub=50)

bank("FUZZ")
FM("SUB SINE", 130, fx=(0, 0, 0, 0), w=0, free=1, kept=1)
OB("FUZZY BASS", (58, 0, 0, 10), 0, kept=1, MODE=MONO, O1_WAVE=W_BOTH, O1_PW=50, O2_WAVE=W_PLS, O2_SEMI=12, O2_FINE=69, O2_LVL=120,
   CUTOFF=66, RESO=24, FENV_AMT=90, FA=0, FD=62, FS=40, AA=2, AS=100, AR=26, DRIVE=124, VINTAGE=60)
FM("RUBBER SUB", 132, g={0: 2, 1: 2, 2: 1, 18: 3, 19: 0}, fx=(12, 0, 0, 0))
OB("BROKEN AMP", (64, 0, 0, 14), MODE=MONO, O1_WAVE=W_SAW, O2_WAVE=W_SAW, O2_SEMI=12, O2_FINE=72, O2_LVL=110, CUTOFF=58, RESO=14,
   FENV_AMT=84, FA=0, FD=70, FS=60, AA=4, AS=112, AR=34, DRIVE=127, VINTAGE=100, KEYTRK=60, p=ins("FUZZ", 40, 70, 90, 70))
FM("TORN BASS", 133, e={0: 52, 1: 20, 2: 40, 3: 0, 4: 70, 5: 40, 6: 0}, g={0: 2, 1: 2, 2: 1, 3: 3, 4: 2, 5: 3, 8: 110, 9: 100, 10: 60, 12: 7,
   18: 5, 19: 0, 20: 0, 21: 0}, env=(0, 80, 90, 44), fx=(30, 0, 0, 6), p={**ins("FUZZ", 58, 60, 88, 100), "P_VOICE": 2})
LO("TOY FUZZ", (0, 0, 60, 0, 0, 0, 0, 70), (0, 60, 100, 26), 1, (30, 0, 0, 6), p=ins("SOFT", 90, 62, 96, 110))

# ------------------------------------------------------------------------------------------------ leads (28)
bank("HOOKS")
FM("MELLOW PULSE", 28, e={0: 61}, g={2: 3, 18: 4, 19: 0}, fx=(0, 100, 45, 35), w=50, free=1, kept=1)
FM("WARM SQUARE", 126, e={0: 70}, g={2: 3, 18: 4}, fx=(15, 40, 40, 35), w=50, free=1, kept=1)
FM("PULSE HERO", 16, e={0: 79}, g={2: 3, 18: 5}, fx=(35, 70, 50, 35), w=50, free=1, kept=1)
P6("SQUARED", 202, e={1: 24, 4: 36, 5: 80}, x={21: 30}, fx=(0, 35, 35, 35), w=50, free=1, kept=1)
OB("PAPER LEAD", (0, 35, 35, 35), 60, kept=1, MODE=MONO, O1_WAVE=W_PLS, O1_PW=64, O2_WAVE=W_PLS, O2_PW=36, O2_SEMI=24, O2_FINE=75,
   O2_LVL=80, CUTOFF=76, RESO=8, FENV_AMT=86, FD=72, FS=50, GLIDE=28, AA=6, AD=80, AS=92, AR=44, LFO_PITCH=9, LFO_DELAY=95,
   LFO_RATE=74, VINTAGE=40)
OB("TWIN SINE", (0, 35, 38, 35), 60, kept=1, MODE=MONO, O1_WAVE=W_PLS, O1_LVL=100, O2_WAVE=W_SAW, O2_LVL=46, O2_SEMI=36, O2_FINE=72,
   CUTOFF=58, RESO=6, FENV_AMT=78, FD=60, FS=30, KEYTRK=100, GLIDE=40, AA=10, AS=100, AR=52, LFO_PITCH=10, LFO_DELAY=80,
   LFO_RATE=70, VINTAGE=50)
LO("CHIP LEAD", (0, 0, 32, 0, 0, 20, 0, 127), (0, 60, 90, 30), 1, (0, 0, 40, 20), 0, kept=1)
VO("VOX LEAD", (32, 0, 0, 2, 90, 8, 72, 0), (6, 70, 105, 55), 1, (0, 20, 45, 40), 0, kept=1)
OB("BRIGHT SQUARE", MODE=MONO, O1_WAVE=W_PLS, O1_PW=64, O2_WAVE=W_PLS, O2_PW=64, O2_SEMI=36, O2_FINE=66, O2_LVL=60, CUTOFF=88, RESO=6,
   FENV_AMT=80, FD=70, FS=60, AA=2, AD=78, AS=96, AR=40, GLIDE=12, LFO_PITCH=8, LFO_DELAY=100, LFO_RATE=76, VINTAGE=25)
OB("SING ALONG", MODE=MONO, O1_WAVE=W_SAW, O2_WAVE=W_SAW, O2_SEMI=12, O2_FINE=73, O2_LVL=100, CUTOFF=76, RESO=12, FENV_AMT=88, FA=14,
   FD=78, FS=64, AA=12, AD=80, AS=108, AR=50, GLIDE=30, LFO_PITCH=10, LFO_DELAY=88, LFO_RATE=73, VINTAGE=30)
P6("SMOOTH LEAD", 214, e={1: 36, 4: 38, 5: 40}, x={18: 0, 17: 30, 21: 8}, p={"P_VOICE": 2})
FM("MELLOW SINE", 120, e={0: 70, 6: 20}, g={18: 3, 19: 0, 2: 3, 20: 0, 21: 0})
FM("WHISTLE", 27, e={6: 24}, fx=(0, 20, 36, 44))
FM("DREAM FLUTE", 129, e={0: 66, 6: 30}, g={11: 0, 12: 3}, fx=(0, 30, 40, 48))
FM("SOFT CLARINET", 124, e={0: 62, 6: 14}, g={2: 3, 18: 2, 19: 0}, fx=(0, 16, 20, 38))
LO("WAVE LEAD", (0, 4, 96, 0, 0, 16, 0, 100), (4, 70, 100, 40), 1, (0, 20, 40, 28), 0)
F6("GLASS LEAD", p(1, 2, 1.3, 1.2, .006, 1.6, .8, .25, mdrop=26), p(2, 1, .7, .8, .006, 1.4, .6, .25, cl=84, det=10),
   p(1, 1, .8, 1.0, .006, 1.4, .8, .25, cl=88, det=4), lfo=(38, 5, 0), mono=1)
PH("PHASE LEAD", (3, 0, 30, 46, 0, 0, 30, 0), (4, 76, 100, 42), 1, p={"P_GLIDE": 30, **lfo(88, 0, pit=1), "P_LFADE": 88})
JU("JUNO SOLO", 105, e={0: 2, 1: 60, 2: 40, 4: 76, 5: 14, 6: 14, 7: 1}, env=(3, 70, 100, 24), x={0: 90, 4: 92, 5: 96, 6: 1, 7: 0},
   p={"P_VOICE": 2, "P_GLIDE": 34})
LO("POCKET LEAD", (0, 1, 0, 0, 0, 14, 0, 127), (2, 70, 110, 44), 1, (0, 16, 36, 34), 0)

# 1.1: the Super Saw
JP("FAR LIGHTS", 24, e={0: 0, 1: 84, 2: 118, 3: 30, 4: 116, 5: 6, 6: 78, 7: 0}, env=(1, 0, 127, 50), x={0: 1, 1: -12, 2: 4, 3: 20, 4: 0, 5: 80, 6: 70, 7: 60,
   11: 0, 12: -10, 13: 18}, free=1, fx=(0, 24, 44, 44), w=90, p={"P_VOICE": 2, "P_GLIDE": 22})
JP("DOUBLE SUN", 17, e={0: 0, 1: 92, 2: 120, 3: 46, 4: 110, 5: 14, 6: 84, 7: 1}, env=(1, 0, 120, 44), x={0: 1, 1: 12, 2: 6, 3: 20, 4: 0, 5: 76, 6: 60, 7: 50,
   11: 0, 12: -6, 13: 10}, free=1, fx=(0, 30, 44, 44), w=90, p={"P_VOICE": 2, "P_GLIDE": 14})
JP("HANDS UP", 24, e={0: 0, 1: 80, 2: 122, 3: 0, 4: 112, 5: 4, 6: 80, 7: 0}, env=(0, 60, 104, 44), x={0: 1, 1: 0, 2: 0, 3: 24, 4: 0, 5: 78, 6: 60, 7: 50,
   11: 0, 12: -14, 13: 20}, free=1, fx=(0, 20, 34, 46), w=100)
JP("SKY HIGH", 17, e={0: 0, 1: 90, 2: 118, 3: 40, 4: 104, 5: 10, 6: 90, 7: 0}, env=(0, 70, 96, 52), x={0: 1, 1: -12, 2: 3, 3: 24, 4: 0, 5: 66, 6: 50, 7: 50,
   11: 0, 12: -8, 13: 12}, free=1, fx=(0, 24, 40, 50), w=110)
JP("CONFETTI", 6, e={0: 0, 1: 78, 2: 116, 3: 0, 4: 60, 5: 12, 6: 116, 7: 0}, env=(0, 44, 0, 34), x={0: 1, 1: 0, 2: 0, 3: 30, 4: 0, 5: 44, 6: 0, 7: 50,
   11: 0, 12: -10, 13: 14}, free=1, fx=(0, 24, 40, 40), w=100)
JP("PAPER ROCKET", 24, e={0: 0, 1: 70, 2: 112, 3: 34, 4: 54, 5: 22, 6: 112, 7: 0}, env=(0, 66, 0, 46), x={0: 1, 1: 12, 2: 4, 3: 30, 4: 0, 5: 52, 6: 0, 7: 46,
   11: 0, 12: -10, 13: 16}, free=1, fx=(0, 16, 56, 40), w=90)
JP("FIFTH GEAR", 17, e={0: 0, 1: 72, 2: 112, 3: 54, 4: 104, 5: 10, 6: 84, 7: 1}, env=(1, 0, 122, 44), x={0: 1, 1: 7, 2: 2, 3: 20, 4: 0, 5: 78, 6: 66, 7: 50,
   11: 0, 12: -4, 13: 8}, free=1, fx=(8, 20, 40, 42), w=80, p={"P_VOICE": 2, "P_GLIDE": 26})
JP("SLOW COMET", 24, e={0: 0, 1: 60, 2: 104, 3: 40, 4: 62, 5: 28, 6: 74, 7: 3}, env=(18, 0, 127, 62), x={0: 2, 1: 12, 2: 3, 3: 40, 4: 30, 5: 90, 6: 80, 7: 70,
   11: 0, 12: 10, 13: 4}, free=1, fx=(0, 30, 60, 60), w=100, p={"P_VOICE": 2, "P_GLIDE": 46, **lfo(70, 0, pit=2), "P_LFADE": 80})
JP("BIG PARADE", 17, e={0: 0, 1: 62, 2: 108, 3: 50, 4: 58, 5: 8, 6: 104, 7: 0}, env=(10, 90, 112, 48), x={0: 1, 1: 0, 2: -5, 3: 24, 4: 38, 5: 84, 6: 70, 7: 50,
   11: 0, 12: 0, 13: 10}, free=1, fx=(6, 24, 22, 46), w=100)
JP("ELASTIC", 6, e={0: 0, 1: 66, 2: 110, 3: 30, 4: 46, 5: 62, 6: 108, 7: 0}, env=(0, 70, 40, 40), x={0: 0, 1: -12, 2: 0, 3: 26, 4: 0, 5: 60, 6: 0, 7: 44,
   9: 0, 11: 0, 12: -2, 13: 8}, free=1, fx=(4, 24, 38, 34), w=90)
JP("SHERBET", 24, e={0: 0, 1: 76, 2: 120, 3: 40, 4: 60, 5: 10, 6: 56, 7: 2}, env=(0, 58, 60, 50), x={0: 0, 1: 12, 2: 5, 3: 40, 4: 0, 5: 60, 6: 30, 7: 50,
   9: 0, 11: 0, 12: 8, 13: 4}, free=1, fx=(0, 50, 40, 56), w=120)

bank("GLIDE")
OB("SLOW ORBIT", MODE=MONO, O1_WAVE=W_SAW, O2_WAVE=W_SAW, O2_SEMI=24, O2_FINE=72, CUTOFF=60, RESO=18, FENV_AMT=84, FA=20, FD=86, FS=70,
   GLIDE=76, AA=14, AD=90, AS=116, AR=62, LFO_PITCH=10, LFO_DELAY=90, LFO_RATE=68, DRIVE=24, VINTAGE=65,
   p=ins("PHASER", 34, 100, 50, 90))
OB("VELVET GLIDE", MODE=MONO, O1_WAVE=W_PLS, O1_PW=60, O2_WAVE=W_SAW, O2_SEMI=12, O2_FINE=66, O2_LVL=66, CUTOFF=52, RESO=10, FENV_AMT=82,
   FA=16, FD=84, FS=60, GLIDE=82, AA=16, AS=116, AR=60, LFO_PWM=34, LFO_RATE=52, VINTAGE=60)
FM("SINE GLIDE", 4, e={6: 14}, fx=(0, 26, 44, 40), p={"P_GLIDE": 66, "P_VOICE": 2})
FM("TALL LEAD", 21, p={"P_GLIDE": 70, "P_VOICE": 2})
P6("PORTA SAW", 75, e={0: 1, 1: 24, 2: 1, 3: 24, 4: 66, 5: 14, 6: 62, 7: 34}, env=(20, 80, 120, 66), x={0: 30, 1: 96, 2: 80, 3: 70, 6: 9, 7: 0,
   8: 0, 9: 0, 10: 0, 14: 0, 15: 0, 16: 0, 18: 0, 20: 10}, p={"P_VOICE": 2, "P_GLIDE": 72})
FM("FUZZ SOLO", 0, e={0: 64, 2: 20, 6: 16}, g={2: 3, 5: 3, 20: 0, 21: 0}, fx=(10, 10, 46, 34),
   p={**ins("FUZZ", 56, 64, 90, 110), "P_GLIDE": 58})
F6("THEREMIN", p(1, 1, .35, 2, .09, 2, 1, .22, mdrop=20), p(2, 1, .2, 2, .12, 2, 1, .2, cl=70, mdrop=30),
   lfo=(39, 12, 6), mono=1, p={"P_GLIDE": 78}, fx=(0, 14, 36, 48))
P6("WIDE GLIDE", 214, e={0: 1, 1: 24, 2: 4, 3: 24, 4: 60, 5: 10, 6: 60, 7: 20}, env=(24, 80, 122, 70), x={0: 20, 1: 90, 2: 90, 3: 80, 4: 50, 5: 50,
   6: 8, 14: 0, 15: 0, 16: 0, 18: 1, 21: 12}, p={"P_GLIDE": 74}, w=80)

# ------------------------------------------------------------------------------------------------ plucks (22) and chords (14)
bank("PLUCKS")
F6("GLASS PLUCK", p(1, 3, 1.6, .16, .001, .55, 0, .35), p(2, 1, 1.0, .12, .001, .4, 0, .35, cl=84, det=10),
   p(1, 1, .8, .3, .001, .7, 0, .35, cl=86, det=4), mlvl=4, dtun=10, fx=(0, 25, 45, 40), w=70, kept=1)
F6("TOY MALLET", p(1, 9, .7, .05, .001, .6, 0, .3), p(4, 1, .4, .1, .001, .16, 0, .2, cl=82),
   p(1, 2, .5, .2, .001, .8, 0, .3, cl=84, det=10), mlvl=4, dtun=10, fx=(0, 25, 45, 40), w=70, kept=1)
JU("PLUCK BELL", 52, e={4: 51}, fx=(0, 75, 45, 40), w=70, free=1, kept=1)
FM("POP PLUCK", 68, e={0: 66}, g={20: 249, 21: 255}, fx=(0, 50, 90, 40), w=70, free=1, kept=1)
FM("SAW PLUCK", 60, e={0: 56}, fx=(0, 50, 50, 40), w=70, free=1, kept=1)
FM("8-BIT ARP", 66, e={0: 119}, g={18: 7}, fx=(0, 25, 45, 40), w=70, free=1, kept=1)
P6("LOW PLUCK", 78, e={4: 41}, fx=(0, 25, 45, 40), w=70, free=1, kept=1)
OB("POSTCARD ARP", (0, 25, 45, 40), 100, kept=1, O1_WAVE=W_PLS, O1_PW=44, O2_WAVE=W_SAW, O2_SEMI=36, O2_LVL=58, O2_FINE=73, FTYPE=LP24,
   CUTOFF=70, RESO=22, FENV_AMT=104, FA=0, FD=60, FS=0, AA=6, AD=70, AS=0, AR=44, KEYTRK=90, VINTAGE=30)
PH("WIRE", (4, 7, 70, 40, 7, 0, 0, 0), (10, 80, 80, 60), 0, (15, 30, 30, 40), 0, kept=1)
F6("KALIMBA", p(1, 6, .9, .035, .001, .9, 0, .4), p(6, 1, .2, .05, .001, .07, 0, .1, cl=80), p(1, 1, .3, .4, .001, 1.1, 0, .4, cl=80, det=9))
P6("CRISPY", 179, e={1: 12, 3: 24, 4: 22}, x={6: 8, 10: 2})
P6("HIGH PLUCK", 54, e={1: 48, 3: 48, 4: 62}, x={14: 0, 15: 0})
JU("PERC PLUCK", 70, e={4: 26}, env=(0, 30, 24, 52))
FM("SOFT ARP", 168, g={20: 0, 21: 0}, e={0: 62})
FM("NYLON", 64, g={18: 2, 19: 0}, fx=(0, 14, 18, 36))
FM("PIZZICATO", 67, env=(0, 66, 0, 56), fx=(0, 20, 12, 44))
OB("TINY SAW", O1_WAVE=W_SAW, O2_WAVE=W_SAW, O2_SEMI=36, O2_FINE=68, O2_LVL=70, FTYPE=LP12, CUTOFF=64, RESO=20, FENV_AMT=100, FA=0, FD=50,
   FS=0, AA=1, AD=64, AS=0, AR=34, KEYTRK=90, VINTAGE=25)
OB("DOT DOT", O1_WAVE=W_PLS, O1_PW=64, O2_WAVE=W_OFF, O2_LVL=0, FTYPE=LP24, CUTOFF=58, RESO=34, FENV_AMT=92, FA=0, FD=42, FS=0, AA=1, AD=58,
   AS=0, AR=26, KEYTRK=110, VINTAGE=15)
F6("CHIME PLUCK", p(1, 4, 1.1, .3, .001, .9, 0, .5), p(2, 7, .5, .12, .001, .5, 0, .4, cl=80, det=9), p(1, 1, .5, .4, .001, 1.0, 0, .5, cl=84, det=5))
F6("PAPER HARP", p(1, 2, .7, .12, .002, 1.1, 0, .6), p(1, 3, .45, .05, .001, .5, 0, .4, cl=86, det=10), p(2, 1, .25, .3, .002, .8, 0, .5, cl=78, det=4),
   lfo=(33, 0, 10), fx=(0, 24, 30, 48))
LO("CHIP ARP", (2, 0, 52, 0, 0, 0, 1, 78), (0, 74, 46, 56), 0, (0, 34, 38, 32), 60)
PH("PHASE PLUCK", (0, 0, 8, 92, 0, 0, 0, 0), (0, 68, 0, 56))

bank("CHORDS")
P6("SOFT POLY", 111, e={1: 12, 3: 12, 4: 53}, x={6: 20}, fx=(0, 30, 35, 35), w=80, free=1, kept=1)
P6("POLY GLIDE", 110, e={4: 46}, x={6: 20}, fx=(0, 30, 35, 35), w=80, free=1, kept=1)
JU("JUNO STAB", 35, e={4: 21}, fx=(0, 50, 35, 35), w=80, free=1, kept=1)
FM("PULSE CHORD", 42, e={0: 79}, fx=(0, 127, 35, 35), w=80, free=1, kept=1)
OB("WINDOW CHORD", (0, 45, 35, 35), 110, kept=1, O2_WAVE=W_PLS, O2_PW=52, O2_FINE=77, CUTOFF=72, RESO=12, FENV_AMT=96, FA=8, FD=66, FS=30,
   FR=50, AA=6, AD=74, AS=70, AR=46, LFO_PWM=24, LFO_RATE=44, VINTAGE=50)
PH("PHASE BRASS", (0, 0, 30, 90, 0, 0, 0, 0), (8, 70, 90, 40), 0, (0, 20, 20, 40), 0, kept=1)
JU("JUNO WIDE", 5, e={0: 2, 1: 40, 2: 30, 4: 66, 5: 6, 6: 26, 7: 0}, env=(4, 70, 74, 36), x={0: 70, 3: 0, 4: 74, 6: 0, 7: 0, 8: 30}, fx=(0, 70, 20, 30), w=90)
FM("SOUL KEYS", 109, g={20: 0, 21: 0, 18: 4}, e={0: 66})
OB("BRIGHT CHORD", O1_WAVE=W_SAW, O2_WAVE=W_SAW, O2_FINE=73, CUTOFF=78, RESO=8, FENV_AMT=92, FA=0, FD=64, FS=40, AA=3, AD=72, AS=64, AR=44,
   VINTAGE=45, SPREAD=110)
JU("TREM CHORD", 74, e={0: 0, 2: 50, 4: 58, 5: 4, 6: 20}, env=(6, 80, 100, 40), x={3: 0, 8: 0}, p=ins("TREM", 40, 96, 96, 96), fx=(0, 50, 14, 30))
P6("HALF LIGHT", 42, e={0: 4, 1: 24, 2: 1, 3: 24, 4: 46, 5: 8, 6: 60, 7: 40}, env=(12, 86, 70, 60), x={0: 10, 1: 84, 2: 40, 3: 60, 4: 44, 6: 10, 8: 0, 9: 0,
   10: 0, 14: 0, 15: 0, 16: 0})
JU("SHORT STAB", 37, e={0: 2, 1: 20, 2: 70, 3: 0, 4: 48, 5: 30, 6: 52, 7: 1}, env=(0, 34, 0, 18), x={2: 0, 3: 0})
FM("WARM CHORD", 41, e={0: 44, 2: 26, 3: 20, 4: 80, 5: 50}, g={2: 3, 18: 6, 19: 8, 20: 5, 21: 0}, env=(20, 84, 90, 62), fx=(0, 60, 16, 32))
F6("GLASS CHORD", p(1, 2, 1.0, .5, .004, 1.6, .4, .4), p(1, 5, .35, .15, .004, .9, .1, .4, cl=84, det=10), p(2, 1, .4, .4, .004, 1.3, .3, .4, cl=80, det=4),
   fx=(0, 50, 20, 32))

# ------------------------------------------------------------------------------------------------ pads (18), strings (12), tapes (13)
bank("PADS")
JU("JUNO SWEEP", 48, e={4: 127}, fx=(0, 75, 25, 60), w=110, free=1, kept=1)
JU("MOVING STRINGS", 4, e={4: 91}, fx=(0, 75, 25, 60), w=110, free=1, kept=1)
P6("SOFT HAZE", 198, e={3: 31, 4: 54}, x={6: 20, 10: 0}, fx=(0, 60, 25, 60), w=110, free=1, kept=1)
FM("GLOW PAD", 147, e={0: 83}, fx=(0, 60, 40, 60), w=110, free=1, kept=1)
OB("MORNING PAD", (0, 60, 25, 60), 120, kept=1, O1_WAVE=W_PLS, O1_PW=50, O2_WAVE=W_SAW, O2_FINE=79, O2_LVL=84, LFO_PWM=40, LFO_RATE=40,
   CUTOFF=74, RESO=8, FENV_AMT=76, FA=70, FD=90, FS=70, FR=90, AA=66, AR=92, VINTAGE=60)
PH("PHASE STRING", (0, 4, 50, 40, 12, 0, 0, 0), (40, 90, 100, 70), 0, (0, 50, 20, 60), 0, kept=1)
ET("ETHER", (105, 127, 94, 110, 94, 23, 51, 42), (21, 0, 127, 85), 0, (0, 34, 0, 37), 64, ins("PHASER", 39, 67, 30, 67), kept=1)
ET("DRIFTING", (105, 127, 94, 110, 94, 64, 127, 60), (21, 0, 127, 85), 0, (0, 34, 0, 37), 64, kept=1)
FM("WARM PAD", 41, e={0: 58}, g={18: 6, 19: 8, 20: 5, 21: 0})
FM("VELVET PAD", 140, e={0: 62}, g={20: 6, 21: 8})
JU("COTTON PAD", 54, e={0: 0, 1: 0, 2: 0, 4: 40, 5: 0, 6: 34, 7: 0}, env=(62, 90, 100, 80), x={0: 70, 2: 0, 4: 50, 8: 20}, fx=(0, 90, 0, 56), w=80)
JU("JUNO GLOW", 54, e={0: 1, 1: 40, 2: 40, 4: 44, 5: 6, 6: 40, 7: 0}, env=(48, 90, 90, 70), x={0: 80, 2: 0, 4: 60, 8: 36}, fx=(0, 80, 15, 50))
OB("FADED PHOTO", O1_WAVE=W_SAW, O2_WAVE=W_SAW, O2_FINE=80, O2_SEMI=24, CUTOFF=50, RESO=6, FENV_AMT=74, FA=80, FD=100, FS=80, FR=90, AA=72, AS=118,
   AR=90, NOISE=8, VINTAGE=110, LFO_PITCH=9, LFO_RATE=52, SPREAD=120)
F6("GLASS PAD", p(1, 2, .6, 4, .6, 3, .85, 1.4, mdrop=34), p(2, 3, .22, 3, .9, 3, .8, 1.4, cl=84, det=10), p(1, 1, .4, 3, .7, 3, .9, 1.4, cl=90, det=4))
OB("LANTERN PAD", O1_WAVE=W_PLS, O1_PW=58, O2_WAVE=W_SAW, O2_SEMI=12, O2_FINE=70, O2_LVL=70, CUTOFF=60, RESO=10, FENV_AMT=80, FA=74, FD=96, FS=76, FR=88,
   AA=58, AS=118, AR=86, LFO_FLT=14, LFO_RATE=30, VINTAGE=40, SPREAD=110, FTYPE=LP12, KEYTRK=60)
JU("SLOW PHASER", 23, e={0: 0, 2: 40, 4: 76, 5: 4, 6: 4, 7: 1}, env=(40, 80, 110, 60), x={3: 0, 6: 0, 8: 0}, p=ins("PHASER", 20, 120, 70, 110), fx=(0, 40, 0, 46))
OB("WIDE OPEN", O1_WAVE=W_BOTH, O1_PW=40, O2_WAVE=W_SAW, O2_FINE=78, FTYPE=SEM, CUTOFF=84, RESO=6, FENV_AMT=72, FA=60, FD=90, FS=80, AA=52, AS=120, AR=80,
   LFO_PWM=30, LFO_RATE=36, VINTAGE=55, SPREAD=127)
PH("SNOW PAD", (3, 1, 34, 20, 9, 0, 0, 0), (66, 90, 110, 88), 0, (0, 60, 24, 66))

# 1.1: the Super Saw
JP("DAYBREAK", 42, e={0: 0, 1: 74, 2: 122, 3: 34, 4: 80, 5: 4, 6: 96, 7: 0}, env=(66, 0, 127, 84), x={0: 1, 1: -12, 2: 3, 3: 20, 4: 90, 5: 100, 6: 90, 7: 86,
   11: 0, 12: -4, 13: 12}, free=1, fx=(0, 30, 20, 62), w=120)
JP("OCEAN WIDE", 45, e={0: 0, 1: 90, 2: 118, 3: 40, 4: 100, 5: 6, 6: 74, 7: 1}, env=(56, 0, 127, 82), x={0: 0, 1: -12, 2: 4, 3: 16, 4: 70, 5: 100, 6: 90, 7: 80,
   9: 0, 11: 0, 12: 0, 13: -4}, free=1, fx=(0, 40, 16, 60), w=127)
JP("VAPOR TRAIL", 54, e={0: 0, 1: 84, 2: 124, 3: 20, 4: 66, 5: 8, 6: 58, 7: 2}, env=(60, 0, 127, 88), x={0: 1, 1: 12, 2: 5, 3: 40, 4: 80, 5: 90, 6: 90, 7: 80,
   11: 0, 12: 0, 13: 8}, free=1, fx=(0, 40, 34, 70), w=127)
JP("UNDERTOW", 42, e={0: 0, 1: 78, 2: 120, 3: 44, 4: 38, 5: 18, 6: 114, 7: 0}, env=(44, 0, 127, 84), x={0: 1, 1: -12, 2: 5, 3: 20, 4: 112, 5: 110, 6: 110, 7: 88,
   11: 0, 12: 2, 13: 6}, free=1, fx=(0, 30, 16, 60), w=120)
JP("RUNNING LIGHTS", 45, e={0: 0, 1: 80, 2: 120, 3: 36, 4: 100, 5: 12, 6: 74, 7: 0}, env=(30, 0, 127, 74), x={0: 1, 1: 12, 2: 5, 3: 24, 4: 60, 5: 100, 6: 90, 7: 80,
   11: 0, 12: -6, 13: 10}, free=1, fx=(0, 24, 26, 36), w=120, p={**lfo(80, 2, amp=127, flt=24), "P_LSYNC": 6})
JP("SOFT FOCUS", 54, e={0: 0, 1: 66, 2: 118, 3: 14, 4: 80, 5: 4, 6: 72, 7: 1}, env=(72, 0, 127, 92), x={0: 3, 1: 0, 2: 0, 3: 24, 4: 80, 5: 100, 6: 90, 7: 86,
   11: 0, 12: 2, 13: 2}, free=1, fx=(0, 60, 16, 72), w=127)
JP("BLUE HOUR", 42, e={0: 0, 1: 72, 2: 118, 3: 40, 4: 92, 5: 8, 6: 80, 7: 1}, env=(58, 0, 127, 84), x={0: 2, 1: 19, 2: 3, 3: 20, 4: 90, 5: 100, 6: 96, 7: 86,
   11: 0, 12: 0, 13: 8}, free=1, fx=(0, 36, 30, 64), w=127)

bank("STRINGS")
ET("STRING MACHINE", (60, 127, 40, 110, 84, 0, 0, 40), (30, 100, 120, 60), 0, (0, 20, 0, 45), 40, kept=1)
ET("STRING CHOIR", (60, 127, 40, 110, 84, 127, 0, 40), (30, 100, 120, 60), 0, (0, 20, 0, 45), 40, kept=1)
ET("DARK ENSEMBLE", (127, 100, 20, 100, 64, 0, 0, 35), (80, 100, 125, 100), 0, (0, 0, 0, 65), 56, kept=1)
SO("ENSEMBLE", (0, 0, 100, 100, 0, 100, 80, 0), (57, 0, 127, 87), 0, (0, 0, 0, 30), 56, warm(30, 25, 30, 40), kept=1)
SO("PHASED", (0, 90, 50, 0, -22, 84, 40, 115), (32, 0, 127, 84), 0, (0, 0, 0, 18), 41, warm(60, 25, 20, 86), kept=1)
SO("VINTAGE MONO", (0, 0, 100, 100, 0, 88, 85, 0), (54, 0, 127, 83), 0, (0, 0, 0, 0), 0, warm(30, 70, 30, 40), kept=1)
SO("STRINGS & BRASS", (0, 0, 60, 40, 48, 100, 80, 0), (57, 0, 127, 87), 0, (0, 0, 0, 30), 56, warm(30, 25, 30, 40), kept=1)
SO("LOW STRINGS", (110, 90, 0, 0, 0, 76, 85, 70), (54, 0, 127, 83), 0, (0, 0, 0, 0), 56, warm(30, 70, 30, 40), kept=1)
P6("PROPHET STRINGS", 192, e={4: 93}, x={6: 20}, fx=(0, 45, 20, 65), w=100, free=1, kept=1)
FM("LUSH STRINGS", 7, e={0: 76}, fx=(0, 127, 20, 65), w=100, free=1, kept=1)
OB("PAPER BRASS", (6, 0, 0, 26), 30, kept=1, O1_WAVE=W_SAW, O2_WAVE=W_SAW, O2_FINE=68, CUTOFF=44, RESO=10, FENV_AMT=100, FA=34, FD=78, FS=60,
   KEYTRK=80, AA=18, AS=108, AR=44, DRIVE=30, VINTAGE=80)
FM("SOFT BRASS", 58, e={0: 52, 2: 40}, g={5: 2, 9: 50, 10: 40, 12: 7, 1: 3, 4: 2, 18: 5, 19: 0, 20: 4, 21: 8}, fx=(0, 30, 0, 44))

bank("TAPES")
TP("TAPE FLUTE", (0, 1, 0, 0, 0, 64, 0, 0), (28, 0, 127, 88), 0, (0, 0, 0, 0), 0, kept=1)
TP("TAPE STRINGS", (1, 0, 0, 0, 0, 64, 0, 0), (28, 0, 127, 88), 0, (0, 0, 0, 0), 0, kept=1)
TP("TAPE CELLOS", (2, 1, 0, 0, 0, 64, 0, 0), (28, 0, 127, 88), 0, (0, 0, 0, 0), 0, kept=1)
TP("TAPE HORNS", (3, 1, 0, 0, 0, 64, 0, 0), (28, 0, 127, 88), 0, (0, 0, 0, 0), 0, kept=1)
TP("FOUR SINGERS", (4, 1, 0, 0, 0, 40, 0, 0), (66, 0, 127, 91), 0, (0, 0, 0, 0), 40, kept=1)
TP("FLUTE & STRINGS", (0, 1, 64, 0, 0, 64, 0, 0), (28, 0, 127, 88), 0, (0, 0, 0, 0), 0, kept=1)
TP("FOUR SINGERS OO", (4, 1, 127, 0, 0, 40, 0, 0), (66, 0, 127, 91), 0, (0, 0, 0, 0), 40, kept=1)
TP("OLD STRINGS", (1, 0, 0, 0, 0, 64, 90, 0), (28, 0, 127, 88), 0, (0, 0, 0, 0), 0, kept=1)
VO("WARM CHOIR", (0, 0, 0, 0, 40, 22, 60, 0), (85, 90, 115, 95), 0, (0, 70, 15, 90), 0, kept=1)
TP("OLD FLUTE", (0, 1, 0, -14, 0, 90, 104, 0), (24, 0, 127, 80))
TP("CELLO & HORNS", (2, 3, 60, -44, 50, 8, 16, 0), (88, 0, 127, 98), w=40, p={"P_VOICE": 0}, fx=(0, 24, 0, 58))
TP("ENDS TOO SOON", (1, 3, 30, 44, 0, 28, 60, 1), (4, 0, 127, 40), w=30, fx=(12, 0, 62, 26))
TP("MIST CHOIR", (4, 1, 22, 14, 0, 34, 50, 0), (80, 0, 127, 98), w=90, fx=(0, 70, 0, 56))

# ------------------------------------------------------------------------------------------------ keys: organs, pianos, toys, bells (42)
bank("ORGANS")
WH("WHEEL GOSPEL", (6, 0, 0, 0, 1, 60, 40, 2), (0, 64, 127, 45), 0, (0, 0, 0, 40), 0, kept=1)
WH("WHEEL FLUTE", (1, 0, -2, 0, 0, 10, 0, 1), (0, 64, 127, 55), 0, (0, 20, 15, 55), 0, kept=1)
P6("CHIFFY", 40, e={1: 48, 3: 24, 4: 62}, fx=(0, 0, 25, 25), w=50, free=1, kept=1)
JU("REEDY", 107, e={4: 43}, fx=(30, 0, 25, 25), w=50, free=1, kept=1)
# (no DRIVE on these pure sounds: it bends a track's notes together, and two keys gave tones that are neither; Dec 27)
WH("TWO DRAWBARS", (4, -8, 0, 0, 0, 50, 26, 0), (0, 64, 127, 40), 0, (0, 0, 0, 26), 0)
WH("CHURCH POP", (12, 2, 1, 0, 0, 20, 10, 1), (10, 64, 127, 60), 0, (0, 14, 0, 60))
WH("SINGLE FLUTE", (0, 0, 0, 0, 3, 34, 0, 0), (0, 64, 127, 46), 0, (0, 20, 0, 38), 30)
JU("PUMP ORGAN", 107, e={0: 1, 1: 66, 2: 34, 3: 5, 4: 64, 5: 4, 6: 16, 7: 1}, env=(24, 60, 118, 26), x={2: 0, 4: 88, 5: 0, 6: 0, 7: 2}, p=lfo(84, 1, amp=14),
   fx=(6, 14, 0, 40))
JU("COMBO ORGAN", 10, e={0: 1, 1: 0, 2: 60, 4: 74, 5: 12, 6: 6, 7: 2}, env=(0, 40, 110, 14), x={3: 2, 4: 94, 6: 1, 7: 0}, fx=(10, 20, 0, 30))
P6("SLEEPY ORGAN", 19, e={1: 24, 4: 36, 5: 30}, x={14: 0}, fx=(0, 24, 0, 48))

bank("PIANOS")
FM("VELVET EP", 104, e={0: 71}, g={18: 7, 20: 249, 21: 255}, fx=(0, 60, 40, 55), w=100, free=1, kept=1)
F6("SOFT TINES", p(1, 1, .9, 1.3, .002, 2.8, .2, .5), p(1, 14, .22, .07, .002, 1.6, .1, .5, cl=86, det=9), p(2, 1, .3, .6, .002, 1.2, 0, .4, cl=72, det=5),
   lfo=(38, 0, 10), mlvl=4, dtun=10, fx=(0, 45, 40, 55), w=100, kept=1)
F6("FM REED", p(1, 2, 1.1, .8, .002, 2.0, .3, .25), p(1, 3, .6, .3, .002, 1.4, .2, .25, cl=88, det=9), p(2, 1, .4, .3, .002, .8, 0, .2, cl=70),
   lfo=(46, 0, 14), mlvl=4, dtun=10, fx=(0, 45, 40, 55), w=100, kept=1)
P6("WURLIE", 34, e={4: 23}, fx=(0, 45, 40, 55), w=100, free=1, kept=1)
F6("STAGE PIANO", p(1, 1, 2.5, 1.0, .001, 3.0, .15, .3), p(1, 11, .5, .05, .001, .5, 0, .3, cl=84), p(1, 1, .6, .9, .001, 2.4, .1, .3, cl=88, det=10))
FM("WORN REED", 171, e={0: 58, 5: 12}, g={18: 4, 19: 8, 20: 0, 21: 0}, fx=(14, 24, 0, 30), p=ins("TREM", 72, 96, 96, 50))
F6("FELT PIANO", p(1, 1, .8, .5, .004, 2.2, 0, .35), p(1, 3, .4, .12, .003, .9, 0, .3, cl=88, det=9), p(2, 1, .35, .35, .003, 1.4, 0, .35, cl=80, det=5),
   fx=(0, 0, 0, 38), w=30)
F6("OLD UPRIGHT", p(1, 1, 2.3, .7, .001, 2.6, 0, .3), p(1, 3, 1.5, .35, .001, 1.6, 0, .3, cl=92, det=12), p(1, 7, .5, .06, .001, .7, 0, .3, cl=84, det=2),
   fb=1, dtun=60, fx=(8, 0, 0, 30), w=30)
PN("CLAVINET", (4, 14, 30, 6, 10, 110, 12, 0), (0, 0, 127, 18), w=0, fx=(0, 0, 0, 14))
PN("HARPSICHORD", (3, 0, 30, 6, 44, 20, 8, 0), (0, 0, 127, 44), w=50, fx=(0, 0, 0, 34))
PN("GRAND PIANO", (2, 8, 60, 12, 26, 100, 0, 0), (0, 0, 127, 58), w=45, fx=(0, 0, 0, 48))
PN("STUDIO UPRIGHT", (1, 0, 70, 0, 34, 90, 14, 0), (0, 0, 127, 40), w=20, fx=(0, 0, 0, 20))
PN("QUIET FELT", (1, -44, 127, -26, 14, 40, 34, 127), (0, 0, 127, 46), w=0, fx=(20, 0, 0, 14))
PN("POP PIANO", (0, 46, 80, -14, 30, 60, 0, 0), (0, 0, 127, 38), w=30, fx=(14, 0, 0, 22))
PN("SALOON PIANO", (1, 18, 80, -10, 118, 80, 70, 0), (0, 0, 127, 40), w=30, fx=(6, 0, 0, 24))
PN("PARLOR PIANO", (1, -26, 76, -14, 74, 80, 110, 20), (0, 0, 127, 46), w=0, fx=(18, 0, 0, 36))
PN("TAPE PIANO", (0, -18, 40, 6, 40, 70, 60, 30), (0, 0, 127, 60), w=40, p=lfo(58, 1, pit=1), fx=(30, 20, 30, 44))
PN("PHASE CLAV", (4, -12, 50, 10, 30, 110, 10, 0), (0, 0, 127, 16), w=0, p=ins("PHASER", 48, 100, 80, 100), fx=(10, 0, 0, 16))

# electric pianos (Dec 26): the engine's TINE. Their stored places come after WARPED PIANO's (10)
PN("SUITCASE", (5, 6, 56, 6, 40, 90, 20, 0), (0, 0, 127, 38), w=30, p=ins("APAN", 48, mix=92), fx=(8, 20, 0, 24), at=11)
PN("MIDNIGHT TINES", (5, -34, 34, 12, 50, 70, 24, 50), (0, 0, 127, 50), w=40, fx=(0, 24, 18, 50), at=12)

bank("TOYS")
F6("TOY PIANO", p(1, 4, .9, .08, .001, .7, 0, .25), p(3, 1, .5, .2, .001, .45, 0, .2, cl=84, det=11), p(1, 11, .4, .03, .001, .3, 0, .2, cl=82, det=3))
LO("TOY ORGAN", (2, 4, 72, 0, 0, 10, 0, 92), (4, 60, 110, 24), 0, (0, 20, 0, 30))
PH("MINI KEYS", (2, 0, 20, 60, 0, 0, 0, 0), (0, 82, 20, 40), 0, (0, 24, 16, 24))
LO("TINY FLUTE", (4, 1, 0, 0, 0, 20, 0, 84), (18, 60, 127, 40), 0, (0, 12, 30, 40), p=lfo(90, 0, amp=16))
PH("PLASTIC EP", (3, 0, 12, 58, 6, 0, 0, 0), (0, 92, 20, 56), 0, (0, 34, 10, 30))
PH("LITTLE BRASS", (0, 2, 12, 58, 5, 0, 0, 0), (14, 76, 100, 30), 0, (0, 0, 10, 26))
PH("TOY STRINGS", (0, 1, 40, 0, 11, 0, 0, 0), (46, 80, 110, 56), 0, (0, 40, 0, 40), 50)
JU("RECORDER", 69, e={0: 1, 1: 0, 3: 7, 4: 46, 6: 30, 7: 1}, env=(8, 24, 118, 20), x={4: 92, 5: 90, 6: 0}, fx=(0, 0, 16, 42))
JU("MELODICA", 98, e={0: 1, 1: 76, 3: 0, 4: 64, 6: 20, 7: 2}, env=(8, 60, 116, 12), x={3: 0, 4: 90, 5: 80, 6: 0, 7: 2}, fx=(0, 0, 34, 40), p=lfo(88, 1, amp=12))
LO("POCKET BELL", (4, 1, 0, 60, 0, 0, 0, 110), (0, 84, 0, 80), 0, (0, 0, 40, 42))
VO("CHEAP VOICE", (72, 40, 60, 3, 80, 6, 80, 20), (8, 70, 100, 40), 0, (0, 14, 20, 30), p=ins("CRUSH", 60, 72, 100, 110))
F6("LOW BATTERY", p(1, 2, 1.0, .3, .002, 1.0, .1, .3), p(1, 1, .8, .5, .002, 1.2, .1, .3, cl=90, det=10), p(3, 1, .3, .1, .002, .4, 0, .2, cl=76),
   dtun=40, p={**lfo(54, 4, pit=1), **ins("CRUSH", 72, 62, 88, 96)})

bank("BELLS")
F6("VIBES", p(1, 4, .45, .12, .002, 2.6, 0, .7), p(4, 1, .15, .2, .001, .5, 0, .4, cl=76), p(1, 1, .2, .8, .002, 2.6, 0, .7, cl=86, det=9),
   lfo=(38, 0, 22), fx=(0, 14, 14, 44))
F6("WIND-UP BOX", p(2, 5, .5, .1, .001, 1.1, 0, .9), p(4, 1, .3, .3, .001, .9, 0, .7, cl=82, det=10), p(2, 13, .25, .03, .001, .2, 0, .2, cl=80), dtun=12)
F6("GLOCKENSPIEL", p(4, 1, .12, .1, .001, 1.4, 0, .9), p(11.04, 1, .05, .1, .001, .5, 0, .5, cl=91), p(21.6, 1, .05, .05, .001, .12, 0, .12, cl=89),
   fx=(0, 6, 8, 40))
JU("CELESTE", 13, e={2: 0, 4: 46, 5: 14, 6: 46}, fx=(0, 24, 20, 48))
F6("TUBULAR BELL", p(1, 3.5, 1.4, 2.0, .001, 3.4, 0, 2.2), p(2, 2.76, .7, 1.0, .001, 2.2, 0, 1.6, cl=84, det=9), p(1, 1, .3, 1, .001, 3, 0, 2, cl=84, det=5))
F6("HAND BELL", p(2, 1, .5, .8, .001, 1.8, 0, 1.1), p(2, 3, .8, .25, .001, 1.4, 0, 1.0, cl=88, det=10), p(4, 5, .3, .08, .001, .6, 0, .6, cl=76))
F6("SNOW GLOBE", p(2, 3.5, .5, .5, .002, 1.6, 0, 1.2), p(4, 3, .3, .4, .02, 1.3, 0, 1.2, cl=82, det=11), p(2, 1, .15, .5, .002, 1.6, 0, 1.2, cl=84, det=3),
   fx=(0, 40, 50, 62), w=90)
FM("CHIME BOX", 169, fx=(0, 14, 36, 50))
F6("GLASS BELL", p(1, 3.5, 1.0, .9, .001, 2.2, 0, 1.4), p(2, 5.4, .5, .4, .001, 1.4, 0, 1.0, cl=84, det=9), p(3, 1, .3, .5, .001, 1.2, 0, 1, cl=78, det=5))
PH("PHASE BELL", (6, 0, 60, 60, 5, 1, 0, 0), (0, 92, 0, 86), 0, (0, 20, 34, 54))

# ------------------------------------------------------------------------------------------------ textures: glitch (17), worn (6)
bank("GLITCH")
P6("SQUARE BUBBLES", 83, e={4: 41}, fx=(0, 65, 25, 60), w=90, free=1, kept=1)
P6("BOBBLE", 168, e={1: 24, 3: 12, 4: 111}, x={6: 20, 10: 0, 14: 1}, fx=(0, 65, 25, 60), w=90, free=1, kept=1)
P6("WATER DROP", 233, e={4: 57, 5: 80}, fx=(0, 65, 25, 60), w=90, free=1, kept=1)
FM("TICK", 166, e={0: 80}, g={18: 7}, fx=(10, 65, 30, 60), w=90, free=1, kept=1)
FM("BEEP BOOP", 196, e={0: 92, 3: 26}, env=(34, 59, 0, 50), fx=(0, 65, 25, 60), w=90, free=1, kept=1)
F6("BLIP", p(1, 1.5, 2.4, .06, .001, .13, 0, .08), p(2, 7, .9, .03, .001, .08, 0, .08, cl=84), fb=3, mlvl=4, dtun=10, fx=(0, 65, 25, 60), w=90, kept=1)
OB("BUBBLE WRAP", (0, 65, 36, 60), 127, kept=1, O1_WAVE=W_PLS, O1_PW=64, O2_LVL=70, O2_SEMI=36, O2_FINE=76, FTYPE=LP24, CUTOFF=62, RESO=84, FENV_AMT=108, FA=0,
   FD=46, FS=0, LFO_SHAPE=L_SH, LFO_RATE=98, LFO_FLT=36, AA=4, AD=58, AS=0, AR=30, KEYTRK=100, VINTAGE=30)
LO("STEPPER", (4, 0, 40, 34, 0, 16, 0, 104), (0, 64, 127, 55), 1, (0, 0, 40, 20), 0, kept=1)
LO("SKIPPER", (2, 0, 64, 20, 0, 0, 0, 120), (0, 58, 30, 40), p={**lfo(96, 4, amp=100, shp=40), "P_LSYNC": 8})
F6("CRUSHED TOY", p(1, 5, 1.2, .08, .001, .4, 0, .15), p(2, 3, .8, .1, .001, .3, 0, .15, cl=88, det=10), p=ins("CRUSH", 44, 56, 110, 127))
LO("RANDOM BITS", (0, 4, 64, 0, 0, 0, 0, 127), (0, 54, 0, 36), p={**lfo(100, 4, shp=63), "P_M1SRC": 5, "P_M1DST": 14, "P_M1AMT": 63})
JU("CHOPPED PAD", 54, e={0: 0, 2: 30, 4: 86, 5: 6, 6: 10}, env=(10, 70, 110, 40), x={2: 0, 4: 60, 8: 0}, p=ins("TREM", 72, 96, 96, 127), fx=(0, 50, 30, 36))
FM("TINY ZAP", 96, e={0: 54, 2: 74, 4: 56}, env=(0, 58, 0, 40), fx=(0, 0, 40, 26))
P6("WOOD BLOCK", 155, e={1: 36, 3: 24, 4: 33}, x={10: 0})
PH("MODEM", (6, 4, 60, 30, 0, 1, 0, 40), (0, 50, 30, 24), p={**lfo(104, 4, shp=50, flt=30), "P_LSYNC": 8})
F6("STATIC TICK", p(7, 11, 5.5, .03, .001, .06, 0, .04), p(3, 13, 4.0, .02, .001, .04, 0, .04, cl=92), fb=7, fx=(0, 0, 40, 24))
OB("SPUTTER", O1_WAVE=W_SAW, O2_WAVE=W_PLS, O2_SEMI=36, O2_FINE=64, O2_LVL=70, FTYPE=BP12, CUTOFF=70, RESO=50, FENV_AMT=80, FA=0, FD=40, FS=30, AA=2, AD=60,
   AS=80, AR=34, LFO_SHAPE=L_SH, LFO_RATE=104, LFO_FLT=70, LFO_AMP=90, VINTAGE=30, SPREAD=110)

bank("WORN")
OB("TAPE HUM", O1_WAVE=W_PLS, O1_PW=30, O1_LVL=80, O2_WAVE=W_SAW, O2_SEMI=12, O2_LVL=100, NOISE=34, CUTOFF=48, RESO=4, FENV_AMT=64, AA=70, AS=127, AR=80,
   VINTAGE=127, LFO_PITCH=10, LFO_RATE=38, p=ins("SOFT", 60, 60, 96, 100))
FM("RADIO NOISE", 193, e={0: 72, 1: 60, 2: 0, 5: 127, 6: 60}, g={8: 60, 11: 100, 12: 9}, env=(40, 80, 120, 70), p=ins("RING", 60, 96, 96, 80), fx=(0, 0, 20, 40))
TP("WARPED", (1, 0, 30, -20, 0, 100, 127, 0), (40, 0, 127, 90), w=50, p={**ins("FLANGER", 12, 110, 60, 80), **lfo(40, 1, pit=1)}, fx=(0, 0, 30, 60))
PN("WARPED PIANO", (1, -34, 60, 12, 90, 60, 127, 40), (0, 0, 127, 76), w=50, p={**ins("FLANGER", 10, 96, 40, 70), **lfo(44, 1, pit=2)}, fx=(30, 0, 36, 60))
FM("OLD PROJECTOR", 97, e={0: 80, 1: 44, 5: 127}, g={9: 40, 11: 100}, env=(50, 80, 120, 66), p=ins("TREM", 100, 96, 96, 100), fx=(0, 0, 0, 30))
VO("GHOST STATION", (0, 95, 88, -3, 40, 96, 76, 40), (60, 90, 110, 92), 0, (0, 30, 40, 70), p=ins("CRUSH", 96, 70, 80, 100))

# 1.1: bigger leads and pads on the synths that 1.0 had. Songs keep a sound's place in its engine, so these come last there
# (late), and in their banks after the others
late("HOOKS")
FM("TRIPLE SAW", 63, e={0: 106, 1: 16, 2: 62, 3: 0, 4: 74, 5: 70, 6: 0}, g={0: 3, 1: 3, 2: 2, 3: 2, 4: 2, 5: 2, 6: 64, 7: 64, 8: 112, 9: 108, 10: 104, 11: 0,
   12: 7, 16: 80, 18: 13, 19: 0, 20: 13, 21: 8}, env=(2, 84, 112, 46), fx=(16, 56, 40, 40), w=70, p={"P_VOICE": 2, "P_GLIDE": 26})
P6("CITY SAW", 214, e={0: 1, 1: 24, 2: 1, 3: 24, 4: 104, 5: 8, 6: 64, 7: 34}, env=(1, 86, 118, 46), x={0: 0, 1: 84, 2: 80, 3: 60, 4: 50, 5: 50, 6: 10, 7: 0,
   8: 0, 9: 0, 10: 0, 14: 0, 15: 0, 16: 0, 18: 1, 21: 24}, p={"P_GLIDE": 22}, fx=(10, 44, 40, 40), w=80)
OB("FIRST CHORUS", (10, 60, 34, 44), 120, O1_WAVE=W_SAW, O2_WAVE=W_SAW, O2_SEMI=24, O2_FINE=80, O2_LVL=110, CUTOFF=112, RESO=10, FENV_AMT=88, FA=0, FD=72,
   FS=70, KEYTRK=80, AA=1, AD=80, AS=104, AR=48, VINTAGE=50)
JU("JUNO RUSH", 35, e={0: 2, 1: 52, 2: 22, 3: 0, 4: 108, 5: 10, 6: 44, 7: 1}, env=(0, 76, 88, 40), x={0: 90, 2: 0, 3: 2, 4: 60, 6: 0, 7: 0},
   fx=(8, 110, 30, 40), w=100)

late("PADS")
FM("CLOUDBURST", 147, e={0: 88, 1: 12, 2: 58, 3: 84, 4: 100, 5: 90, 6: 0}, g={0: 3, 1: 3, 2: 2, 3: 2, 4: 2, 5: 2, 6: 64, 7: 64, 8: 112, 9: 110, 10: 100, 11: 0,
   12: 7, 16: 70, 18: 12, 19: 0, 20: 13, 21: 8}, env=(60, 96, 118, 78), fx=(0, 70, 20, 60), w=120)
OB("SUNUP", (0, 64, 20, 60), 127, O1_WAVE=W_BOTH, O1_PW=44, O2_WAVE=W_SAW, O2_SEMI=24, O2_FINE=80, O2_LVL=112, FTYPE=LP12, CUTOFF=98, RESO=8, FENV_AMT=92,
   FA=84, FD=100, FS=90, FR=90, AA=50, AS=124, AR=80, LFO_PWM=30, LFO_RATE=40, VINTAGE=55, KEYTRK=70)
JU("HIGH TIDE", 4, e={0: 2, 1: 60, 2: 18, 3: 0, 4: 104, 5: 8, 6: 30, 7: 1}, env=(48, 96, 112, 76), x={0: 80, 2: 0, 3: 1, 4: 44, 6: 0, 7: 0, 8: 30},
   fx=(0, 110, 16, 60), w=120)


# ------------------------------------------------------------------------------------------------ the tables (tools/trim_banks.py calls it)
def after_trim(gains):
    """sounds/: bank.h, the presets of the engines kept whole; fm6_bank.h, FM6's; bank_ex.h, RM_EX (engines.c rm_preset)"""
    row = lambda r: '    {"%s", {%s}, {%s}, 0, %d, FX(%s)},' % (r[0], ", ".join(map(str, r[1])), ", ".join(map(str, r[2])), r[3], ", ".join(map(str, r[4])))
    H = ["/* SPDX-License-Identifier: GPL-3.0-only */", "/* Generated by styles/retromodern/library.py (tools/trim_banks.py): do not edit */", "#pragma once"]
    put = lambda f, l: (Path(__file__).resolve().parent / "sounds" / f).write_text("\n".join(H + l) + "\n")
    L = []
    for c, rows in _T.items():
        if c != "F6":
            L += ["static const preset_t RM_%s[] = {" % c] + [row(r) for r in rows] + ["};"]
    put("bank.h", L)
    put("fm6_bank.h", ["static const preset_t FM6_PRESETS[] = {"] + [row(r) for r in _T["F6"]] + ["};"] + ["static const char *const N_FM6_PATCH[] = {" + ", ".join('"F%d"' % (i + 1) for i in range(len(FM6_PATCHES))) + ', "OWN", '
          + ", ".join('"B%d"' % (i + 1) for i in range(32)) + ", 0};"])
    num = {"P6": 15, "JU": 16, "JP": 17, "FM": 18, "OB": 20, "F6": 12, **ENGINES}
    seen = {(c, i): dict(q) for c, i, q, _ in _X}
    for _, l in LIBRARY:
        for s in l:
            if s[0] in ENGINES:                         # (the others' levels: trim_banks.py)
                seen.setdefault((s[0], s[1]), {})["P_SGAIN"] = max(-24, min(9, round(gains.get(s[2], 0) + s[3].get("db", 0))))
    L = ["static const uint8_t RM_EX[] = {"]
    for (c, i), q in seen.items():
        L += ["    %d, %d, %d, %s," % (num[c], i, len(q), ", ".join("%s, %s" % (k, "%d" % (v & 255)) for k, v in q.items()))]
    L += ["    255};"]
    put("bank_ex.h", L)
    print("bank.h", {c: len(r) for c, r in _T.items()}, "extras", len(seen))


if __name__ == "__main__":
    for c, l in LIBRARY:
        print(f"{c:9s}{len(l):3d}  " + ", ".join(s[2] for s in l))
    n = [s[2] for _, l in LIBRARY for s in l]
    assert len(n) == len(set(n)), "a name twice"
    print(len(n), "sounds,", len(KEPT), "heard and kept; longest name", max(n, key=len))
