/* SPDX-License-Identifier: GPL-3.0-only */
/* The small Felucca engines RetroModern plays (style.h STYLE_KEEP_ENGINES), with its own sounds (sounds/bank.h, made by
 * library.py) in place of Felucca's: PHASE (Felucca-Engines, MIT) and VOICE as they are, LOFI and WHEEL our copies. Felucca's own
 * tables (ENG_x_F, their presets) are named by nothing, so the compiler leaves them out. */
#include "sounds/bank.h"
#include "eng_lofi.c"
#include "eng_wheel.c"
#define ENG_PHASE ENG_PHASE_F
#include "../../firmware/engines/src/eng_phase.c"
#undef ENG_PHASE
static const engine_t ENG_PHASE = {
    .name = "PHASE",
    .page_title = {"PHS", "LINE"},
    .edit = {
        {"WAVE", F_ENUM, 0, 7, 0, N_PD_WAVE, 0},
        {"WAVE2", F_ENUM, 0, 8, 0, N_PD_WAVE2, 0},
        {"DCW", F_PCT, 0, 127, 60, 0, 0},
        {"ENV", F_PCT, 0, 127, 64, 0, 0},
        {"DTN", F_INT, 0, 127, 0, 0, "ct"},
        {"LINE", F_ENUM, 0, 1, 0, N_PD_LINE, 0},
        {"SUB", F_PCT, 0, 127, 0, 0, 0},
        {"FOLD", F_PCT, 0, 127, 0, 0, 0},       /* 0 = off */
    },
    .presets = RM_PH,
    .npresets = NELEM(RM_PH),
    .note_on = phase_note_on,
    .render = phase_render,
    .keep = 0x30,                /* FOLD's DC blocker: a retrigger does not restart it */
    .knob = {P_E2, P_E3, P_E4, P_REL},
};

#define ENG_FORMANT ENG_FORMANT_F
#include "../../firmware/src/eng_formant.c"
#undef ENG_FORMANT
static const engine_t ENG_FORMANT = {
    .name = "VOICE",
    .page_title = {"VOWL", "TONE"},
    .edit = {
        {"VOWL", F_INT, 0, 127, 0, 0, 0},
        {"VOWL2", F_INT, 0, 127, 64, 0, 0},
        {"TALK", F_TIME, 0, 127, 0, 0, 0},
        {"SHIFT", F_SEMI, -12, 12, 0, 0, 0},
        {"BUZZ", F_PCT, 0, 127, 64, 0, 0},
        {"BRTH", F_PCT, 0, 127, 10, 0, 0},
        {"Q", F_PCT, 0, 127, 64, 0, 0},
        {"RAND", F_PCT, 0, 127, 0, 0, 0},
    },
    .presets = RM_VO,
    .npresets = NELEM(RM_VO),
    .note_on = formant_note_on,
    .render = formant_render,
    .knob = {P_E0, P_E4, P_E5, P_E2},
    .poly = 4,
};
