/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern's effect pack, second direction (Dec 22, 2026; chosen by ear): machines that move the sound or play with
 * it in time, and leave the notes clean;
 * and (Dec 27) three that wear it out: VINYL WORN GRAMO (DUST and CHEWED were tried and cut). VINYL took WARM's number (1 to 3 dB on most sounds: not heard),
 * WORN took SPARKLE's (a ring of octaves, retired). firmware/src/effect_slot.h has the rules. Three of them keep a memory at half the sample rate, which
 * reaches 186 ms back (the slot's 8 KB), BACK one of 8 bits (372 ms). */
enum { FX_CLEAN, FX_VINYL, FX_TOY, FX_DRIFT, FX_DOUBLE, FX_FLANGE, FX_ROTARY, FX_THROB, FX_SWEEP, FX_CHOP, FX_SLAP, FX_DEEP, FX_WORN,
       FX_BACK, FX_GATE, FX_SKIP, FX_GRAMO, FX_COUNT };
#define FX_FADE 75
static const char *const FX_INFO[FX_COUNT] = {
    "the sound as it is", "a dusty old record", "a small sampler", "drifting old tape", "a second player", "two tape machines", "a spinning speaker",
    "pulses in time", "opens and closes in time", "chopped into a rhythm", "a short tape echo", "an octave below", "a worn-out tape",
    "turns pieces backwards", "a tight, gated pulse", "a skipping CD",
    "a wind-up record player"};
typedef struct {
    uint32_t pos, len, bar;             /* the 16th: samples into it, its length (swung); bars since PLAY */
    uint8_t idx, mode, on, dir;         /* the 16th, 0..15; the machine; a trick under way; BACK: which way the memory is written */
    int32_t g;                          /* the stage's level, Q15 */
    uint32_t quiet, oq, w, rs;
    float a, env;                       /* AMOUNT, gliding; the input's level */
    float ph1, ph2, ph3, rw, rt, rw2, rt2, d0, d1;   /* turns, wanders, where the taps read */
    float z[8], fb, gn, hold, cnt, hx, k;
    uint32_t sl, sn, sw;                /* a slice: its length, where it is, samples kept */
    struct { float c, q, dq, amp, dr, f; } sc[3];   /* VINYL, GRAMO: scratches: turns until the needle meets it, its life 0..1, a turn's share of it, how deep, its drift a turn, its note */
    float tg[3], md[3], va[3], f2;      /* .. what changes from turn to turn, gliding; a pop's note */
} fx_t;
static fx_t fxs[NTRK] __attribute__((section(".pool")));
#define FAI static inline __attribute__((always_inline))
FAI float fx_clip(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
FAI float fx_rnd(fx_t *s) { return (float)((int32_t)noise32(&s->rs) >> 8) * (1.0f / 8388608.0f); }
FAI float fx_sin(float p) { return (float)osc_sine((uint32_t)(int32_t)(p * 1048575.0f) << 12) * (1.0f / 32768.0f); }   /* p 0..1 */
FAI float fx_turn(float *p, float inc) { *p += inc; if (*p >= 1.0f) *p -= 1.0f; return *p; }
FAI int16_t fx_s16(float x) { int32_t y = (int32_t)(x * 0.25f); return (int16_t)(y > 32767 ? 32767 : y < -32767 ? -32767 : y); }
/* the memory, d samples (d >= 1) before place w */
FAI float fx_rd(const int16_t *b, uint32_t w, float d)
{
    uint32_t i = (uint32_t)(int32_t)d, q = w - i;
    float f = d - (float)(int32_t)i, x = (float)b[q & (SL_LEN - 1u)];
    return (x + ((float)b[(q - 1u) & (SL_LEN - 1u)] - x) * f) * 4.0f;
}
FAI float fx_win(float p) { p = p < 0.5f ? p * 2.0f : 2.0f - p * 2.0f; return p * p * (3.0f - 2.0f * p); }   /* a grain's fade: two half a grain apart add to 1 */

static void fx_wipe(uint32_t k) { uint32_t i; if (!sl_lent) for (i = 0; i < SL_LEN; i++) sl_buf[k][i] = 0; }
static __attribute__((noinline)) void fx_reset(uint32_t k)
{
    fx_t *s = &fxs[k];
    uint32_t i;
    fx_wipe(k);
    s->w = s->on = s->dir = 0;
    s->env = s->rw = s->rt = s->rw2 = s->rt2 = s->fb = s->hold = s->cnt = s->hx = s->ph1 = s->ph3 = s->k = 0.0f;
    s->ph2 = 0.37f;
    s->gn = 1.0f;
    s->d0 = s->d1 = 200.0f;
    for (i = 0; i < 8u; i++) s->z[i] = 0.0f;
    s->sl = s->sn = s->sw = 0;
    for (i = 0; i < 3u; i++) s->tg[i] = s->md[i] = s->va[i] = s->sc[i].dq = 0.0f;
    s->f2 = 0.075f;
    s->rs |= 1u;
    s->a = -1.0f;
}
static void fx_drop(void) { uint32_t k; for (k = 0; k < NTRK; k++) SK_FAR(fx_reset)(k); }
static void fx_start(void) { uint32_t k; for (k = 0; k < NTRK; k++) { fxs[k].idx = 15; fxs[k].pos = fxs[k].len = 0; fxs[k].bar = 0xFFFFFFFFu; fxs[k].sl = fxs[k].on = 0; } }

/* a new 16th of len samples (the tricks that begin on one) */
static void fx_16th(fx_t *s, uint32_t k, uint32_t len)
{
    uint32_t r = noise32(&s->rs) >> 8, q, h = s->idx;
    float a = s->a < 0.0f ? 0.5f : s->a;
    if (s->mode == FX_SKIP) {
        s->sl = 0;
        if ((float)(r & 1023u) > a * a * 620.0f + 90.0f * a || !h) return;
        q = 2u + ((r >> 10) & 1u) * 2u;                          /* a half, a quarter; an eighth, high up */
        if (((r >> 12) & 127u) < (uint32_t)(int32_t)(a * 60.0f)) q *= 2u;
        s->sl = clamp(len / q, 200, SL_LEN - 8u); s->sn = s->sw = 0;
    } else if (s->mode == FX_BACK && !(h & 1u)) {               /* every 8th: the last one, backwards */
        s->sl = clamp(len * 2u, 400, 2u * (2u * SL_LEN) - 16u) & ~1u;
        s->sn = 0; s->dir ^= 1u;
        s->on = (uint8_t)((float)(r & 1023u) < a * 1100.0f - 40.0f);
        if (s->sw < 2u) s->sw++;
    }
    (void)k;
}
FAI uint32_t fx_clock(const track_t *t, fx_t *s, uint32_t k, uint32_t n)
{
    uint32_t m;
    if (s->pos >= s->len) {
        s->idx = (uint8_t)((s->idx + 1u) & 15u);
        if (!s->idx) s->bar++;
        s->len = swing_step_len(t, (uint32_t)FS * 60u / (uint32_t)song.g[G_BPM] / 4u, s->idx);
        s->pos = 0;
        SK_FAR(fx_16th)(s, k, s->len);
    }
    m = s->len - s->pos < n ? s->len - s->pos : n;
    s->pos += m;
    return m;
}

/* the wear, once a block: where the tape is read (t), its top (kt), its level (gt), a tick (ex), a pop (ep). In the
 * flash: only the loop (fx_run) needs the fast memory */
typedef struct { float t, kt, gt, ex, ep; } fx_wear_t;
static __attribute__((noinline)) void fx_wear(fx_t *s, uint32_t n, float a, float bt, fx_wear_t *o)
{
    const uint32_t M = s->mode, r = (uint32_t)noise32(&s->rs);
    float lv = s->env, t = 60.0f, kt = 1.0f, gt = 1.0f, dn = 0.0f, tl = 0.0f, pop = 0.0f, e;
    o->ex = o->ep = 0.0f;
    s->rw += (fx_rnd(s) - s->rw) * 0.004f; s->rt += (s->rw * 9.0f - s->rt) * 0.008f;
    s->rw2 += (fx_rnd(s) - s->rw2) * 0.004f; s->rt2 += (s->rw2 * 9.0f - s->rt2) * 0.008f;
    if (M != FX_WORN) {                                      /* a record: 33 turns a minute, or about 78 by a spring; no two turns the same */
        const uint32_t G = M == FX_GRAMO, first = s->ph3 == 0.0f;
        const float hz = G ? 1.3f * (1.0f + 0.06f * s->va[2]) : 0.5556f, in = hz * bt, p0_ = s->ph1, p = fx_turn(&s->ph1, in), D = G ? 14.0f + 76.0f * a : 30.0f + 370.0f * a;
        uint32_t j;
        float w, q;
        for (j = 0; j < 3u; j++) {
            if (p < p0_ || first) s->tg[j] = fx_rnd(s);
            s->md[j] += (s->tg[j] - s->md[j]) * 3.0f * in; s->va[j] += (s->md[j] - s->va[j]) * 3.0f * in;
        }
        w = fx_sin(p); q = p * 2.0f; q = fx_sin(q >= 1.0f ? q - 1.0f : q);
        gt = G ? gt : 1.0f + 0.12f * a;
        t += D * (1.6f + (0.75f + 0.3f * s->va[0]) * w + 0.25f * s->va[1] * q + 0.3f * s->va[2]);
        if (G) {                                             /* the crackle swells as the worn side comes round, now more, now less, now early, now late, over a bed that thins and thickens */
            q = p + 0.12f * s->va[0]; q = q < 0.0f ? q + 1.0f : q >= 1.0f ? q - 1.0f : q;
            e = 0.5f + 0.5f * fx_sin(q); e *= e;
            t += (15.0f + 75.0f * a) * fx_clip(s->rt, -1.0f, 1.0f);  /* (the governor hunts) */
            dn = (8.0f + 26.0f * a) * fx_clip(0.8f + 1.5f * s->rt2, 0.2f, 2.0f) + 60.0f * a * e * fx_clip(0.55f + 0.75f * s->va[1], 0.05f, 1.4f);
            tl = (0.08f + 0.36f * a) * (0.75f + 0.35f * e);
            kt = 0.42f - 0.1f * a + 0.05f * s->va[2];
            /* the horn as loud as what goes in, whatever it is (Dec 28: it took 11 dB off a beat, the kick being below it) */
            e = s->d1 > 1.0f ? lv / s->d1 : 1.3f; e = fx_clip(e * (0.85f + 0.35f * e), 1.0f, 6.0f); s->k += (e - (s->k == 0.0f ? s->k = e : s->k)) * 0.01f;
            gt = s->k * (1.0f + 0.1f * s->va[1] + 0.1f * s->rt2);
        } else {
            dn = (5.0f + 29.0f * a) * fx_clip(0.9f + 1.6f * s->rt2 + 0.6f * s->va[1], 0.15f, 2.2f); tl = 0.08f + 0.34f * a; kt = 0.85f - 0.55f * a;
        }
        /* a scratch lies across the grooves: the needle meets it once a turn, each time a little further on and not as deep or deeper, then it is past; the next one lies elsewhere */
        for (j = 0; j < 1u + (a > 0.3f) + (a > 0.6f); j++) {
            if (s->sc[j].dq == 0.0f) {
                s->sc[j].c = 1.35f + 1.2f * fx_rnd(s); s->sc[j].q = first ? 0.25f + 0.2f * fx_rnd(s) : 0.0f; s->sc[j].dq = 1.0f / (7.0f + 4.0f * fx_rnd(s));
                e = 0.5f + 0.5f * fx_rnd(s); s->sc[j].amp = 0.45f + 0.6f * e * e; s->sc[j].dr = 0.05f * fx_rnd(s); s->sc[j].f = 0.078f + 0.032f * fx_rnd(s);
                if (first) s->sc[j].c *= 0.4f;
            }
            s->sc[j].c -= in;
            if (s->sc[j].c > 0.0f) continue;
            s->sc[j].c += 1.0f + s->sc[j].dr + 0.015f * fx_rnd(s); s->sc[j].q += s->sc[j].dq;
            if (s->sc[j].q >= 1.0f) { s->sc[j].dq = 0.0f; continue; }
            e = 1.0f - fx_win(s->sc[j].q); e = (1.0f - e * e) * s->sc[j].amp * (0.7f + 0.4f * fx_rnd(s));
            if (fx_rnd(s) < -0.7f) continue;                   /* (now and then the needle rides over it) */
            pop = (0.04f + 0.15f * a) * e;                      /* (among the crackle, not over it) */ s->f2 = s->sc[j].f * (1.0f + 0.15f * fx_rnd(s));
        }
    } else {                               /* the oxide has come off in places: the level and the top drop out for a moment; between, both wander */
        t += 140.0f + 130.0f * a * fx_clip(s->rt, -1.0f, 1.0f) + (3.0f + 9.0f * a) * fx_sin(fx_turn(&s->ph1, 6.7f * bt));
        kt = fx_clip(0.62f - 0.28f * a + 0.22f * s->rt2, 0.16f, 0.9f); gt = 1.12f + 0.1f * a + 0.28f * a * s->rt2;
        if (s->sl) {
            e = fx_win((float)(int32_t)s->sn * s->k); s->sn += n;
            gt *= 1.0f - e * s->ph2; kt *= 1.0f - 0.82f * e;
            if (s->sn >= s->sl) s->sl = 0;
        } else if ((float)(int32_t)((r >> 8) & 0xFFFFu) < bt * 65536.0f * (0.5f + 3.1f * a)) {
            s->sl = 2200u + ((uint32_t)noise32(&s->rs) >> 19); s->sn = 0;   /* 50 .. 235 ms */
            s->k = 1.0f / (float)(int32_t)s->sl;
            s->ph2 = 0.45f + 0.5f * a * (0.5f + 0.5f * fx_rnd(s));
        }
    }
    if ((float)(int32_t)(r & 0xFFFFu) < dn * bt * 65536.0f) {   /* a tick: most are small, a few are not; each a little brighter or darker than the last */
        float u = 0.5f + 0.5f * fx_rnd(s), u4 = u * u; u4 *= u4;
        o->ex = lv * tl * (0.1f + 0.35f * u4 * u) * (r & 0x10000u ? -1.0f : 1.0f); s->cnt = 0.22f + 0.38f * (0.5f + 0.5f * fx_rnd(s));
    }
    if (pop > 0.0f) o->ep = lv * pop * (r & 0x20000u ? -1.0f : 1.0f);
    o->t = t; o->kt = kt; o->gt = gt;
}

/* m samples from the 16th's sample p0 on, in place */
OW_RA static __attribute__((noinline)) void fx_run(fx_t *s, uint32_t k, float *v, uint32_t n, uint32_t p0)
{
    int16_t *b = sl_buf[k];
    const float a = s->a, in = 1.0f / (float)n, bt = (float)n / (float)FS;
    float *z = s->z;
    uint32_t i;
    switch (s->mode) {
    case FX_VINYL: case FX_WORN: case FX_GRAMO: {   /* the wear (fx_wear). No hiss: every crack is a single tick, as loud as the music is */
        const uint32_t M = s->mode;
        fx_wear_t o;
        float g = s->gn, d = s->d0, e, kl, f1, fl = s->hx, fh = s->hold, lv = s->env, pk = 0.0f, po = 0.0f, gt, ex, ep, f2;
        uint32_t wr = s->w;
        SK_FAR(fx_wear)(s, n, a, bt, &o);
        f1 = s->cnt; gt = o.gt; ex = o.ex; ep = o.ep; f2 = s->f2;
        if (s->ph3 == 0.0f) { d = o.t; g = gt; }                   /* (it begins where it should be) */
        if (s->fb == 0.0f) s->fb = o.kt;
        s->ph3 = 1.0f;
        kl = s->fb; kl += (o.kt - kl) * 0.12f; s->fb = kl;
        e = fx_clip((o.t - d) * in, -0.05f, 0.05f);
        for (i = 0; i < n; i++) {
            float x = v[i], y = x, q = x < 0.0f ? -x : x;
            pk = q > pk ? q : pk;
            b[wr & (SL_LEN - 1u)] = fx_s16(x); d += e; y = fx_rd(b, wr, d); wr++;
            if (M == FX_GRAMO) {                                /* the horn: few lows, no top, two notes of its own */
                z[2] += (y - z[2]) * 0.034f; y -= 0.72f * z[2]; z[3] += (y - z[3]) * 0.022f; y -= 0.72f * z[3];
                fl += 0.155f * fh; q = y - fl - 0.45f * fh; fh += 0.155f * q; y = y * 0.75f + fh * 0.5f;
                q = z[1] < 0.0f ? -z[1] : z[1]; po = q > po ? q : po;
            }
            z[0] += (y - z[0]) * kl; z[1] += (z[0] - z[1]) * kl;
            g += (gt - g) * 0.006f;
            y = z[1] * g;
            z[4] += f1 * z[5]; z[5] += f1 * (ex - z[4] - 0.8f * z[5]);         /* a tick: 1.5 to 4 kHz, gone in a millisecond */
            z[6] += f2 * z[7]; z[7] += f2 * (ep - z[6] - 0.55f * z[7]);       /* a pop: 280 to 880 Hz, about 4 ms */
            ex *= 0.5f; ep *= 0.95f;                                 /* (rounded: an edge is a fault, not a record) */
            v[i] = y + z[5] * 1.6f + z[7] * 1.4f;
        }
        lv *= s->quiet ? 0.984f : 0.999f;                       /* (the crackle sinks with a note as it fades, in about 0.7 s: held up, its pops stood out as faults; it goes when the sound has gone) */
        s->env = pk > lv ? pk : lv;
        if (M == FX_GRAMO) { s->d1 *= 0.999f; s->d1 = po > s->d1 ? po : s->d1; }
        s->w = wr; s->d0 = d; s->gn = g; s->hx = fl; s->hold = fh;
    } break;
    case FX_TOY: {                                              /* sampled at 20 .. 7 kHz in 8 bits that follow the level, filtered on both sides as a good one is */
        float st = 2.0f + a * 8.5f, h = s->hold, c = s->cnt, kf = fx_clip(3.0f / st, 0.2f, 0.9f);
        for (i = 0; i < n; i++) {
            z[0] += (v[i] - z[0]) * kf; z[1] += (z[0] - z[1]) * kf;
            c -= 1.0f;
            if (c <= 0.0f) {
                float x = z[1], y = x < 0.0f ? -x : x;
                int32_t e = 0, u = (int32_t)y;
                while (u >= 32) u >>= 1, e++;                    /* (5 bits and an exponent) */
                u = (u << e) + ((1 << e) >> 1); u = (int32_t)y ? u : 0;
                h = x < 0.0f ? -(float)u : (float)u;
                c += st;
            }
            z[2] += (h - z[2]) * kf; z[3] += (z[2] - z[3]) * kf;
            v[i] = z[3] * (1.05f + 0.35f * a);
        }
        s->hold = h; s->cnt = c;
    } break;
    case FX_DRIFT: case FX_DOUBLE: case FX_FLANGE: case FX_ROTARY: {   /* the short-memory ones: one or two moving taps */
        float d0 = s->d0, d1 = s->d1, t0, t1, w, dry, g0, g1, a0 = z[5], a1, da, e0, e1;
        uint32_t wr = s->w;
        s->rw += (fx_rnd(s) - s->rw) * 0.004f; s->rt += (s->rw * 9.0f - s->rt) * 0.008f;
        s->rw2 += (fx_rnd(s) - s->rw2) * 0.004f; s->rt2 += (s->rw2 * 9.0f - s->rt2) * 0.008f;
        a1 = 1.0f;
        if (s->mode == FX_DRIFT) {
            w = 0.6f * fx_sin(fx_turn(&s->ph1, 0.55f * bt)) + 0.25f * fx_sin(fx_turn(&s->ph2, 1.31f * bt)) + 0.5f * s->rt;
            t0 = 20.0f + (1.0f + fx_clip(w, -1.0f, 1.0f)) * (20.0f + 640.0f * a * a) + (3.0f + 5.0f * a) * (1.0f + fx_sin(fx_turn(&s->ph3, 6.7f * bt)));
            t1 = t0; dry = 0.0f; g0 = 1.0f; g1 = 0.0f;
        } else if (s->mode == FX_DOUBLE) {                      /* 17 and 26 ms, each a few cents out and wandering */
            t0 = 850.0f + (60.0f + 520.0f * a) * (fx_sin(fx_turn(&s->ph1, 0.31f * bt)) + s->rt * 0.5f);
            t1 = 1250.0f + (60.0f + 560.0f * a) * (fx_sin(fx_turn(&s->ph2, 0.43f * bt)) + s->rt2 * 0.5f);
            dry = 0.9f - 0.25f * a; g0 = 0.25f + 0.4f * a; g1 = 0.2f + 0.4f * a;
        } else if (s->mode == FX_FLANGE) {                      /* one machine still at 3 ms, the other slides past it */
            w = fx_sin(fx_turn(&s->ph1, 0.11f * bt));
            t0 = 132.0f; t1 = 136.0f + 124.0f * w * (0.35f + 0.65f * a);
            dry = 0.0f; g0 = 0.72f - 0.14f * a; g1 = 0.35f + 0.2f * a;
        } else {                                                /* the horn: 0.9 .. 6.6 turns a second, its pitch and level */
            float sp = 0.9f + 5.7f * a;
            s->k += (sp - s->k) * 0.002f;
            w = fx_sin(fx_turn(&s->ph1, s->k * bt));
            t0 = 60.0f + (14.0f + 24.0f * a) * w; t1 = t0; dry = 0.0f; g0 = 1.0f; g1 = 0.0f;
            a1 = 0.8f + (0.3f + 0.36f * a) * fx_sin(s->ph1 + 0.25f >= 1.0f ? s->ph1 - 0.75f : s->ph1 + 0.25f);
        }
        a0 = a0 == 0.0f ? a1 : a0;
        da = (a1 - a0) * in;
        e0 = fx_clip((t0 - d0) * in, -0.05f, 0.05f); e1 = fx_clip((t1 - d1) * in, -0.05f, 0.05f);
        for (i = 0; i < n; i++) {
            float x = v[i], y;
            b[wr & (SL_LEN - 1u)] = fx_s16(x + s->fb);
            d0 += e0; d1 += e1;
            y = fx_rd(b, wr, d0) * g0;
            if (g1 > 0.0f) y += fx_rd(b, wr, d1) * g1;
            if (s->mode == FX_FLANGE) s->fb = fx_clip(y * 0.66f * a, -131071.0f, 131071.0f);
            if (s->mode == FX_ROTARY) {                          /* (the lows stay in the drum, hardly moving) */
                z[0] += (x - z[0]) * 0.09f;
                z[1] += (y - z[1]) * 0.09f;
                a0 += da;
                y = z[0] + (y - z[1]) * a0 * 1.12f;
            }
            v[i] = x * dry + y;
            wr++;
        }
        s->w = wr; s->d0 = d0; s->d1 = d1; z[5] = a0;
    } break;
    case FX_THROB: {                                            /* 8ths, rounded; the lows less than the top */
        float p = ((float)(int32_t)(s->idx & 1u) + (float)(int32_t)p0 / (float)(int32_t)s->len) * 0.5f, dp = 0.5f / (float)(int32_t)s->len, g = s->gn, tg;
        for (i = 0; i < n; i++, p += dp) {
            if (!(i & 7u)) { tg = 0.5f + 0.5f * fx_sin(p + 0.22f >= 1.0f ? p - 0.78f : p + 0.22f); tg = fx_clip((tg - 0.5f) * (1.0f + 0.6f * a) + 0.5f, 0.0f, 1.0f); tg = 1.0f - a * (1.0f - tg * tg * (3.0f - 2.0f * tg)); }
            g += (tg - g) * 0.02f;
            v[i] *= g * (1.0f + 0.35f * a);
        }
        s->gn = g;
    } break;
    case FX_SWEEP: {                                            /* a low-pass that opens and closes over a bar */
        float p = ((float)(int32_t)s->idx + (float)(int32_t)p0 / (float)(int32_t)s->len) * (1.0f / 16.0f), o = 0.5f - 0.5f * fx_sin(p + 0.25f >= 1.0f ? p - 0.75f : p + 0.25f);
        float hz = 7000.0f * SK_FAR(sy_fexp2)(-(1.0f - o) * (1.5f + 4.0f * a) + a * 0.4f), f0 = z[4], f1 = fx_clip(hz * (6.2832f / (float)FS), 0.01f, 1.05f), q = 1.1f - 0.85f * a, l = z[0], h = z[1];
        f0 = f0 == 0.0f ? f1 : f0;
        for (i = 0; i < n; i++) {
            float f = f0 + (f1 - f0) * in * (float)(int32_t)i, hp;
            l += f * h; hp = v[i] - l - q * h; h += f * hp;
            v[i] = l * (0.95f - 0.12f * a);
        }
        z[0] = l; z[1] = h; z[4] = f1;
    } break;
    case FX_CHOP: {                                             /* four rhythms over AMOUNT's turn, each deeper as it goes */
        static const uint16_t PAT[4] = {0x7777, 0x5555, 0x6DB6, 0x5B5B};
        uint32_t q = a < 0.25f ? 0u : a < 0.5f ? 1u : a < 0.75f ? 2u : 3u;
        float tg = (PAT[q] >> s->idx) & 1u && p0 * 10u < s->len * 8u ? 1.0f : 0.1f - 0.1f * a, g = s->gn;
        for (i = 0; i < n; i++) { g += (tg - g) * 0.012f; v[i] *= g * 1.25f; }
        s->gn = g;
    } break;
    case FX_GATE: {                                             /* every step the same: 8ths, from half of AMOUNT on 16ths; open, falling a little, shut */
        const uint32_t e = a < 0.5f, h = s->idx & 1u;
        float q = a < 0.5f ? a * 2.0f : a * 2.0f - 1.0f, len = (float)(int32_t)s->len * (e ? 2.0f : 1.0f), at = (float)(int32_t)(p0 + (e && h ? s->len : 0u));
        float op = len * (0.68f - 0.22f * q), fl = 0.12f * (1.0f - a), g = s->gn, tg = at < op ? 1.0f - 0.35f * at / op : fl;
        const float k0 = tg > g ? 0.03f : 0.008f;                 /* (opens in 1 ms, shuts in 3) */
        for (i = 0; i < n; i++) {
            g += (tg - g) * k0;
            z[0] += (v[i] - z[0]) * (0.12f + 0.8f * g);          /* the top goes first as it shuts */
            v[i] = z[0] * g * (1.25f + 0.2f * a);
        }
        s->gn = g;
    } break;
    case FX_SLAP: case FX_DEEP: {   /* half-rate memory: 186 ms */
        uint32_t w = s->w;
        float hx = s->hx, fb = s->fb;
        float d = s->mode == FX_SLAP ? 118.0f * (float)FS / 2000.0f + 6.0f * fx_sin(fx_turn(&s->ph1, 0.7f * bt)) : 0.0f;
        const float G = 1500.0f;   /* a grain, half-rate samples */
        for (i = 0; i < n; i++, w++) {
            float x = v[i], y = 0.0f;
            uint32_t hw = w >> 1;
            float fr = (w & 1u) ? 0.5f : 0.0f;
            z[0] += (x - z[0]) * 0.6f;
            if (w & 1u) b[hw & (SL_LEN - 1u)] = fx_s16((z[0] + hx) * 0.5f + fb);
            else hx = z[0];
            if (s->mode == FX_SLAP) {
                y = fx_rd(b, hw - 1u, d - fr + 1.0f);
                z[1] += (y - z[1]) * 0.35f; z[2] += (z[1] - z[2]) * 0.03f;   /* (darker, and no lows building up) */
                fb = (z[1] - z[2]) * (0.1f + 0.62f * a);
                v[i] = x * (1.0f - 0.25f * a) + (z[1] - z[2] * 0.5f) * (0.25f + 0.7f * a);
            } else {                                             /* two grains, half a grain apart, read at half the speed */
                if (w & 1u) {
                    float p = s->ph1 + 0.5f / G, q, r0, r1;
                    p -= p >= 1.0f ? 1.0f : 0.0f; s->ph1 = p;
                    q = p + 0.5f; q -= q >= 1.0f ? 1.0f : 0.0f;
                    r0 = p * G; r1 = q * G;
                    y = fx_rd(b, hw, r0 + 1.0f) * fx_win(p) + fx_rd(b, hw, r1 + 1.0f) * fx_win(q);
                    z[3] = z[2];
                    z[2] += (y - z[2]) * 0.226f;
                    y = (z[2] + z[3]) * 0.5f;
                } else y = z[2];
                v[i] = x * (1.0f - 0.35f * a) + y * (0.25f + 0.9f * a);
            }
        }
        s->w = w; s->hx = hx; s->fb = fb;
    } break;
    case FX_BACK: {                                             /* 8 bits (a square-root law) at half rate; read and written in the same places */
        int8_t *c = (int8_t *)b;
        const int32_t L = (int32_t)(s->sl >> 1);
        float hx = s->hx, hold = s->hold, mk = s->k, last = s->cnt;
        for (i = 0; i < n; i++) {
            float x = v[i], y;
            int32_t j = (int32_t)(s->sn >> 1);
            if (j < L) {
                uint32_t at = (uint32_t)(s->dir ? L - 1 - j : j) & (2u * SL_LEN - 1u);
                if (!(s->sn & 1u)) { int32_t o = c[at]; last = hold; hold = (float)(o * (o < 0 ? -o : o)) * 8.0f; hx = x; }
                else {
                    float u = (x + hx) * 0.5f; int32_t t = (int32_t)((u < 0.0f ? -u : u) * 0.125f), r = 0, bi = 64;
                    for (; bi; bi >>= 1) if ((r + bi) * (r + bi) <= t && r + bi < 128) r += bi;
                    c[at] = (int8_t)(u < 0.0f ? -r : r);
                }
                s->sn++;
            }
            y = (s->sn & 1u) ? (last + hold) * 0.5f : hold;
            z[0] += (y - z[0]) * 0.5f; z[1] += (z[0] - z[1]) * 0.5f;
            mk += ((s->on && s->sw > 1u ? 1.0f : 0.0f) - mk) * 0.006f;
            v[i] = x * (1.0f - mk) + z[1] * mk * 1.1f;
        }
        s->hx = hx; s->hold = hold; s->k = mk; s->cnt = last;
    } break;
    case FX_SKIP:
        if (s->sl) {
            const uint32_t L = s->sl;
            for (i = 0; i < n; i++) {
                if (s->sw < L) {
                    b[s->sw++] = fx_s16(v[i]);
                    if (s->sw + 64u > L) v[i] *= (float)(int32_t)(L - s->sw) * (1.0f / 64.0f);
                } else {
                    uint32_t e = L - s->sn;
                    float f = s->sn < 64u ? (float)(int32_t)s->sn * (1.0f / 64.0f) : e < 64u ? (float)(int32_t)e * (1.0f / 64.0f) : 1.0f;
                    v[i] = (float)b[s->sn] * 4.0f * f;
                    s->sn = s->sn + 1u >= L ? 0u : s->sn + 1u;
                }
            }
        }
        break;
    default: break;
    }
}

OW_RA static __attribute__((noinline)) void fx_track(track_t *t, int32_t *b, int32_t *sd, uint32_t n)
{
    uint32_t k = (uint32_t)(t - trk) % NTRK, i, m;
    fx_t *s = &fxs[k];
    const track_t *src = bend_src(t);                /* (PERFORM's key held: another track's effect) */
    uint32_t want = bend_id(t) % FX_COUNT, mem;
    int32_t tg, nz = 0;
    float v[CTL], at = fx_clip((float)src->p[P_SLDEPTH] * (1.0f / (float)STYLE_EFFECT_AMOUNT), 0.0f, 1.0f);
    /* (Dec 28) the amount every song holds is all of it: HOME's KNOB 3 blends, and its
     * 100 % stopped at 85 % of what these can do */
    for (i = 0; i < n; i++) nz |= b[i];
    s->quiet = nz ? 0u : s->quiet + n;
    if (want != s->mode && !s->g) { s->mode = (uint8_t)want; SK_FAR(fx_reset)(k); }
    mem = s->mode == FX_VINYL || (s->mode >= FX_DRIFT && s->mode <= FX_ROTARY) || (s->mode >= FX_SLAP && s->mode != FX_GATE);
    tg = want == s->mode && want != FX_CLEAN && !(mem && sl_lent) ? (127 - clamp(src->p[P_SLRATE], 0, 127)) * 258 : 0;
    if ((!s->g && !tg) || s->mode == FX_CLEAN || (mem && sl_lent)) {
        s->g = 0;
        for (i = 0; i < n;) i += fx_clock(t, s, k, n - i);
        return;
    }
    s->a = s->a < 0.0f ? at : s->a + (at - s->a) * 0.02f;
    for (i = 0; i < n; i++) v[i] = (float)clamp(b[i], -131071, 131071);
    for (i = 0; i < n; i += m) { m = fx_clock(t, s, k, n - i); fx_run(s, k, v + i, m, s->pos - m); }
    nz = 0;
    for (i = 0; i < n; i++) {
        int32_t d = tg - s->g, y = clamp((int32_t)v[i], -250000, 250000);
        s->g += clamp(d, -FX_FADE, FX_FADE);
        b[i] = b[i] + (((y - b[i]) >> 3) * (s->g >> 3) >> 9);
        nz |= y > 3 || y < -3;
    }
    if (sd) for (i = 0; i < n; i++) sd[i] = (int32_t)((float)sd[i] * (1.0f - 0.7f * (float)s->g * (1.0f / 32768.0f)));
    if (!nz && s->quiet > FS / 2u) {
        for (i = 0; i < n; i++) b[i] = 0;
        for (i = 0; i < 4u; i++) s->z[i] = 0.0f;
        s->fb = s->hold = s->hx = s->cnt = 0.0f;
    }
    s->oq = nz ? 0u : s->oq + n;
}
OW_RA static void fx_idle(track_t *t, uint32_t n) { uint32_t k = (uint32_t)(t - trk) % NTRK, i; fxs[k].quiet += n; for (i = 0; i < n;) i += fx_clock(t, &fxs[k], k, n - i); }
OW_RA static int fx_busy(const track_t *t) { const fx_t *s = &fxs[(uint32_t)(t - trk) % NTRK]; return s->g && (s->quiet < FS / 2u || s->oq < FS / 8u); }
#define CE_COUNT FX_COUNT
#define CE_INFO FX_INFO
#define CE_SHUFFLE CE_NONE
#define ce_track fx_track
#define ce_idle fx_idle
#define ce_busy fx_busy
#define ce_block() ((void)0)
#define ce_start fx_start
#define ce_drop fx_drop
#define ce_step(k) (fxs[k].idx)
#define ce_reset(k) SK_FAR(fx_reset)(k)
