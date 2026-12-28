/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern: the TAPES engine (eng_tapes.c) under rough use: every tape, high and low notes, a key again while it sounds,
 * the tape turned while it plays, glides, chords, the tape's end. No overflow of a wave, no number out of range, no jump
 * in the sound that the wave itself does not make, silence at the end. With COST=1: instructions a sample and voice (Mac).
 *   cc -O1 -fsanitize=address,undefined ... (tapes_test.sh) */
#define FM1SK_UI 1
#define FM1SK_SONG 1
#define FM1SK_KNOBS 1
#define UI_TEST_NO_MAIN 1
#include "../../../tests/ui_test.c"
#include <libproc.h>
#include <sys/resource.h>

static int32_t o[2u * CTL];
static int bad;
static float last, jump, peak;
static double sum; static uint32_t cnt;
static void need(int ok, const char *w) { printf("%-5s %s\n", ok ? "ok" : "FAIL", w); bad += !ok; }
static void play(uint32_t ms)
{
    uint32_t b, i;
    for (b = 0; b < ms * FS / 1000u / CTL; b++) {
        memset(o, 0, sizeof o);
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++) {
            float x = (float)o[2u * i] / 65536.0f, d = fabsf(x - last);
            jump = d > jump ? d : jump;
            peak = fabsf(x) > peak ? fabsf(x) : peak;
            sum += x * x; cnt++;
            last = x;
        }
    }
}
static void clear(void) { jump = peak = 0; sum = 0; cnt = 0; }
static void load(uint32_t e, uint32_t q) { set_engine_of(&trk[0], e); apply_preset_to(&trk[0], q); play(60); clear(); }
static uint64_t work_done(void) { struct rusage_info_v4 r; return proc_pid_rusage(getpid(), RUSAGE_INFO_V4, (rusage_info_t *)&r) ? 0 : r.ri_instructions; }
static double cost(uint32_t ms, uint32_t *worst)
{
    uint64_t a = work_done(), w = 0; uint32_t b, nb = ms * FS / 1000u / CTL;
    for (b = 0; b < nb; b++) { uint64_t c = work_done(), d; memset(o, 0, sizeof o); mix_block(o, CTL); d = work_done() - c; w = d > w ? d : w; }
    if (worst) *worst = (uint32_t)(w / CTL);
    return (double)(work_done() - a) / (nb * CTL);
}
int main(void)
{
    static const char *const NM[] = {"FLUTE", "STRINGS", "CELLOS", "HORNS", "CHOIR"};
    char w[120];
    uint32_t q, i, k;
    ui_power_on();
    song.master_q12 = 4096;
    if (getenv("COST")) {
        static const uint8_t CH[4] = {53, 57, 60, 64};
        double rest;
        load(21, 0); play(3000); rest = cost(1000, 0);
        for (q = 0; q < 5u + 4u; q++) {
            static const uint32_t OT[4][2] = {{ENGI_OBV, 7}, {ENGI_JUNO, 0}, {ENGI_FM6, 0}, {ENGI_JP, 0}};
            uint32_t e = q < 5u ? 21u : OT[q - 5u][0], pi = q < 5u ? q : OT[q - 5u][1], ws, ws2; double c;
            load(e, pi); trk[0].p[P_VOICE] = V_POLY; trk[0].p[P_SUS] = 127;
            play(2500);
            for (i = 0; i < 4u; i++) trk_note_on(&trk[0], CH[i], 100);
            cost(60, &ws); c = cost(1000, &ws2); clear(); play(2000);
            printf("%-9s %-14s %4.0f a voice, 4 notes start: %5u the worst block (held: %5u), level %.1f dB\n", ENGINES[e]->name, ENGINES[e]->presets[pi].name, (c - rest) / 4.0, ws, ws2, 10 * log10(sum / cnt));
            for (i = 0; i < 4u; i++) trk_note_off(&trk[0], CH[i]);
        }
        return 0;
    }
    for (q = 0; q < 5u; q++) {
        tpmem_t *m;
        float j0, mx = 0;
        int32_t wpk = 0;
        load(21, q);
        m = tpmem_of(&trk[0]);
        for (i = 0; i < 4u; i++) trk_note_on(&trk[0], 48 + 7 * i, 127);
        for (i = 0; i < 40u; i++) {                      /* 4 s: past the loop */
            play(100);
            for (k = 0; k < sizeof m->v[0].u / 2u; k++) { int32_t a = ((int16_t *)&m->v[0].u)[k]; a = a < 0 ? -a : a; wpk = a > wpk ? a : wpk; }
        }
        mx = peak; j0 = jump;
        printf("%s: 4 notes peak %.2f rms %.1f dB, biggest step %.3f, a wave's peak %d\n", NM[q], mx, 10 * log10(sum / cnt), j0, (int)wpk);
        need(mx > .02f && mx < 1.f && wpk < 32767, "sounds, and no wave clips");
        for (i = 0; i < 4u; i++) trk_note_off(&trk[0], 48 + 7 * i);
        play(3000); clear(); play(200);
        need(peak < 1e-4f, "silent after the release");
        /* the same key again and again, mono, with glide: no step bigger than the waves' own */
        load(21, q); trk_note_on(&trk[0], 60, 100); play(1500); j0 = jump; clear();
        for (i = 0; i < 12u; i++) { trk_note_on(&trk[0], 60, 100); play(137); }
        snprintf(w, sizeof w, "a key again while it sounds: step %.4f against %.4f held", jump, j0);
        need(jump < j0 * 1.6f + .002f, w);
        trk_note_off(&trk[0], 60); play(1500);
        trk[0].p[P_VOICE] = V_LEGATO; trk[0].p[P_GLIDE] = 70; clear();
        trk_note_on(&trk[0], 36, 100); play(300); trk_note_on(&trk[0], 96, 100); play(900); trk_note_on(&trk[0], 24, 100); play(900);
        need(peak < 1.f, "a glide over five octaves"); trk_note_off(&trk[0], 24); trk_note_off(&trk[0], 96); trk_note_off(&trk[0], 36);
    }
    load(21, 0); trk_note_on(&trk[0], 60, 100); play(500); jump = 0; play(1000);
    { float j0 = jump; clear();
      for (i = 0; i < 30u; i++) { trk[0].p[P_E0 + TP_TAPE] = (int16_t)(i % 5u); trk[0].p[P_E0 + TP_BLEND] = (int16_t)(i * 37 % 128); trk[0].p[P_E0 + TP_TONE] = (int16_t)(i * 29 % 128 - 64); play(77); }
      snprintf(w, sizeof w, "every knob turned while it plays: step %.4f (still: %.4f)", jump, j0); need(peak < 1.f && jump < .12f, w); }
    for (q = 0; q < 5u; q++) {                           /* TONE full up, both tapes: no wave may clip */
        int32_t wpk = 0;
        tpmem_t *m = tpmem_of(&trk[0]);
        load(21, q); trk[0].p[P_E0 + TP_TONE] = 63; trk[0].p[P_E0 + TP_BLEND] = q == 4u ? 0 : 64; trk[0].p[P_E0 + TP_TAPE2] = (int16_t)((q + 1u) % 4u);
        for (i = 0; i < 3u; i++) trk_note_on(&trk[0], 40 + 9 * i, 127);
        for (i = 0; i < 40u; i++) { play(100); for (k = 0; k < sizeof m->v[0].u / 2u * 1u; k++) { int32_t a = ((int16_t *)&m->v[0].u)[k]; a = a < 0 ? -a : a; wpk = a > wpk ? a : wpk; } }
        snprintf(w, sizeof w, "%s with TONE full up: a wave's peak %d, rms %.1f dB", NM[q], (int)wpk, 10 * log10(sum / cnt)); need(wpk < 32767 && peak < 1.f, w);
    }
    load(21, 1); trk[0].p[P_E0 + TP_ENDS] = 1; trk_note_on(&trk[0], 60, 100); play(900); { float a = peak; clear(); play(1500); clear(); play(300); need(a > .01f && peak < 1e-4f, "ENDS: the tape runs out"); }
    load(21, 1); trk[0].p[P_E0 + TP_AGE] = 127; clear(); for (i = 0; i < 128u; i += 3) { trk_note_on(&trk[0], i, 127); play(60); trk_note_off(&trk[0], i); } need(peak < 1.f, "AGE at full, every third key of the range");
    printf(bad ? "TAPES: FAILED\n" : "TAPES: passed\n");
    return bad != 0;
}
