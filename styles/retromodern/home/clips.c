/* SPDX-License-Identifier: GPL-3.0-only */
/* The home page's sounds and moving screens, played by the firmware itself (home/make_media.sh builds and runs it):
 *   clips song DIR PIECE VISUAL          8 bars, then the last notes ring out: a.wav, f_NNN.ppm (one every 5 * 22 blocks)
 *   clips vis DIR VISUAL                 the dancey piece's last 4 bars, for one visual
 *   clips fx FILE EFFECT                 a loop of 4 bars, the effect on every track (0: none), at the amount a new song starts with
 *   clips play DIR SONG LEVELS TRACKS PICTURES   a song of songs.py: LEVELS "104,104,104,104", TRACKS a mask, PICTURES 1: the screen too
 *   clips one FILE SOUND PHRASE          a sound of the bank on its own: 0 chords, 1 a tune, 2 a quick line, 3 a bass, 4 a beat */
#define SHOTS_NO_MAIN 1
#include "../look/shots.c"
#define BLK (22u * CTL)
static void frames_(const char *d, int nf) { int f; char nm[400]; for (f = 0; f < nf; f++) { run(5, 1); snprintf(nm, sizeof nm, "f_%03d", f); screen_save(d, nm); } }
static void clean_(void) { trk[1].p[P_E0 + TP_AIR] = 0; }          /* OLD STRINGS without the breath of their tape: a hiss on a page that starts quietly */
static void retune(uint32_t k, const char *nm) { if (!sound(k, nm)) { fprintf(stderr, "no sound %s\n", nm); exit(1); } }
static void clear_(uint32_t k, uint32_t n) { uint32_t s; trk[k].p[P_SLEN] = (int16_t)n; for (s = 0; s < 128u; s++) step_clear(&trk[k].step[s]), trk[k].step[s].time = ST_REST; }
static int one(const char *file, const char *nm, int ph)
{
    static const uint8_t C[2][4] = {{57, 60, 64, 71}, {53, 57, 60, 67}};
    static const uint8_t T[][3] = {{0,76,3},{3,79,3},{6,76,2},{8,74,2},{10,72,4},{14,71,2},{16,72,3},{19,76,3},{22,72,2},{24,69,7}};
    static const uint8_t A[16] = {0, 1, 2, 3, 2, 1, 2, 3, 0, 2, 1, 3, 2, 3, 1, 2};
    static const uint8_t B[][3] = {{0,33,3},{3,33,1},{6,45,2},{8,33,2},{11,40,1},{12,43,2},{14,45,2},{16,29,3},{19,29,1},{22,41,2},{24,29,2},{27,36,1},{28,40,3}};
    static const uint8_t D[32] = {1,8,8,8,2,8,8,1,8,8,1,8,2,8,32,8,1,8,8,1,2,8,8,8,1,8,1,8,2,8,16,2};
    uint32_t s, i, k; uint8_t n;
    for (k = 0; k < 4u; k++) clear_(k, 32);
    retune(0, nm); song.g[G_BPM] = 104;
    for (s = 0; s < 32u; s++) switch (ph) {
        case 0: if (s % 16u == 0) note_at(&trk[0], s, C[s / 16u], 4, 15, 96); break;
        case 2: n = (uint8_t)(C[s / 16u][A[s & 15u]] + 12 + ((s & 15u) >= 8u && A[s & 15u] == 3 ? 12 : 0)); note_at(&trk[0], s, &n, 1, 1, s & 3u ? 84 : 104); break;
        case 4: for (i = 0; i < 8u; i++) if (D[s] >> i & 1u) grid_hit(&trk[0], s, i, 1); break;
        default: break; }
    if (ph == 1) for (i = 0; i < sizeof T / 3u; i++) note_at(&trk[0], T[i][0], &T[i][1], 1, T[i][2], 100);
    if (ph == 3) for (i = 0; i < sizeof B / 3u; i++) note_at(&trk[0], B[i][0], &B[i][1], 1, B[i][2], 104);
    song.sel = 0; press(B_HOME); run(200, 0); press(B_PLAY); run((uint32_t)(32. * 15. / 104. * FS / BLK) - 2u, 1); press(B_PLAY); run((uint32_t)(1.6 * FS / BLK), 1);
    wavf(file); return 0;
}
static int fxloop(const char *file, int e)          /* two passes: the first fills the tails and is thrown away, the second loops */
{
    uint32_t k, s; const uint32_t len = 64u * 15u * FS / 96u;
    if (!piece(0)) return 1;
    clean_(); retune(0, "WOOL BASS"); retune(3, "DEAD ROOM");
    for (k = 0; k < 4u; k++) { for (s = 0; s < 64u; s++) trk[k].step[s] = trk[k].step[s + 64u]; trk[k].p[P_SLEN] = 64; trk[k].p[P_SLCR] = (int16_t)e; trk[k].p[P_SLDEPTH] = STYLE_EFFECT_AMOUNT; trk[k].p[P_SLRATE] = 0; }
    trk[0].p[P_LEVEL] = (int16_t)(trk[0].p[P_LEVEL] * 7 / 10); trk[3].p[P_LEVEL] = (int16_t)(trk[3].p[P_LEVEL] * 6 / 10);
    song.g[G_BPM] = 96; press(B_HOME); run(200, 0); press(B_PLAY); run(len / BLK, 0); run(len / BLK + 60u, 1);
    wavf(file); return 0;
}
static int play(const char *d, const char *file, const char *lv, int mask, int pics)
{
    static const struct { const char *n; int p; } P[] = {{"SLCR", P_SLCR}, {"SLDEPTH", P_SLDEPTH}, {"ITYPE", P_ITYPE}, {"IA", P_IA}, {"IB", P_IB}, {"IC", P_IC}, {"IMIX", P_IMIX},
        {"CHOR", P_CHOR}, {"DLY", P_DLY}, {"REV", P_REV}, {"PAN", P_PAN}, {"GLIDE", P_GLIDE}, {"VOICE", P_VOICE}};
    FILE *f = fopen(file, "r"); char ln[200], nm[400], w[40]; int a, b, e, st, m, ve, n, len = 0, L[4], q[4]; uint32_t k, i; double sec; int bars = 0, ns = 0;
    static uint8_t rec[OWS_MAX]; uint32_t rn; char title[PROJ_NAME_LEN + 1] = "";
    if (!f || sscanf(lv, "%d,%d,%d,%d", L, L + 1, L + 2, L + 3) != 4) return 1;
    while (fgets(ln, sizeof ln, f)) switch (ln[0]) {
        case 'R': { FILE *g; snprintf(nm, sizeof nm, "%s.in", d); g = fopen(nm, "rb"); if (!g) return 3;      /* a song made elsewhere: DIR.in */
            rn = (uint32_t)fread(rec, 1, sizeof rec, g); fclose(g); if (ows_restore(rec, rn)) return 3; break; }
        case 'E': if (sscanf(ln + 2, "%d", &len) != 1) return 2;                                            /* longer: the new steps empty */
            for (k = 0; k < 4u; k++) { for (i = (uint32_t)trk[k].p[P_SLEN]; i < (uint32_t)len; i++) step_clear(&trk[k].step[i]), trk[k].step[i].time = ST_REST; trk[k].p[P_SLEN] = (int16_t)len; }
            break;
        case 'X': if (sscanf(ln + 2, "%d %d %d %d", &a, &b, &e, &n) != 4) return 2;                         /* steps copied: track, to, from, how many */
            for (i = 0; i < (uint32_t)n; i++) trk[a].step[b + (int)i] = trk[a].step[e + (int)i];
            break;
        case 'A': if (sscanf(ln + 2, "%d %d %d %d", &a, &b, &e, &n) != 4) return 2;                         /* a section (start, bars, name), and it plays next (mute) */
            arr.sec[ns].start = (uint8_t)a; arr.sec[ns].len = (uint8_t)b; arr.sec[ns].name = (uint8_t)e;
            arr.row[ns].sec = (uint8_t)ns; arr.row[ns].rep = 1; arr.row[ns].mute = (uint8_t)n; ns++; bars += b; arr.nrow = (uint8_t)ns; arr.end = ARR_STOP; arr.mode = ARR_SONG; break;
        case 'T': ln[strlen(ln) - 1] = 0; snprintf(title, sizeof title, "%s", ln + 2); break;
        case 'B': if (sscanf(ln + 2, "%d %d %d %d", &a, &b, &e, &len) != 4) return 2;
            song.g[G_BPM] = (int16_t)a; song.g[G_SWING] = (int16_t)b; song.g[G_WORLD] = (int16_t)e;
            for (k = 0; k < 4u; k++) for (i = 0; i < (uint32_t)len; i++) step_clear(&trk[k].step[i]), trk[k].step[i].time = ST_REST;
            break;
        case 'S': ln[strlen(ln) - 1] = 0; k = (uint32_t)(ln[2] - '0'); retune(k, ln + 4); if (L[k]) trk[k].p[P_LEVEL] = (int16_t)L[k]; trk[k].p[P_SLEN] = (int16_t)len; break;
        case 'P': if (sscanf(ln + 2, "%d %39s %d", &a, w, &b) != 3) return 2;
            for (i = 0; i < sizeof P / sizeof P[0] && !str_eq(P[i].n, w); i++) ;
            if (i == sizeof P / sizeof P[0]) return 2;
            trk[a].p[P[i].p] = (int16_t)b; break;
        case 'N': { uint8_t nn[4]; n = sscanf(ln + 2, "%d %d %d %d %d %d %d %d %d", &a, &st, &b, &ve, &e, q, q + 1, q + 2, q + 3) - 5;
            if (n < 1) return 2;
            if (!(mask >> a & 1)) break;
            for (i = 0; i < (uint32_t)n; i++) nn[i] = (uint8_t)q[i];
            note_at(&trk[a], (uint32_t)st, nn, (uint32_t)n, (uint32_t)b, (uint32_t)ve); trk[a].step[st].flags = (uint8_t)e; break; }
        case 'H': if (sscanf(ln + 2, "%d %d %d %d %d", &a, &st, &m, &ve, &e) != 5) return 2;
            if (!(mask >> a & 1)) break;
            for (i = 0; i < 8u; i++) if (m >> i & 1) grid_hit(&trk[a], (uint32_t)st, i, 1);
            trk[a].step[st].vel = (uint8_t)ve; trk[a].step[st].flags = (uint8_t)e; break;
        default: break; }
    fclose(f);
    if (bars) len = bars * 16;
    if (mask == 15) { rn = ows_capture(rec, sizeof rec); memset(rec + 8, 0, PROJ_NAME_LEN); memcpy(rec + 8, title, strlen(title)); snprintf(nm, sizeof nm, "%s.out", d); f = fopen(nm, "wb"); fwrite(rec, 1, rn, f); fclose(f); }
    sec = len * 15. / song.g[G_BPM] - 24. / song.g[G_BPM];
    song.sel = 2; press(B_HOME); run(200, 0); press(B_PLAY); run(1, 0); n = (int)(sec * FS / BLK / 5.);
    if (pics) frames_(d, n); else run((uint32_t)n * 5u, 1);
    press(B_PLAY); for (i = 0; i < 25u; i++) { run(5, 1); if (pics) snprintf(nm, sizeof nm, "g_%03u", i), screen_save(d, nm); }
    snprintf(nm, sizeof nm, "%s/a%d.wav", d, mask); wavf(nm); return 0;
}
int main(int c, char **v)
{
    char nm[400]; int q;
    ui_power_on(); frame(); song.master_q12 = 4096; song.sel = 2; pcm = malloc(sizeof(float) * 2u * 44100u * 60u);
    if (c > 4 && str_eq(v[1], "one")) return one(v[2], v[3], atoi(v[4]));
    if (c > 3 && str_eq(v[1], "fx")) return fxloop(v[2], atoi(v[3]));
    if (c > 6 && str_eq(v[1], "play")) return play(v[2], v[3], v[4], atoi(v[5]), atoi(v[6]));
    q = str_eq(v[1], "vis") ? 2 : atoi(v[3]);
    if (!piece(q)) return 1;
    if (q == 0) clean_(), trk[2].p[P_SLCR] = 1;                 /* the quiet one: its piano on an old record */
    song.g[G_WORLD] = (int16_t)atoi(v[c - 1]);
    press(B_HOME); run(200, 0); press(B_PLAY); run(3, 0);
    { double bar = 240. / PC_[q].bpm * FS / BLK; if (str_eq(v[1], "vis")) run((uint32_t)(bar * 4), 0), frames_(v[2], (int)(bar * 4 / 5)); else frames_(v[2], (int)(bar * 8 / 5)); }
    if (str_eq(v[1], "song")) { press(B_PLAY); { int f; for (f = 0; f < 30; f++) { run(5, 1); snprintf(nm, sizeof nm, "g_%03d", f); screen_save(v[2], nm); } } }
    snprintf(nm, sizeof nm, "%s/a.wav", v[2]); wavf(nm); return 0;
}
