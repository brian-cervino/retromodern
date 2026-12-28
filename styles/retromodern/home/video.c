/* SPDX-License-Identifier: GPL-3.0-only */
/* The overview video's performance: PLUCKER built up and played on the firmware itself, in one take (home/make_video.sh builds and runs it).
 *   video DIR SONG.out     SONG.out: the song as the firmware's own record (make_songs.sh writes it)
 * -> DIR/a.wav, DIR/screen.rgb (240 x 240 RGB, 30 a second), DIR/events.tsv (seconds, name; n0..n3: a note of that track). video.py makes the film. */
#define SHOTS_NO_MAIN 1
#include "../look/shots.c"
#define VFPS 30u
static FILE *f_rgb, *f_ev; static double t0; static uint32_t caps; static uint16_t was[4];
static double now(void) { return (double)(pn / 2u) / FS; }
static void ev(const char *n) { fprintf(f_ev, "%.4f\t%s\n", now(), n); }
static void capture(void)
{
    static uint8_t px[240u * 240u * 3u]; uint32_t i;
    for (i = 0; i < 240u * 240u; i++) { uint16_t c = swap16(host_screen[i]); px[3u * i] = (uint8_t)((c >> 11) * 255u / 31u); px[3u * i + 1u] = (uint8_t)(((c >> 5) & 63u) * 255u / 63u); px[3u * i + 2u] = (uint8_t)((c & 31u) * 255u / 31u); }
    if (ow_seq_on() && !ow.seq_view)                         /* (SEQ's CPU number is this computer's, not an FM-1's: left out) */
        for (i = 0; i < 240u * 240u; i++) if (i % 240u >= 188u && i / 240u >= 17u && i / 240u < 32u) px[3u * i] = px[3u * i + 1u] = px[3u * i + 2u] = 0;
    fwrite(px, 1, sizeof px, f_rgb);
}
static void tick(void)                                       /* 16 ms: sound, the screen, what each track started */
{
    uint32_t k; char nm[4] = "n0";
    song.batt_raw = 700; run(1, 1);
    for (k = 0; k < 4u; k++) if (song.playing && trk[k].seq_idx != was[k]) {
        const step_t *s = &trk[k].step[was[k] = trk[k].seq_idx];
        if (!(ow.mute >> k & 1u) && (k == 3u ? s->hit : s->time == ST_NOTE && s->n)) nm[1] = (char)('0' + k), ev(nm); }
    while ((double)caps / VFPS < now()) capture(), caps++;
}
static void until(double s) { while (now() + 1e-9 < s) tick(); }
static double B(double b) { return t0 + b * 2.0; }           /* 120 BPM: a bar is 2 s */
static void bar(double b) { until(B(b)); }
static void sel(uint32_t k) { song.sel = (uint8_t)k; ui.force = 1; tick(); }
static void go(uint32_t b) { btn_down(b); tick(); tick(); btn_up(b); tick(); }
static void tapk(uint32_t k) { key_down(k); tick(); tick(); key_up(k); tick(); }
static void pick(uint32_t k, const char *nm)                 /* PRESETS turned onto a sound: from the one before it, so the FM-1 says its name */
{
    uint32_t q; int16_t lv = trk[k].p[P_LEVEL];
    for (q = 1; q < OW_NLIST && !str_eq(ENGINES[OW_LIST[q][1] % NENGINES]->presets[OW_LIST[q][2]].name, nm); q++) ;
    if (q == OW_NLIST) { fprintf(stderr, "no sound %s\n", nm); exit(1); }
    sound(k, ENGINES[OW_LIST[q - 1u][1] % NENGINES]->presets[OW_LIST[q - 1u][2]].name); turn(EN_PRESET, 1); trk[k].p[P_LEVEL] = lv;
}
static void effect(int e)                                    /* RETROFI on every track; ALGORITHM's last click picks it on the chosen one */
{
    uint32_t k;
    for (k = 0; k < 4u; k++) trk[k].p[P_SLCR] = (int16_t)(k == song.sel ? (e ? e - 1 : 1) : e), trk[k].p[P_SLDEPTH] = STYLE_EFFECT_AMOUNT;
    turn(EN_ALGO, e ? 1 : -1);
}
static uint32_t key_of(uint32_t k, uint32_t note)
{
    uint32_t i;
    for (i = 0; i < 27u; i++) if (kb_map(&trk[k], i) == note) return i;
    fprintf(stderr, "no key for %u\n", note); exit(1);
}
int main(int c, char **v)
{
    static uint8_t rec[OWS_MAX]; static step_t bass[64], beat[64]; static track_t keep; static const uint8_t VIS[4] = {24, 25, 9, 6};   /* ARCS FOLD PIVOT LANES */
    static const uint8_t ROW[6] = {0, 1, 2, 3, 2, 4}; static const uint8_t LN[4] = {0, 3, 1, 4};
    FILE *f = fopen(v[2], "rb"); uint32_t n, k, s, i; char nm[400]; arr_row_t rows[6]; arr_sec_t secs[5];
    n = (uint32_t)fread(rec, 1, sizeof rec, f); fclose(f);
    snprintf(nm, sizeof nm, "%s/screen.rgb", v[1]); f_rgb = fopen(nm, "wb"); snprintf(nm, sizeof nm, "%s/events.tsv", v[1]); f_ev = fopen(nm, "w");
    pcm = calloc(sizeof(float) * 2u, FS * 90u);
    ui_power_on(); frame(); if (ows_restore(rec, n)) return 3;
    song.master_q12 = 4096; song.g[G_WORLD] = 16; arr.mode = ARR_SEQ;
    for (k = 0; k < 4u; k++) trk[k].p[P_SLEN] = 64, was[k] = 0xFFFF;
    for (i = 0; i < 6u; i++) rows[i] = arr.row[0], rows[i].sec = ROW[i], rows[i].rep = 1, rows[i].flags = 0, rows[i].mute = i ? 0 : 9;
    memcpy(secs, arr.sec, sizeof secs); arr_defaults(); arr.mode = ARR_SEQ;
    memcpy(bass, trk[0].step, sizeof bass); memcpy(beat, trk[3].step, sizeof beat);
    for (s = 0; s < 64u; s++) step_clear(&trk[0].step[s]), step_clear(&trk[3].step[s]), trk[0].step[s].time = trk[3].step[s].time = ST_REST;
    song.sel = 1; press(B_HOME); run(200, 0);
    until(0.5); press(B_PLAY); t0 = now(); ev("play");
    /* 0: the chords and the tune. 2..5: PRESETS on the chords, a sound a bar */
    { static const char *const P[3] = {"TAPE STRINGS", "FOUR SINGERS", "STRINGS & BRASS"}; bar(1.97); keep = trk[1];
      for (i = 0; i < 3u; i++) { bar(2.0 + i - .03); pick(1, P[i]); ev(P[i]); } }
    bar(4.97); { extern int printf(const char *, ...); sound(1, ENGINES[keep.engine]->presets[keep.preset].name); for (k = 0; k < sizeof keep.p / sizeof keep.p[0]; k++) trk[1].p[k] = keep.p[k]; turn(EN_PRESET, 1); turn(EN_PRESET, -1); for (k = 0; k < sizeof keep.p / sizeof keep.p[0]; k++) trk[1].p[k] = keep.p[k]; }
    /* 6..9: the bass played on the keys into SEQ */
    bar(5.6); sel(0); go(B_OCTDN); go(B_SEQ); ow.wr = 1; ow.sel = 0; ui.force = 1; ev("rec");
    for (s = 96; s < 160u; s++) if (bass[s % 64u].time == ST_NOTE) { until(B(s / 16.) - .01); i = key_of(0, bass[s % 64u].note[0]); key_down(i); until(B((s + 1.7) / 16.)); key_up(i); }
    /* what was played, as the song has it (its velocities) */
    for (n = s = 0; s < 64u; s++) n += trk[0].step[s].time == ST_NOTE && bass[s].time == ST_NOTE && trk[0].step[s].note[0] == bass[s].note[0];
    fprintf(stderr, "bass: %u notes recorded where the song has them, of 32\n", n);
    memcpy(trk[0].step, bass, sizeof bass);
    /* 10..11: the beat, a drum at a time */
    bar(9.8); go(B_OCTUP); sel(3); if (!ow_seq_on()) go(B_SEQ); ev("beat");
    for (i = 0; i < 4u; i++) for (s = 0; s < 16u; s++) { bar(9.94 + i * .5 + s / 40.); ow.bar = (uint8_t)(trk[3].seq_idx / 16u);
        for (k = 0; k < 4u; k++) if (beat[k * 16u + s].hit >> LN[i] & 1u) grid_hit(&trk[3], k * 16u + s, LN[i], 1); ui.force = 1; }
    bar(11.9); memcpy(trk[3].step, beat, sizeof beat);
    /* 12..17: RETROFI on the whole song, two bars each, then clean */
    sel(1); go(B_HOME); bar(11.97); effect(12); ev("worn"); bar(13.97); effect(1); ev("dusty"); bar(15.97); effect(15); ev("skip");
    bar(17.97); effect(0); for (k = 0; k < 4u; k++) trk[k].p[P_SLCR] = 0; ev("clean");
    /* 18..19: the song from its sections */
    arr.nrow = 0; btn_down(B_SEQ); while (!ow.seq_view) tick(); ev("song"); turn(EN_SELECT, 1);
    for (i = 0; i < 5u; i++) { bar(18.2 + i * .13); arr.sec[i] = secs[i]; ui.force = 1; }
    bar(19.05); arr.nrow = 1; arr.row[0] = rows[0]; turn(EN_SELECT, 1);
    for (i = 0; i < 6u; i++) { bar(19.1 + i * .1); arr.row[i] = rows[i]; arr.nrow = (uint8_t)(i + 1u); ui.force = 1; }
    bar(19.95); for (k = 0; k < 4u; k++) trk[k].p[P_SLEN] = 208; arr.end = ARR_STOP; arr.mode = ARR_SONG; ar.qrow = 3; btn_up(B_SEQ); tick(); go(B_HOME);
    /* 20..23: the chorus, a visual a bar */
    for (i = 0; i < 4u; i++) { bar(20. + i); song.g[G_WORLD] = VIS[i]; ui.force = 1; ev("visual"); }
    /* 24..27: PERFORM over the hook */
    bar(23.7); btn_down(B_HOME); while (!ow_mute_on()) tick(); song.g[G_WORLD] = 16; ui.force = 1; bar(24.0); tapk(white(3)); ev("drop"); bar(25.0); key_down(key_at(1, 2)); ev("sweep"); bar(26.75); key_up(key_at(1, 2)); bar(26.97); tapk(white(3)); ev("back"); bar(27.8); btn_up(B_HOME); tick();
    /* 28..: the last chorus, the ending */
    bar(28.0); song.g[G_WORLD] = 16; go(B_HOME); sel(2); ev("big"); bar(30.0); ev("install"); bar(32.0); ev("end"); bar(35.2); ev("stop");
    snprintf(nm, sizeof nm, "%s/a.wav", v[1]); wavf(nm); fclose(f_rgb); fclose(f_ev);
    fprintf(stderr, "%.2f s, %u pictures, playing %d\n", now(), caps, song.playing); return 0;
}
