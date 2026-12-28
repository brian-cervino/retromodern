/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern: ETHER and SHINE (eng_strings.c) and PIANO (eng_piano.c) under rough use, as tapes_test.c does for TAPES: chords at full, the same key
 * again, a five-octave glide, every knob turned while it plays, the highest and lowest keys, all four tracks at once; no
 * number out of range, no jump, silence at the end. With COST=1: instructions a sample (Mac). tapes_test.sh builds it */
#define FM1SK_UI 1
#define FM1SK_SONG 1
#define FM1SK_KNOBS 1
#define UI_TEST_NO_MAIN 1
#include "../../../tests/ui_test.c"
#include <libproc.h>
#include <sys/resource.h>
static int32_t o[2u * CTL];
static int bad;
static float last, jump, peak, side;
static double sum; static uint32_t cnt;
static void need(int ok, const char *w) { printf("%-5s %s\n", ok ? "ok" : "FAIL", w); bad += !ok; }
static void play(uint32_t ms)
{
    uint32_t b, i;
    for (b = 0; b < ms * FS / 1000u / CTL; b++) {
        memset(o, 0, sizeof o);
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++) {
            float x = (float)o[2u * i] / 65536.0f, y = (float)o[2u * i + 1u] / 65536.0f, d = fabsf(x - last);
            jump = d > jump ? d : jump;
            peak = fabsf(x) > peak ? fabsf(x) : peak;
            side = fabsf(x - y) > side ? fabsf(x - y) : side;
            sum += x * x; cnt++;
            last = x;
        }
    }
}
static void clear(void) { jump = peak = side = 0; sum = 0; cnt = 0; }
static void dry(track_t *t) { t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0; }
static void load(uint32_t e, uint32_t q) { set_engine_of(&trk[0], e); apply_preset_to(&trk[0], q); dry(&trk[0]); play(400); clear(); }
static uint64_t work_done(void) { struct rusage_info_v4 r; return proc_pid_rusage(getpid(), RUSAGE_INFO_V4, (rusage_info_t *)&r) ? 0 : r.ri_instructions; }
static double cost(uint32_t ms)
{
    uint64_t a = work_done(); uint32_t b, nb = ms * FS / 1000u / CTL;
    for (b = 0; b < nb; b++) { memset(o, 0, sizeof o); mix_block(o, CTL); }
    return (double)(work_done() - a) / (nb * CTL);
}
int main(void)
{
    static const uint8_t CH[8] = {53, 57, 60, 64, 67, 69, 72, 76};
    char w[160];
    uint32_t e, q, i, k;
    ui_power_on();
    song.master_q12 = 4096;
    if (getenv("COST")) {
        double rest;
        load(21, 0); play(3000); rest = cost(500);
        for (e = 21; e < 25u; e++)
            for (q = 0; q < ENGINES[e]->npresets; q++) {
                double c[4];
                for (k = 0; k < 4u; k++) {
                    load(e, q); trk[0].p[P_VOICE] = V_POLY; trk[0].p[P_SUS] = 127; play(1500);
                    for (i = 0; i < (1u << k); i++) trk_note_on(&trk[0], CH[i], 100);
                    play(300); c[k] = cost(500) - rest;
                    for (i = 0; i < (1u << k); i++) trk_note_off(&trk[0], CH[i]);
                    play(3000);
                }
                printf("%-6s %-15s 1 note %4.0f, 4 notes %4.0f, 8 notes %4.0f: %3.0f a note + %3.0f once\n", ENGINES[e]->name, ENGINES[e]->presets[q].name, c[0], c[2], c[3], (c[2] - c[0]) / 3, c[0] - (c[2] - c[0]) / 3);
            }
        return 0;
    }
    for (e = 22; e < 25u; e++)
        for (q = 0; q < ENGINES[e]->npresets; q++) {
            float j0;
            const char *nm = ENGINES[e]->presets[q].name;
            load(e, q);
            for (i = 0; i < 8u; i++) trk_note_on(&trk[0], CH[i], 127);
            play(3000);
            snprintf(w, sizeof w, "%s: 8 keys at full: peak %.2f, rms %.1f dB, side %.2f", nm, peak, 10 * log10(sum / cnt), side);
            need(peak > .02f && peak < 1.f, w);
            for (i = 0; i < 8u; i++) trk_note_off(&trk[0], CH[i]);
            play(7000); clear(); play(200);
            need(peak < 1e-4f && side < 1e-4f, "silent after the release");
            trk_note_on(&trk[0], 60, 100); if (e == 24u) clear(); play(1500); if (e != 24u) clear(); play(1000); j0 = jump; clear();   /* (PIANO: against a first strike) */
            for (i = 0; i < 12u; i++) { trk_note_on(&trk[0], 60, 100); play(137); }
            snprintf(w, sizeof w, "a key again while it sounds: step %.4f against %.4f held", jump, j0);
            need(jump < j0 * 1.6f + .002f, w);
            trk_note_off(&trk[0], 60); play(3000);
            trk[0].p[P_VOICE] = V_LEGATO; trk[0].p[P_GLIDE] = 70; clear();
            trk_note_on(&trk[0], 36, 100); play(300); trk_note_on(&trk[0], 96, 100); play(900); trk_note_on(&trk[0], 24, 100); play(900);
            need(peak < 1.f && peak > .003f, "a glide over five octaves");
            trk_note_off(&trk[0], 24); trk_note_off(&trk[0], 96); trk_note_off(&trk[0], 36); play(3000);
            load(e, q); trk[0].p[P_VOICE] = V_UNISON; clear(); trk_note_on(&trk[0], 45, 127); play(1500);
            snprintf(w, sizeof w, "UNISON: peak %.2f", peak); need(peak < 1.f && peak > .02f, w); trk_note_off(&trk[0], 45); play(3000);
            load(e, q);
            for (i = 0; i < 4u; i++) trk_note_on(&trk[0], CH[i], 100);
            play(1500); clear(); play(1000); j0 = jump; clear();
            for (i = 0; i < 240u; i++) {
                k = i % 8u;
                trk[0].p[P_E0 + k] = (int16_t)clamp((int32_t)tp_hash(i) % 128, ENGINES[e]->edit[k].min, ENGINES[e]->edit[k].max);
                if (i % 13u == 0) trk[0].p[P_SPRD] = (int16_t)(tp_hash(i + 9u) % 128u);
                play(23);
            }
            snprintf(w, sizeof w, "every knob thrown about: peak %.2f, step %.4f (still: %.4f)", peak, jump, j0);
            need(peak < 1.f, w);
            for (i = 0; i < 4u; i++) trk_note_off(&trk[0], CH[i]);
            play(7000);
            for (k = 0; k < 8u; k++) trk[0].p[P_E0 + k] = ENGINES[e]->edit[k].max;
            clear();
            for (i = 0; i < 128u; i += 3) { trk_note_on(&trk[0], i, 127); play(60); trk_note_off(&trk[0], i); }
            snprintf(w, sizeof w, "all knobs full up, every third key: peak %.2f", peak); need(peak < 1.f, w);
            for (k = 0; k < 8u; k++) trk[0].p[P_E0 + k] = ENGINES[e]->edit[k].min;
            play(7000); clear(); trk_note_on(&trk[0], 60, 127); play(500); trk_note_off(&trk[0], 60); play(7000); clear(); play(200);
            need(peak < 1e-4f, "all knobs down: nothing left hanging");
        }
    for (i = 0; i < 4u; i++) { set_engine_of(&trk[i], 22u + (i % 3u)); apply_preset_to(&trk[i], i % 3u); }
    play(400); clear();
    for (i = 0; i < 16u; i++) trk_note_on(&trk[i & 3u], 40 + 3 * i, 110);
    play(3000); need(peak > .02f, "four tracks of them at once");
    printf(bad ? "STRINGS AND PIANO: FAILED\n" : "STRINGS AND PIANO: passed\n");
    return bad != 0;
}
