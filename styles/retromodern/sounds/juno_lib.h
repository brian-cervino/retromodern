/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-106's 128 factory Juno-106 programs (PatttF/fm-106 fm106_presets.h, GPL-3.0), converted by
 * tools/gen_juno_bank.py: do not edit; trimmed to the library by tools/trim_banks.py. JUNO_PRESETS the part preset_t holds, JUNO_EXT the rest (eng_juno.c
 * juno_preset) */
typedef struct { uint8_t kbd, pol, gate, range, lrate, lfade, lpit, lflt, lshp, mono; } juno_ext_t;

static const preset_t JUNO_PRESETS[] = {
    {"JUNO BOUNCE", {2, 44, 110, 0, 40, 26, 60, 0}, {0, 40, 26, 10}, 0, 0, {9, 31, 1, 7}, 0},   /* ELECTRO: factory 35 */
    {"WARM ROUND", {0, 0, 60, 0, 42, 22, 34, 0}, {2, 62, 58, 18}, 0, 0, {1, 1, 1, 9}, 0},   /* ROUND: factory 24 */
    {"JUNO SOLO", {2, 60, 40, 0, 76, 14, 14, 1}, {3, 70, 100, 24}, 0, 0, {1, 26, 35, 31}, 0},   /* HOOKS: factory 105 */
    {"PLUCK BELL", {1, 8, 49, 0, 51, 0, 49, 0}, {0, 85, 75, 53}, 0, 0, {1, 76, 46, 41}, 0},   /* PLUCKS: factory 52 */
    {"PERC PLUCK", {1, 0, 0, 0, 26, 0, 90, 0}, {0, 30, 24, 52}, 0, 0, {1, 21, 43, 33}, 0},   /* PLUCKS: factory 70 */
    {"JUNO STAB", {1, 48, 57, 0, 21, 23, 81, 1}, {0, 30, 39, 2}, 0, 0, {1, 51, 36, 36}, 0},   /* CHORDS: factory 35 */
    {"JUNO WIDE", {2, 40, 30, 0, 66, 6, 26, 0}, {4, 70, 74, 36}, 0, 0, {1, 71, 21, 31}, 0},   /* CHORDS: factory 5 */
    {"TREM CHORD", {0, 52, 50, 0, 58, 4, 20, 0}, {6, 80, 100, 40}, 0, 0, {1, 51, 15, 31}, 0},   /* CHORDS: factory 74 */
    {"SHORT STAB", {2, 20, 70, 0, 48, 30, 52, 1}, {0, 34, 0, 18}, 0, 0, {1, 31, 25, 29}, 0},   /* CHORDS: factory 37 */
    {"JUNO SWEEP", {1, 51, 42, 28, 127, 40, 67, 1}, {0, 63, 127, 82}, 0, 0, {1, 76, 26, 61}, 0},   /* PADS: factory 48 */
    {"MOVING STRINGS", {2, 19, 14, 0, 91, 20, 4, 1}, {13, 87, 88, 35}, 0, 0, {1, 76, 26, 61}, 0},   /* PADS: factory 4 */
    {"COTTON PAD", {0, 0, 0, 0, 40, 0, 34, 0}, {62, 90, 100, 80}, 0, 0, {1, 91, 1, 57}, 0},   /* PADS: factory 54 */
    {"JUNO GLOW", {1, 40, 40, 0, 44, 6, 40, 0}, {48, 90, 90, 70}, 0, 0, {1, 81, 16, 51}, 0},   /* PADS: factory 54 */
    {"SLOW PHASER", {0, 51, 40, 0, 76, 4, 4, 1}, {40, 80, 110, 60}, 0, 0, {1, 41, 1, 47}, 0},   /* PADS: factory 23 */
    {"REEDY", {1, 36, 0, 0, 43, 0, 53, 0}, {3, 44, 109, 0}, 0, 0, {31, 1, 26, 26}, 0},   /* ORGANS: factory 107 */
    {"PUMP ORGAN", {1, 66, 34, 5, 64, 4, 16, 1}, {24, 60, 118, 26}, 0, 0, {7, 15, 1, 41}, 0},   /* ORGANS: factory 107 */
    {"COMBO ORGAN", {1, 0, 60, 0, 74, 12, 6, 2}, {0, 40, 110, 14}, 0, 0, {11, 21, 1, 31}, 0},   /* ORGANS: factory 10 */
    {"RECORDER", {1, 0, 0, 7, 46, 0, 30, 1}, {8, 24, 118, 20}, 0, 0, {1, 1, 17, 43}, 0},   /* TOYS: factory 69 */
    {"MELODICA", {1, 76, 0, 0, 64, 0, 20, 2}, {8, 60, 116, 12}, 0, 0, {1, 1, 35, 41}, 0},   /* TOYS: factory 98 */
    {"CELESTE", {1, 0, 0, 0, 46, 14, 46, 0}, {0, 44, 0, 81}, 0, 0, {1, 25, 21, 49}, 0},   /* BELLS: factory 13 */
    {"CHOPPED PAD", {0, 23, 30, 0, 86, 6, 10, 0}, {10, 70, 110, 40}, 0, 0, {1, 51, 31, 37}, 0},   /* GLITCH: factory 54 */
};
#define JUNO_NLIB 21u

static const juno_ext_t JUNO_EXT[] = {
    {60, 0, 0, 1, 43, 0, 0, 0, 0, 0},
    {70, 0, 0, 0, 92, 92, 0, 0, 0, 0},
    {90, 0, 0, 0, 92, 96, 1, 0, 0, 0},
    {127, 0, 0, 2, 92, 0, 1, 0, 8, 0},
    {73, 0, 0, 0, 96, 90, 1, 0, 0, 0},
    {41, 0, 1, 0, 43, 0, 0, 0, 0, 0},
    {70, 0, 0, 0, 74, 0, 0, 0, 30, 0},
    {36, 0, 0, 0, 76, 92, 0, 0, 0, 0},
    {10, 0, 0, 0, 43, 0, 0, 0, 0, 0},
    {0, 1, 0, 2, 100, 0, 0, 0, 51, 0},
    {111, 0, 0, 0, 96, 0, 0, 0, 19, 0},
    {70, 0, 0, 0, 50, 0, 1, 0, 20, 0},
    {80, 0, 0, 0, 60, 0, 1, 0, 36, 0},
    {71, 0, 0, 0, 94, 83, 0, 0, 0, 0},
    {65, 0, 1, 0, 85, 85, 0, 0, 36, 0},
    {65, 0, 0, 0, 88, 0, 0, 2, 36, 0},
    {109, 0, 1, 2, 94, 86, 1, 0, 0, 0},
    {127, 0, 0, 0, 92, 90, 0, 0, 0, 0},
    {98, 0, 0, 0, 90, 80, 0, 2, 0, 0},
    {38, 0, 0, 2, 80, 0, 0, 0, 0, 0},
    {127, 0, 0, 0, 60, 0, 1, 0, 0, 0},
};
/* each program's level in the library's balance, dB (P_SGAIN: tools/level_library.py) */
static const int8_t JUNO_LIBGAIN[JUNO_NLIB] = {7, 7, 5, -2, 6, 2, -6, 2, 4, -2, -4, 0, -4, 4, -1, 6, 4, 4, 7, 2, 9};
/* each program's stereo spread, 0..127 (P_SPRD: the bigger tone's, by category) */
static const uint8_t JUNO_LIBSPRD[JUNO_NLIB] = {0, 0, 40, 70, 60, 80, 90, 70, 70, 110, 110, 80, 90, 90, 50, 40, 40, 20, 20, 50, 70};
