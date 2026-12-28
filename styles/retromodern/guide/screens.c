/* SPDX-License-Identifier: GPL-3.0-only */
/* The manual's screen pictures (screens.sh), from the firmware itself: look/shots.c with the pages the manual needs added (MAN).
 * RetroModern's look as pictures (ALL=1 DIR VISUAL stills: every page), clips with sound (SONG=1..3 DIR VISUAL), a walk through the pages
 * (WALK=1) and the start-up (INTRO=1). VISUAL: the song's number, 15 6 9 16 24 25. look/shots.sh builds it */
#define ZZ_EBM_NO_MAIN 1
#include "zz_ebm.c"
static void raw_save(const char *dir, const char *name)
{
    char path[512];
    uint32_t i;
    FILE *f;
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    f = fopen(path, "wb");
    if (!f) return;
    ui.msg_t = 0; ui.hot_t = 0; ui.force = 1;
    song.batt_raw = 700;                          /* (Hyperlands, Dec 19: a full battery in the pictures; the host has none) */
    fprintf(f, "P6\n240 240\n255\n");
    for (i = 0; i < 240u * 240u; i++) {
        uint16_t c = swap16(host_screen[i]);           /* canvas stores panel-order RGB565 */
        uint8_t b[3] = {(uint8_t)((c >> 11) * 255u / 31u), (uint8_t)(((c >> 5) & 63u) * 255u / 63u), (uint8_t)((c & 31u) * 255u / 31u)};
        fwrite(b, 1, 3, f);
    }
    fclose(f);
}
static float *pcm; static uint32_t pn;
static void wavf(const char *p) { FILE *f = fopen(p, "wb"); uint32_t sr = FS, br = FS * 8u, ds = pn * 4u, rs = 36u + ds, s = 16; uint16_t ch = 2, ba = 8, bp = 32, fm = 3;
 fwrite("RIFF",1,4,f);fwrite(&rs,4,1,f);fwrite("WAVEfmt ",1,8,f);fwrite(&s,4,1,f);fwrite(&fm,2,1,f);fwrite(&ch,2,1,f);fwrite(&sr,4,1,f);fwrite(&br,4,1,f);fwrite(&ba,2,1,f);fwrite(&bp,2,1,f);fwrite("data",1,4,f);fwrite(&ds,4,1,f);fwrite(pcm,4,pn,f);fclose(f); }
static void run(uint32_t n, int rec) { static int32_t o[2u * CTL]; uint32_t i, b, j; for (i = 0; i < n; i++) { for (b = 0; b < 22u; b++) { memset(o, 0, sizeof o); mix_block(o, CTL); if (rec) for (j = 0; j < 2u * CTL; j++) pcm[pn++] = o[j] / 65536.f; } frame(); } }
/* three pieces of our own, 8 bars each, that build: SONG=1 intimate, 2 orchestral, 3 dancey */
typedef struct { const char *snd[4]; int bpm; uint8_t ch[4][4], root[4]; int in[4]; } piece_t;     /* in: the bar each track comes in */
static const piece_t PC_[3] = {
    {{"SLEEPY BASS", "OLD STRINGS", "QUIET FELT", "CLICKS"}, 82, {{57,60,64,65},{58,62,65,69},{57,60,65,67},{55,60,62,64}}, {38,46,41,40}, {2,0,0,4}},
    {{"FULL BASS", "STRINGS & BRASS", "TUBULAR BELL", "BIG ROOM"}, 74, {{60,64,67,72},{59,64,67,71},{60,65,69,72},{60,65,68,74}}, {36,40,41,41}, {2,0,0,4}},
    {{"PICKED BASS", "SLOW PHASER", "VELVET GLIDE", "DEAD ROOM"}, 116, {{60,64,67,71},{60,64,66,69},{57,60,64,69},{59,62,67,71}}, {45,38,41,40}, {2,0,4,0}}};
static const uint8_t TU_[3][40][3] = {
    {{2,81,2},{4,79,2},{6,77,4},{12,76,4},{18,77,2},{20,76,2},{22,74,6},{30,72,2},{32,72,4},{36,77,2},{38,79,2},{40,81,6},{48,79,6},{56,76,2},{58,74,2},{60,72,4},
     {66,81,2},{68,84,2},{70,81,4},{76,79,4},{82,81,2},{84,79,2},{86,77,6},{94,76,2},{96,77,4},{100,81,2},{102,84,2},{104,86,6},{112,84,6},{120,81,2},{122,79,2},{124,77,4}},
    {{0,79,6},{8,76,4},{12,79,4},{16,83,8},{26,79,6},{32,84,6},{40,81,4},{44,84,4},{48,80,10},{60,79,4},{64,84,6},{72,79,4},{76,84,4},{80,86,8},{90,83,6},{96,88,6},{104,84,4},{108,81,4},{112,80,6},{120,84,8}},
    {{64,76,3},{67,79,3},{70,81,6},{78,83,2},{80,81,4},{84,78,4},{88,76,6},{96,76,3},{99,79,3},{102,84,6},{110,83,2},{112,83,6},{118,79,2},{120,76,8}}};
static int piece(int q)
{
    const piece_t *c = &PC_[q]; uint32_t k, b, s, i;
    for (k = 0; k < 4u; k++) { if (!sound(k, c->snd[k])) return 0; trk[k].p[P_SLEN] = 128; for (s = 0; s < 128u; s++) step_clear(&trk[k].step[s]), trk[k].step[s].time = ST_REST; }
    for (i = 0; i < 40u && TU_[q][i][1]; i++) note_at(&trk[2], TU_[q][i][0], &TU_[q][i][1], 1, TU_[q][i][2], TU_[q][i][0] < 64 ? 88 : 108);
    for (b = 0; b < 8u; b++) { uint32_t o = b * 16u; uint8_t n;
        note_at(&trk[1], o, c->ch[b & 3u], 4, q == 2 ? 14 : 15, b < 4u ? 74 : 100);
        if ((int)b >= c->in[0]) { static const uint8_t B[3][9][3] = {{{0,0,6},{7,0,3},{10,7,2},{12,0,4}}, {{0,0,6},{6,0,2},{8,0,4},{12,12,2},{14,7,2}}, {{0,0,2},{3,0,1},{4,12,1},{6,7,1},{7,12,2},{10,0,1},{11,10,1},{12,12,2},{14,7,2}}}; for (i = 0; i < 9u && (i == 0 || B[q][i][2]); i++) if (B[q][i][2]) n = (uint8_t)(c->root[b & 3u] + B[q][i][1]), note_at(&trk[0], o + B[q][i][0], &n, 1, B[q][i][2], i ? 92 : 108); }
        if ((int)b >= c->in[3]) for (s = 0; s < 16u; s++) { uint32_t m = 0;
            if (q == 0) { static const uint8_t D[2][16] = {{1,0,8,8,2,32,8,1,0,8,1,8,2,64,8,0},{1,0,8,0,2,8,8,1,64,8,0,1,2,8,40,8}}; m = D[b & 1u][s]; }
            else if (q == 1) { static const uint8_t D[2][16] = {{1,0,8,0,8,0,1,0,2,0,9,0,8,0,8,1},{1,0,8,0,8,0,1,0,2,0,9,0,8,64,64,32}}; m = D[b & 1u][s]; if (s == 0 && (b == 4u || b == 6u)) m |= 128; if (b == 7u && s > 7u) m = s < 11u ? 66 : s < 14u ? 34 : 35; }
            else { static const uint8_t D[16] = {1,8,16,8,11,8,16,8,1,8,16,8,11,8,16,8}; m = D[s]; if ((b & 3u) == 3u && s > 13u) m |= 2; }
            for (i = 0; i < 8u; i++) if (m >> i & 1u) grid_hit(&trk[3], o + s, i, 1); } }
    if (q < 2) trk[0].p[P_LEVEL] = (int16_t)(trk[0].p[P_LEVEL] * 7 / 10);     /* BASSCUT */
    song.g[G_BPM] = (int16_t)c->bpm; return 1;
}
int main(int c, char **v)
{
    static const uint8_t CH[4][4] = {{60, 64, 67, 71}, {59, 64, 67, 74}, {57, 60, 65, 69}, {59, 62, 67, 71}}, RT[4] = {36, 40, 41, 43};
    static const uint8_t ML[][3] = {{0,79,2},{3,76,1},{4,72,2},{6,74,2},{10,76,3},{14,74,2},{16,79,2},{19,76,1},{20,71,2},{22,74,4},{28,83,2},{30,81,2},{32,84,2},{35,81,1},{36,77,2},{38,79,2},{42,81,4},{48,79,2},{51,74,1},{52,71,2},{54,74,2},{58,79,2},{60,81,2},{62,83,2}};
    uint32_t s, k, f; const char *d = v[1]; char nm[400];
    ui_power_on(); frame();
    for (k = 0; k < 4u; k++) { trk[k].p[P_SLEN] = 64; for (s = 0; s < 64u; s++) step_clear(&trk[k].step[s]), trk[k].step[s].time = ST_REST; }
    if (!sound(0, "WOOL BASS") || !sound(1, "TAPE STRINGS") || !sound(2, getenv("LEAD") ? getenv("LEAD") : "PAPER HARP") || !sound(3, "BIG ROOM")) return 1;
    for (k = 0; k < 4u; k++) { static const uint8_t B[][3] = {{0,0,3},{3,0,1},{6,12,2},{8,0,3},{11,7,1},{14,12,2}}; uint8_t n; uint32_t q;
        for (q = 0; q < 6u; q++) n = (uint8_t)(RT[k] + B[q][1]), note_at(&trk[0], k * 16u + B[q][0], &n, 1, B[q][2], 105);
        note_at(&trk[1], k * 16u, CH[k], 4, 15, 85); }
    for (s = 0; s < sizeof ML / 3; s++) note_at(&trk[2], ML[s][0], &ML[s][1], 1, ML[s][2], 105);
    for (s = 0; s < 64u; s++) { uint32_t b = s % 16u; if (b == 0 || b == 7 || b == 10) grid_hit(&trk[3], s, LK, 1); if (b == 4 || b == 12) grid_hit(&trk[3], s, 1, 1); if (b % 2u == 0) grid_hit(&trk[3], s, 3, 1); }
    song.g[G_BPM] = 100; song.master_q12 = 4096; song.sel = 2; pcm = malloc(sizeof(float) * 2u * 44100u * 30u);
    int nf = 120; if (getenv("SONG")) { int q = atoi(getenv("SONG")) - 1; if (!piece(q)) return 1; nf = (int)(128 * 15000.0 / PC_[q].bpm / 79.8186 + 0.5); }
    if (getenv("DRUMS")) {                                   /* 1: a beat and nothing else; 2: then the chords, the bass and the tune join, two bars apart */
        static const uint32_t IN[3] = {64, 32, 96}; int m = atoi(getenv("DRUMS"));
        if (!sound(3, "PAPER")) return 1; trk[3].p[P_LEVEL] = (int16_t)(trk[3].p[P_LEVEL] * 6 / 10);
        for (s = 0; s < 32u; s++) trk[3].step[s] = trk[3].step[64u + s], trk[3].step[32u + s] = trk[3].step[64u + s];
        for (k = 0; k < 3u; k++) for (s = 0; s < 128u; s++) if (m == 1 || s < IN[k]) step_clear(&trk[k].step[s]), trk[k].step[s].time = ST_REST;
        if (m == 1) nf = nf / 2; }
song.g[G_WORLD] = (int16_t)(c > 2 ? atoi(v[2]) : 6);
    if (getenv("FXN")) trk[2].p[P_SLCR] = (int16_t)atoi(getenv("FXN"));
    if (!getenv("SONG")) { press(B_PLAY); press(B_HOME); run(600, 0); } else { press(B_HOME); run(200, 0); press(B_PLAY); run(3, 0); }
    { extern int printf(const char *, ...); const char *q = getenv("SONG"); if (q) for (k = 0; k < 4u; k++) fprintf(stderr, "trk %u cat %d\n", k, (int)ow_layer(ow_trk_cat(&trk[k]))); }
    if (getenv("INTRO")) { int q; for (q = 0; q < 52; q++) { in_frame((float)(q * 40)); snprintf(nm, sizeof nm, "f_%03d", q); raw_save(d, nm); } return 0; }
    if (getenv("ALL") || getenv("WALK")) {                  /* a song with things going on: sections, a chorus, a sweep, an arpeggio */
        static const uint8_t SN[4] = {1, 2, 3, 4}; int q;
        for (q = 0; q < 4; q++) { arr.sec[q].start = (uint8_t)(q * 2); arr.sec[q].len = 2; arr.sec[q].name = SN[q]; }
        arr.nrow = 7; for (q = 0; q < 7; q++) { static const uint8_t R[7] = {0, 1, 2, 1, 2, 3, 2}; arr.row[q].sec = R[q]; arr.row[q].rep = q == 6 ? 2 : 1; } arr.row[3].mute = 8; arr.row[4].flags = ARR_FFILL; arr.mode = ARR_SEQ;
        trk[1].p[P_CHOR] = 70; trk[1].p[P_DLY] = 90; trk[1].p[P_REV] = 80; trk[2].p[P_LRATE] = 36; trk[2].p[P_LWAVE] = 0; trk[2].p[OP_LD[1]] = 44;
        if (getenv("SOLO1")) trk[0].p[P_AMODE] = 1;
    }
    if (getenv("WORDS")) { trk[2].p[P_SLCR] = 3; press(B_HOME); run(1200, 0); screen_save(d, "home"); btn_down(B_FX); run(60, 0); btn_up(B_FX); run(4, 0); turn(EN_K1, 4); run(10, 0); screen_save(d, "fxsetup"); press(B_FX); press(B_HOME); btn_down(B_SEQ); run(60, 0); screen_save(d, "song"); btn_up(B_SEQ); return 0; }
    if (getenv("WALK")) {                                   /* the pages one after another, a few seconds each */
        static const struct { int b, t, n; } K[] = {{0, 2, 32}, {B_SEQ, 2, 32}, {B_SEQ, 3, 32}, {B_EDIT, 1, 32}, {B_ENV, 1, 30}, {-3, 1, 36}, {B_LFO, 2, 32}, {-1, 0, 36}, {-2, 2, 24}, {0, 2, 26}};
        uint32_t w, g = 0; int nn;
        run(1660, 0);
        for (w = 0; w < sizeof K / sizeof K[0]; w++) {
            song.sel = (uint8_t)K[w].t; if (K[w].b > 0) { run(4, 0); press((uint32_t)K[w].b); } else if (K[w].b == 0) press(B_HOME); else if (K[w].b == -3) { run(4, 0); press(B_FX); } else if (K[w].b == -1) { trk[0].p[P_AMODE] = 1; trk[0].p[P_AOCT] = 2; ow_pg_open(OP_ARP); } else { trk[0].p[P_AMODE] = 0; press(B_HOME); btn_down(B_SEQ); run(48, 0); btn_up(B_SEQ); }
            if (K[w].b == B_SEQ) { ow.sel = -1; ow.wr = 0; }
            for (nn = 0; nn < K[w].n; nn++) { if (ow.sel >= 0 && 0) ow.sel = -1; if (K[w].b == B_SEQ) ow.bar = (uint8_t)(TSEL->seq_idx / 16u); run(5, 1); snprintf(nm, sizeof nm, "f_%03u", g++); screen_save(d, nm); }
        }
        snprintf(nm, sizeof nm, "%s/a.wav", d); wavf(nm); return 0;
    }
    if (getenv("ONE")) { screen_save(d, getenv("ONE")); return 0; }
    if (c > 3) {                                            /* stills: HOME, SEQ, EDIT, ENV, FX, drums, the song view */
        static const struct { const char *n; int b; int t; } P[] = {{"home", B_HOME, 2}, {"seq", B_SEQ, 2}, {"edit", B_EDIT, 2}, {"env", B_ENV, 1}, {"fx", B_FX, 1}, {"lfo", B_LFO, 2}, {"arp", B_ARP, 0}, {"drums", B_SEQ, 3}, {"save", B_SAVE, 2}};
        if (getenv("ALL")) run(1700, 0);
        for (k = 0; k < sizeof P / sizeof P[0]; k++) { press(B_HOME); trk[0].p[P_AMODE] = P[k].b == B_ARP; trk[0].p[P_AOCT] = 2; song.sel = (uint8_t)P[k].t; run(10, 0); if (P[k].b != B_HOME) press(P[k].b); run(40, 0); screen_save(d, P[k].n); }
        press(B_HOME); btn_down(B_SEQ); run(60, 0); screen_save(d, "song"); btn_up(B_SEQ);
        if (getenv("ALL")) {
        btn_down(B_SEQ); run(60, 0); btn_up(B_SEQ); run(4, 0); turn(EN_SELECT, 1); run(20, 0); screen_save(d, "sections"); turn(EN_SELECT, 1); run(6, 0); turn(EN_K1, 2); run(20, 0); screen_save(d, "arrange");
        press(B_HOME); run(10, 0); btn_down(B_HOME); run(60, 0); screen_save(d, "perform"); btn_up(B_HOME); press(B_HOME); run(10, 0);
        btn_down(B_FX); run(60, 0); screen_save(d, "fxsetup"); btn_up(B_FX); run(4, 0); press(B_FX); run(4, 0); press(B_HOME); run(10, 0);
        song.sel = 1; ow_pg_open(OP_CHORD); press(B_PLAY); run(60, 0); trk[1].p[P_CHRD] = 1; trk[1].p[P_SCALE] = 2; key_down(9); run(30, 0); screen_save(d, "chord"); key_up(9); trk[1].p[P_CHRD] = 0; trk[1].p[P_SCALE] = 0; press(B_PLAY); run(60, 0); press(B_HOME);
        song.sel = 0; ow_pg_open(OP_FENV); run(60, 0); screen_save(d, "filter"); ow_pg_open(OP_EDIT); run(60, 0); screen_save(d, "edit0"); press(B_HOME); song.sel = 1;
        press(B_GLO); run(4, 0); press(B_GLO); run(4, 0); turn(EN_K1, 1); run(20, 0); screen_save(d, "glo"); press(B_HOME); run(4, 0); press(B_GLO); run(20, 0); screen_save(d, "guide"); press(B_HOME); run(10, 0);
        turn(EN_PRESET, 1); run(4, 0); screen_save(d, "presets"); turn(EN_PRESET, -1); run(120, 0);
        for (k = 2; k < OW_GLO_N; k++) {                    /* every page of GLO, the pop-ups */
            press(B_GLO); run(4, 0); press(B_GLO); run(4, 0); ow.glo_pg = (uint8_t)k; ui.force = 1; run(20, 0); snprintf(nm, sizeof nm, "glo%u", k); screen_save(d, nm); press(B_HOME); run(4, 0);
        }
        btn_down(B_OCTUP); run(4, 0); turn(EN_PRESET, 1); run(10, 0); screen_save(d, "bank"); btn_up(B_OCTUP); run(300, 0);
        ui_message("STOP SONG FIRST"); run(6, 0); screen_save(d, "toast"); run(300, 0);
        press(B_PLAY); run(60, 0);
        for (k = 0; k < 3; k++) { static const uint8_t C[3] = {CF_CLEAR_ALL, CF_LOAD_PROJ, CF_LEARN_CLEAR}; confirm_open(C[k], 1); run(6, 0); snprintf(nm, sizeof nm, "ask%u", k); screen_save(d, nm); ui.confirm = 0; ui.force = 1; run(6, 0); }
        cin_total = 4; cin_left = 3; ui.force = 1; ui_draw(); lcd_sync(); screen_save(d, "countin"); cin_left = 0; run(6, 0);
        ui.uboot = 1; ui.force = 1; ui_draw(); lcd_sync(); screen_save(d, "update"); ui.uboot = 0; ui.force = 1; run(6, 0);
        /* the manual's own: a tidy song view, a stopped SAVE, REC's page, NOTES, LFO MOTION, DRUM FX, a drum's ENV, the RETROFI pick, one hit chosen */
        press(B_HOME); run(20, 0); if (song.playing) press(B_PLAY); run(40, 0);
        song.sel = 2; btn_down(B_SAVE); run(60, 0); btn_up(B_SAVE); run(10, 0); screen_save(d, "m_save"); press(B_HOME); run(20, 0);
        song.sel = 1; press(B_SEQ); run(10, 0); btn_down(B_REC); run(60, 0); btn_up(B_REC); run(4, 0); turn(EN_K4, 1); run(20, 0); screen_save(d, "m_rec"); press(B_REC); press(B_HOME); run(200, 0);
        song.sel = 1; ow_pg_open(OP_LFO2); run(60, 0); screen_save(d, "m_lfo2"); ow_pg_open(OP_NOTES); turn(EN_K1, 2); turn(EN_K3, 30); run(60, 0); screen_save(d, "m_notes"); press(B_HOME); run(20, 0);
        song.sel = 3; press(B_FX); run(10, 0); press(B_FX); run(10, 0); key_down(2); run(10, 0); key_up(2); for (k = 0; k < 24; k++) turn(EN_K3, 2), run(1, 0); run(300, 0); screen_save(d, "m_dfx"); press(B_HOME); run(20, 0);
        press(B_ENV); run(10, 0); key_down(2); run(10, 0); key_up(2); run(200, 0); screen_save(d, "m_denv"); press(B_EDIT); run(200, 0); screen_save(d, "m_dedit"); press(B_HOME); run(20, 0);
        press(B_SEQ); run(300, 0); screen_save(d, "m_drums"); press(B_HOME); run(20, 0);
        song.sel = 2; press(B_SEQ); run(10, 0); { uint32_t b, n, i, best = 0, bn = 0; for (b = 0; b < 8u; b++) { for (n = i = 0; i < 16u; i++) n += trk[2].step[b * 16u + i].time == ST_NOTE; if (n > bn) bn = n, best = b; } for (b = 0; b < best; b++) turn(EN_K1, 1), run(2, 0); for (i = 0; i < 15u && trk[2].step[best * 16u + i].time != ST_NOTE; i++) turn(EN_K2, 1), run(2, 0); } run(300, 0); screen_save(d, "m_seq"); press(B_HOME); run(20, 0);
        song.sel = 2; press(B_PLAY); run(400, 0); turn(EN_ALGO, 1); run(4, 0); screen_save(d, "m_algo"); run(300, 0);
        turn(EN_PRESET, 1); run(4, 0); screen_save(d, "m_preset"); run(300, 0);
        ow.glo_pg = 0; ow_gd = 0; press(B_GLO); ow.glo_pg = 0; ow_gd = 0; ui.force = 1; run(20, 0); screen_save(d, "m_guide"); press(B_HOME); run(10, 0);
        press(B_PLAY); run(40, 0); btn_down(B_SEQ); run(60, 0); btn_up(B_SEQ); run(4, 0); for (k = 0; k < 2; k++) turn(EN_K1, 1), run(12, 0); run(200, 0); screen_save(d, "m_beat");
        }
        return 0;
    }
    if (getenv("LISTX")) { ow.mute = 8; ow_quiet = 8; ow_qbase = 8; trk[0].p[P_AMODE] = 1; trk[1].p[P_SLCR] = 2; }
    if (getenv("REST")) {                                    /* nothing playing */
        if (song.playing) press(B_PLAY); run(900, 0); press(B_HOME); run(40, 0);
        for (f = 0; f < 150u; f++) { run(5, 1); snprintf(nm, sizeof nm, "f_%03u", f); screen_save(d, nm); }
        snprintf(nm, sizeof nm, "%s/a.wav", d); wavf(nm); return 0; }
    if (getenv("LIVE")) {                                    /* the keys played by hand: LIVE=1 stopped, 2 over the song */
        static const uint8_t K[][4] = {{4,3,7,0},{9,8,12,0},{14,13,17,0},{18,18,26,0},{21,27,30,0},{16,30,38,0},{4,42,58,0},{8,42,58,0},{11,42,58,0},{15,42,58,0},{23,46,49,0},{25,50,60,0},{2,66,69,3},{4,70,72,3},{0,74,77,3},{2,78,80,3},{0,80,82,3},{6,84,86,3},{0,88,90,3},{2,92,94,3},{10,96,98,3},{1,100,116,0},{6,103,118,0},{10,106,120,0},{13,109,122,0},{20,112,124,0}};
        if (atoi(getenv("LIVE")) == 1 && song.playing) press(B_PLAY), run(400, 0);
        if (atoi(getenv("LIVE")) == 1) { press(B_HOME); run(20, 0); }
        nf = 140;
        for (f = 0; f < (uint32_t)nf; f++) {
            for (k = 0; k < sizeof K / 4; k++) { if (K[k][1] == f) { if (K[k][3] != song.sel || !f) song.sel = K[k][3] ? 3 : 2, run(1, 1); key_down(K[k][0]); } if (K[k][2] == f) key_up(K[k][0]); }
            run(5, 1); snprintf(nm, sizeof nm, "f_%03u", f); screen_save(d, nm);
        }
        snprintf(nm, sizeof nm, "%s/a.wav", d); wavf(nm); return 0;
    }
    for (f = 0; f < (uint32_t)nf; f++) { if (OW_HOMEOFF()) song.sel = (uint8_t)((f * 4u / (uint32_t)nf + 2u) & 3u);     /* LISTSEL: each track in turn */
        run(5, 1); snprintf(nm, sizeof nm, "f_%03u", f); screen_save(d, nm); }
    snprintf(nm, sizeof nm, "%s/a.wav", d); wavf(nm);
    return 0;
}
