/* SPDX-License-Identifier: GPL-3.0-only
 * RetroModern's two string machines.
 *
 * ETHER, after ETHER 1.9 (lelacnoir-lab), its STRINGS engine: Copyright (C) 2026 3dSam (Clipper). Per note three copies of
 *   the 16', 8' and 4' registers, phase-locked as a divider's, each copy's pitch swayed by a slow and a fast LFO a third of a
 *   turn on; a 12 dB low-pass; a soft, lopsided drive. COLOR runs through six voicings (violin, viola, cello, brass, organ,
 *   choir); MOVE lets it drift by itself, at SPEED.
 * SHINE, after Shine On 3.5 (zvenson): the machine whole. The keys only open and close; all of a track's notes go through one
 *   set of fixed stops (BASS, CELLO, VIOLA, VIOLIN, BRASS: formant filters), then one TONE, a gentle saturation, one ensemble
 *   (a line read in three places, swayed a third of a turn apart) and one phaser. Its filters and lines in floating point.
 *   Stereo as WIDTH says: at 0 the three lines are summed, as the machines of the seventies came out of the back.
 * Both GPL-3.0-only (CREDITS.md). */

/* a saw with its step rounded (polyBLEP), -32768 .. 32767 */
static inline __attribute__((always_inline)) int32_t st_saw(uint32_t ph, uint32_t inc)
{
    int32_t s = (int32_t)(ph >> 16) - 32768;
    if (ph + inc < (inc << 1))
        s -= blep(ph, inc);
    return s;
}

/* ------------------------------------------------------------------ ETHER --- */
enum { ET_16, ET_8, ET_4, ET_ENS, ET_CUT, ET_COLOR, ET_MOVE, ET_SPEED };
typedef struct { uint32_t slow, fast, move; int32_t dq[3]; uint32_t color; } etmem_t;
ENG_MEM_FITS("ETHER", sizeof(etmem_t));
static etmem_t *etmem_of(const track_t *t) { return (etmem_t *)ENG_MEM((uint32_t)(t - trk) % NPART); }

/* COLOR's six voicings: the three registers' weights (%), the wave towards a square, the filter's offset */
static const int16_t ET_VOICING[6][5] = {
    {18, 100, 92, 0, 8}, {40, 100, 78, 12, 3}, {105, 88, 35, 28, -8}, {95, 105, 75, 75, 1}, {70, 100, 56, 106, -2}, {32, 98, 67, 48, -13},
};

/* (in the flash, as so_post: set-up once a block; RAMTEXT, app.ld, has no room for more than the loops) */
static __attribute__((noinline)) void et_block(track_t *t)
{
    static const uint16_t MHZ[] = {50, 83, 139, 232, 387, 646, 1078, 1798, 3000, 3000};   /* SPEED: 0.05 .. 3 Hz */
    etmem_t *m = etmem_of(t);
    int32_t sp = clamp(t->p[P_E0 + ET_SPEED], 0, 127) * 8, b = sp / 127, w = sp - b * 127, ens = clamp(t->p[P_E0 + ET_ENS], 0, 127);
    int32_t c = clamp(t->p[P_E0 + ET_COLOR], 0, 127) * 5, d = (clamp(t->p[P_E0 + ET_MOVE], 0, 127) * 5 + 1) / 2, lo, hi;
    uint32_t k;
    m->move += (uint32_t)(MHZ[b] + (MHZ[b + 1] - MHZ[b]) * w / 127) * 3117u;    /* (2^32 CTL / FS / 1000) */
    lo = clamp(c - d, 0, 635);
    hi = clamp(c + d, 0, 635);
    m->color = (uint32_t)(d ? lo + (((hi - lo) * ((osc_sine(m->move) + 32768) >> 1)) >> 15) : c);
    m->slow += 1529745u;                                /* 0.49 Hz */
    m->fast += 15403000u;                               /* 4.9 Hz */
    for (k = 0; k < 3u; k++) {                          /* each copy's pitch, x (1 + dq / 65536): up to +-14 and +-4 cents */
        int32_t s = osc_sine(m->slow + k * 0x55555555u) * 14 + osc_sine(m->fast + k * 0x55555555u) * 4;
        m->dq[k] = (s >> 4) * ens / 6845;           /* (/ (260096 / 38)) */
    }
}

static void et_note_on(track_t *t, voice_t *v)
{
    if (!v->env && !v->env_out) {                       /* the three start together, as one input's lines do; a UNISON's
                                                         * voices each from their own place */
        uint32_t r = t->p[P_VOICE] == V_UNISON ? tp_hash((uint32_t)(v - t->v) + 77u) : 0u;
        v->ph[0] = v->ph[1] = v->ph[2] = r;
        v->s[0] = v->s[1] = 0;
    }
}

/* one register of one copy into acc: ga x the saw, less gb x the saw half a turn on (gb = ga: a square) */
static SK_HOT void et_add(int32_t *acc, uint32_t ph, uint32_t inc, int32_t ga, int32_t gb, uint32_t n)
{
    uint32_t i;
    if (gb)
        for (i = 0; i < n; i++, ph += inc)
            acc[i] += (st_saw(ph, inc) * ga - st_saw(ph + 0x80000000u, inc) * gb) >> 11;
    else
        for (i = 0; i < n; i++, ph += inc)
            acc[i] += (st_saw(ph, inc) * ga) >> 11;
}
static SK_HOT void et_out(const int32_t *acc, int32_t *out, uint32_t n, const vmod_t *m, const tsvf_t *f, int32_t *s)
{
    int32_t a = s[0], b = s[1];
    const int32_t off = softclip(768);
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t y = tsvf_lp(f, acc[i] >> 5, &a, &b);
        y += ((softclip(((y * 7) >> 2) + 768) - off - y) * 129) >> 9;   /* the drive: a quarter of a soft, lopsided clip */
        y = soft_knee(y, 16000);
        out[i] += voice_amp(y, m, i) << 2;
    }
    s[0] = a;
    s[1] = b;
}

static OW_RF void et_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    etmem_t *mm = etmem_of(t);
    int32_t acc[CTL], w[5], ga[3], gb[3], c = clamp((int32_t)mm->color + (m->shape - (64 << 8)) * 5 / 256, 0, 635);
    int32_t b = c >= 635 ? 4 : c / 127, x = c - b * 127, r = (int32_t)(tp_hash((uint32_t)(v - t->v) + (uint32_t)(t - trk) * 8u) & 255u) - 128;
    uint32_t i, k, inc = m->inc >> 1;
    tsvf_t f;
    for (i = 0; i < 5u; i++)
        w[i] = (ET_VOICING[b][i] * (127 - x) + ET_VOICING[b + 1][i] * x) / 127;
    for (i = 0; i < 3u; i++) {
        int32_t g = clamp(p[P_E0 + i], 0, 127) * 34 * w[i] / 100;
        gb[i] = (g * (w[3] * 129)) >> 15;
        ga[i] = g - gb[i];
    }
    inc += (uint32_t)((int32_t)(inc >> 12) * r >> 4);   /* each voice's own tuning, up to +-3 cents */
    for (i = 0; i < n; i++)
        acc[i] = 0;
    for (k = 0; k < 3u; k++) {
        uint32_t in = inc + (uint32_t)(((int32_t)(inc >> 12) * mm->dq[k]) >> 4);
        for (i = 0; i < 3u; i++)
            if (ga[i])
                SK_FAR(et_add)(acc, v->ph[k] << i, in << i, ga[i], gb[i], n);
        v->ph[k] += in * n;
    }
    tsvf_coef(&f, clamp(p[P_E0 + ET_CUT], 0, 127) * 256 + w[4] * 256 + m->cutoff + (m->pitch16 - 60 * 16) * 8, 13);
    SK_FAR(et_out)(acc, out, n, m, &f, v->s);
}

/* 16' 8' 4' ENSEMBLE / CUT COLOR MOVE SPEED */
static const engine_t ENG_ETHER = {
    .name = "ETHER",
    .page_title = {"STOPS", "TONE"},
    .edit = {
        {"16'", F_PCT, 0, 127, 40, 0, 0},
        {"8'", F_PCT, 0, 127, 127, 0, 0},
        {"4'", F_PCT, 0, 127, 70, 0, 0},
        {"ENSEMBLE", F_PCT, 0, 127, 100, 0, 0},
        {"CUT", F_CUTOFF, 0, 127, 92, 0, 0},
        {"COLOR", F_PCT, 0, 127, 0, 0, 0},
        {"MOVE", F_PCT, 0, 127, 0, 0, 0},
        {"SPEED", F_PCT, 0, 127, 42, 0, 0},
    },
    .presets = RM_ET,
    .npresets = NELEM(RM_ET),
    .note_on = et_note_on,
    .render = et_render,
    .knob = {P_E0 + ET_CUT, P_E0 + ET_COLOR, P_E0 + ET_ENS, P_E0 + ET_MOVE},
    .block = et_block,
    .mem = sizeof(etmem_t),
};

/* ------------------------------------------------------------------ SHINE --- */
enum { SO_BASS, SO_CELLO, SO_VIOLA, SO_VIOLIN, SO_BRASS, SO_TONE, SO_ENS, SO_PHASER };
#define SO_WARM P_FM1_ATK                       /* kept with the sound, not on a knob: the saturation, */
#define SO_VINT P_FM1_DEC                       /* how far the keys drift apart, */
#define SO_PRATE P_FM1_SUS                      /* the phaser's speed */
#define SO_PFB P_FM1_REL                        /* .. and its feedback */
#define SO_LN 512u                              /* the ensemble's line: 6 ms +- 4.7 ms */
#define SO_RING 280u                            /* blocks the stops and the ensemble ring on after the last note: 0.2 s */
enum { SF_CB, SF_CE, SF_CEF, SF_VAH, SF_VA, SF_VAF, SF_VIH, SF_VI, SF_TR, SF_TRL, SF_HO, SF_N };
enum { SG_BASS, SG_CELLO, SG_VIOLA, SG_VIOLIN, SG_TRUMPET, SG_HORN, SG_N };
typedef struct { float a1, a2, a3, k; } so_svf_t;
typedef struct {
    uint32_t ph[NVOICE];                        /* each key's 16' phase; the 8' and the 4' are its double and quadruple */
    int32_t drift[NVOICE];
    int32_t rng, cut;                           /* the newest note's filter modulation, for the one TONE */
    int32_t bus[4][CTL];                        /* 16' saw, 8' saw, 4' saw, 8' square */
    float f[SF_N][2], tone[2], g[SG_N];
    float br, lp[6], w[3], tonev;
    float px[2][6], py[2][6], pfb[2], pa[2];
    uint32_t slow, fast, pph, wr, ring;
    float line[SO_LN];
} somem_t;
ENG_MEM_FITS("SHINE", sizeof(somem_t));
static somem_t *somem_of(const track_t *t) { return (somem_t *)ENG_MEM((uint32_t)(t - trk) % NPART); }
#if FM1SK_UI
static int32_t ow_side[NTRK][CTL];              /* (voice.c: the track's side, left less right, added after its level) */
static uint8_t ow_st[NTRK];
#endif

/* a filter at a fixed corner: g = tan(pi f / FS), k its damping (2: none left over) */
#define SO_A1(g, k) (1.0f / (1.0f + (g) * ((g) + (k))))
#define SO_F(g, k) {SO_A1(g, k), SO_A1(g, k) * (g), SO_A1(g, k) * (g) * (g), k}
static const so_svf_t SO_FC[SF_N] = {
    [SF_CB] = SO_F(0.064208f, 1.196f),          /* 900 Hz, a small bump */
    [SF_CE] = SO_F(0.128906f, 1.414f),          /* 1.8 kHz */
    [SF_CEF] = SO_F(0.028564f, 0.732f),         /* the cello's body, 400 Hz */
    [SF_VAH] = SO_F(0.017822f, 1.414f),         /* 250 Hz off the bottom */
    [SF_VA] = SO_F(0.179932f, 1.414f),          /* 2.5 kHz */
    [SF_VAF] = SO_F(0.085693f, 0.635f),         /* the viola's formant, 1.2 kHz */
    [SF_VIH] = SO_F(0.042725f, 1.414f),         /* 600 Hz off the bottom */
    [SF_VI] = SO_F(0.372070f, 1.414f),          /* 5 kHz */
    [SF_TR] = SO_F(0.107178f, 0.610f),          /* the trumpet's band, 1.5 kHz */
    [SF_TRL] = SO_F(0.179932f, 1.414f),
    [SF_HO] = SO_F(0.042725f, 1.587f),          /* the horn, 600 Hz */
};
static inline __attribute__((always_inline)) float so_lp(const so_svf_t *c, float *s, float in, float *bp)
{
    float v3 = in - s[1], v1 = c->a1 * s[0] + c->a2 * v3, v2 = s[1] + c->a2 * s[0] + c->a3 * v3;
    s[0] = 2.0f * v1 - s[0];
    s[1] = 2.0f * v2 - s[1];
    *bp = v1;
    return v2;
}
static inline __attribute__((always_inline)) float so_tanh(float x)      /* 32768 tanh(x / 32768), close enough to hear no edge */
{
    float y;
    x *= 1.0f / 32768.0f;
    x = x > 3.0f ? 3.0f : x < -3.0f ? -3.0f : x;
    y = x * x;
    return 32768.0f * x * (27.0f + y) / (27.0f + 9.0f * y);
}
static inline __attribute__((always_inline)) float so_knee(float x)      /* straight to 98304, then never past 131072 */
{
    float a = x < 0.0f ? -x : x;
    if (a <= 98304.0f)
        return x;
    a = (a - 98304.0f) * (1.0f / 32768.0f);
    a = 98304.0f + 32768.0f * a / (1.0f + a);
    return x < 0.0f ? -a : a;
}
/* tan(pi hz / FS), hz up to 19.8 kHz */
static inline __attribute__((always_inline)) float so_tan(float hz)
{
    float x = hz * (3.14159265f / (float)FS), y;
    x = x > 1.413f ? 1.413f : x;
    y = x * x;
    return x * (15.0f - y) / (15.0f - 6.0f * y);
}

static OW_RF void so_block(track_t *t)
{
    somem_t *m = somem_of(t);
    uint32_t i, k;
    for (k = 0; k < 4u; k++)
        for (i = 0; i < CTL; i++)
            m->bus[k][i] = 0;
}

static void so_note_on(track_t *t, voice_t *v)
{
    somem_t *m = somem_of(t);
    uint32_t k = (uint32_t)(v - t->v) % NVOICE;
    if (!m->rng)
        m->rng = 0x12345678;
    if (!v->env && !v->env_out)                 /* (a key still sounding keeps its phase: no click) */
        m->ph[k] = noise32(&m->rng);
}

/* one key's saw at one footage (sq: a square), into its bus */
static SK_HOT void so_key(int32_t *bus, uint32_t ph, uint32_t inc, uint32_t sq, uint32_t n, const vmod_t *m)
{
    uint32_t i;
    if (sq)
        for (i = 0; i < n; i++, ph += inc)
            bus[i] += ((st_saw(ph, inc) - st_saw(ph + 0x80000000u, inc)) * amp_at(m, i)) >> 13;
    else
        for (i = 0; i < n; i++, ph += inc)
            bus[i] += (st_saw(ph, inc) * amp_at(m, i)) >> 13;
}

static OW_RF void so_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    somem_t *mm = somem_of(t);
    const int16_t *p = t->p;
    uint32_t k = (uint32_t)(v - t->v) % NVOICE, inc = m->inc >> 1;
    int32_t c = (int32_t)(tp_hash(k + 5u) % 13u) - 6, vint = clamp(p[SO_VINT], 0, 127);
    (void)out;
    mm->drift[k] += (int32_t)(noise32(&mm->rng) % 45u) - 22;
    mm->drift[k] -= mm->drift[k] / 1024;
    c = c * vint * 16 / 128 + mm->drift[k] * vint / 128;             /* 1/4096 semitone */
    inc += (uint32_t)(((int32_t)(inc >> 16) * c * 15) / 16);
    mm->cut = m->cutoff;
    if (p[P_E0 + SO_BASS] > 0 || mm->g[SG_BASS] > 0.001f)
        SK_FAR(so_key)(mm->bus[0], mm->ph[k], inc, 0, n, m);
    if (p[P_E0 + SO_CELLO] > 0 || p[P_E0 + SO_VIOLA] > 0 || mm->g[SG_CELLO] + mm->g[SG_VIOLA] > 0.001f)
        SK_FAR(so_key)(mm->bus[1], mm->ph[k] << 1, inc << 1, 0, n, m);
    if (p[P_E0 + SO_VIOLIN] > 0 || mm->g[SG_VIOLIN] > 0.001f)
        SK_FAR(so_key)(mm->bus[2], mm->ph[k] << 2, inc << 2, 0, n, m);
    if (p[P_E0 + SO_BRASS] || mm->g[SG_TRUMPET] + mm->g[SG_HORN] > 0.001f)
        SK_FAR(so_key)(mm->bus[3], mm->ph[k] << 1, inc << 1, 1, n, m);
    mm->ph[k] += inc * n;
}

/* the stops: each its bus through its filters, at its level (to: where the level is going), into x */
static SK_HOT void so_stops(somem_t *m, float *x, const float *to, uint32_t n)
{
    uint32_t i, q;
    for (i = 0; i < n; i++)
        x[i] = 0.0f;
    for (q = 0; q < SG_N; q++) {
        const int32_t *b = m->bus[q == SG_BASS ? 0 : q <= SG_VIOLA ? 1 : q == SG_VIOLIN ? 2 : 3];
        float g = m->g[q], dg = (to[q] - g) * (0.234f / (float)CTL), y, u, bp, bq;
        if (g < 0.001f && to[q] < 0.001f) {
            m->g[q] = 0.0f;
            continue;
        }
        for (i = 0; i < n; i++, g += dg) {
            u = (float)b[i];
            switch (q) {
            case SG_BASS:
                y = so_lp(&SO_FC[SF_CB], m->f[SF_CB], u, &bp);
                break;
            case SG_CELLO:
                y = so_lp(&SO_FC[SF_CE], m->f[SF_CE], u, &bp);
                so_lp(&SO_FC[SF_CEF], m->f[SF_CEF], u, &bq);
                y += 0.5f * bq;
                break;
            case SG_VIOLA:
                y = so_lp(&SO_FC[SF_VAH], m->f[SF_VAH], u, &bp);
                u -= SO_FC[SF_VAH].k * bp + y;
                y = so_lp(&SO_FC[SF_VA], m->f[SF_VA], u, &bp);
                so_lp(&SO_FC[SF_VAF], m->f[SF_VAF], u, &bq);
                y += 0.375f * bq;
                break;
            case SG_VIOLIN:
                y = so_lp(&SO_FC[SF_VIH], m->f[SF_VIH], u, &bp);
                u -= SO_FC[SF_VIH].k * bp + y;
                y = so_lp(&SO_FC[SF_VI], m->f[SF_VI], u, &bp);
                break;
            case SG_TRUMPET:
                y = 0.5f * so_lp(&SO_FC[SF_TRL], m->f[SF_TRL], u, &bp);
                so_lp(&SO_FC[SF_TR], m->f[SF_TR], u, &bq);
                y += 1.25f * bq;
                break;
            default:
                y = so_lp(&SO_FC[SF_HO], m->f[SF_HO], u, &bp);
                break;
            }
            x[i] += y * g;
        }
        m->g[q] = g;
    }
}
/* TONE, the saturation, a lift above 3 kHz; then into the line and out of its three places: x the middle, sd the side */
static SK_HOT void so_ens(somem_t *m, float *x, float *sd, const so_svf_t *tone, float warm, const float *dw, uint32_t n)
{
    float br = m->br, l0 = m->lp[0], l1 = m->lp[1], l2 = m->lp[2], l3 = m->lp[3], l4 = m->lp[4], l5 = m->lp[5], bp;
    float w[3] = {m->w[0], m->w[1], m->w[2]};
    uint32_t i, k, wr = m->wr;
    for (i = 0; i < n; i++) {
        float y = so_knee(x[i] * (0.28125f * 0.046875f)), t[3];
        y = 2.0f * so_tanh(so_lp(tone, m->tone, y, &bp) * warm);
        br += (y - br) * 0.3357f;
        y = so_knee(y + (y - br) * 0.098f) * 0.5f;
        l0 += (y - l0) * 0.6714f;               /* the line's input filter: two poles at ~8 kHz */
        l1 += (l0 - l1) * 0.6714f;
        m->line[wr & (SO_LN - 1u)] = l1;
        wr++;
        for (k = 0; k < 3u; k++) {              /* four points round each place (Hermite) */
            uint32_t b = (uint32_t)w[k], a = wr - b;
            float f = w[k] - (float)b, p0 = m->line[(a + 1u) & (SO_LN - 1u)], p1 = m->line[a & (SO_LN - 1u)];
            float p2 = m->line[(a - 1u) & (SO_LN - 1u)], p3 = m->line[(a - 2u) & (SO_LN - 1u)];
            float c1 = 0.5f * (p2 - p0), c2 = p0 - 2.5f * p1 + 2.0f * p2 - 0.5f * p3, c3 = 0.5f * (p3 - p0) + 1.5f * (p1 - p2);
            t[k] = p1 + f * (c1 + f * (c2 + f * c3));
            w[k] += dw[k];
        }
        y = (t[0] + t[1] + t[2]) * 0.6875f;
        l2 += (y - l2) * 0.6714f;               /* .. and its output filter */
        l3 += (l2 - l3) * 0.6714f;
        y = (t[0] - t[2]) * 0.6875f;
        l4 += (y - l4) * 0.6714f;
        l5 += (l4 - l5) * 0.6714f;
        x[i] = l3;
        sd[i] = l5;
    }
    m->br = br;
    m->lp[0] = l0; m->lp[1] = l1; m->lp[2] = l2; m->lp[3] = l3; m->lp[4] = l4; m->lp[5] = l5;
    m->w[0] = w[0]; m->w[1] = w[1]; m->w[2] = w[2];
    m->wr = wr;
}
/* six all-passes in a row, their corner moving from m->pa to a over the block, fed back; mixed with the sound itself */
static SK_HOT void so_phase(somem_t *m, uint32_t ch, float *x, float a, float fbk, float mix, uint32_t n)
{
    float *px = m->px[ch], *py = m->py[ch], fb = m->pfb[ch], c = m->pa[ch], dc = (a - c) * (1.0f / (float)CTL);
    uint32_t i, k;
    for (i = 0; i < n; i++, c += dc) {
        float in = x[i], u = 0.5f * in + fb * fbk;
        u = u > 60000.0f ? 60000.0f : u < -60000.0f ? -60000.0f : u;
        for (k = 0; k < 6u; k++) {
            float y = c * (py[k] - u) + px[k];
            px[k] = u;
            py[k] = y;
            u = y;
        }
        fb = u;
        x[i] = in + (2.0f * u - in) * mix;
    }
    m->pfb[ch] = fb;
    m->pa[ch] = a;
}

static float so_stop_gain(int32_t v) { v = clamp(v, 0, 127); return (float)(v * v) * (5.0f / 65536.0f); }
/* (in the flash, its loops in RAM) */
static __attribute__((noinline)) uint32_t so_post(track_t *t, int32_t *out, uint32_t n)
{
    somem_t *m = somem_of(t);
    const int16_t *p = t->p;
    float x[CTL], sd[CTL], to[SG_N], dw[3], g, k = 1.2207f;
    int32_t br = clamp(p[P_E0 + SO_BRASS], -64, 63), d;
    uint32_t i, q, tr = (uint32_t)(t - trk) % NTRK;
    so_svf_t tone;
    int st = 0, on, fresh;
    for (i = 0; i < NVOICE && !t->v[i].active; i++)
        ;
    on = i < NVOICE;
    if (on)
        m->ring = SO_RING;
    else if (!m->ring)
        return 0;                               /* at rest: nothing runs */
    else if (!--m->ring) {                      /* rung out: the next note starts from a clean machine */
        for (i = 0; i < SO_LN; i++)
            m->line[i] = 0.0f;
        for (i = 0; i < SF_N; i++)
            m->f[i][0] = m->f[i][1] = 0.0f;
        for (i = 0; i < 6u; i++)
            m->lp[i] = m->px[0][i] = m->px[1][i] = m->py[0][i] = m->py[1][i] = 0.0f;
        m->tone[0] = m->tone[1] = m->br = m->pfb[0] = m->pfb[1] = 0.0f;
        m->tonev = 0.0f;
        return 0;
    }
#if FM1SK_UI
    st = ow_st[tr] && p[P_SPRD] > 0;
#endif
    to[SG_BASS] = so_stop_gain(p[P_E0 + SO_BASS]);
    to[SG_CELLO] = so_stop_gain(p[P_E0 + SO_CELLO]);
    to[SG_VIOLA] = so_stop_gain(p[P_E0 + SO_VIOLA]);
    to[SG_VIOLIN] = so_stop_gain(p[P_E0 + SO_VIOLIN]);
    to[SG_TRUMPET] = so_stop_gain(br > 0 ? br * 2 : 0);              /* BRASS: right the trumpet, left the horn */
    to[SG_HORN] = so_stop_gain(br < 0 ? br * -2 : 0);
    g = (float)(clamp(p[P_E0 + SO_TONE], 0, 127) + 9) + (float)m->cut * (1.0f / 256.0f);   /* semitones */
    g = g < 20.0f ? 20.0f : g > 134.0f ? 134.0f : g;
    fresh = m->tonev == 0.0f;
    if (fresh) {                     /* the first note after a rest: everything where it belongs */
        m->tonev = g;
        for (i = 0; i < SG_N; i++)
            m->g[i] = to[i];
    }
    m->tonev += (g - m->tonev) * 0.031f;        /* 23 ms */
    g = so_tan(440.0f * sy_fexp2((m->tonev - 69.0f) * (1.0f / 12.0f)));
    tone.a1 = 1.0f / (1.0f + g * (g + k));
    tone.a2 = tone.a1 * g;
    tone.a3 = tone.a2 * g;
    tone.k = k;
    m->slow += 29217u * CTL;                    /* 0.3 Hz and 3 Hz */
    m->fast += 292175u * CTL;
    d = clamp(p[P_E0 + SO_ENS], 0, 127);
    for (q = 0; q < 3u; q++) {                  /* the three places' next stop, in samples back */
        float a = 265.0f + ((float)osc_sine(m->slow + q * 0x55555555u) + 0.2f * (float)osc_sine(m->fast + q * 0x55555555u)) *
                               (float)(d * d) * (0.010742f / 32767.0f);
        if (fresh)
            m->w[q] = a;
        dw[q] = (a - m->w[q]) * (1.0f / (float)CTL);
    }
    d = clamp(p[SO_WARM], 0, 127);
    SK_FAR(so_stops)(m, x, to, n);
    SK_FAR(so_ens)(m, x, sd, &tone, 1.0f + (float)(d * d) * (3.0f / 16129.0f), dw, n);
    d = clamp(p[P_E0 + SO_PHASER], 0, 127);
    if (d) {
        int32_t r = clamp(p[SO_PRATE], 0, 127), c;
        float fb = (float)clamp(p[SO_PFB], 0, 120) * (206.0f / 32768.0f), a[2];
        m->pph += (uint32_t)(5 + ((r * r * 395) >> 14)) * 974u * CTL;
        for (c = 0; c < (st ? 2 : 1); c++) {    /* 120 Hz .. 6 kHz, the right a quarter turn on */
            float u = (float)osc_tri(m->pph + (uint32_t)c * 0x40000000u) * (0.48f / 32768.0f) + 0.5f;
            g = so_tan(120.0f * sy_fexp2(u * 5.643856f));
            a[c] = (1.0f - g) / (1.0f + g);
            if (m->pa[c] == 0.0f)
                m->pa[c] = a[c];
        }
        if (st) {
            for (i = 0; i < n; i++) {           /* (middle and side to left and right, and back) */
                float l = x[i] + sd[i], rr = x[i] - sd[i];
                x[i] = l;
                sd[i] = rr;
            }
            SK_FAR(so_phase)(m, 1, sd, a[1], fb, (float)d * (1.0f / 256.0f), n);
        }
        SK_FAR(so_phase)(m, 0, x, a[0], fb, (float)d * (1.0f / 256.0f), n);
        if (st)
            for (i = 0; i < n; i++) {
                float l = x[i], rr = sd[i];
                x[i] = 0.5f * (l + rr);
                sd[i] = 0.5f * (l - rr);
            }
    }
    for (i = 0; i < n; i++)
        out[i] += (int32_t)(x[i] * 4.0f);           /* (a full chord at the level of the other engines) */
#if FM1SK_UI
    if (st) {
        d = clamp(p[P_SPRD] * 2, 0, 127);
        for (i = 0; i < n; i++)
            ow_side[tr][i] = (int32_t)(sd[i] * (float)d * (4.0f / 127.0f));
    }
#endif
    return on ? 0u : 1u;
}

/* BASS CELLO VIOLA VIOLIN / BRASS TONE ENSEMBLE PHASER */
static const engine_t ENG_SHINE = {
    .name = "SHINE",
    .page_title = {"STOPS", "MACHINE"},
    .edit = {
        {"BASS", F_PCT, 0, 127, 0, 0, 0},
        {"CELLO", F_PCT, 0, 127, 0, 0, 0},
        {"VIOLA", F_PCT, 0, 127, 100, 0, 0},
        {"VIOLIN", F_PCT, 0, 127, 100, 0, 0},
        {"BRASS", F_BIPCT, -64, 63, 0, 0, 0},
        {"TONE", F_PCT, 0, 127, 100, 0, 0},
        {"ENSEMBLE", F_PCT, 0, 127, 80, 0, 0},
        {"PHASER", F_PCT, 0, 127, 0, 0, 0},
    },
    .presets = RM_SO,
    .npresets = NELEM(RM_SO),
    .note_on = so_note_on,
    .render = so_render,
    .knob = {P_E0 + SO_TONE, P_E0 + SO_ENS, P_E0 + SO_PHASER, P_E0 + SO_VIOLIN},
    .block = so_block,
    .post = so_post,
    .mem = sizeof(somem_t),
};
