/* SPDX-License-Identifier: GPL-3.0-only */
/* The organs (Dec 27).
 * WHEEL: a note starts the same with another key held; the pure
 * sounds have no DRIVE (it bends a track's notes together: tones of neither key) */
#define FM1SK_UI 1
#define FM1SK_SONG 1
#define FM1SK_KNOBS 1
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static int32_t o[2u * CTL];
static float x[32768 + CTL];
static void adv(uint32_t n, int rec) { uint32_t b, i; for (b = 0; b < n; b += CTL) { memset(o, 0, sizeof o); mix_block(o, CTL); if (rec) for (i = 0; i < CTL; i++) x[b + i] = (float)(o[2 * i] + o[2 * i + 1]); } }
static double tone(int at, int n, double f) { int i; double c = 0, s = 0; for (i = 0; i < n; i++) { double h = .5 - .5 * cos(2 * M_PI * i / n), a = 2 * M_PI * f * i / 44100; c += x[at + i] * h * cos(a); s += x[at + i] * h * sin(a); } return 10 * log10(c * c + s * s + 1); }
static double hz(double n) { return 440 * pow(2, (n - 69) / 12); }
static track_t *load(const char *name)
{
    uint32_t q, i; track_t *t = &trk[0];
    for (q = 0; q < OW_NLIST; q++) if (!strcmp(ENGINES[OW_LIST[q][1]]->presets[OW_LIST[q][2]].name, name)) break;
    if (q == OW_NLIST) return 0;
    set_engine_of(t, OW_LIST[q][1]); apply_preset_to(t, OW_LIST[q][2]); t->engine = t->eng_req; t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0;
    for (i = 0; i < NVOICE; i++) if (t->v[i].active) voice_kill(&t->v[i]);
    adv(66150, 0); return t;
}
int main(void)
{
    static const char *const A[5] = {"SINGLE FLUTE", "WHEEL GOSPEL", "WHEEL FLUTE", "TWO DRAWBARS", "CHURCH POP"}, *const B[4] = {"TWO DRAWBARS", "CHIFFY", "LITTLE BRASS", "SINGLE FLUTE"};
    int bad = 0, i, k; ui_power_on(); song.master_q12 = 2048;
    for (i = 0; i < 5; i++) {                              /* A#5's octave as it starts, alone and with C3 held (no harmonic of C3 near either) */
        double d[2]; track_t *t = 0;
        for (k = 0; k < 2; k++) { if (!(t = load(A[i]))) break; if (k) trk_note_on(t, 48, 100); adv(22050, 0); trk_note_on(t, 82, 100); adv(4096, 1); d[k] = tone(256, 2646, hz(94)) - tone(256, 2646, hz(82)); trk_note_off(t, 82); trk_note_off(t, 48); }
        k = t && (fabs(d[0] - d[1]) < 3 || (d[0] < -45 && d[1] < -45)); printf("%s  %-13s a high note starts the same over a held low one (its octave %.0f, %.0f dB)\n", k ? "ok  " : "FAIL", A[i], d[0], d[1]); bad |= !k;
    }
    for (i = 0; i < 4; i++) {                              /* C3 + A#3: their difference, the sum, twice one less the other */
        double a = hz(48), b = hz(58), top, w; track_t *t = load(B[i]); if (!t) { bad = 1; continue; }
        trk_note_on(t, 48, 100); trk_note_on(t, 58, 100); adv(22050, 0); adv(32768, 1); trk_note_off(t, 48); trk_note_off(t, 58);
        top = fmax(tone(0, 32768, a), tone(0, 32768, b)); w = fmax(fmax(tone(0, 32768, b - a), tone(0, 32768, a + b)), fmax(tone(0, 32768, 2 * b - a), tone(0, 32768, 2 * a - b))) - top;
        k = w < -45; printf("%s  %-13s two keys make no third tone (%.0f dB)\n", k ? "ok  " : "FAIL", B[i], w); bad |= !k;
    }
    puts(bad ? "ORGANS: FAILED" : "ORGANS: passed"); return bad;
}
