/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern: a sound is the same however it is played (Dec 22).
 * A chord from silence against the same chord on voices still ringing: the level of its bands, 0.15 to 0.5 s in, and the start's sharpest
 * corner (a click). A held chord from silence is not enough: songs strike again and again. After tests/style_test.sh. */
#define FM1SK_UI 1
#define FM1SK_SONG 1
#define FM1SK_KNOBS 1
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#define N (44100 / 2)
static int32_t o[2u * CTL];
static double x[N + CTL];
static int bad;
static void adv(uint32_t ms, int rec)
{
    uint32_t b, i, n = ms * 441u / 10u / CTL, w = 0;
    for (b = 0; b < n; b++) {
        memset(o, 0, sizeof o); mix_block(o, CTL);
        if (rec) for (i = 0; i < CTL && w < N; i++) x[w++] = (o[2 * i] + o[2 * i + 1]) / 131072.0;
    }
    while (rec && w < N) x[w++] = 0;
}
/* the energy in five bands, by two-pole resonators' difference of low-passes */
static void bands(double *e)
{
    static const double F[6] = {80, 250, 700, 1800, 4500, 11000};
    double l[6][4] = {{0}}; int i, b, q;
    for (b = 0; b < 5; b++) e[b] = 0;
    for (i = 0; i < N; i++) {
        double y[6];
        for (b = 0; b < 6; b++) { double k = 1 - exp(-2 * M_PI * F[b] / 44100), v = x[i]; for (q = 0; q < 4; q++) v = l[b][q] += (v - l[b][q]) * k; y[b] = v; }
        if (i > 6615) for (b = 0; b < 5; b++) e[b] += (y[b + 1] - y[b]) * (y[b + 1] - y[b]);
    }
}
static double corner(void) { int i; double m = 0; for (i = 2; i < 1323; i++) { double d = fabs(x[i] - 2 * x[i - 1] + x[i - 2]); if (d > m) m = d; } return m; }
static const uint8_t C[4] = {60, 64, 67, 71}, L[8] = {48, 50, 53, 55, 57, 59, 62, 65};
static void one(const char *name, double lim)
{
    double E[2][5], K[2] = {0, 0}, d = 0, top; int r, k, i, b, np; uint32_t q; track_t *t = &trk[0];
    for (q = 0; q < OW_NLIST; q++) if (!strcmp(ENGINES[OW_LIST[q][1]]->presets[OW_LIST[q][2]].name, name)) break;
    if (q == OW_NLIST) { printf("FAIL no sound %s\n", name); bad = 1; return; }
    set_engine_of(t, OW_LIST[q][1]); apply_preset_to(t, OW_LIST[q][2]); t->engine = t->eng_req;
    t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0; np = (int)trk_nvoice(t); memset(E, 0, sizeof E);
    adv(500, 0);
    for (r = 0; r < 4; r++) for (k = 0; k < 2; k++) {
        double e[5];
        adv(3000 + 37u * (uint32_t)r, 0);
        if (k) { for (i = 0; i < np; i++) trk_note_on(t, L[(i + r) & 7], 100); adv(260 + 11u * (uint32_t)r, 0); for (i = 0; i < np; i++) trk_note_off(t, L[(i + r) & 7]); adv(8, 0); }
        for (i = 0; i < (np < 4 ? np : 4); i++) trk_note_on(t, C[i], 100);
        adv(500, 1);
        for (i = 0; i < 4; i++) trk_note_off(t, C[i]);
        bands(e); for (b = 0; b < 5; b++) E[k][b] += e[b];
        if (corner() > K[k]) K[k] = corner();
    }
    for (top = 0, b = 0; b < 5; b++) if (E[0][b] > top) top = E[0][b];
    for (b = 0; b < 5; b++) if (E[0][b] > top * 0.003) { double z = fabs(10 * log10(E[1][b] / E[0][b])); if (z > d) d = z; }
    printf("%s %-16s bands within %.1f dB (at most %.1f), sharpest corner %.3f from silence, %.3f on ringing voices\n", d > lim || K[1] > K[0] * 1.6 + 0.02 ? "FAIL" : "ok  ", name, d, lim, K[0], K[1]);
    if (d > lim || K[1] > K[0] * 1.6 + 0.02) bad = 1;
}
int main(void)
{
    ui_power_on(); song.master_q12 = 2048;
    one("FOUR SINGERS", 4); one("FOUR SINGERS OO", 4);   /* (their other four voices still fade out behind it; 17 and 12 before the fix) */
    one("GLASS PLUCK", 1.5); one("HAND BELL", 1.5); one("STAGE PIANO", 1.5); one("SUITCASE", 1.5); one("MIDNIGHT TINES", 1.5);
    one("FELT PIANO", 1.5); one("LOW BATTERY", 1.5); one("HIGH PLUCK", 1.5); one("WURLIE", 1.5); one("SOFT POLY", 2.5);
    puts(bad ? "replay test FAILED" : "replay test passed");
    return bad;
}
