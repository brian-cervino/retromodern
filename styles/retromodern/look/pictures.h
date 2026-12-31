/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern's five pictures, made for the FM-1 (Dec 22, 2026).
 *
 * The method: one byte a pixel, in the world's frame (cv_px, 240 x 170). A byte is one of the picture's ten colours (0 .. 9)
 * or, at an edge, a mix of two of them (10 .. 234: each pair, one to five sixths). So a shape is drawn once, over what is
 * there, with a clean edge; the insides are filled a run at a time; and sending the frame is one look-up a pixel. Only the
 * firmware's own maths (sin_turns, sqrtfx): no libm. What it needs for a moment lives past the frame (HW_TAIL).
 *
 * What they hear (PM): who plays what, the last hits, 48 bands of the mix (sp_update), and how full the song is (PM.w). */
#define PC_W FB_W
#define PC_H FB_H
#define PC_NI __attribute__((noinline))                       /* one copy each: the flash is what is short here, not the time */
/* ---------------------------------------------------------------- the pencil */
#define PC_FB ((uint8_t *)(void *)cv_px)
#define PC_DOM (HW_TAIL)                                     /* [256] a byte's main colour */
#define PC_MIX (HW_TAIL + 256)                               /* [16 a][b] for a < b: the first of the pair's five bytes */
#define PC_PAL ((uint16_t *)(void *)(HW_TAIL + 512))         /* [256] the screen's colours */
#define PC_TMP (HW_TAIL + 1024)                              /* 8356 bytes for a picture's own use */
static int pc_id;
static uint16_t pc_c16(int r, int g, int b)                  /* as the panel takes it (sent straight there: B & W's grey neutral here) */
{
    uint16_t c = (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3);
    return swap16(ow_bw ? ow_bw_px(c) : c);
}
static PC_NI void pc_open(int id)
{
    int a, b, q, c = PC_N, i;
    pc_id = id;
    for (a = 0; a < PC_N; a++) {
        const uint8_t *A = PC_C(id, a);
        PC_DOM[a] = (uint8_t)a;
        PC_PAL[a] = pc_c16(A[0], A[1], A[2]);
        for (b = a + 1; b < PC_N; b++) {
            const uint8_t *B = PC_C(id, b);
            PC_MIX[16 * a + b] = (uint8_t)c;
            for (q = 1; q < 6; q++, c++) {
                int v[3];
                for (i = 0; i < 3; i++)
                    v[i] = (A[i] * (6 - q) + B[i] * q + 3) / 6;
                PC_DOM[c] = (uint8_t)(q < 3 ? a : b);
                PC_PAL[c] = pc_c16(v[0], v[1], v[2]);
            }
        }
    }
    for (i = 0; i < PC_W * PC_H / 4; i++)
        g_fb_w[i] = 0;
}
static inline uint8_t pc_mix(int a, int b, int q)            /* a, with q sixths (1 .. 5) of b */
{
    return (uint8_t)(a == b ? a : a < b ? PC_MIX[16 * a + b] + q - 1 : PC_MIX[16 * b + a] + 5 - q);
}
static inline void pc_put(uint8_t *p, int c, int q)          /* q sixths of c over what is there */
{
    if (q >= 6)
        *p = (uint8_t)c;
    else if (q > 0) {
        int d = PC_DOM[*p];
        if (d != c)
            *p = pc_mix(d, c, q);
    }
}
static inline int pc_q(float cov) { cov = cov * 8.7f - 0.85f; return cov <= 0 ? 0 : (int)cov; }   /* a share 0 .. 1 to sixths, a little hard */
static inline float pc_fl(float v) { return (float)ifloor(v); }
/* a run on row Y from x = a to b; cs: how much its edges lean (1 upright); k: how much of the row it takes */
static PC_NI void pc_edge(uint8_t *r, int i, int n, float a, float b, float cs, float k, int c)
{
    i = i < 0 ? 0 : i; n = n > PC_W ? PC_W : n;
    for (; i < n; i++) {
        float x = (float)i + 0.5f, l = (x - a) * cs + 0.5f, h = (b - x) * cs + 0.5f;
        pc_put(r + i, c, pc_q((sat(l) + sat(h) - 1) * k));
    }
}
static PC_NI float psq(float x) { return sqrtfx(x); }
static PC_NI void pc_run(int Y, float a, float b, float cs, float k, int c)
{
    uint8_t *r;
    int i0, i1, f0, f1;
    float s = 0.5f / cs;
    if (Y < 0 || Y >= PC_H || k <= 0 || b <= a || b < -4 || a > PC_W + 4)
        return;
    a = a < -8 ? -8 : a; b = b > PC_W + 8 ? PC_W + 8 : b;
    r = PC_FB + Y * PC_W;
    i0 = ifloor(a - s); i1 = ifloor(b + s) + 1;
    f0 = ifloor(a + s + 0.5f); f1 = ifloor(b - s + 0.5f);    /* the pixels wholly in: f0 .. f1 - 1 */
    if (k < 1 || f1 <= f0) {
        pc_edge(r, i0, i1, a, b, cs, k, c);
        return;
    }
    pc_edge(r, i0, f0, a, b, cs, 1, c);
    pc_edge(r, f1, i1, a, b, cs, 1, c);
    f0 = f0 < 0 ? 0 : f0; f1 = f1 > PC_W ? PC_W : f1;
    for (; f0 < f1; f0++)
        r[f0] = (uint8_t)c;
}
static PC_NI void pc_disc(float cx, float cy, float r, int c)
{
    int X, Y, y0, y1, big = r > 6;
    float ro, ri, r2 = r * r, i2r;
    if (r < 0.3f)
        return;
    i2r = 0.5f / r; ro = (r + 0.5f) * (r + 0.5f); ri = r > 0.5f ? (r - 0.5f) * (r - 0.5f) : 0;
    y0 = ifloor(cy - r - 0.5f); y1 = ifloor(cy + r + 0.5f) + 1;
    y0 = y0 < 0 ? 0 : y0; y1 = y1 > PC_H ? PC_H : y1;
    for (Y = y0; Y < y1; Y++) {
        float dy = (float)Y + 0.5f - cy, w = ro - dy * dy, h, x;
        uint8_t *p = PC_FB + Y * PC_W;
        int a, b, f0 = 9999, f1 = 0;
        if (w <= 0)
            continue;
        w = psq(w);
        a = ifloor(cx - w); b = ifloor(cx + w) + 1;
        if (big && (h = ri - dy * dy) > 0) {                 /* the inside, a run */
            h = psq(h);
            f0 = ifloor(cx - h + 0.5f); f1 = ifloor(cx + h + 0.5f);
            if (f0 < 0) f0 = 0;
            if (f1 > PC_W) f1 = PC_W;
            for (X = f0; X < f1; X++)
                p[X] = (uint8_t)c;
        }
        a = a < 0 ? 0 : a; b = b > PC_W ? PC_W : b;
        for (X = a; X < b; X++) {
            if (X == f0) {
                X = f1 > f0 ? f1 : f0;
                if (X >= b)
                    break;
            }
            x = (float)X + 0.5f - cx;
            pc_put(p + X, c, pc_q((r2 - x * x - dy * dy) * i2r + 0.5f));
        }
    }
}
static PC_NI void pc_cap(float x0, float y0, float x1, float y1, float r, int c)   /* a thick line with round ends, upright or level */
{
    pc_disc(x0, y0, r, c);
    pc_disc(x1, y1, r, c);
    if (x0 == x1) {
        int Y;
        for (Y = ifloor(y0); Y <= ifloor(y1); Y++)
            pc_run(Y, x0 - r, x0 + r, 1, 1, c);
    } else {
        int Y;
        for (Y = ifloor(y0 - r); Y <= ifloor(y0 + r); Y++) {
            float k = sat((float)Y + 1 - (y0 - r)), k2 = sat(y0 + r - (float)Y);
            pc_run(Y, x0, x1, 1, k < k2 ? k : k2, c);
        }
    }
}
/* (0.9.2) nine rows at a time; nine rows that are as they were are not sent again: less to send, so a page can move more often. After
 * anything else was on the screen (ui.force, and the box gone: hw.sig_strip 0) all of them go */
static uint32_t pc_was[PC_H / HW_CR + 1u] __attribute__((section(".pool")));
static uint8_t pc_all;                                       /* 1: send the whole picture (another page may have drawn there) */
static PC_NI void pc_show(void)
{
    uint32_t r0, rows, c = 0, n = 0, i, all = ui.force || pc_all || !hw.sig_strip;
    pc_all = 0;
    for (r0 = 0; r0 < PC_H; r0 += rows, c++) {
        uint16_t *o = HW_CH + (n & 1u) * HW_CR * FB_W;
        const uint8_t *p = PC_FB + r0 * PC_W;
        const uint32_t *w = (const uint32_t *)(const void *)p;
        const uint16_t *pal = PC_PAL;
        uint32_t h = 2166136261u + (uint32_t)pc_id;
        rows = PC_H - r0 < HW_CR ? PC_H - r0 : HW_CR;
        for (i = 0; i < rows * PC_W / 4u; i++)
            h = (h ^ w[i]) * 16777619u + (h >> 15);
        if (!all && h == pc_was[c])
            continue;
        pc_was[c] = h;
        n++;
        for (i = 0; i < rows * PC_W; i++)
            o[i] = pal[p[i]];
        ow_world_blit(o, HW_Y0 + r0, rows);
        OW_LOOP_POLL();
    }
}

/* ---------------------------------------------------------------- the ears */
#define PM_LV 8
static struct {
    int L, P, B, D;                                          /* the tracks: tune, chords, bass, drums (-1: none) */
    float pos, t, dt, rate, lead, kick, snare;               /* pos: the clock in 16ths, no jumps; rate: this frame in 40 ms */
    float cn[4], bn, ln, lx, bh, lh, kk, sn;                 /* smoothed: the chord's notes, the bass's, the tune's, the hits */
    float s[48], ph[48], b8[8], w, mx, rms;                  /* the bands; a clock a band; eight broad bands; how full */
    uint32_t was, t0, ln_, evn, down;
    float px, amp;                                           /* the newest note played: its place, how alive the keys are */
    struct { float x, t, rel, a, pos; uint8_t m, k, dr, fresh; } lv[PM_LV];   /* what is played on the keys (pm_live) */
    struct { float pos, x; } rd[12];                         /* where the last notes played began */
    uint8_t rdn, nlv, run, kb;
} PM __attribute__((section(".pool")));
static PC_NI float ps(float a, float b, float x) { return smooth01((x - a) / (b - a)); }
static PC_NI float psin(float rad) { return sin_turns(rad * 0.15915494f); }
static PC_NI float pcos(float rad) { return cos_turns(rad * 0.15915494f); }
/* *s goes k of the way to `to` in 40 ms, whatever the frame takes */
static PC_NI float pl(float *s, float to, float k) { float q = k * PM.rate; return *s += (to - *s) * (q / (1 - k + q)); }
static PC_NI float pbnd(float u) { float f = clampf(u, 0, 1) * 46.99f; int i = (int)f; f -= (float)i; return PM.s[i] * (1 - f) + PM.s[i + 1] * f; }
static PC_NI float pbnd_avg(float a, float b) { float t = 0; int i; for (i = 0; i < 5; i++) t += pbnd(a + (b - a) * (float)i * 0.25f); return t * 0.2f; }
static PC_NI float phash(uint32_t x, uint32_t y) { uint32_t h = x * 374761393u + y * 668265263u; h = (h ^ h >> 13) * 1274126177u; return (float)((h ^ h >> 16) & 0xffffu) * (1.0f / 65535.0f); }
static PC_NI float phit(int k, int lane, float ms)                 /* the last hit of a drum (lane < 0: any note): 1 .. 0 */
{
    const hw_ev_t *ev;
    float b = 0;
    uint32_t now = fm1_ms;
    if (k < 0)
        return 0;
    HW_EACH(ev, (uint32_t)k, (uint32_t)ms)
        if (lane < 0 || ev->lane == lane) {
            float v = 1.0f - (float)(now - ev->w) / ms;
            b = v > b ? v : b;
        }
    return b;
}
static PC_NI int pheld(int k, float *n)                            /* a note of the track held now */
{
    int i;
    if (k >= 0)
        for (i = 0; i < NVOICE; i++)
            if (trk[k].v[i].active && trk[k].v[i].gate) {
                *n = (float)trk[k].v[i].note;
                return 1;
            }
    return 0;
}
static int plen(int k) { return trk[k].p[P_SLEN] > 0 ? trk[k].p[P_SLEN] : 16; }
/* the note track k sounds at 16th s, ties followed back to where it began, or 0 */
static PC_NI const step_t *pat(int k, int s, int *start)
{
    const track_t *t = &trk[k];
    int len = plen(k), n = 0, q = ((s % len) + len) % len;
    if (!song.playing) {                                     /* (stopped, the steps say nothing: the keys do) */
        *start = 0;
        return 0;
    }
    while (t->step[q].time == ST_TIE && n < len) {
        n++;
        q = q ? q - 1 : len - 1;
    }
    *start = s - n;
    return t->step[q].time == ST_NOTE ? &t->step[q] : 0;
}
static PC_NI const step_t *pstart(int k, int s)                    /* the note that begins at 16th s, or 0 */
{
    int len;
    const step_t *e;
    if (k < 0 || s < 0 || !song.playing)
        return 0;
    len = plen(k);
    e = &trk[k].step[s % len];
    return e->time == ST_NOTE ? e : 0;
}
static PC_NI float ppitch(const step_t *e) { return clampf(((float)e->note[0] - 70) * (1.0f / 17), 0, 1); }
static PC_NI int ptune(int i, float *g, float *p)                  /* the tune's note at place i of the last 16: how long ago, how high */
{
    int cur = ifloor(PM.pos), s = cur - ((cur - i) & 15);
    const step_t *e = pstart(PM.L, s);
    if (!e)
        return 0;
    *g = PM.pos - (float)s;
    *p = ppitch(e);
    return 1;
}
/* What is played on the keys (0.9.1): stopped, every note that starts; playing, the selected track's while a key is down, and any note its
 * steps do not have. Each key has its own place (x: low to high, 0 .. 1; a drum: its lane), is bright while it is held and fades when let go */
static PC_NI int pm_steps(uint32_t k, uint32_t m, int dr)
{
    int q, j;
    for (q = 0; q < 2; q++) {
        const step_t *e = &trk[k].step[(trk[k].seq_idx + (uint32_t)plen((int)k) - (uint32_t)q) % (uint32_t)plen((int)k)];
        if (e->time != ST_NOTE)
            continue;
        if (dr)
            for (j = 0; j < 8; j++)
                if ((e->hit >> j & 1u) && HW_LANE[j] == HW_LANE[drum_lane(m) & 7u])
                    return 1;
        for (j = 0; j < e->n && j < 4; j++)
            if (e->note[j] == m)
                return 1;
    }
    return 0;
}
static PC_NI void pm_live(void)
{
    uint32_t j, i, n;
    for (i = 0; i < PM_LV; i++)
        PM.lv[i].fresh = 0;
    if (hw.evn - PM.evn > HW_NEV)
        PM.evn = hw.evn - HW_NEV;
    for (; PM.evn != hw.evn; PM.evn++) {
        const hw_ev_t *e = &hw.ev[PM.evn % HW_NEV];
        int dr = drum_track(&trk[e->k]);
        if (fm1_ms - e->w > 400u || (song.playing && (e->k != song.sel || (!(kb_prev & ~kb_layer) && pm_steps(e->k, e->m, dr)))))
            continue;
        for (n = 0, i = 0; i < PM_LV; i++) {                 /* the same key again, or the one longest gone */
            if (PM.lv[i].a > 0 && PM.lv[i].m == e->m && PM.lv[i].k == e->k) { n = i; break; }
            if (PM.lv[i].a < PM.lv[n].a || (PM.lv[i].a == PM.lv[n].a && PM.lv[i].t > PM.lv[n].t)) n = i;
        }
        if (!dr) {                                           /* two octaves and a bit across, wherever the hands are */
            if (!PM.kb) PM.kb = (uint8_t)(e->m > 12 ? e->m / 12u * 12u : 12);
            if (e->m < PM.kb) PM.kb = e->m;
            if (e->m > PM.kb + 26) PM.kb = (uint8_t)(e->m - 26);
        }
        PM.lv[n].m = e->m; PM.lv[n].k = e->k; PM.lv[n].dr = (uint8_t)dr; PM.lv[n].fresh = 1;
        PM.lv[n].t = (float)(fm1_ms - e->w) * 0.001f; PM.lv[n].rel = 0; PM.lv[n].a = 1; PM.lv[n].pos = PM.pos;
        PM.lv[n].x = dr ? ((float)e->lane + 0.5f) * 0.125f : (float)(e->m - PM.kb) * (1.0f / 26);
        if (!dr) {
            PM.px = PM.lv[n].x;
            PM.rd[PM.rdn % 12u].pos = PM.pos; PM.rd[PM.rdn++ % 12u].x = PM.px;
        }
    }
    PM.amp = 0; PM.nlv = 0;
    for (i = 0; i < PM_LV; i++) {
        int held = 0;
        if (PM.lv[i].a <= 0)
            continue;
        if (!PM.lv[i].dr)
            for (j = 0; j < NVOICE; j++) {
                const voice_t *v = &trk[PM.lv[i].k].v[j];
                held |= v->active && v->gate && v->note == PM.lv[i].m;
            }
        if (!PM.lv[i].fresh) PM.lv[i].t += PM.dt;
        if (!held) PM.lv[i].rel += PM.dt;
        PM.lv[i].a = (1 - 0.3f * sat(PM.lv[i].t * 4)) * sat(1 - PM.lv[i].rel * 2);
        if (PM.lv[i].a > PM.amp) PM.amp = PM.lv[i].a;
        PM.nlv++;
    }
}
#define PM_EACH(i) for (i = 0; i < PM_LV; i++) if (PM.lv[i].a > 0)
static PC_NI void pc_listen(uint32_t now, const hw_t *T)
{
    uint32_t k, i = trk[0].seq_idx;
    float ms = 15000.0f / (float)(song.g[G_BPM] > 20 ? song.g[G_BPM] : 120), f, n, e = 0, db;
    int c, q, st;
    const step_t *h;
    PM.L = PM.P = PM.B = PM.D = -1;
    for (k = 0; k < NTRK; k++) {
        int kd = T[k].kind;
        if (kd == HK_DRUM) PM.D = (int)k;
        else if (kd == HK_UNDER) PM.B = (int)k;
        else if (kd == HK_PAD || kd == HK_DRONE || kd == HK_GROUND) PM.P = (int)k;
        else if (kd != 0xFF) PM.L = (int)k;
    }
    if (PM.L < 0) {                                          /* no lead: of two chord sounds, the one with fewer notes at once has the tune */
        float best = 99, most = -1;
        int bi = -1, mi = -1;
        for (k = 0, c = 0; k < NTRK; k++)
            if (T[k].kind == HK_PAD || T[k].kind == HK_DRONE || T[k].kind == HK_GROUND) {
                int nn = 0, hh = 0, len = plen((int)k);
                float m;
                for (q = 0; q < len; q++)
                    if (trk[k].step[q].time == ST_NOTE)
                        nn += trk[k].step[q].n, hh++;
                m = hh ? (float)nn / (float)hh : 50;
                c++;
                if (m < best) best = m, bi = (int)k;
                if (m < 50 && m > most) most = m, mi = (int)k;
            }
        if (c > 1 && bi != mi && best < 50)
            PM.L = bi, PM.P = mi;
    }
    PM.dt = PM.ln_ ? (float)(now - PM.ln_) * 0.001f : 0.08f;
    PM.dt = PM.dt > 0.25f ? 0.25f : PM.dt;                   /* (back from another page: no leap) */
    PM.ln_ = now;
    PM.rate = PM.dt * 25.0f;
    PM.t += PM.dt;
    if (i != PM.was)
        PM.was = i, PM.t0 = now;
    f = (float)(now - PM.t0) / ms;
    if (song.playing)
        PM.pos = (float)i + (f > 1 ? 1 : f);
    else                                                     /* stopped, the clock runs on: what is played has somewhere to go */
        PM.pos += PM.dt * 1000.0f / ms;
    if (PM.run != song.playing || PM.pos > 1e6f) {
        PM.run = song.playing;
        if (PM.pos > 1e6f) PM.pos = 0;
        for (c = 0; c < 12; c++) PM.rd[c].pos = -999;
    }
    pm_live();
    h = PM.P < 0 ? 0 : pat(PM.P, (int)i, &st);
    if (h && h->n)
        for (c = 0; c < 4; c++)
            pl(&PM.cn[c], sat(((float)h->note[c < h->n ? c : h->n - 1] - 55) * (1.0f / 22)), 0.34f);
    if (pheld(PM.B, &n)) pl(&PM.bn, sat((n - 36) * 0.05f), 0.40f);
    if (pheld(PM.L, &n)) pl(&PM.ln, sat((n - 70) * (1.0f / 15)), 0.55f);
    if (PM.L >= 0 && pat(PM.L, (int)i, &st)) pl(&PM.lx, (float)(st & 15) * (1.0f / 15), 0.55f);
    for (c = 0, q = 0; c < PM_LV; c++)                       /* the keys lead: the chord's places, the tune's */
        if (PM.lv[c].a > 0 && !PM.lv[c].dr && !song.playing)
            pl(&PM.cn[q++ & 3], PM.lv[c].x, 0.34f);
    if (PM.amp > 0.3f && !drum_track(TSEL))
        pl(&PM.ln, PM.px, 0.55f), pl(&PM.lx, PM.px, 0.55f);
    pl(&PM.bh, phit(PM.B, -1, 420), 0.6f);
    f = phit(PM.L, -1, 500);
    pl(&PM.lh, f > PM.amp ? f : PM.amp, 0.6f);
    pl(&PM.kk, phit(PM.D, 0, 420), 0.7f);
    pl(&PM.sn, phit(PM.D, 1, 320), 0.7f);
    for (k = 0; k < 256u; k++) {                             /* how loud, then how full: against the song's own loudest */
        float a = (float)(ow_lr.l[k] + ow_lr.r[k]) * (1.0f / 65536);
        e += a * a;
    }
    e *= 1.0f / 256;
    if (PM.mx == 0) PM.mx = -17;
    pl(&PM.rms, e, e > PM.rms ? 0.10f : 0.045f);
    db = 3.0103f * sp_lg2(PM.rms + 1e-9f);
    if (db > PM.mx) pl(&PM.mx, db, 0.3f);
    f = ps(PM.mx - 14, PM.mx - 2, db);
    n = PM.amp * (0.22f + 0.07f * (float)PM.nlv);            /* a key played is never too quiet to see */
    pl(&PM.w, f > n ? f : n, PM.amp > 0.3f ? 0.2f : 0.09f);
    sp.frame = ~hw.frame;
    sp_update();
    for (c = 0; c < 48; c++) {                               /* low bands move like heavy things, high ones like light ones */
        float u = (float)c * (1.0f / 47), v = e > 1e-8f ? sp.band[c] : 0;
        pl(&PM.s[c], v, v > PM.s[c] ? 0.30f + 0.5f * u : 0.10f + 0.28f * u);
        PM.ph[c] += PM.dt * (0.5f + 2.2f * u) * (0.25f + 2.0f * PM.s[c]);
    }
    for (c = 0; c < 8; c++)
        pl(&PM.b8[c], pbnd_avg(0.02f + 0.12f * (float)c, 0.10f + 0.12f * (float)c), 0.45f);
}
/* the tune's mark: a disc with an eye while it is new; a ring of the ground keeps it clear */
static PC_NI void pc_note(float x, float y, float g, int c, int eye)
{
    float r = 3.6f + 4.8f * ps(6, 0, g);
    pc_disc(x, y, r + 2, PG);
    pc_disc(x, y, r, c);
    if (g < 2)
        pc_disc(x, y, r * 0.46f, eye);
}

/* ---------------------------------------------------------------- LANES (0.9.4): five lanes side by side in one long S, a band each, low to high. They set out from the top left and reach as far as the song is full; the
 * beat runs along them, and round both bends; the tune rides the lane of its pitch. (0.9.5) the whole S is always there, thin; notes make it thick, a drum
 * alone runs the whole way on its own lane, and with nothing playing a slow swell goes round */
#define LP_RM 28.5f
#define LP_W 10.4f
static float lp_xr = 170, lp_xl = 70;
static PC_NI void lp_at(float s, float o, float *x, float *y)
{
    float hl = 3.14159f * LP_RM, m = lp_xr - lp_xl, th;
    if (s < lp_xr) { *x = s; *y = 28 + o; return; }
    s -= lp_xr;
    if (s < hl) { th = s / LP_RM - 1.5708f; *x = lp_xr + (LP_RM - o) * pcos(th); *y = 56.5f + (LP_RM - o) * psin(th); return; }
    s -= hl;
    if (s < m) { *x = lp_xr - s; *y = 85 - o; return; }
    s -= m;
    if (s < hl) { th = s / LP_RM - 1.5708f; *x = lp_xl - (LP_RM + o) * pcos(th); *y = 113.5f + (LP_RM + o) * psin(th); return; }
    s -= hl; *x = lp_xl + s; *y = 142 + o;
}
static PC_NI float lp_ang(float dx, float dy)                /* 0 .. pi round a bend, dx > 0 */
{
    float a = absf(dy), t = a < dx ? a / dx : dx / a, v = t * (1.0584f - 0.273f * t);
    if (a >= dx) v = 1.5708f - v;
    return 1.5708f + (dy < 0 ? -v : v);
}
enum { LP_LEN = 700 };
static uint8_t lp_b16[5];                                    /* a lane's road, a thin line all of the S (0.9.5): half its width in 16ths */
static inline int lp_road(int j, int D) { int q = ((lp_b16[j] - D + 8) * 6 + 8) >> 4; return q <= 0 ? 0 : q > 6 ? 6 : q; }
static inline void lp_px(uint8_t *p, int c, int b, int q)    /* the road b sixths, lit q sixths over it */
{
    q = q <= 0 ? b : q >= 6 ? 6 : b + ((6 - b) * q + 3) / 6;
    if (q >= 6) *p = (uint8_t)c; else if (q > 0) *p = pc_mix(PG, c, q);
}
static inline void lp_dot(uint8_t *p, float o, float s, const uint8_t *h1, const uint8_t *h2, const uint8_t *C, const uint8_t *P)
{
    int j, i, D, q;
    o = o * (1 / LP_W) + 2.5f; if (o <= 0) return; j = (int)o; if (j > 4) return;
    i = (int)s; i = (i < 0 ? 0 : i >= LP_LEN ? LP_LEN - 1 : i) + j * LP_LEN;
    D = (int)(16 * absf(o - (float)j - 0.5f) * LP_W);
    lp_px(p, C[j], lp_road(j, D), h1[i] ? ((h1[i] - D + 8) * 6 + 8) >> 4 : 0);
    if (h2[i]) { q = ((h2[i] - D + 8) * 6 + 8) >> 4; if (q >= 6) *p = P[j]; else if (q > 0) pc_put(p, P[j], q); }
}
static PC_NI void pc_lanes(void)
{
    enum { LEN = LP_LEN };
    static const uint8_t CC[5] = {PR, PW, PB, PY, PR}, CP[5] = {PG, PB, PW, PG, PG};
    static float op[5], lv[5];
    static uint8_t pu[5][16] __attribute__((section(".pool"))), hi[5][32] __attribute__((section(".pool")));
    static float hv[5], quiet = 9, rest = 1, notes;
    float loud = PM.amp; int snd = PM.amp > 0;
    static int was = -1;
    uint8_t *h1 = PC_TMP, *h2 = PC_TMP + 5 * LEN;
    const float W = ps(0.06f, 0.88f, PM.w), V = 25.5f;
    int j, k, i, X, Y, a, cur = ifloor(PM.pos);
    if (cur < was || cur > was + 32) { for (j = 0; j < 80; j++) pu[j >> 4][j & 15] = 0; for (j = 0; j < 160; j++) hi[j >> 5][j & 31] = 0; }
    was = cur;
    for (i = 0; i < 10 * LEN; i++) h1[i] = 0;
    hv[0] = phit(PM.D, 0, 300); hv[1] = maxf(phit(PM.D, 5, 300), phit(PM.D, 6, 300)); hv[2] = phit(PM.D, 1, 300); hv[3] = phit(PM.D, 7, 300);   /* the kit, low to high: a lane each */
    hv[4] = maxf(maxf(phit(PM.D, 2, 200), phit(PM.D, 3, 300)), phit(PM.D, 4, 300));
    for (j = 0; j < 5; j++) loud = maxf(loud, hv[j]);
    for (k = 0; k < NTRK && !snd; k++) if (!drum_track(&trk[k])) for (i = 0; i < NVOICE; i++) snd |= trk[k].v[i].active && trk[k].v[i].gate;
    pl(&notes, snd ? 1 : 0, snd ? 0.22f : 0.05f);            /* notes light the lanes from the left, drums only run along them */
    quiet = loud > 0 || snd || W > 0.05f ? 0 : quiet + PM.dt;
    pl(&rest, quiet > 1.6f ? 1 : 0, quiet > 1.6f ? 0.05f : 0.25f);
    for (j = 0; j < 5; j++) {
        float v = pbnd_avg(0.02f + 0.19f * (float)j, 0.18f + 0.19f * (float)j), J = (float)j, key = 0, R, w; int e = cur - (j & 1), q = e >> 1;
        pl(&lv[j], v, 0.14f);
        v = sat(v + (j == 0 ? 0.6f * PM.kk : j == 3 ? 0.5f * PM.sn : 0));
        PM_EACH(k) if ((int)(PM.lv[k].x * 4.99f) == j) key = maxf(key, PM.lv[k].a);
        if (e >= 0) {
            uint8_t z = (uint8_t)(255 * v);
            if (!(e & 1) && PM.pos - (float)cur < 0.75f && z > pu[j][q & 15]) pu[j][q & 15] = z;
            pu[j][(q + 1) & 15] = 0;
        }
        pl(&op[j], sat(0.10f + 0.95f * ps(0.07f * J, 0.42f + 0.09f * J, W) + 0.12f * lv[j] + 0.40f * key), key > 0 ? 0.25f : 0.10f);
        R = (70 + 660 * op[j]) * notes; if (R < 4) R = 0; w = 3.0f + 2.0f * sat(0.35f * W + lv[j] + key);
        for (i = 0; i < LEN && (float)i < R; i++) { float d = R - (float)i; h1[j * LEN + i] = (uint8_t)(16 * (d < w ? psq(w * w - (w - d) * (w - d)) : w)); }
        if (cur >= 0) { uint8_t z = (uint8_t)(255 * hv[j]); if (hv[j] > 0.55f && z > hi[j][cur & 31]) { if (!hi[j][(cur - 1) & 31] || PM.pos - (float)cur > 0.35f || hv[j] > 0.9f) hi[j][cur & 31] = z; } hi[j][(cur + 1) & 31] = 0; }
        lp_b16[j] = (uint8_t)(16 * (1.15f + 1.5f * hv[j]));
        for (k = 0; k < 28; k++) {                           /* a hit runs the whole way, past where the lane is lit */
            int n = cur - k, i0, i1; float c, h, rr = 4.6f, d, z;
            if (n < 0 || !hi[j][n & 31]) continue;
            c = (PM.pos - (float)n) * V; h = j == 4 ? 1.5f : j == 0 ? 13 : 8; i0 = (int)maxf(0, c - h - rr); i1 = (int)minf((float)(LEN - 1), c + h + rr);
            for (i = i0; i <= i1; i++) if ((float)i > R - w) { d = absf((float)i - c) - h; z = d > 0 ? rr * rr - d * d : rr * rr; if (z > 0) { z = 16 * psq(z); if (z > h1[j * LEN + i]) h1[j * LEN + i] = (uint8_t)z; } }
        }
        if (rest > 0.02f) for (k = 0; k < 2; k++) {          /* nothing playing: a slow swell goes round, lane after lane */
            float c = PM.t * 46 - J * 26 + (float)k * 450, d, z; int i0, i1; c -= 900 * pc_fl(c * (1.0f / 900)); c -= 100;
            i0 = (int)maxf(0, c - 96); i1 = (int)minf((float)(LEN - 1), c + 96);
            for (i = i0; i <= i1; i++) { d = 1 - absf((float)i - c) * (1.0f / 96); z = d * d * (3 - 2 * d) * rest; z = 16 * (1.15f + 3.1f * z); if (z > 18 && z > h1[j * LEN + i]) h1[j * LEN + i] = (uint8_t)z; }
        }
        for (k = 0; k < 14; k++) {
            int n = (cur >> 1) - k; float L, c, h, r = w * 0.42f; int i0, i1;
            if (n < 0 || (L = (float)pu[j][n & 15] * (1.0f / 255)) < 0.06f) continue;
            c = (PM.pos - (float)(2 * n) - (float)(j & 1)) * V; h = 1 + 17 * sat(L * 1.2f);
            i0 = (int)maxf(0, c - h - r); i1 = (int)minf((float)(LEN - 1), c + h + r); if ((float)i1 > R - w) i1 = (int)(R - w);
            for (i = i0; i <= i1; i++) { float d = absf((float)i - c) - h, z = d > 0 ? r * r - d * d : r * r; if (z > 0) { z = 16 * psq(z); if (z > h2[j * LEN + i]) h2[j * LEN + i] = (uint8_t)z; } }
        }
    }
    pl(&lp_xr, 164 + 24 * PM.cn[2], 0.05f); pl(&lp_xl, 54 + 24 * PM.bn, 0.05f);
    {
        const float HL = 3.14159f * LP_RM, s1 = lp_xr, s2 = s1 + HL, s3 = s2 + lp_xr - lp_xl, s4 = s3 + HL;
        const int xr = (int)(lp_xr + 0.5f), xl = (int)(lp_xl + 0.5f);
        for (Y = 0; Y < PC_H; Y++) {
            uint8_t *p = PC_FB + Y * PC_W; const float y = (float)Y + 0.5f;
            int leg = Y < 56 ? 0 : Y < 113 ? 1 : 2, xa = leg ? xl : 0, xb = leg == 2 ? PC_W : xr, dir = leg == 1 ? -1 : 1; float o, d;
            o = (leg == 0 ? y - 28 : leg == 1 ? 85 - y : y - 142) * (1 / LP_W) + 2.5f; j = ifloor(o);
            if (j >= 0 && j < 5) {                           /* a straight leg: one lane, one distance, the whole row */
                const uint8_t *g1, *g2; int L2, D, q, b; float sx = leg == 0 ? (float)xa + 0.5f : leg == 1 ? s2 + lp_xr - (float)xa - 0.5f : s4 + (float)xa + 0.5f - lp_xl;
                d = absf(o - (float)j - 0.5f) * LP_W; D = (int)(16 * d); i = (int)sx; g1 = h1 + j * LEN; g2 = h2 + j * LEN; b = lp_road(j, D);
                for (X = xa; X < xb; X++, i += dir) {
                    int n = i < 0 ? 0 : i >= LEN ? LEN - 1 : i;
                    if (!g1[n]) { if (b) lp_px(p + X, CC[j], b, 0); continue; }
                    lp_px(p + X, CC[j], b, ((g1[n] - D + 8) * 6 + 8) >> 4);
                    if ((L2 = g2[n])) { q = ((L2 - D + 8) * 6 + 8) >> 4; if (q >= 6) p[X] = CP[j]; else if (q > 0) pc_put(p + X, CP[j], q); }
                }
            }
            if (leg == 0 || leg == 1) {                      /* the bend on the right */
                const float dy = y - 56.5f, m2 = 3080 - dy * dy;
                if (m2 > 0) for (X = xr; X < PC_W; X++) {
                    float dx = maxf((float)X + 0.5f - lp_xr, 0.01f), r2 = dx * dx + dy * dy; if (r2 > 3080) break;
                    if (r2 < 6.2f) continue;
                    lp_dot(p + X, LP_RM - psq(r2), s1 + LP_RM * lp_ang(dx, dy), h1, h2, CC, CP);
                }
            }
            if (leg) {                                       /* the bend on the left */
                const float dy = y - 113.5f; if (dy * dy < 3080) for (X = xl - 1; X >= 0; X--) {
                    float dx = maxf(lp_xl - (float)X - 0.5f, 0.01f), r2 = dx * dx + dy * dy; if (r2 > 3080) break;
                    if (r2 < 6.2f) continue;
                    lp_dot(p + X, psq(r2) - LP_RM, s3 + LP_RM * lp_ang(dx, dy), h1, h2, CC, CP);
                }
            }
        }
    }
    for (a = 27 + 11; a >= 0; a--) {
        const step_t *e = a < 27 ? pstart(PM.L, cur - a) : 0; float ag, x, y, r;
        if (!e && a < 27) continue;
        ag = PM.pos - (e ? (float)(cur - a) : PM.rd[a - 27].pos); if (ag < 0 || ag > 27) continue;
        j = (int)((e ? ppitch(e) : PM.rd[a - 27].x) * 4.99f);
        if (6 + ag * V > 64 + 660 * op[j]) continue;
        lp_at(6 + ag * V, ((float)j - 2) * LP_W, &x, &y); r = 5.4f + 3.4f * ps(5, 0, ag);
        pc_disc(x, y, r + 1.8f, PG); pc_disc(x, y, r, PK); pc_disc(x, y, r * 0.44f, PR);
    }
}
/* ---------------------------------------------------------------- PIVOT (0.9.1): four columns, one a track in its own colour and
 * shape: a disc the drums, a quarter the bass, two halves the chords, a leaf the tune. Low, middle, high from the bottom up; a
 * note lights its tile and turns it a quarter round. Tiles at rest stay dark */
#define PV_S 52.0f
static PC_NI void pv_span(int Y, float l, float lc, float r, float rc, float k, int c, int L)
{
    uint8_t *p = PC_FB + Y * PC_W;
    int X = ifloor(l - 0.5f / lc), e = ifloor(r + 0.5f / rc) + 1, q, in = L >= 6 ? c : pc_mix(PG, c, L);
    X = X < 0 ? 0 : X; e = e > PC_W ? PC_W : e;
    for (; X < e; X++) {
        float x = (float)X + 0.5f, v = (sat((x - l) * lc + 0.5f) + sat((r - x) * rc + 0.5f) - 1) * k;
        q = pc_q(v);
        if (q >= 6)
            p[X] = (uint8_t)in;
        else if (q > 0 && !p[X] && (q = (q * L + 3) / 6) > 0)
            p[X] = q >= 6 ? (uint8_t)c : pc_mix(PG, c, q);
    }
}
/* what is inside nd discs and nh half planes (all of them), row by row */
static PC_NI void pv_shape(int nd, const float *d, int nh, const float *h, float y0, float y1, int c, int L)
{
    int Y, i;
    for (Y = y0 < 0 ? 0 : ifloor(y0); Y < PC_H && (float)Y < y1; Y++) {
        float y = (float)Y + 0.5f, l = -9, r = PC_W + 9, lc = 1, rc = 1, k = 1;
        for (i = 0; i < nd && k > 0; i++) {
            float R = d[3 * i + 2], v = absf(y - d[3 * i + 1]), w;
            k = minf(k, sat(R - v + 0.5f));
            if (k <= 0) break;
            v = v > R - 0.3f ? R - 0.3f : v;
            w = psq(R * R - v * v);
            if (d[3 * i] - w > l) l = d[3 * i] - w, lc = w / R;
            if (d[3 * i] + w < r) r = d[3 * i] + w, rc = w / R;
        }
        for (i = 0; i < nh && k > 0; i++) {                  /* (nx, ny) from (px, py) on */
            float nx = h[4 * i], ny = h[4 * i + 1], px = h[4 * i + 2], v = ny * (y - h[4 * i + 3]), x;
            if (absf(nx) < 0.02f) { k = minf(k, sat(v + 0.5f)); continue; }
            x = px - v / nx;
            if (nx > 0) { if (x > l) l = x, lc = nx; }
            else if (x < r) r = x, rc = -nx;
        }
        if (k > 0 && r > l - 1)
            pv_span(Y, l, lc < 0.05f ? 0.05f : lc, r, rc < 0.05f ? 0.05f : rc, k, c, L);
    }
}
static PC_NI void pc_pivot(const hw_t *T)
{
    static float lo[4], hi[4], am[4][3], rt[4][3];
    static uint8_t to[4][3], in_;
    static uint32_t seen;
    int k, j;
    if (!in_) {
        in_ = 1;
        for (k = 0; k < 4; k++) {
            lo[k] = 128;
            for (j = 0; j < 3; j++) to[k][j] = (uint8_t)(k * 3 + j * 2 + (k & j)) & 3u, rt[k][j] = (float)to[k][j];
        }
    }
    if (hw.evn - seen > HW_NEV) seen = hw.evn;
    for (; seen != hw.evn; seen++) {
        const hw_ev_t *e = &hw.ev[seen % HW_NEV];
        float m = (float)e->m;
        k = e->k & 3;
        if (T[k].kind == HK_DRUM)
            j = e->lane == 0 ? 0 : e->lane == 1 || e->lane == 7 || e->lane == 5 || e->lane == 6 ? 1 : 2;
        else {                                               /* low, middle or high of what the track has played */
            if (lo[k] > 127) lo[k] = m - 5, hi[k] = m + 5;
            lo[k] = minf(lo[k] + 0.04f, m); hi[k] = maxf(hi[k] - 0.04f, m);
            j = (int)((m - lo[k]) * 2.999f / maxf(hi[k] - lo[k], 6));
            j = j > 2 ? 2 : j;
        }
        if (fm1_ms - e->w > 300u) continue;
        if (am[k][j] < 0.97f || PM.lv[0].fresh) to[k][j]++;
        am[k][j] = 1;
    }
    for (k = 0; k < 4; k++) {
        float n = 0;
        int held = T[k].kind == HK_DRUM ? 0 : pheld(k, &n);
        for (j = 0; j < 3; j++) {
            const float cx = 36 + 56 * (float)k, cy = 141 - 56 * (float)j;
            const int c = PG_T[PIC_PIVOT][k], kind = T[k].kind;
            float r = PV_S * 0.5f, A = am[k][j], cs, sn, d[6], h[8];
            int L;
            pl(&rt[k][j], (float)to[k][j], 0.42f);
            if (rt[k][j] > 64 && to[k][j] > 64) rt[k][j] -= 64, to[k][j] -= 64;
            L = 2 + (int)(4.4f * A + 0.8f * PM.b8[j * 2 + (k & 1)]);
            L = T[k].a < 0.5f ? 1 : L > 6 ? 6 : L;
            am[k][j] = maxf(0, A - PM.dt * (held && A > 0.55f ? 0.5f : 1.9f));
            cs = cos_turns(rt[k][j] * 0.25f); sn = sin_turns(rt[k][j] * 0.25f);
            if (kind == HK_DRUM) {                           /* a disc, and a hole that closes as it is struck */
                r *= 0.80f + 0.20f * A;
                d[0] = cx; d[1] = cy; d[2] = r;
                pv_shape(1, d, 0, h, cy - r - 1, cy + r + 1, c, L);
                if (A < 0.95f) pc_disc(cx, cy, r * 0.42f * (1 - A), PG);
            } else if (kind == HK_UNDER) {                   /* a quarter, turning about its tile's middle */
                float px = cx - r * (cs - sn), py = cy - r * (sn + cs);
                d[0] = px; d[1] = py; d[2] = PV_S;
                h[0] = cs; h[1] = sn; h[2] = px; h[3] = py; h[4] = -sn; h[5] = cs; h[6] = px; h[7] = py;
                pv_shape(1, d, 2, h, cy - 38, cy + 38, c, L);
            } else if (kind == HK_PAD || kind == HK_DRONE || kind == HK_GROUND) {   /* two halves */
                d[0] = cx + 1.5f * cs; d[1] = cy + 1.5f * sn; d[2] = r - 1.5f;
                h[0] = cs; h[1] = sn; h[2] = d[0]; h[3] = d[1];
                pv_shape(1, d, 1, h, cy - 29, cy + 29, c, L);
                d[0] = cx - 1.5f * cs; d[1] = cy - 1.5f * sn; h[0] = -cs; h[1] = -sn; h[2] = d[0]; h[3] = d[1];
                pv_shape(1, d, 1, h, cy - 29, cy + 29, c, L > 4 ? 3 : 1);
            } else {                                         /* a leaf */
                float ux = r * (cs - sn), uy = r * (sn + cs);
                d[0] = cx - ux; d[1] = cy - uy; d[2] = PV_S; d[3] = cx + ux; d[4] = cy + uy; d[5] = PV_S;
                pv_shape(2, d, 0, h, cy - 38, cy + 38, c, L);
            }
        }
    }
}
/* ---------------------------------------------------------------- DOTS (0.9.4): a column a track, 1 2 3 4 as below it; up is high; a dot is
 * big while its note sounds, and only then. The drums, from the foot: kick, snare and clap, toms, hats and cymbals. Every other track
 * spreads what it plays over its four dots */
static PC_NI void pc_dots(void)
{
    enum { NR = 4 };
    static const uint8_t CC[4] = {PR, PY, PS, PK}, DR[8] = {0, 1, 3, 3, 3, 2, 2, 1};   /* (HW_LANE's: K S CH OH CY LT HT clap) */
    static float r_[4][NR] __attribute__((section(".pool"))), hit[4][NR] __attribute__((section(".pool"))), lo[4] __attribute__((section(".pool"))), hi[4] __attribute__((section(".pool")));
    static uint32_t age[4][NVOICE] __attribute__((section(".pool")));
    static uint8_t en[4], ps_[4];
    int k, i, j;
    for (k = 0; k < 4; k++) {
        const track_t *t = &trk[k]; const int dr = drum_track(t); float to[NR] = {0, 0, 0, 0}; int pass;
        if (en[k] != t->engine || ps_[k] != t->preset || hi[k] <= lo[k]) en[k] = t->engine, ps_[k] = t->preset, lo[k] = 1, hi[k] = 0;
        for (pass = 0; pass < 2; pass++)                     /* the range first, then the dots */
            for (i = 0; i < NVOICE; i++) {
                const voice_t v = t->v[i]; float m = (float)v.note, vel; int nw;
                if (!v.active || !v.note) continue;
                nw = v.age != age[k][i];
                if (!pass) {
                    if (dr || !(v.gate || nw)) continue;
                    if (hi[k] <= lo[k]) lo[k] = m - 5, hi[k] = m + 6;
                    lo[k] = minf(lo[k], m); hi[k] = maxf(hi[k], m);
                    continue;
                }
                age[k][i] = v.age;
                if (!dr && hi[k] <= lo[k]) continue;
                j = dr ? DR[HW_LANE[drum_lane(v.note) & 7u] & 7u] : (int)(sat((m - lo[k]) / (hi[k] - lo[k] + 1)) * 3.999f);
                vel = 0.70f + 0.30f * sat((float)v.vel * (1.0f / 110));
                if (nw) hit[k][j] = vel;
                if (v.gate && !dr) to[j] = maxf(to[j], 0.66f * vel);
            }
        if (hi[k] - lo[k] > 11.5f) lo[k] += 0.10f * PM.dt, hi[k] -= 0.10f * PM.dt;     /* (an odd note far out is forgotten in time) */
        for (j = 0; j < NR; j++) {
            float q = maxf(to[j], hit[k][j]), r = 2.6f + 17.6f * q, z; const float x = 30 + 60 * (float)k, y = 148 - 42 * (float)j;
            z = pl(&r_[k][j], r, r > r_[k][j] ? 0.92f : 0.34f);
            hit[k][j] = maxf(0, hit[k][j] - PM.dt * (dr ? 3.6f : 2.2f)); if (hit[k][j] < 0.05f) hit[k][j] = 0;
            pc_disc(x, y, z, CC[k]);
        }
    }
}
/* ---------------------------------------------------------------- ARCS: opening up. Seven quarter circles from the corner, a band
 * each; short strokes while it is quiet, edge to edge when the song is full */
static PC_NI void pc_arc(float R, float w, float a0, float sp, int c)   /* round (0, PC_H), from a0 on through sp (< half a turn) */
{
    float c0 = pcos(a0), s0 = psin(a0), c1 = pcos(a0 + sp), s1 = psin(a0 + sp), ro = R + w * 0.5f, ri = R - w * 0.5f,
          o2 = ro * ro, n2 = ri * ri, io = 0.5f / ro, ii = 0.5f / ri;
    int Y, X, y0 = ifloor((float)PC_H - ro - 1);
    for (Y = y0 < 0 ? 0 : y0; Y < PC_H; Y++) {
        float dy = (float)Y + 0.5f - (float)PC_H, d2 = dy * dy, xo = (ro + 0.5f) * (ro + 0.5f) - d2, xi = (ri - 0.5f) * (ri - 0.5f) - d2,
              fo = (ro - 0.5f) * (ro - 0.5f) - d2, fi = (ri + 0.5f) * (ri + 0.5f) - d2, lo = 0, hi = PC_W;
        uint8_t *p = PC_FB + Y * PC_W;
        int a, b, fa, fb;
        if (xo <= 0)
            continue;
        /* inside both sides: c0 y - s0 x >= 0, s1 x - c1 y >= 0 */
        if (s0 > 1e-4f) hi = minf(hi, c0 * dy / s0); else if (s0 < -1e-4f) lo = maxf(lo, c0 * dy / s0); else if (c0 * dy < 0) continue;
        if (s1 > 1e-4f) lo = maxf(lo, c1 * dy / s1); else if (s1 < -1e-4f) hi = minf(hi, c1 * dy / s1); else if (c1 * dy > 0) continue;
        xo = psq(xo); xi = xi > 0 ? psq(xi) : 0;
        fo = fo > 0 ? psq(fo) : -1; fi = fi > 0 ? psq(fi) : 0;
        lo = maxf(lo, xi); hi = minf(hi, xo);
        a = ifloor(lo); b = ifloor(hi) + 1;
        a = a < 0 ? 0 : a; b = b > PC_W ? PC_W : b;
        fa = ifloor(maxf(lo, fi) + 0.5f); fb = ifloor(minf(hi, fo) + 0.5f);
        fa = fa < a ? a : fa; fb = fb > b ? b : fb;
        for (X = a; X < b; X++) {
            float x, d;
            int q0, q1;
            if (X == fa && fb > fa) {
                for (; X < fb; X++)
                    p[X] = (uint8_t)c;
                if (X >= b)
                    break;
            }
            x = (float)X + 0.5f; d = x * x + d2;
            q0 = pc_q((o2 - d) * io + 0.5f); q1 = pc_q((d - n2) * ii + 0.5f);
            pc_put(p + X, c, q0 < q1 ? q0 : q1);
        }
    }
    pc_disc(R * c0, (float)PC_H + R * s0, w * 0.5f, c);
    pc_disc(R * c1, (float)PC_H + R * s1, w * 0.5f, c);
}
static PC_NI void pc_arcs(void)
{
    static const uint8_t CC[7] = {PR, PW, PY, PB, PR, PW, PY};
    static float op[7];
    float W = ps(0.06f, 0.90f, PM.w), g, p, k[7] = {0};
    int j, i;
    PM_EACH(i) {                                             /* the rings a key lies between open for it */
        j = PM.lv[i].dr ? (int)(PM.lv[i].x * 5) : (int)(PM.lv[i].x * 4.99f);
        k[j] = maxf(k[j], PM.lv[i].a); k[j + 1] = maxf(k[j + 1], PM.lv[i].a);
    }
    for (j = 0; j < 7; j++) {
        float J = (float)j, E = PM.b8[j], w = 5 + 19 * maxf(E, 0.55f * k[j]) + (j == 6 ? 5 * PM.sn : 0), sp, mid;
        pl(&op[j], sat(0.06f + 0.86f * ps(0.09f * J, 0.45f + 0.07f * J, W) + 0.20f * E + 0.42f * k[j]), k[j] > 0 ? 0.3f : 0.18f);
        sp = 0.24f + 1.72f * op[j];
        mid = -0.7854f + (1 - op[j]) * 0.52f * psin(PM.t * (0.35f + 0.05f * J) + 1.9f * J);
        pc_arc(58 + 32 * J, w, mid - sp * 0.5f, sp, CC[j]);
    }
    pc_disc(0, PC_H, 26 + 11 * PM.kk + 4 * PM.b8[0], PY);
    pc_disc(0, PC_H, 9 + 9 * PM.bh, PG);
    PM_EACH(i)                                               /* and it lights there, as long as it is held */
        if (!PM.lv[i].dr) {
            float q = PM.lv[i].x * 4.99f, R = 74 + 32 * pc_fl(q), a = -1.32f + 1.12f * (q - pc_fl(q)), y = (float)PC_H + R * psin(a), z = 3 + 9 * PM.lv[i].a;
            pc_disc(R * pcos(a), y, z + 2.5f, PG);
            pc_disc(R * pcos(a), y, z, PK);
            pc_disc(R * pcos(a), y, z * 0.42f, PG);
        }
    for (i = 0; i < 16; i++)
        if (ptune(i, &g, &p)) {
            float R = 74 + 32 * pc_fl(p * 4.99f), a = -1.5708f + 0.09817f * ((float)i + 0.5f), y = (float)PC_H + R * psin(a);
            if (y > 6)
                pc_note(R * pcos(a), y, g, PK, PG);
        }
}
/* ---------------------------------------------------------------- FOLD: going separate ways, coming back together. Five lanes, a
 * band each, down, up through the fold and down again. A pulse can set off every eighth, as long as its band is loud then,
 * and takes half a bar for a leg; on the back of the fold the colours change places */
static PC_NI void pc_fold(void)
{
    static const uint8_t CC[5] = {PW, PR, PB, PY, PR}, PC[5] = {PB, PG, PW, PG, PB}, BC[5] = {PW, PR, PB, PY, PR};
    static float yt = 22, yb_ = 148, sw, lv[5];
    static uint8_t pu[5][16] __attribute__((section(".pool")));                                /* a pulse's length, by lane and eighth */
    static int was = -1;
    const float W = ps(0.08f, 0.88f, PM.w), IN = 0.16f;
    float x4[4], yT[5], yB, of[5], wd[5], at = 0, tot = 0;
    int j, g, Y, X, a, cur = ifloor(PM.pos), k;
    if (cur < was || cur > was + 32)
        for (j = 0; j < 80; j++)
            pu[j >> 4][j & 15] = 0;
    was = cur;
    for (j = 0; j < 5; j++) {
        float v = pbnd_avg(0.02f + 0.19f * (float)j, 0.18f + 0.19f * (float)j);
        int e = cur - (j & 1), q = e >> 1;
        pl(&lv[j], v, 0.10f);
        v = sat(v + (j == 0 ? 0.6f * PM.kk : j == 3 ? 0.5f * PM.sn : 0));
        if (e >= 0) {
            uint8_t z = (uint8_t)(255 * v);
            if (!(e & 1) && PM.pos - (float)cur < 0.75f && z > pu[j][q & 15])
                pu[j][q & 15] = z;
            pu[j][(q + 1) & 15] = 0;                         /* (the next one's place) */
        }
        PM_EACH(k)                                           /* a key sends its own pulse down its lane */
            if (4 - (int)(PM.lv[k].x * 4.99f) == j) {
                pl(&lv[j], 1, 0.35f * PM.lv[k].a);
                if (PM.lv[k].fresh && e >= 0) pu[j][q & 15] = 255;
            }
        wd[j] = 9 + 6 * W + 9 * lv[j];
        tot += wd[j] + 1.5f;
    }
    pl(&yt, 24 - 16 * PM.ln, 0.08f); pl(&yb_, 152 - 14 * PM.bn, 0.08f); pl(&sw, 16 * (PM.cn[1] - 0.5f), 0.08f);
    x4[0] = -26; x4[1] = 62 + sw + 5 * psin(PM.t * 0.7f); x4[2] = 150 - sw * 0.6f + 6 * psin(PM.t * 0.6f + 2); x4[3] = 246 + sw * 0.4f;
    yB = yb_ > 165 ? 165 : yb_;
    for (j = 0; j < 5; j++) {
        of[j] = at + wd[j] * 0.5f - (tot - 1.5f) * 0.5f + (1 - W) * (float)(j - 2) * 13;
        at += wd[j] + 1.5f;
        yT[j] = yt + (2 + 17 * (1 - W)) * psin(PM.t * 1.5f - 0.95f * (float)j);
        yT[j] = yT[j] < 5 ? 5 : yT[j];
    }
    for (g = 0; g < 3; g++) {
        float slope = x4[g + 1] - x4[g], H[5], len[5], cs[5], ih[5];
        for (j = 0; j < 5; j++) {
            H[j] = yB - yT[j]; ih[j] = 1 / H[j]; len[j] = psq(H[j] * H[j] + slope * slope); cs[j] = H[j] / len[j];
        }
        for (Y = 0; Y < PC_H; Y++) {
            float y = (float)Y + 0.5f, tt[5], xc[5], kk_[5], lo = 999, hi = -999;
            uint8_t *p = PC_FB + Y * PC_W;
            for (j = 0; j < 5; j++) {
                float k0 = sat((float)Y + 1 - yT[j]), k1 = sat(yB - (float)Y);
                k0 = g == 0 ? 1 : k0; k1 = g == 2 ? 1 : k1;
                kk_[j] = k0 < k1 ? k0 : k1;
                if (kk_[j] <= 0)
                    continue;
                tt[j] = g & 1 ? (yB - y) * ih[j] : (y - yT[j]) * ih[j];
                xc[j] = x4[g] + slope * tt[j] + of[j];
                lo = minf(lo, xc[j] - wd[j] * 0.5f); hi = maxf(hi, xc[j] + wd[j] * 0.5f);
            }
            if (hi < 0 || lo > PC_W)
                continue;
            if (g)                                           /* what a leg covers is out of sight, between its lanes too */
                pc_run(Y, lo - 2, hi + 2, 0.8f, 1, PG);
            for (j = 0; j < 5; j++) {
                float w = wd[j], r, r2, i2r, u, sn, pa[2], ph[2];
                int c, pc, n0, np = 0, i0, i1;
                if (kk_[j] <= 0 || xc[j] + w * 0.5f < 0 || xc[j] - w * 0.5f > PC_W)
                    continue;
                c = g == 1 ? PP : CC[j]; pc = g == 1 ? BC[j] : PC[j];
                pc_run(Y, xc[j] - w * 0.5f, xc[j] + w * 0.5f, cs[j], kk_[j], c);
                r = w * cs[j] * 0.20f + 0.5f; r2 = r * r; i2r = 0.5f / r; sn = slope * cs[j] * ih[j];
                u = PM.pos - 8 * ((float)g + tt[j] - IN) - (float)(j & 1);
                n0 = ifloor(u * 0.5f);                       /* the eighth this point of the lane left the edge */
                for (k = n0 - 1; k <= n0 + 1 && np < 2; k++) {
                    float L, d, h;
                    if (k < 0 || k > (cur >> 1) || !pu[j][k & 15] || (cur >> 1) - k > 14)
                        continue;
                    L = (float)pu[j][k & 15] * (1.0f / 255);
                    if (L < 0.05f)
                        continue;
                    h = 0.5f * (3 + 0.17f * len[j] * sat(L * 1.25f));
                    d = -(u - 2 * (float)k) * 0.125f * len[j];
                    if (absf(d) - h > r + 1 + r * absf(sn) / cs[j])
                        continue;
                    pa[np] = d; ph[np++] = h;
                }
                if (!np)
                    continue;
                i0 = ifloor(xc[j] - (r + 0.5f) / cs[j]); i1 = ifloor(xc[j] + (r + 0.5f) / cs[j]) + 1;
                i0 = i0 < 0 ? 0 : i0; i1 = i1 > PC_W ? PC_W : i1;
                for (X = i0; X < i1; X++) {
                    float xh = (float)X + 0.5f - xc[j], x = xh * cs[j], al = absf(pa[0] + xh * sn) - ph[0];
                    if (np > 1) {
                        float a2 = absf(pa[1] + xh * sn) - ph[1];
                        al = a2 < al ? a2 : al;
                    }
                    al = al < 0 ? 0 : al;
                    pc_put(p + X, pc, pc_q(((r2 - al * al - x * x) * i2r + 0.5f) * kk_[j]));
                }
            }
        }
        for (a = 0; a < 26 + 12; a++) {                      /* the tune rides the lanes; so does what is played */
            const step_t *e = a < 26 ? pstart(PM.L, cur - a) : 0;
            float ag, sg, in, iy, tq, x, r;
            if (!e && a < 26)
                continue;
            ag = PM.pos - (e ? (float)(cur - a) : PM.rd[a - 26].pos);
            if (ag < 0 || ag > 26)
                continue;
            j = 4 - (int)((e ? ppitch(e) : PM.rd[a - 26].x) * 4.99f);
            in = (5 - of[j] - x4[0]) / (x4[1] - x4[0]); iy = (9 - yT[j]) * (1 / (yB - yT[j]));
            sg = maxf(in, iy) + ag * 0.125f;
            if (sg < 0 || sg >= 3 || (int)sg != g)
                continue;
            tq = sg - (float)g; x = x4[g] + slope * tq + of[j];
            r = 5.0f + 3.6f * ps(5, 0, ag);
            {
                float yy = g & 1 ? yB + (yT[j] - yB) * tq : yT[j] + (yB - yT[j]) * tq;
                pc_disc(x, yy, r + 1.8f, PG);
                pc_disc(x, yy, r, PK);
                pc_disc(x, yy, r * 0.44f, PB);
            }
        }
    }
}
static PC_NI void pc_draw(int id, uint32_t now, const hw_t *T)
{
    pc_listen(now, T);
    pc_open(id);
    switch (id) {
    case PIC_LANES: pc_lanes(); break;
    case PIC_PIVOT: pc_pivot(T); break;
    case PIC_DOTS: pc_dots(); break;
    case PIC_ARCS: pc_arcs(); break;
    default: pc_fold();
    }
}
