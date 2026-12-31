/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern's pages: the middles of ENV, FILTER, EDIT, FX, LFO and ARP as flat shapes in the song's
 * drawing's own colours, with pic.h's pencil. (0, 0) is the picture's corner: screen row HW_Y0. */
static void hw_adsr(const track_t *t, float *A, float *D, float *S, float *R);
static float hw_lfo_at(uint32_t w, float u);
/* a chip: a filled box with letters on it (WRITE, warnings); its width */
static int32_t pg_chip(int32_t x, int32_t y, const char *s, uint16_t bg, uint16_t fg)
{
    int32_t w = text_w(&AF_S, s) + 10;
    cv_rect(x, y, w, 15, bg);
    cv_free_text(x + 5, y + 1, &AF_S, s, fg, bg, w);
    return w;
}
/* the box that names the sound bank while OCT + PRESETS goes through them: its colour, its name, and all the banks in a row */
static void pg_bank_box(int32_t x, int32_t y, uint32_t c, const char *nm)
{
    uint32_t k, at = c < PG_NBK - 1u ? c : PG_NBK - 1u;
    uint16_t C = pg_bank(c);
    cv_rect(x, y, OW_BANK_W, OW_BANK_H, C);
    cv_rect(x + 30, y + 2, OW_BANK_W - 32, OW_BANK_H - 4, lk.ground);
    cv_free_text(x + 40, y + 5, &AF_M, nm, lk.ink, lk.ground, OW_BANK_W - 46);
    for (k = 0; k < PG_NBK; k++)
        cv_rect(x + 40 + (int32_t)k * 9, y + (k == at ? 29 : 34), 7, k == at ? 16 : 6, ow_bw && k != at ? lk.ink2 : pg_bank(k));
}
#if BOARD_SMK37
static uint32_t pg_sec(uint32_t i) { return 8u + (i & 7u); }
#else
static uint32_t pg_sec(uint32_t i) { static const uint8_t O[8] = {1, 0, 2, 3, 1, 0, 2, 3}; return O[i & 7u]; }
#endif
static void pg_ltr(int32_t x, int32_t y, char ch, uint32_t k) { char b[2] = {ch, 0}; cv_rect(x, y - 1, 15, 15, pg_trk(k)); cv_free_text(x + (15 - text_w(&AF_S, b)) / 2, y, &AF_S, b, pg_on(k), pg_trk(k), 15); }
static void pg_dot(int32_t X, int32_t Y, int32_t r, uint16_t c, uint16_t bg)     /* a dot, clean at its edge; sixteenths of a pixel */
{
    int32_t x, y, q;
    for (y = (Y - r) / 16 - 1; y <= (Y + r) / 16 + 1; y++)
        for (x = (X - r) / 16 - 1; x <= (X + r) / 16 + 1; x++) {
            int n = 0;
            for (q = 0; q < 16; q++) {
                int32_t dx = x * 16 + (q & 3) * 4 + 2 - X, dy = y * 16 + (q >> 2) * 4 + 2 - Y;
                n += dx * dx + dy * dy < r * r;
            }
            if (n)
                cv_pset(x, y, n == 16 ? c : ux_mix(bg, c, n * 100 / 16));
        }
}
static void pg_pill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, uint16_t bg)     /* a note: round ends when it is tall enough */
{
    if (h < 5 || w < h + 1) {
        cv_rect(x, y, w, h, c);
        return;
    }
    pg_dot(x * 16 + h * 8, y * 16 + h * 8, h * 8, c, bg);
    pg_dot((x + w) * 16 - h * 8, y * 16 + h * 8, h * 8, c, bg);
    cv_rect(x + h / 2, y, w - 2 * (h / 2), h, c);
}
static void pg_col(int X, float yl, float yr, float base, int c)   /* a column from the edge (yl .. yr across it) to the base */
{
    float lo = yl < yr ? yl : yr, hi = yl < yr ? yr : yl, b = base;
    int Y, y0, y1;
    if (X < 0 || X >= PC_W)
        return;
    if (lo > b) { float q = hi; hi = lo; lo = b; b = q; (void)hi; hi = lo; }
    y0 = ifloor(lo); y1 = ifloor(b - 0.001f);
    y0 = y0 < 0 ? 0 : y0; y1 = y1 >= PC_H ? PC_H - 1 : y1;
    for (Y = y0; Y <= y1; Y++) {
        float k = sat(((float)Y + 1 - lo) / (hi - lo + 1)), e = sat(b - (float)Y);
        pc_put(PC_FB + Y * PC_W + X, c, pc_q(k < e ? k : e));
    }
}
#define PGX0 16.0f
#define PGW 208.0f
#define PGB 156.0f                                           /* the base line */
#define PGH 130.0f
static void pg_rule(float y, int c) { pc_run(ifloor(y), PGX0, PGX0 + PGW, 1, 1, c); }
/* (0.9.2) the selected track's notes as
 * they sound: when each was struck, when it was let go (pg_poll, every turn of the main loop) */
typedef struct { uint32_t age, on, off; uint8_t st, m, g; } pg_nt_t;      /* st: 0 none, 1 held, 2 let go */
static struct {
    pg_nt_t n[NVOICE];
    float heat[64], peak, tail;                              /* LFO: how loud it was as the ball passed; the level, falling fast and slowly */
    int8_t old[3][54], rest[54];                             /* EDIT: the last three waves, and the last loud one */
    uint32_t was, cyc_ph, old_t;
    float dt;                                                /* the time since the last frame, ms */
    uint8_t k, cyc, heard;
} PGL __attribute__((section(".pool")));                  /* (Dec 28: the main memory is the fuller one) */
static PC_NI void pg_poll(uint32_t now)
{
    const track_t *t = TSEL;
    uint32_t i;
    if (PGL.k != song.sel + 1u) {                             /* another track: what sounds there began now */
        memset(&PGL, 0, sizeof PGL);
        PGL.k = (uint8_t)(song.sel + 1u);
        PGL.was = now;
        for (i = 0; i < NVOICE; i++)
            PGL.n[i].age = t->v[i].active && t->v[i].gate ? t->v[i].age + 1u : t->v[i].age;
    }
    for (i = 0; i < NVOICE; i++) {
        const voice_t *v = &t->v[i];
        pg_nt_t *n = &PGL.n[i];
        if (v->active && v->stage != 4u && n->age != v->age) {
            n->age = v->age; n->on = now; n->off = 0; n->st = 1; n->m = v->note; n->g = v->vel;
        }
        if (n->st == 1u && (!v->active || !v->gate || v->stage >= 3u)) {
            n->st = 2; n->off = now;
        }
    }
}
/* how loud a note is by the envelope drawn, t after it was struck (s), let go at `off` (< 0: held); *u: its place, 0 .. 4 stages */
static PC_NI float pg_at(float t, float off, float A, float D, float S, float R, float *u)
{
    float h = off < 0 || t < off ? t : off, v;
    if (h < A) { v = h / A; *u = h / A; }
    else if (h < A + D) { v = 1 - (1 - S) * (h - A) / D; *u = 1 + (h - A) / D; }
    else { float q = h - A - D; v = S; *u = 2 + q / (q + 0.8f); }       /* (held on: slower and slower towards the end of its hold) */
    if (h < t) {
        float q = (t - off) / R;
        v *= q < 1 ? 1 - q : 0;
        if (q >= 1) *u = 4;                                  /* (let go early, or with no sustain: still on the line, where it is as loud) */
        else if (S > 0.05f) { v = v < S ? v : S; *u = 3 + (1 - v / S) * 0.98f; }
        else *u = 1 + (1 - v) * 0.98f;
    }
    return v;
}
/* the track's own sound from low to high in 26 parts, 0 .. 1 (30 Hz .. 2.6 kHz: what the scope's memory holds) */
static PC_NI void pg_bands(float *b)
{
    int i, j;
    uint32_t at = ow_sc.at[song.sel];
    for (i = 0; i < 26; i++) {
        float f = 30.0f * sy_fexp2((float)i * 0.248f) / (FS / 8.0f), c = 2 * cos_turns(f), s1 = 0, s2 = 0, p;
        for (j = 0; j < (int)OW_SCN; j++) {
            float s0 = (float)ow_sc.w[song.sel][(at + (uint32_t)j) % OW_SCN] + c * s1 - s2;
            s2 = s1; s1 = s0;
        }
        p = s1 * s1 + s2 * s2 - c * s1 * s2;
        p = sqrtfx(p > 0 ? p : 0) * (1.0f / 1800.0f) * (1 + (float)i * 0.09f);
        b[i] = p / (p + 0.35f) * 1.25f;
        b[i] = b[i] > 1 ? 1 : b[i];
    }
}
static void pg_env(uint32_t now)
{
    const uint8_t *T = PG_T[pg_pic()];
    float A, D, S, R, tot, xa, xd, xs;
    int X, filt = ow_uni(TSEL) >= 0 && ow_uni_page() == 1;
    int nb = 0, glow, dr = drum_track(TSEL);
    float bx[NVOICE], by[NVOICE], br[NVOICE], lit = 0;
    const char *l0, *l1;
    uint32_t i0 = ow_pg_id(0, &l0), i1 = ow_pg_id(1, &l1);
    hw_adsr(TSEL, &A, &D, &S, &R);
    tot = A + D + 0.6f + R;
    if (i0 < 0xF0u && str_eq(l0, "CUTOFF")) {                /* the filter: a bar a band, what it lets through */
        const param_desc_t *d0 = track_desc(TSEL, i0);
        float c = (float)(TSEL->p[i0] - d0->min) / (float)(d0->max - d0->min ? d0->max - d0->min : 1), q = 0.7f;
        if (i1 < 0xF0u && str_eq(l1, "RESO")) {
            const param_desc_t *d1 = track_desc(TSEL, i1);
            q = 0.7f + 7.0f * (float)(TSEL->p[i1] - d1->min) / (float)(d1->max - d1->min ? d1->max - d1->min : 1);
        }
        float bnd[26] = {0};
        if (filt)
            pg_bands(bnd);
        for (X = 0; X < 26; X++) {
            float u = ((float)X + 0.5f) / 26.0f, f = sy_fexp2((u - (0.1f + 0.85f * c)) * 10.0f), f2 = f * f,
                  m = 1.0f / sqrtfx((1.0f - f2) * (1.0f - f2) + f2 / (q * q)), y = 82.0f - 6.0206f * sy_flog2(m > 1e-4f ? m : 1e-4f) * 2.6f,
                  x = PGX0 + 4 + (float)X * 8;
            y = clampf(y, 14, PGB - 3);
            {                                                /* dark: what the filter lets through; bright in it: the sound, low to high */
                int c = !filt ? PP : f < 0.8f ? T[song.sel & 3u] : f < 1.25f ? PK : PP;
                float top = PGB - 3 - (PGB - 3 - y) * bnd[X];
                if (!filt || c == PP)
                    pc_cap(x, y, x, PGB - 3, 2.6f, PP);
                else {
                    int Y, Z, dk = pc_mix(PG, c, 2);         /* (a mix is no colour for the pencil: filled by hand) */
                    for (Y = ifloor(y) - 1; Y < (int)PGB; Y++)
                        for (Z = -2; Z <= 2; Z++)
                            PC_FB[Y * PC_W + (int)x + Z] = (uint8_t)dk;
                    pc_run(ifloor(y) - 2, (float)((int)x - 2), (float)((int)x + 3), 1, 1, c);
                }
                if (filt && bnd[X] > 0.1f && PGB - 3 - y > 4) pc_cap((float)(int)x + 0.5f, top, (float)(int)x + 0.5f, PGB - 2.5f, 2.6f, c == PP ? T[song.sel & 3u] : c);
            }
        }
        if (filt)
            return;
    }
    glow = 2 + (int)(2.6f * sat(PGL.peak * 5));
    {                                                        /* its notes: each a ball that goes along the line as its sound does */
        const float X4[5] = {PGX0, PGX0 + A / tot * PGW, PGX0 + (A + D) / tot * PGW, PGX0 + (A + D + 0.6f) / tot * PGW, PGX0 + PGW};
        uint32_t i;
        for (i = 0; i < NVOICE; i++) {
            pg_nt_t *n = &PGL.n[i];
            float t = (float)(now - n->on) * 0.001f, u, v, x;
            int q;
            if (!n->st)
                continue;
            v = pg_at(t, dr ? A + D : n->st == 2u ? (float)(n->off - n->on) * 0.001f : -1, A, D, S, R, &u);
            if ((n->st == 2u && u >= 3.99f) || (dr && t > A + D + R)) {
                n->st = 0;
                continue;
            }
            q = u >= 4 ? 3 : (int)u; x = X4[q] + (u - (float)q) * (X4[q + 1] - X4[q]);
            if (nb < NVOICE) { bx[nb] = x; by[nb] = PGB - v * PGH; br[nb++] = 4.0f + 3.0f * (float)n->g / 127.0f; }
            lit = x > lit ? x : lit;
        }
    }
    xa = PGX0 + A / tot * PGW; xd = PGX0 + (A + D) / tot * PGW; xs = PGX0 + (A + D + 0.6f) / tot * PGW;
    for (X = (int)PGX0; X < (int)(PGX0 + PGW); X++) {        /* its four stages: a line of four colours */
        float y[2];
        int j, st = (float)X + 0.5f < xa ? 0 : (float)X + 0.5f < xd ? 1 : (float)X + 0.5f < xs ? 2 : 3;
        for (j = 0; j < 2; j++) {
            float x = (float)(X + j), v = x < xa ? (x - PGX0) / (xa - PGX0) : x < xd ? 1 - (1 - S) * (x - xa) / (xd - xa) : x < xs ? S : S * (1 - (x - xs) / (PGX0 + PGW - xs));
            y[j] = PGB - v * PGH;
        }
        {                                                    /* (0.9.1) a bright line, its colour dark under it */
            int c = st == 0 ? T[1] : st == 1 ? T[0] : st == 2 ? T[2] : T[3], Y = ifloor(maxf(y[0], y[1])) + 4;
            pg_col(X, y[0], y[1], PGB, c);
            for (; Y < (int)PGB; Y++)
                PC_FB[Y * PC_W + X] = pc_mix(PG, c, (float)X < lit ? glow : nb ? 1 : 2);
        }
    }
    for (X = 0; X < nb; X++) {
        pc_disc(bx[X], by[X], br[X] + 2, PG);
        pc_disc(bx[X], by[X], br[X], PK);
    }
}
static PC_NI float pg_pt(const float *p, float x) { int i = (int)x, j = i < 105 ? i + 1 : 105; i = i > 105 ? 105 : i; return p[i] + (p[j] - p[i]) * (x - (float)i); }
static void pg_wave(uint32_t now, float lv)                  /* EDIT: the sound itself, its two halves in two colours; behind it the last
                                                              * ones, further and further back; under it a dot a note, by its pitch */
{
    const uint8_t *T = PG_T[pg_pic()];
    static float pts[106];                                  /* (here and PGL: the main memory, not the pool, since 1.0.9's DRUM FX) */
    int X, j, c0 = T[song.sel & 3u], c1 = c0 == T[1] ? T[0] : T[1], live = lv >= 0.008f;
    float Y = 88.0f, amp = 20.0f + 50.0f * sat(maxf(lv, PGL.peak) * 3.4f);
    if (live) {
        float m = 0;
        hw_wave(song.sel, pts, 106, 120);
        for (X = 0; X < 106; X++) m += pts[X];
        for (X = 0; X < 106; X++) pts[X] = clampf(pts[X] - m / 106, -1, 1);
        PGL.heard = 1;
        for (X = 0; X < 53; X++) PGL.rest[X] = (int8_t)(pts[2 * X] * 100);
    } else if (PGL.heard) {                                   /* silent: the last it played, dark and still */
        for (X = 0; X < 106; X++) pts[X] = (float)(PGL.rest[X / 2] + ((X & 1) && X < 105 ? PGL.rest[X / 2 + 1] : PGL.rest[X / 2])) * 0.005f;
        amp = 44;
    } else {                                                 /* nothing played yet: two turns of a saw */
        for (X = 0; X < 106; X++) {
            float u = (float)X / 53.0f;
            pts[X] = (u - (float)ifloor(u)) * 2 - 1;
        }
        amp = 44;
    }
    if (live)
        for (j = 2; j >= 0; j--)                             /* where it was a moment ago: its shadow */
            for (X = 0; X < 210; X++) {
                float a = (float)X * 0.25f, y0 = (float)PGL.old[j][(int)a], y1 = (float)PGL.old[j][(int)a + 1], v = y0 + (y1 - y0) * (a - (float)(int)a);
                int c = pc_mix(PG, v > 0 ? c0 : c1, j ? 1 : 2), y, e = ifloor(v > 0 ? v : -v);
                uint8_t *q = PC_FB + ifloor(Y) * PC_W + 15 + X;
                for (y = 0; y < e; y++)
                    q[(v > 0 ? -1 - y : y) * PC_W] = (uint8_t)c;
            }
    for (X = 0; X < 210; X++) {
        float ya = pg_pt(pts, (float)X * 0.5f) * amp, yb = pg_pt(pts, (float)X * 0.5f + 0.5f) * amp;
        if (ya + yb > 0)
            pg_col(15 + X, Y - (ya > 0 ? ya : 0), Y - (yb > 0 ? yb : 0), Y, live ? c0 : PP);
        else {
            float h = -(ya < yb ? ya : yb), l = -(ya < yb ? yb : ya);
            int k, n = ifloor(h) + 1;
            l = l > 0 ? l : 0;
            for (k = 0; k <= n && ifloor(Y) + k < PC_H; k++)
                pc_put(PC_FB + (ifloor(Y) + k) * PC_W + 15 + X, live ? c1 : PP, pc_q(sat((h - (float)k) / (h - l + 1))));
        }
    }
    pg_rule(Y, live ? PK : PP);
    if (live && now - PGL.old_t >= 100u) {                    /* (kept ten times a second, whatever the frames) */
        PGL.old_t = now;
        memcpy(PGL.old[2], PGL.old[1], sizeof PGL.old[0]);     /* (no memmove on the chip) */
        memcpy(PGL.old[1], PGL.old[0], sizeof PGL.old[0]);
        for (X = 0; X < 54; X++) PGL.old[0][X] = (int8_t)(pts[X < 53 ? 2 * X : 105] * amp);
    }
    for (X = 0; X < (int)NVOICE; X++) {
        const pg_nt_t *n = &PGL.n[X];
        float a = (float)(now - n->on) / 260.0f, x = PGX0 + 4 + clampf(((float)n->m - 24) / 78, 0, 1) * (PGW - 8);
        if (n->st == 1u || (n->st == 2u && now - n->off < 400u)) {
            float r = 3.2f + (a < 1 ? 3.0f * (1 - a) : 0);
            r *= n->st == 2u ? 1 - (float)(now - n->off) / 400.0f : 1;
            pc_disc(x, 160, r + 2, PG);
            pc_disc(x, 160, r, PK);
        }
    }
}
static PC_NI void pg_ring(float cx, float cy, float R, float w, int c)   /* a ring w wide, clean at both edges */
{
    int Y, s;
    float ro = R + w * 0.5f, ri = R - w * 0.5f, k = w < 1 ? w : 1;
#define RX(r) ((r) > 0 && (r) * (r) > dy2 ? psq((r) * (r) - dy2) : 0)
    for (Y = ifloor(cy - ro) - 1; Y <= ifloor(cy + ro) + 1; Y++) {
        float dy = (float)Y + 0.5f - cy, dy2 = dy * dy, o = RX(ro + 0.7f), of = RX(ro - 0.7f), in = RX(ri - 0.7f), nf = RX(ri + 0.7f);
        if (Y < 0 || Y >= PC_H || o <= 0)
            continue;
        for (s = -1; s < 2; s += 2) {                        /* each side: its outer edge, the inside at once, its inner edge */
            int X, x0 = ifloor(s < 0 ? cx - o : cx + in), x1 = ifloor(s < 0 ? cx - in : cx + o) + 1,
                f0 = ifloor(s < 0 ? cx - of : cx + nf) + 1, f1 = ifloor(s < 0 ? cx - nf : cx + of);
            uint8_t *r = PC_FB + Y * PC_W;
            if (s > 0 && in <= 0) x0 = ifloor(cx);
            if (s < 0 && in <= 0) x1 = ifloor(cx);
            if (k < 1 || of <= 0 || w < 1.6f) f0 = f1 = 0;
            x0 = x0 < 0 ? 0 : x0; x1 = x1 > PC_W ? PC_W : x1;
            for (X = x0; X < x1; X++) {
                if (X >= f0 && X < f1)
                    r[X] = (uint8_t)c;
                else {
                    float dx = (float)X + 0.5f - cx, d = psq(dx * dx + dy2);
                    pc_put(r + X, c, pc_q((sat(ro - d + 0.5f) + sat(d - ri + 0.5f) - 1) * k));
                }
            }
        }
    }
#undef RX
}
static void pg_fx(uint32_t now)                              /* FX: the sound a disc, its edge the sound itself; a note goes out through the
                                                              * REVERB's rooms as a ring, and along the DELAY's echoes at its real time */
{
    const track_t *t = TSEL;
    const uint8_t *T = PG_T[pg_pic()];
    const hw_ev_t *ev;
    float ch = (float)t->p[P_CHOR] / 127.0f, dl = (float)t->p[P_DLY] / 127.0f, rv = (float)t->p[P_REV] / 127.0f, lv = sat(PGL.peak * 5), hit = phit((int)song.sel, -1, 260),
          cx = 80, cy = 85, r = 23 + 6 * lv + 3 * hit, dt = (float)delay_samples() * (1000.0f / FS), w[33], m = 0;
    int i, q, c0 = T[song.sel & 3u], c1 = c0 == T[1] ? T[0] : T[1], c2 = c0 == T[2] ? T[3] : T[2], own = t->p[P_DIST] > 0;
    if (op.pg == OP_DFX) {                                   /* DRUM FX: the picked drum's own amounts (0: the track's) */
        const uint8_t *f = ow_dfx[trk_index(t) % NPART][ow_dk_sel[trk_index(t) % NTRK] % DV_NLANE];
        ch = f[DFX_CHO] ? (float)(f[DFX_CHO] - 1) / 127.0f : ch;
        dl = f[DFX_DLY] ? (float)(f[DFX_DLY] - 1) / 127.0f : dl;
        rv = f[DFX_REV] ? (float)(f[DFX_REV] - 1) / 127.0f : rv;
        own = f[DFX_INS] ? f[DFX_INS] > 1 : own;
    }
    dt = dt < 40 ? 40 : dt;
    for (i = 3; i > 0; i--) {                                /* REVERB: rooms round it, one after another as it goes up; they fill with what
                                                              * is left of the sound */
        float k = sat(rv * 3 - (float)(i - 1)), R = 34 + 13 * (float)i;
        if (k > 0.02f)
            pg_ring(cx, cy, R, 7 * k * (0.35f + 0.85f * sat(PGL.tail * 6)), i == 2 ? PP : c2);
    }
    if (rv > 0.02f) {                                        /* .. and each note a bright ring going out through them */
        float T1 = 500 + 1300 * rv, R1 = 40 + 40 * sat(rv * 1.3f);
        uint32_t one = 0;
        HW_EACH(ev, song.sel, (uint32_t)T1) {
            if (one && ev->w - one < 60u)                    /* (a chord goes out as one) */
                continue;
            one = ev->w;
            float a = (float)(now - ev->w) / T1, e = 1 - (1 - a) * (1 - a);
            pg_ring(cx, cy, r + (R1 - r) * e, (1.2f + 3.2f * (float)ev->g / 127.0f) * (1 - a), PK);
        }
    }
    for (i = 4; i > 0; i--) {                                /* DELAY: its echoes going off to the right, smaller each time */
        float x = 170 + (float)(i - 1) * 19, k = sat(dl * 4 - (float)(i - 1)), e = 0, s = 11.5f - 2 * (float)i;
        HW_EACH(ev, song.sel, 6000u) {
            float a = ((float)(now - ev->w) - (float)i * dt) / (dt < 400 ? dt : 400);
            if (a >= 0 && a < 1 && 1 - a > e)
                e = 1 - a;
        }
        if (k > 0.02f) {
            pc_disc(x, cy, s * (0.55f + 0.45f * k) + 5 * e, PG);
            pc_disc(x, cy, s * (0.55f + 0.45f * k) - 2 + 5 * e, e > 0.6f ? PK : c1);
        } else if (dl <= 0.01f)
            pc_disc(x, cy, 1.6f, PP);
    }
    if (dl > 0.02f)                                          /* .. and the note on its way from one to the next */
        HW_EACH(ev, song.sel, 6000u) {
            float a = (float)(now - ev->w) / dt, n = 4 * dl;
            if (a < (n > 1 ? n : 1)) {
                float x = a < 1 ? cx + r + (170 - cx - r) * a : 170 + 19 * (a - 1), h = a - (float)(int)a;
                pc_disc(x, cy - 15 * 4 * h * (1 - h), 3.4f - 0.4f * a, PK);
            }
        }
    if (ch > 0.01f) {                                        /* CHORUS: its double, drifting */
        float ph = (float)(now % 600000u) * 0.0011f, o = 5 + 15 * ch;
        pc_disc(cx + psin(ph) * o, cy + pcos(ph * 0.8f) * o * 0.6f, r + 2 * lv, c1);
    }
    pc_disc(cx, cy, r, c0);
    if (lv > 0.02f) {                                        /* its edge: the wave, the same above and below */
        float p[33];
        hw_wave(song.sel, p, 33, 72);
        for (q = 0; q < 3; q++) {                            /* (rounded: a soft edge, whatever the sound) */
            float a = p[1];
            for (i = 0; i < 33; i++) {
                float b = p[i];
                p[i] = (a + 2 * b + p[i < 32 ? i + 1 : 31]) * 0.25f;
                a = b;
            }
        }
        for (i = 0; i < 33; i++) m += p[i];
        for (i = 0; i < 33; i++) { w[i] = clampf(p[i] - m / 33, -1, 1); w[i] *= (w[i] > 0 ? 11 : 3) * (0.35f + 0.65f * lv); }
        for (i = 0; i < 65; i++) {
            q = i < 33 ? i : 64 - i;
            pc_disc(cx + cos_turns((float)i / 64) * (r + w[q] - 3.4f), cy + sin_turns((float)i / 64) * (r + w[q] - 3.4f), 3.4f, c0);
            if (w[q] > 4) pc_disc(cx + cos_turns((float)i / 64) * (r + w[q] * 0.5f - 3.4f), cy + sin_turns((float)i / 64) * (r + w[q] * 0.5f - 3.4f), 3.6f, c0);
        }
    }
    if (own || bend_id(t)) pc_disc(cx, cy, 6 + 5 * lv, PG);       /* its EFFECT: the hole in the middle, open as it sounds */
}
static void pg_lfo(uint32_t now)                             /* LFO: its shape; each dot as big as the sound was when the LFO passed it */
{
    const track_t *t = TSEL;
    const uint8_t *T = PG_T[pg_pic()];
    uint32_t w = (uint32_t)t->p[P_LWAVE] % 5u, dest = ow_lfo_dest(t);
    int32_t dp = ow_lfo_depth(t);
    float cyc = 240.0f / (float)(song.g[G_BPM] > 20 ? song.g[G_BPM] : 120) * (float)(t->p[P_LSYNC] ? lfo_sync_inc(t) : LFO_INC[t->p[P_LRATE] & 127]) * (FS / (float)CTL / 4294967296.0f), A = 58.0f * (0.16f + 0.84f * (float)(dp < 0 ? -dp : dp) / 64.0f), Y = 85, sg = dp < 0 ? -1.0f : 1.0f;
    int i, c = dp ? T[song.sel & 3u] : PP;
    float u0, ux;
    cyc = cyc < 1 ? 1 : cyc > 5 ? 5 : cyc;                   /* (a bar of it: one turn at least, five at most) */
    u0 = (float)(t->lfo_ph >> 8) / 16777216.0f;
    if (t->lfo_ph < PGL.cyc_ph)                               /* a turn done: on to the next of the turns shown */
        PGL.cyc = (uint8_t)((float)PGL.cyc + 1.0f < cyc - 0.05f ? PGL.cyc + 1 : 0);
    PGL.cyc_ph = t->lfo_ph;
    ux = ((float)PGL.cyc + u0) / cyc;
    if (ux > 1) { ux = u0 / cyc; PGL.cyc = 0; }
    for (i = 0; i < 64; i++) {
        float d = ux * 63.0f - (float)i, l = sat(PGL.peak * 5);
        PGL.heat[i] -= PGL.heat[i] * sat(PGL.dt / 1400.0f);
        if (d >= -0.5f && d < 1.5f + cyc * 1.5f && l > PGL.heat[i])
            PGL.heat[i] = l;
    }
    for (i = 0; i < 64; i++) {                               /* the shape in dots: PITCH moves them, VOLUME makes them grow,
                                                              * the rest hang them on the line */
        float u = (float)i / 63.0f, x = PGX0 + 2 + u * (PGW - 4), v = hw_lfo_at(w, u * cyc) * sg, y = Y - v * A;
        if (dest == MD_AMP)
            pc_disc(x, Y, dp ? 1.2f + 2.6f * (0.5f + 0.5f * v) * (0.4f + 0.6f * A / 58) + 2.4f * PGL.heat[i] : 2.0f, c);
        else {
            if (dest != MD_PITCH && dp)
                pc_run(0, 0, 0, 1, 0, c), pc_cap(x, y < Y ? y : Y, x, y < Y ? Y : y, 0.6f, c);
            pc_disc(x, y, 1.7f + 2.9f * PGL.heat[i], c);
        }
    }
    if (dp) {
        float x = PGX0 + 2 + ux * (PGW - 4), v = hw_lfo_at(w, ux * cyc) * sg, y = dest == MD_AMP ? Y : Y - v * A, h = phit((int)song.sel, -1, 350), l = sat(PGL.peak * 5);
        if (h > 0)                                           /* a note: a ring from the ball */
            pg_ring(x, y, 10 + 20 * (1 - h), 3 * h, PK);
        pc_disc(x, y, 8.5f + 3 * l, PG);
        pc_disc(x, y, 6.5f + 3 * l, PK);
    }
    (void)now;
}
static float pg_nsrc(const hw_ev_t *ev, uint32_t from)        /* what a note sends, -1 .. 1 */
{
    return from == MS_VEL ? (float)hw.evv[ev - hw.ev] / 127.0f : from == MS_KEY ? clampf(((float)ev->m - 60.0f) / 64.0f, -1.0f, 1.0f) : (float)hw.evr[ev - hw.ev] / 128.0f;
}
/* NOTES (LFO's third page): the last eight notes, how far each moves what TO names: up from the line, down from the top one when
 * AMOUNT is under 0; KEY and RANDOM both ways from the middle. ENVELOPE: the sound's own rise and fall, a ball a note */
static void pg_notes(uint32_t now)
{
    const track_t *t = TSEL;
    const hw_ev_t *ev;
    const uint8_t *T = PG_T[pg_pic()];
    uint32_t from = ow_nr_from(t, op.nrt), n = 0, i = 0;
    int32_t am = ow_nr_amt(t, op.nrt);
    int both = from == MS_KEY || from == MS_RAND, c = am ? T[song.sel & 3u] : PP;
    float a = (float)am / 64.0f, Y = both ? 85 : am < 0 ? 22 : PGB - 6, H = both ? 58 : 118;
    pg_rule(Y, PP);
    if (from == MS_ENV) {
        float A, D, S, R, tot, x, v;
        hw_adsr(t, &A, &D, &S, &R);
        tot = A + D + 0.6f + R;
#define PN_AT(x) ((x) < A ? (x) / A : (x) < A + D ? 1 - (1 - S) * ((x) - A) / D : (x) < A + D + 0.6f ? S : S * (1 - ((x) - A - D - 0.6f) / R))
        for (i = 0; i < 52; i++) {
            float y;
            x = (float)i / 51 * tot;
            v = PN_AT(x);
            y = Y - (v > 0 ? v : 0) * a * H;
            if (am)
                pc_cap(PGX0 + 2 + x / tot * (PGW - 4), y < Y ? y : Y, PGX0 + 2 + x / tot * (PGW - 4), y < Y ? Y : y, 0.6f, c);
            pc_disc(PGX0 + 2 + x / tot * (PGW - 4), y, 2.0f, c);
        }
        HW_EACH(ev, song.sel, (uint32_t)(tot * 1000)) {
            x = (float)(now - ev->w) / 1000;
            v = PN_AT(x);
            pc_disc(PGX0 + 2 + x / tot * (PGW - 4), Y - v * a * H, 8.5f, PG);
            pc_disc(PGX0 + 2 + x / tot * (PGW - 4), Y - v * a * H, 6.5f, PK);
        }
#undef PN_AT
        return;
    }
    HW_EACH(ev, song.sel, 0x7FFFFFFFu)
        n++;
    HW_EACH(ev, song.sel, 0x7FFFFFFFu)
        if (i++ + 8u >= n) {
            float x = 28 + (float)(i + 7u - n) * 26.2f, y = Y - clampf(pg_nsrc(ev, from) * a, -1, 1) * H;   /* (fewer than eight: from the right) */
            float h = phit((int)song.sel, -1, 350);
            pc_cap(x, y < Y ? y : Y, x, y < Y ? Y : y, 1.6f, c);
            if (i == n) {                                     /* the newest: a ring goes out from it */
                if (h > 0) pg_ring(x, y, 10 + 20 * (1 - h), 3 * h, PK);
                pc_disc(x, y, 11.0f, PG);
                pc_disc(x, y, 9.0f, PK);
            } else
                pc_disc(x, y, 6.0f, c);
        }
}
static void pg_arp(uint32_t now)
{
    const uint8_t *T = PG_T[pg_pic()];
    const hw_ev_t *ev;
    float span = 60000.0f / (float)(song.g[G_BPM] > 20 ? song.g[G_BPM] : 120) * 6.0f, top = 24, bot = 146;
    int lo = 127, hi = 0, n = 0, i, c = T[song.sel & 3u];
    HW_EACH(ev, song.sel, (uint32_t)span) {
        lo = ev->m < lo ? ev->m : lo;
        hi = ev->m > hi ? ev->m : hi;
        n++;
    }
    if (!TSEL->p[P_AMODE] || drum_track(TSEL) || !n) {       /* off, or nothing held: the climb it would play */
        static const uint8_t TRI[3] = {0, 3, 7};
        uint32_t md = (uint32_t)TSEL->p[P_AMODE], oc = (uint32_t)clamp(TSEL->p[P_AOCT], 1, 4), m = 3u * oc, j;
        for (j = 0; j < 12u; j++) {
            uint32_t s = j % m, idx = md == 2u ? m - 1u - s : md == 3u ? ((j / m) & 1u ? m - 1u - s : s) : md == 4u ? (uint32_t)(hw_rnd((float)j * 1.7f) * (float)m) % m : s;
            float semi = (float)(TRI[idx % 3u] + 12u * (idx / 3u)), y = bot - 20 - semi / (float)(12u * oc) * (float)(30 + 18 * oc);
            pc_disc(24 + (float)j * 17.4f, y, 5.5f, md ? c : PP);
            if (!md) pc_disc(24 + (float)j * 17.4f, y, 3.7f, PG);
        }
        return;
    }
    i = 0;
    HW_EACH(ev, song.sel, (uint32_t)span) {
        float f = 1 - (float)(now - ev->w) / span, x = 222 - (float)(now - ev->w) / span * 206,
              y = bot - (hi > lo ? (float)(ev->m - lo) / (float)(hi - lo) : 0.5f) * (bot - top);
        pc_disc(x, y, i == n - 1 ? 9.0f : 3 + 4 * f, i == n - 1 ? PK : c);
        i++;
    }
}
static void pg_draw(uint32_t now, float lv)
{
    pg_poll(now);
    PGL.dt = (float)(now - PGL.was);
    PGL.dt = PGL.dt > 200 ? 200 : PGL.dt;
    PGL.was = now;
    PGL.peak -= PGL.peak * sat(PGL.dt / 160.0f);                /* the level: up at once, down in a sixth of a second, .. */
    PGL.peak = lv > PGL.peak ? lv : PGL.peak;
    PGL.tail += (PGL.peak - PGL.tail) * sat(PGL.dt / (PGL.peak > PGL.tail ? 200.0f : 1100.0f));   /* .. and as a room lets go of it */
    pc_open(ow_bw ? PIC_LIST : pg_pic());                    /* (B & W: the same bright greys whatever the visual) */
    if (op.pg == OP_FX || op.pg == OP_DFX)
        pg_fx(now);
    else if (op.pg == OP_LFO || op.pg == OP_LFO2)
        pg_lfo(now);
    else if (op.pg == OP_NOTES)
        pg_notes(now);
    else if (op.pg == OP_ARP)
        pg_arp(now);
    else if ((op.pg == OP_EDIT && !(ow_uni(TSEL) >= 0 && op.edit2)) || (op.pg == OP_AMP && ow_uni(TSEL) >= 0))
        pg_wave(now, lv);
    else
        pg_env(now);
}
/* the song's VISUAL, small, in its own colours (hold SEQ): 60 x 46, worked out a pixel at a time */
static int pg_mini(int id, float x, float y)                 /* its colour at x, y of 60 x 46 */
{
#define RR(a, b) sqrtfx((x - (a)) * (x - (a)) + (y - (b)) * (y - (b)))
    static const uint8_t CC[6] = {PW, PK, PY, PR, PB, PG};
    if (id == PIC_LANES) {                                   /* its five lanes in their long S */
        static const uint8_t LC[5] = {PR, PW, PB, PY, PR};
        float o;
        int k;
        if (y < 23 ? x > 44.5f : x < 15.5f)                  /* the bends */
            o = y < 23 ? 7.7f - RR(44.5f, 15.3f) : RR(15.5f, 30.7f) - 7.7f;
        else
            o = y < 15.3f ? y - 7.6f : y < 30.7f ? 23 - y : y - 38.4f;
        o = o * (1 / 2.75f) + 2.5f;
        k = ifloor(o);
        return k >= 0 && k < 5 && absf(o - (float)k - 0.5f) < 0.40f ? LC[k] : PG;
    }
    if (id == PIC_PIVOT) {                                   /* its four shapes, two rows */
        int k = ifloor(x / 15), j = y > 23;
        float u = x - 15 * (float)k - 7.5f, v = y - 23 * (float)j - 11.5f, a = 6.7f;
        const int c = PG_T[id][k > 3 ? 3 : k], dk = PP;
        if (absf(u) > a || absf(v) > a) return PG;
        if (j) v = -v;
        if (k == 0) return (u + a) * (u + a) + (v + a) * (v + a) < 4 * a * a ? c : PG;
        if (k == 1) return u * u + v * v < a * a ? (absf(u) < 0.6f ? PG : (u > 0) == j ? c : dk) : PG;
        if (k == 2) return (u + a) * (u + a) + (v + a) * (v + a) < 4 * a * a && (u - a) * (u - a) + (v - a) * (v - a) < 4 * a * a ? c : PG;
        return u * u + v * v < a * a && u * u + v * v > (j ? 0.0f : 6.0f) ? c : PG;
    }
    if (id == PIC_DOTS) {                                    /* a column a track, some of them sounding */
        static const uint8_t DC[4] = {PR, PY, PS, PK}, ON[4] = {1, 6, 4, 9};
        int i = ifloor(x / 15), j = ifloor((46 - y) / 11.5f);
        float dx = x - 15 * (float)i - 7.5f, dy = 46 - y - 11.5f * (float)j - 5.75f, r;
        i = i > 3 ? 3 : i; j = j > 3 ? 3 : j;
        r = ON[i] >> j & 1 ? 5.1f : 1.0f;
        return dx * dx + dy * dy < r * r ? DC[i] : PG;
    }
    if (id == PIC_ARCS) {
        float d = RR(0, 46);
        int k = (int)(d / 6);
        return k == 0 ? PR : (k & 1) && d < 74 ? (k == 1 ? PY : k == 3 ? PW : k == 5 ? PB : k == 7 ? PR : PY) : PG;
    }
    if (id == PIC_LIST) {                                    /* the track list: a square and a line of steps each */
        int r = ifloor(y / 11.6f);
        float v = y - 11.6f * (float)r, u = x - 13 - 6.6f * pc_fl((x - 13) / 6.6f) - 3.3f;
        r = r > 3 ? 3 : r;
        if (v > 10.4f)
            return PG;
        return x < 10.4f ? PG_T[id][r] : x > 13 && x < 59 && u * u + (v - 5.2f) * (v - 5.2f) < ((ifloor((x - 13) / 6.6f) * 3 + r) % 4 ? 0.9f : 4.4f) ? PK : PG;
    }
    {                                                        /* FOLD */
        float u = x < 24 ? x + y * 0.62f : x - y * 0.62f + 3;
        int k;
        if (x < 24 + 0.0f * y && u < 24) { k = ifloor((u + 6) / 5); return k & 1 ? PP : PG; }
        k = ifloor((x - y * 0.62f - 6) / 6);
        return k < 0 ? (x + y * 0.62f > 23 && x - y * 0.62f < 6 && x + y * 0.62f < 60 ? PP : PG) : k == 0 ? PW : k == 1 ? PR : k == 2 ? PB : k == 3 ? PY : PG;
    }
#undef RR
}
static void pg_thumb(int32_t bx, int32_t by)
{
    int id = pg_pic(), X, Y, q;
    for (Y = 0; Y < 46; Y++)
        for (X = 0; X < 60; X++) {
            int s[3] = {0, 0, 0};
            for (q = 0; q < 9; q++) {
                const uint8_t *p = PC_C(id, pg_mini(id, (float)X + 0.17f + 0.33f * (float)(q % 3), (float)Y + 0.17f + 0.33f * (float)(q / 3)));
                s[0] += p[0]; s[1] += p[1]; s[2] += p[2];
            }
            cv_pset(bx + X, by + Y, OW_RGB(s[0] / 9, s[1] / 9, s[2] / 9));
        }
}
