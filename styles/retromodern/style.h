/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern's style, begun from the blank one: what is not
 * redefined here is Hyperlands'. */
#ifndef STYLE_RETROMODERN_H
#define STYLE_RETROMODERN_H
#include "../hyperlands/style.h"

#undef STYLE_NAME
#define STYLE_NAME "RETROMODERN"
#undef STYLE_TITLE
#define STYLE_TITLE "RetroModern"

/* its mark on everything it stores ("RTM", first letter lowest): never change it once songs exist */
#undef STYLE_MARK
#undef STYLE_GUARD
#define STYLE_MARK 0x4D5452u
#define STYLE_GUARD 1

/* its character effect, RETROFI: sixteen that move the sound, play along with it or wear it out (effect.c). ALGORITHM gives them well turned up */
#undef STYLE_ROW_PLAIN                      /* (ARRANGE: its own way, a light box for a track that plays; Hyperlands': plain numbers) */
#define STYLE_ROW_PLAIN 0
#undef STYLE_EFFECT_PACK
#undef STYLE_EFFECT_TITLE
#undef STYLE_EFFECT_SHORT
#undef STYLE_EFFECT_WORDS
#undef STYLE_EFFECT_PICK
#undef STYLE_EFFECT_PLURAL
#undef STYLE_EFFECT_NAMES
#define STYLE_EFFECT_PACK "../../styles/retromodern/effect.c"
#define STYLE_EFFECT_TITLE "RETROFI"
#define STYLE_EFFECT_SHORT "RTFI"
#define STYLE_EFFECT_WORDS "RETROFI effect"
#define STYLE_EFFECT_PICK "PICK ONE: " CN_ALGO     /* (PERFORM's RETROFI key, with none on any track) */
#define STYLE_EFFECT_PLURAL "RETROFI"                /* (.. OFF, .. ON) */
#define STYLE_EFFECT_NAMES \
    "CLEAN", "VINYL", "TOY", "DRIFT", "DOUBLE", "FLANGE", "ROTARY", "THROB", "SWEEP", "CHOP", "SLAP", "DEEP", "WORN", "BACK", \
    "GATE", "SKIP", "GRAMO"   /* (stored in songs since 0.8: append only; 0.9.9: VINYL was WARM, WORN was SPARKLE) */
#define STYLE_EFFECT_AMOUNT 108

/* a note struck while its voice still rings begins as one from silence does (FM6, PROPHET: voice.c, eng_fm6.c, eng_p600.c) */
#define STYLE_FRESH_NOTES 1

/* its own engines (engines.c): 21 TAPES, the tape keyboard; 22 ETHER and 23 SHINE, two string machines; 24 PIANO. Append only, once
 * songs exist. Their costs: measured on the FM-1 (Dec 22, build 0.7, GLO > INFO); before that, from the Mac's instruction count (tapes/tapes_test.sh cost; OBERVAVE has 316 there
 * and 7.1 % on the FM-1); GLO > INFO's VOICE COST test on an FM-1 will give the real ones */
#define STYLE_ENGINES_N 4
#define STYLE_ENGINES_SRC "../../styles/retromodern/engines.c"
#define STYLE_ENGINES &ENG_TAPES, &ENG_ETHER, &ENG_SHINE, &ENG_PIANO,
#define STYLE_ENGINES_ORDER 21, 22, 23, 24,
#define STYLE_ENGINES_VCOST 75, 200, 120, 200,
#define STYLE_ENGINES_COSTS case 21u: return 31u; case 22u: return 74u; case 23u: return 46u; case 24u: return 59u; \
    case 2u: return 55u; case 3u: return 35u; case 5u: return 65u; case 7u: return 42u;   /* (measured on the FM-1, build 0.7; 2 3 5 7: PHASE LOFI VOICE WHEEL, a little over) */
#define STYLE_ENGINES_PRESET(e, p, pi) rm_preset(e, p, pi)

/* which of the core's engines it plays: Felucca's small PHASE, LOFI, VOICE and WHEEL are back (kept.c); MONO (19) is out:
 * none of RetroModern's sounds needs it, and its room goes to its own engines. SUPERSAW (17) since 1.1: memory.json makes the room */
#define STYLE_P600_QUIET 3       /* PROPHET's circuit hiss 18 dB lower: on bright sounds WIDTH spread it to the sides (Dec 22) */
#define STYLE_KEEP_ENGINES (1u << 2 | 1u << 3 | 1u << 5 | 1u << 7)
#define STYLE_KEPT_SRC "../../styles/retromodern/kept.c"
/* what the LFO and NOTES can move on these engines besides PITCH, FILTER, VOLUME, PAN and the effects, under the names EDIT gives
 * them (heard on each by tests/style_test.c). PIANO reads its knobs as a note starts, before either can reach them: none of its
 * own. LOFI, WHEEL and PIANO have no filter */
#define STYLE_LFO_TO \
    {2u, MD_E1 + 2, 0}, {2u, MD_E1 + 4, 0}, {2u, MD_E1 + 7, 0},                         /* PHASE: DCW DTN FOLD */ \
    {3u, MD_E1 + 7, 0}, {3u, MD_E1 + 3, 0}, {3u, MD_E1 + 5, 0}, {3u, MD_E1 + 4, 0},     /* LOFI: TONE CRSH VIB SWP */ \
    {5u, MD_E1 + 0, 0}, {5u, MD_E1 + 3, 0}, {5u, MD_E1 + 4, 0}, {5u, MD_E1 + 5, 0},     /* VOICE: VOWL SHIFT BUZZ BRTH */ \
    {7u, MD_E1 + 1, 0}, {7u, MD_E1 + 2, 0}, {7u, MD_E1 + 3, 0},                         /* WHEEL: SUB BODY TOP */ \
    {21u, MD_E1 + 2, 0}, {21u, MD_E1 + 3, 0}, {21u, MD_E1 + 6, 0},                      /* TAPES: BLEND (CHOIR: VOWEL) TONE AGE */ \
    {22u, MD_E1 + 2, 0}, {22u, MD_E1 + 3, 0}, {22u, MD_E1 + 5, 0}, {22u, MD_E1 + 6, 0}, /* ETHER: 4' ENSEMBLE COLOR MOVE */ \
    {23u, MD_E1 + 3, 0}, {23u, MD_E1 + 4, 0}, {23u, MD_E1 + 6, 0}, {23u, MD_E1 + 7, 0}, /* SHINE: VIOLIN BRASS ENSEMBLE PHASER */
#define STYLE_LR_AT              /* (1 KB from the pool to main memory: each keeps just over what the build asks for) */
#define STYLE_NO_FILTER (1u << 3 | 1u << 7 | 1u << 24)
#define STYLE_DROP_ENGINES (1u << 19)
#define STYLE_VOICE_LEVEL 40                       /* VOICE under its limiter (page 1: "very distorted") */
#define STYLE_FM6_BANK "../../styles/retromodern/sounds/fm6_bank.h"   /* FM6's patches: library.py FM6_PATCHES */

/* its sounds (library.py; made by STYLE=retromodern python3 tools/trim_banks.py and tools/gen_obv_lib.py) */
#undef STYLE_LIB_P600
#undef STYLE_LIB_JP
#define STYLE_LIB_JP "../../styles/retromodern/sounds/jp_lib.h"
#undef STYLE_LIB_JUNO
#undef STYLE_LIB_FMINI
#undef STYLE_LIB_OBV
#undef STYLE_LIB_GAINS
#define STYLE_LIB_P600 "../../styles/retromodern/sounds/p600_lib.h"
#define STYLE_LIB_JUNO "../../styles/retromodern/sounds/juno_lib.h"
#define STYLE_LIB_FMINI "../../styles/retromodern/sounds/fmini_lib.h"
#define STYLE_LIB_OBV "../../styles/retromodern/sounds/obv_lib.h"
#define STYLE_LIB_GAINS "../../styles/retromodern/sounds/lib_gains.h"
/* (0.9.2) the sound in pieces of 5.8 ms (Hyperlands: 2.9), the guard's line where it leaves the same time to spare, and what cut the
 * sound on GLO > INFO, KNOB 3 (ow_cuts.c) */
#define STYLE_HALF_FRAMES 256
#define STYLE_GUARD_PCT 92u
#define STYLE_CUT_LOG 1

/* its 16 banks (library.py's order): whose colour and place in the worlds each takes (Hyperlands' 14: 1..4 basses, 5..7
 * leads, 8 11 pads, 9 10 12 keys, 13 14 textures), its family in PRESETS, and a bank (+ 1) for Felucca's nine categories */
#define STYLE_BANK_AS 1, 3, 2, 5, 5, 10, 9, 8, 11, 11, 12, 9, 10, 10, 13, 14
#define STYLE_BANK_FAMILIES "BASS", "BASS", "BASS", "LEAD", "LEAD", "KEYS", "KEYS", "PAD", "PAD", "PAD", "KEYS", "KEYS", "KEYS", "KEYS", "TEXTURE", "TEXTURE"
#define STYLE_BANK_OF 0, 3, 5, 9, 7, 13, 1, 16, 0

#define STYLE_OLD_PERFORM 0      /* PERFORM without the effects no key reaches: room in the fast memory (core.h) */

/* its kits (kits.py) */
#define STYLE_OLD_KITS 0
#undef STYLE_KIT_IDS
#undef STYLE_KIT_NAMES
#undef STYLE_KIT_TRIMS
#undef STYLE_KIT_COSTS
#undef STYLE_KIT_PRESETS
#undef STYLE_KIT_ORDER
#undef STYLE_COST_TEST
#define STYLE_KIT_IDS DK_BIGRM, DK_DEADRM, DK_THRIFT, DK_RBOX, DK_POSTC, DK_CLICKS, DK_SKIP, DK_PAPER, \
    DK_A80, DK_R78, DK_E09, DK_N84   /* (stored in songs: append only) */
#define STYLE_KIT_NAMES "BIGRM", "DEADRM", "THRIFT", "RBOX", "POSTCD", "CLICKS", "SKIPNG", "PAPER", "ANALOG", "RHYTHM", "ELECT", "NEON"
#define STYLE_KIT_TRIMS 2149, 3107, 4096, 6058, 3329, 6128, 3693, 7805, \
    2256, 5538, 2975, 2446   /* (to about -24.5 LUFS on a plain beat; the last four to -25.5, beside SK-ONE. ui.c KIT_DB adds dB by a kit's place, for Hyperlands' order: counted in) */
#define STYLE_KIT_COSTS case DK_BIGRM: return 76u; case DK_DEADRM: return 64u; case DK_THRIFT: return 42u; case DK_RBOX: return 41u; \
    case DK_POSTC: return 48u; case DK_CLICKS: return 42u; case DK_SKIP: return 50u; case DK_PAPER: return 53u; \
    case DK_A80: return 50u; case DK_R78: return 45u; case DK_E09: return 51u; case DK_N84: return 63u;   /* (against SK-ONE's 58, on the Mac) */
#define STYLE_KIT_PRESETS STYLE_KIT("BIG ROOM", DK_BIGRM, 14), STYLE_KIT("DEAD ROOM", DK_DEADRM, 18), STYLE_KIT("THRIFT", DK_THRIFT, 17), \
    STYLE_KIT("RHYTHM BOX", DK_RBOX, 20), STYLE_KIT("POSTCARD", DK_POSTC, 21), STYLE_KIT("CLICKS", DK_CLICKS, 24), \
    STYLE_KIT("SKIPPING", DK_SKIP, 22), STYLE_KIT("PAPER", DK_PAPER, 25), \
    STYLE_KIT("ANALOG 80", DK_A80, 23), STYLE_KIT("RHYTHM 78", DK_R78, 20), STYLE_KIT("ELECTRO 09", DK_E09, 15), STYLE_KIT("NEON 84", DK_N84, 19),
#define STYLE_KIT_ORDER 5, 6, 9, 13, 15, 16, 11, 10, 12, 8, 14, 7, 4   /* DRUM_PRESETS' places: 0..3 Felucca's kits, 4 SK-ONE, 5.. these */
#define STYLE_COST_TEST \
    {0, "TAPE STRINGS", "TAPES"}, {0, "FOUR SINGERS", "SINGERS"}, {0, "ETHER", "ETHER"}, {0, "ENSEMBLE", "SHINE"}, {0, "GRAND PIANO", "PIANO"}, \
    {0, "JUNO SWEEP", "JUNO"}, {0, "SOFT POLY", "PROPHET"}, {0, "GLOW PAD", "FMINI"}, {0, "MORNING PAD", "OBERVAVE"}, \
    {0, "SOFT TINES", "FM6"}, {0, "PHASE STRING", "PHASE"}, {0, "CHIP LEAD", "LOFI"}, {0, "WARM CHOIR", "VOICE"}, \
    {0, "WHEEL GOSPEL", "WHEEL"}, {DK_BIGRM + 1u, 0, "BIG ROOM"}, {DK_DEADRM + 1u, 0, "DEAD ROOM"}

/* its patterns (drum lanes as bits: engines.c GRIDS); the first is SAVE > PHRASES' 14 */
#undef STYLE_PATTERNS
#undef STYLE_PATTERN_KITS
#undef STYLE_PATTERN_ORDER
#undef STYLE_PATTERN_WORLDS
#undef STYLE_PATTERN_SOUNDS
#define STYLE_PATTERNS \
    {"BALLAD", {137, 0, 8, 0, 10, 0, 8, 1, 8, 0, 9, 0, 10, 0, 16, 0}}, \
    {"SPACEPOP", {9, 0, 16, 1, 10, 0, 17, 0, 9, 0, 16, 1, 10, 0, 16, 32}}, \
    {"TOY RIFF", {9, 0, 8, 1, 10, 0, 8, 4, 9, 0, 8, 1, 10, 0, 12, 0}}, \
    {"LULLABY", {9, 0, 8, 0, 8, 0, 9, 0, 10, 0, 8, 4, 8, 0, 16, 4}}, \
    {"STEADY", {9, 0, 9, 0, 10, 0, 9, 0, 9, 0, 9, 0, 10, 0, 9, 0}}, \
    {"GLIDE", {129, 0, 128, 0, 130, 0, 128, 1, 128, 0, 129, 0, 130, 0, 64, 32}}, \
    {"LOUNGE", {13, 0, 8, 4, 10, 0, 13, 0, 9, 0, 12, 32, 12, 0, 9, 64}}, \
    {"POST", {9, 0, 8, 8, 10, 0, 9, 0, 9, 0, 9, 8, 14, 0, 16, 0}}, \
    {"BLIPS", {9, 0, 8, 8, 2, 1, 8, 32, 9, 8, 16, 1, 4, 32, 8, 64}}, \
    {"LATE BUS", {9, 0, 16, 1, 10, 0, 16, 8, 9, 0, 17, 0, 10, 0, 16, 8}}, \
    {"CRACKLE", {137, 0, 8, 4, 2, 8, 40, 1, 8, 16, 1, 8, 2, 4, 8, 64}}, \
    {"SNOWFALL", {9, 0, 8, 0, 10, 0, 8, 32, 136, 0, 9, 16, 12, 0, 8, 64}},
#define STYLE_PATTERN_KITS \
    {"BIG ROOM", 76}, {"BIG ROOM", 124}, {"DEAD ROOM", 112}, {"THRIFT", 68}, \
    {"DEAD ROOM", 138}, {"DEAD ROOM", 118}, {"RHYTHM BOX", 104}, {"POSTCARD", 120}, \
    {"SKIPPING", 126}, {"POSTCARD", 110}, {"CLICKS", 92}, {"PAPER", 84}
#define STYLE_PATTERN_ORDER 9, 7, 8, 10, 0, 1, 2, 5, 4, 6, 3, 11
#define STYLE_PATTERN_WORLDS 6, 16, 24, 9, 25, 9, 24, 25, 16, 6, 16, 9   /* (its visual: LANES DOTS ARCS PIVOT ..) */
#define STYLE_PATTERN_SOUNDS \
    {"WOOL BASS", "TAPE STRINGS", "TAPE FLUTE"}, \
    {"FUZZY BASS", "FOUR SINGERS", "PAPER HARP"}, \
    {"FELT BASS", "JUNO GLOW", "TOY PIANO"}, \
    {"SLEEPY BASS", "PUMP ORGAN", "WORN REED"}, \
    {"TIGHT SAW", "COMBO ORGAN", "FUZZ SOLO"}, \
    {"PICKED BASS", "SLOW PHASER", "SLOW ORBIT"}, \
    {"FM UPRIGHT", "SINGLE FLUTE", "VIBES"}, \
    {"HEADPHONE BASS", "WARM PAD", "POP PLUCK"}, \
    {"RUBBER", "PULSE CHORD", "DOT DOT"}, \
    {"STEP BASS", "GLOW PAD", "MELLOW PULSE"}, \
    {"SUB SINE", "WARM CHORD", "GLASS BELL"}, \
    {"HOLLOW BASS", "MIST CHOIR", "WIND-UP BOX"}

/* a new song's four tracks */
#undef STYLE_FRESH_START
#define STYLE_FRESH_START {20, 2, 0}, {21, 1, 0}, {20, 10, 0}, {ENGI_DRUM, 6, 0}   /* WOOL BASS, TAPE STRINGS, SLOW ORBIT, DEAD ROOM (library.py's places) */

/* its look (0.9): five drawings and a plain track list in place of the worlds, one a song (hold SEQ, KNOB 4), each with its own
 * colours for the whole screen. A song keeps its number, so these keep the worlds' (songs from 0.7 and 0.8 open on one):
 * 15 TRACKS, 6 LANES, 9 PIVOT, 16 DOTS, 24 ARCS, 25 FOLD; the other numbers show LANES (0.9.1 had OVAL there) */
#define STYLE_LOOK "../../styles/retromodern/look/colours.h"
#define STYLE_LOOK_DRAW "../../styles/retromodern/look/draw.h"
#undef STYLE_WORLD_TITLE
#undef STYLE_WORLD_ORDER
#undef STYLE_WORLD_NAMES
#define STYLE_WORLD_TITLE "VISUAL"
#define STYLE_WORLD_ORDER 15, 6, 9, 16, 24, 25
#define RM_V6 "LANES", "LANES", "LANES", "LANES", "LANES", "LANES"
#define STYLE_WORLD_NAMES \
    RM_V6, "LANES", "LANES", "LANES", "PIVOT", "LANES", "LANES", "LANES", "LANES", "LANES", "TRACKS", "DOTS", \
    RM_V6, "LANES", "ARCS", "FOLD", "LANES", "LANES"

/* GLO > GUIDE (Dec 28): the tapes, string machines, pianos and Felucca's four have their own knobs on ENV and EDIT */
#undef STYLE_GUIDE_ENV
#undef STYLE_GUIDE_EDIT
#undef STYLE_GUIDE_EDIT2
#undef STYLE_GUIDE_FENV
#define STYLE_GUIDE_ENV "synths: ATTACK DECAY SUSTAIN RELEASE. Others: the sound's main knobs"
#define STYLE_GUIDE_EDIT "how the sound is made"
#define STYLE_GUIDE_EDIT2 "more knobs. Synths: FILTER, FILTER ENV, VOICE"
#define STYLE_GUIDE_FENV "EDIT, on synths: straight to FILTER ENV"

#endif
