/* SPDX-License-Identifier: GPL-3.0-only */
/* the track list: four rows, no picture. A square with the track's number in its own colour, its sound's name, the bar it is playing (a dot
 * where a note starts, a line while it holds; drums: big dots the kick and snare) and, under it, how loud it is now: a line that moves with the
 * steps and with what is played on the keys. The row in use has its colour behind it, dark. Black behind it all (0.9.1).
 * Drawn with the firmware's own text; a row is drawn again only when something in it changed, its line alone when only that did */
#define LI_P lk.ground
#define LI_K lk.ink
static uint16_t li_mix(uint16_t a, uint16_t b, int q)          /* q / 16 of a over b */
{ int r = ((a >> 11) * q + (b >> 11) * (16 - q)) / 16, g = ((a >> 5 & 63) * q + (b >> 5 & 63) * (16 - q)) / 16, l = ((a & 31) * q + (b & 31) * (16 - q)) / 16; return (uint16_t)(r << 11 | g << 5 | l); }
static void li_dot(int cx16, int cy16, int r16, uint16_t c, uint16_t bg)     /* sixteenths of a pixel; 4 x 4 points a pixel */
{ int x, y, i, j; for (y = (cy16 - r16) / 16 - 1; y <= (cy16 + r16) / 16 + 1; y++) for (x = (cx16 - r16) / 16 - 1; x <= (cx16 + r16) / 16 + 1; x++) { int n = 0; for (j = 0; j < 4; j++) for (i = 0; i < 4; i++) { int u = x * 16 + 2 + 4 * i - cx16, v = y * 16 + 2 + 4 * j - cy16; if (u * u + v * v <= r16 * r16) n++; } if (n) cv_rect(x, y, 1, 1, li_mix(c, bg, n)); } }
static uint32_t li_big(void) { uint32_t j, m = 0; for (j = 0; j < 8u; j++) if (HW_LANE[j] == 0 || HW_LANE[j] == 1 || HW_LANE[j] == 7) m |= 1u << j; return m; }     /* the kick, the snare */
static uint32_t li_sig[NTRK] __attribute__((section(".pool")));
static void li_rows(int all)
{
    static uint8_t lit[NTRK], was[NTRK];
    static float lvl[NTRK];
    uint32_t i, k, now = fm1_ms;
    const int32_t NX = PG_BKW ? 74 : 58;                       /* the name, past its bank's square */
    float e2[NTRK];
    for (i = 0; i < NTRK; i++) {
        const track_t *t = &trk[i];
        uint32_t q = (ow_quiet >> i) & 1u, solo = (ow.solo >> i) & 1u, sel = i == song.sel, drum = ow_trk_cat(t) == 0u, nb = 0, held, ph = 0, sig;
        int32_t right = 232, len = t->p[P_SLEN] > 0 ? t->p[P_SLEN] : 16, pos = song.playing ? (int32_t)(t->seq_idx % (uint32_t)len) : 0,
                b0 = pos / 16 * 16, s0 = b0, w;
        uint16_t C = pg_trk(i), bg = sel ? li_mix(C, LI_P, 4) : LI_P, fg = LI_K, dm, sq;
        uint8_t bar;
        const char *bd[4], *m = solo ? "SOLO" : "MUTE";
        char b[2] = {(char)('1' + i), 0}, nm[24];
        sound_name(t, nm);
        e2[i] = hw_rms(i);                                   /* (as the worlds measure it) */
        lvl[i] += (e2[i] - lvl[i]) * (e2[i] > lvl[i] ? 0.7f : 0.3f);
        bar = (uint8_t)(q ? 0 : sat(psq(lvl[i] * 1.6f)) * 43.0f);
        {                                                    /* a key played: the square flashes */
            const hw_ev_t *ev;
            lit[i] = 0;
            if (!song.playing || (sel && (kb_prev & ~kb_layer)))
                HW_EACH(ev, i, 110u) lit[i] = 1;
        }
        if (t->p[P_SLCR]) bd[nb++] = N_SLCR[t->p[P_SLCR] % (int32_t)(sizeof N_SLCR / sizeof N_SLCR[0])];
        if ((ow_hold >> i) & 1u) bd[nb++] = "HOLD";
        if (t->p[P_AMODE]) bd[nb++] = "ARP";
        if (t->p[P_CHRD]) bd[nb++] = "CHORD";
        while (s0 > 0 && t->step[s0].time == ST_TIE) s0--;   /* a note held over from the bar before */
        held = s0 < b0 && t->step[s0].time == ST_NOTE;
        sig = str_hash(5381u, nm) * 33u + (q | solo << 1 | sel << 2 | held << 3 | (uint32_t)song.playing << 4 | drum << 5);
        for (k = 0; k < nb; k++) sig = str_hash(sig, bd[k]);
        for (k = 0; k < 16u; k++) {
            const step_t *e = &t->step[(b0 + (int32_t)k) % len];
            sig = sig * 33u + (uint32_t)e->time * 512u + (e->time == ST_NOTE && drum ? e->hit : 0u);
        }
        sig = sig * 31u + (uint32_t)(pos & 15) + 16u * lit[i];
        if (!all && sig == li_sig[i]) {
            if (bar != was[i]) {
                cv_begin(240, 3, bg);
                cv_rect(0, 0, 48, 3, q ? li_mix(C, LI_P, 5) : lit[i] ? LI_K : C);
                cv_rect(58, 0, bar * 4, 3, C);
                cv_blit(0, (uint32_t)HW_Y0 + 48u * i + 42u);
                was[i] = bar;
            }
            continue;
        }
        li_sig[i] = sig; was[i] = bar;
        if (q) fg = li_mix(LI_K, LI_P, 9);
        dm = li_mix(fg, bg, q ? 9 : 10);
        sq = q ? li_mix(C, LI_P, 5) : lit[i] ? LI_K : C;
        cv_begin(240, 48, LI_P);
        cv_rect(0, 0, 240, 47, bg);
        cv_rect(0, 0, 48, 47, sq);
        cv_free_text(24 - text_w(&AF_L, b) / 2, 9, &AF_L, b, q ? LI_K : pg_on(i), sq, 40);
        cv_rect(58, 42, bar * 4, 3, C);
        if (q || solo) {
            w = text_w(&AF_S, m) + 10; right -= w;
            cv_rect(right, 6, w, 15, LI_K);
            cv_free_text(right + 5, 7, &AF_S, m, LI_P, LI_K, w);
            right -= 6;
        }
        for (k = nb; k-- > 0;) {
            w = text_w(&AF_S, bd[k]) + 8;
            if (right - w < NX + text_w(&AF_M, nm) + 6) continue;
            right -= w;
            cv_frame(right, 6, w, 15, dm);
            cv_free_text(right + 4, 7, &AF_S, bd[k], dm, bg, w);
            right -= 4;
        }
        if (PG_BKW) cv_rect(58, 10, 10, 10, q ? li_mix(pg_bank(ow_trk_cat(t)), bg, 8) : pg_bank(ow_trk_cat(t)));     /* its sound bank's colour */
        cv_free_text(NX, 6, &AF_M, nm, fg, bg, right - NX);
        for (k = 0; k < 16u; k++) {
            const step_t *e = &t->step[(b0 + (int32_t)k) % len];
            int hit = e->time == ST_NOTE, cur = song.playing && (int32_t)k == (pos & 15), r;
            int32_t cx = 62 + (int32_t)k * 11;
            if (hit) held = 1; else if (e->time != ST_TIE) held = 0;
            if (!hit && held) cv_rect(ph ? cx - 6 : cx - 11, 29, ph ? 7 : 12, 2, q ? dm : C);
            ph = (uint32_t)hit;
            r = hit ? (drum && !(e->hit & li_big()) ? 36 : 62) + (cur && !q ? 12 : 0) : cur ? 34 : held ? 0 : 18;
            if (r) li_dot(cx * 16 + 8, 30 * 16, r, cur ? fg : hit && !q ? C : dm, bg);
            if (cur && hit && !q) li_dot(cx * 16 + 8, 30 * 16, r / 2 - 6, bg, fg);
        }
        cv_blit(0, (uint32_t)HW_Y0 + 48u * i);
    }
}
