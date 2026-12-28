/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern's pages (Dec 23): under random playing no illegal pixel, no number that is none, and the screen always the picture's (rows that
 * did not change are not sent again); and nothing of the sound bank's box stays on any page. look_test.sh builds and runs it: SEED, or 0 the box */
#include "zz_sh.c"
static uint32_t rs; static uint32_t R(uint32_t n) { rs = rs * 1664525u + 1013904223u; return (rs >> 8) % n; }
static int pages(uint32_t seed)
{
    static const uint8_t W[7] = {6, 9, 16, 24, 25, 15, 3}; static const int B[8] = {B_ENV, B_FX, B_LFO, B_EDIT, B_ARP, B_HOME, B_SEQ, B_GLO};
    uint32_t f, k, s, bad = 0, n = 0, i, il = 0, st = 0, nt = 0; rs = seed * 7919u;
    ui_power_on(); frame(); piece((int)R(3)); pcm = malloc(64); song.master_q12 = 4096; press(B_HOME); run(20, 0);
    for (f = 0; f < 420; f++) {
        if (R(9) == 0) song.g[G_WORLD] = W[R(7)], ui.force = 1;
        if (R(4) == 0) press((uint32_t)B[R(8)]);
        if (R(8) == 0) {                                     /* NOTES (LFO's third page): any source, any place it offers, any amount */
            static const uint8_t F[5] = {0, MS_VEL, MS_KEY, MS_RAND, MS_ENV}; uint8_t o[OW_MLIST]; uint32_t q = ow_mlist(TSEL, o, 0);
            press(B_HOME); ow_pg_open(OP_NOTES); op.nrt = (uint8_t)R(2); TSEL->p[ow_nr(op.nrt)] = F[R(5)]; TSEL->p[ow_nr(op.nrt) + 1u] = o[R(q)]; TSEL->p[ow_nr(op.nrt) + 2u] = (int16_t)((int)R(128) - 64); nt++;
        }
        if (R(14) == 0) press(B_PLAY); if (R(9) == 0) song.sel = (uint8_t)R(4);
        if (R(10) == 0) { btn_down(R(2) ? B_OCTUP : B_OCTDN); run(3, 0); turn(EN_PRESET, R(2) ? 1 : -1); run(R(12), 0); btn_up(B_OCTUP); btn_up(B_OCTDN); }
        if (R(6) == 0) turn(EN_PRESET, R(2) ? 1 : -1);
        for (i = 0; i < 4; i++) if (R(3) == 0) turn(EN_K1 + i, (int)R(41) - 20);
        for (i = 0; i < 3; i++) if (R(3) == 0) key_down(R(27)); for (i = 0; i < 5; i++) if (R(2) == 0) key_up(R(27));
        if (R(60) == 0) fm1_ms += R(100000);
        run(1 + R(6), 0);
        if (hw_fb_page() && ow_head_own() && !ow.glo && !ow_mute_on() && !ow_fx_on() && !ow_save_on() && !ui.confirm && !name_on() && !ow.bank_t) {
            hw_poll(); lcd_sync(); pg_draw(fm1_ms, hw.lvs[song.sel]);
            for (k = 0; k < PC_W * PC_H; k++) if (PC_FB[k] > 234) { il++; break; }
            pc_show(); lcd_sync(); s = 0; for (k = 0; k < PC_W * PC_H; k++) s += host_screen[HW_Y0 * 240 + k] != PC_PAL[PC_FB[k]];
            if (s) { st++; if (st < 4) printf("  page %d: %u pixels are not the picture's (frame %u)\n", op.pg, s, f); } n++;
        }
        if (!(PGL.peak >= 0 && PGL.peak < 9) || !(PGL.tail >= 0 && PGL.tail < 9)) bad++;
        for (k = 0; k < 64; k++) if (!(PGL.heat[k] >= 0 && PGL.heat[k] <= 1.001f)) { bad++; break; }
    }
    printf("seed %u: %u pages looked at (NOTES opened %u times), illegal %u, stale %u, wrong numbers %u\n", seed, n, nt, il, st, bad); return bad || il || st;
}
static int box(void)
{
    static const struct { const char *n; int w, b; } P[] = {{"tracks", 15, B_HOME}, {"lanes", 6, B_HOME}, {"dots", 16, B_HOME}, {"seq", 6, B_SEQ}, {"env", 6, B_ENV}, {"fx", 6, B_FX}, {"lfo", 6, B_LFO}, {"edit", 6, B_EDIT}};
    static uint16_t a[240 * 240]; uint32_t k, i, bad = 0;
    ui_power_on(); frame(); piece(1); pcm = malloc(64); song.master_q12 = 4096;
    for (k = 0; k < sizeof P / sizeof P[0]; k++) {
        uint32_t n = 0; song.g[G_WORLD] = (int16_t)P[k].w; song.sel = 1; press(B_HOME); run(10, 0); if (P[k].b != B_HOME) press((uint32_t)P[k].b); run(30, 0);
        btn_down(B_OCTUP); run(4, 0); turn(EN_PRESET, 1); run(10, 0); btn_up(B_OCTUP);
        { uint32_t j; for (j = 0; j < 400; j++) { run(1, 0); } }
        memcpy(a, host_screen, sizeof a); ui.force = 1; ui.msg_t = 0; ui_draw(); lcd_sync();
        for (i = 0; i < 240u * 240u; i++) { uint32_t x = i % 240u, y = i / 240u; if (x >= 16 && x < 224 && y >= 94 && y < 146 && a[i] != host_screen[i]) n++; }
        printf("%-7s %5u pixels differ in the box's place\n", P[k].n, n); bad += n > 1200;
    }
    return bad != 0;
}
int main(int c, char **v) { return c > 1 && atoi(v[1]) ? pages((uint32_t)atoi(v[1])) : box(); }
