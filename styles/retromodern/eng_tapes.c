/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern: TAPES, the tape keyboard: flute, strings, cellos and horns, and a choir of four singers. Our own engine
 * (after a prototype chosen by ear on Dec 22). No recording is in here.
 *
 * A tape (tapes_bank.h) is how loud each of a recording's ten harmonics is, and where in its cycle, 20 times a second.
 * One short wave (one cycle, 128 points) is built from a frame; a voice reads two frames' waves at its pitch and glides
 * from one to the next, which is exactly what ten sines with moving levels would give, for the price of two reads. The
 * movement runs a little faster on high keys and slower on low ones, as tape does (half as much, in octaves), and
 * loops after 3 seconds. A wave is built one harmonic a block, ahead of time, so no block carries more than a little.
 *
 * CHOIR: a voice's wave from a throat's resonances (AH to OO), made for the note as it starts, in two sizes of singer;
 * four singers read them, each a few cents off, with its own vibrato and drift.
 *
 * EDIT 1 (TAPE)  TAPE, TAPE 2 and BLEND (the second tape's movement mixed in, no dearer), TONE (darker / brighter)
 * EDIT 2 (WEAR)  START (how far into the tape a key begins), AIR (breath; the middle 4 dB under the recordings'), AGE (each key a
 *                little off in pitch and level), ENDS (the tape runs out after so many seconds)
 * On CHOIR: TAPE 2 does nothing and BLEND is the VOWEL, for the next note. LFO > FLT moves TONE, LFO > SHP the BLEND. */
#include "sounds/tapes_bank.h"

enum { TP_TAPE, TP_TAPE2, TP_BLEND, TP_TONE, TP_START, TP_AIR, TP_AGE, TP_ENDS };
#define TP_CHOIR TAPE_N
#define TP_N 128u                        /* a tape wave's points (its tenth harmonic: 13 points a cycle) */
#define TP_CN 256u                       /* a choir wave's */
#define TP_FRAME ((float)CTL * 20.0f / (float)FS * 65536.0f)   /* frames a block at the tape's own pitch, Q16 */
enum { TPS_PREP = 1, TPS_ON };           /* building the first waves (silent for ~3 ms), then playing */

typedef struct {
    union {
        int16_t w[3][TP_N + 1u];         /* the waves: this frame's, the next one's, the one being built */
        int16_t c[2][TP_CN + 1u];        /* the choir's: the two larger singers', the two smaller ones' */
    } u;
    uint32_t pos;                        /* between this frame and the next, Q16 */
    uint32_t cph[4], vph[4];             /* the singers' phases: the note's, the vibrato's */
    int16_t drift[4];                    /* each singer's slow walk, 1/16 cent */
    uint16_t gain[4];                    /* .. and level, Q15 (each comes in a moment after the last) */
    uint32_t blocks, seed;
    uint8_t choir, tape, st, fade;       /* what this voice plays (kept while it sounds); fade: blocks into the first ramp */
    uint8_t a, b, c;                     /* which wave is which */
    uint8_t fr, bh, bto;                 /* the frame of the wave being built (or next), the harmonics done, 1 = being built */
    float f0, f1;                        /* (choir) the pitch the waves were made for, and are being moved to */
    uint8_t late;                        /* (retrigger) a is the old sound, frozen */
} tp_v_t;
typedef struct {
    tp_v_t v[NVOICE];
    int32_t air[CTL];                    /* one breath for the part; each voice reads it from its own place */
    int32_t lp[2], hp[2], st;            /* (two of each: soft at the top, no rumble) */
} tpmem_t;
ENG_MEM_FITS("TAPES", sizeof(tpmem_t));
static tpmem_t *tpmem_of(const track_t *t) { return (tpmem_t *)ENG_MEM((uint32_t)(t - trk) % NPART); }

static inline uint32_t tp_hash(uint32_t x)
{
    x = (x ^ (x >> 15)) * 0x85EBCA6Bu;
    x = (x ^ (x >> 13)) * 0xC2B2AE35u;
    return x ^ (x >> 16);
}

/* harmonic h (1..) at level lv (Q15) and phase ph (256 a cycle) into a wave of n points and its guard: replaced (h = 1)
 * or added */
static OW_RF void tp_add(int16_t *w, uint32_t n, uint32_t h, int32_t lv, uint32_t ph, int fresh)
{
    uint32_t i, a = ph + 64u, st = h * (256u / n);      /* (cosine: the tables' phases are a cosine's) */
    for (i = 0; i <= n; i++, a += st) {
        int32_t y = (lv * TAPE_SIN[a & 255u]) >> 15;
        if (!fresh)
            y += w[i];
        w[i] = (int16_t)clamp(y, -32767, 32767);
    }
}

/* TONE: harmonic h's level times h^x: x -2.5 .. +0.8 (the lowest untouched) */
static inline float tp_tilt(const track_t *t, int32_t cut)
{
    float x = (float)clamp(t->p[P_E0 + TP_TONE], -64, 63) * (1.0f / 64.0f) + (float)cut * (1.0f / (127.0f * 256.0f));
    x = x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x;
    return x < 0.0f ? x * 2.5f : x * 0.8f;
}

static uint32_t tp_next(const tape_t *T, uint32_t f) { return f + 2u >= T->n ? T->loop : f + 1u; }   /* (the last frame is
                                                                                                      * the loop's first) */

/* one more harmonic of the wave being built: the tape's, or both tapes' (BLEND); 1 = the wave is ready */
static OW_RF int tp_build(const track_t *t, tp_v_t *o, const vmod_t *m, float tilt, int32_t bl)
{
    const tape_t *A = &TAPE[o->tape % TAPE_N], *B = &TAPE[(uint32_t)clamp(t->p[P_E0 + TP_TAPE2], 0, (int32_t)TAPE_N - 1)];
    int16_t *w = o->u.w[o->bto];
    uint32_t k = o->bh, h = k + 1u, nk = bl > 0 && B->k > A->k ? B->k : A->k;
    float g = tilt != 0.0f && k ? sy_fexp2(tilt * sy_flog2((float)h)) : 1.0f;
    if (tilt > 0.0f)                                    /* (brighter: the whole a little lower, or the wave would clip) */
        g *= 1.0f / (1.0f + tilt * 1.6f);
    if (k >= nk || (k && (m->inc >> 16) * h > 13374u)) {   /* (above 9 kHz: left out) */
        o->bh = 0xFFu;
        return 1;
    }
    if (!k)
        tp_add(w, TP_N, 1u, 0, 0, 1);
    if (k < A->k && bl < 127) {
        const uint8_t *d = A->d + 2u * (k * A->n + o->fr);
        int32_t lv = (int32_t)((float)(A->hg[k] * d[0]) * g * (float)(127 - bl) * (1.0f / (255.0f * 127.0f)));
        tp_add(w, TP_N, h, lv > 32767 ? 32767 : lv, d[1], 0);
    }
    if (k < B->k && bl > 0) {
        const uint8_t *d = B->d + 2u * (k * B->n + (o->fr < B->n ? o->fr : B->loop));
        int32_t lv = (int32_t)((float)(B->hg[k] * d[0]) * g * (float)bl * (1.0f / (255.0f * 127.0f)));
        tp_add(w, TP_N, h, lv > 32767 ? 32767 : lv, d[1], 0);
    }
    o->bh++;
    return 0;
}

/* one harmonic of the choir's two waves: the throat's gain at its frequency, a smaller singer's a little higher */
static OW_RF int32_t tp_lv(uint32_t h, uint32_t z, float f0, float r, float tilt)
{
    float f = (float)h * f0, x = f * (z ? 0.01f / 1.03f : 0.01f / 0.97f), v;
    uint32_t i = (uint32_t)(int32_t)x;
    if (h > 64u || f > 6500.0f || i > 70u) return 0;
    x -= (float)i;
    v = ((float)CHOIR_V[0][i] * (1.0f - x) + (float)CHOIR_V[0][i + 1u] * x) * (1.0f - r)
      + ((float)CHOIR_V[1][i] * (1.0f - x) + (float)CHOIR_V[1][i + 1u] * x) * r;
    v *= (float)CHOIR_H[h] * (0.75f / 32767.0f);
    if (tilt != 0.0f)
        v *= sy_fexp2(tilt * sy_flog2((float)h)) * (tilt > 0.0f ? 1.0f / (1.0f + tilt * 4.0f) : 1.0f);
    return v > 32767.0f ? 32767 : (int32_t)v;
}
/* the voice goes on to another note: its waves move there a harmonic at a time (the difference added: no click) */
static OW_RF void tp_move(const track_t *t, tp_v_t *o, float tilt)
{
    uint32_t h = o->bh / 2u + 1u, z = o->bh & 1u;
    float r = (float)clamp(t->p[P_E0 + TP_BLEND], 0, 127) * (1.0f / 127.0f);
    int32_t d;
    if (h > 64u || (float)h * (o->f0 < o->f1 ? o->f0 : o->f1) > 6500.0f) { o->bh = 0xFFu; o->f0 = o->f1; return; }
    d = tp_lv(h, z, o->f1, r, tilt) - tp_lv(h, z, o->f0, r, tilt);
    if (d) tp_add(o->u.c[z], TP_CN, h, d, tp_hash(h * 7u + z * 131u), 0);
    o->bh++;
}
static OW_RF int tp_sing(const track_t *t, tp_v_t *o, float f0, float tilt)
{
    uint32_t h = o->bh / 2u + 1u, z = o->bh & 1u;
    float f = (float)h * f0, x = f * (z ? 0.01f / 1.03f : 0.01f / 0.97f), v, r = (float)clamp(t->p[P_E0 + TP_BLEND], 0, 127) * (1.0f / 127.0f);
    uint32_t i = (uint32_t)(int32_t)x;
    if (h > 64u || f > 6500.0f || i > 70u) {
        o->bh = 0xFFu;
        return 1;
    }
    x -= (float)i;
    v = ((float)CHOIR_V[0][i] * (1.0f - x) + (float)CHOIR_V[0][i + 1u] * x) * (1.0f - r)
      + ((float)CHOIR_V[1][i] * (1.0f - x) + (float)CHOIR_V[1][i + 1u] * x) * r;
    v *= (float)CHOIR_H[h] * (0.75f / 32767.0f);
    if (tilt != 0.0f)
        v *= sy_fexp2(tilt * sy_flog2((float)h)) * (tilt > 0.0f ? 1.0f / (1.0f + tilt * 4.0f) : 1.0f);
    tp_add(o->u.c[z], TP_CN, h, v > 32767.0f ? 32767 : (int32_t)v, tp_hash(h * 7u + z * 131u), h == 1u);
    o->bh++;
    return 0;
}

static void tp_note_on(track_t *t, voice_t *v)
{
    uint32_t k = (uint32_t)(v - t->v) % NVOICE, i, tape = (uint32_t)clamp(t->p[P_E0 + TP_TAPE], 0, (int32_t)TP_CHOIR);
    tp_v_t *o = &tpmem_of(t)->v[k];
    int32_t s0 = clamp(t->p[P_E0 + TP_START], 0, 127);
    int live = v->env > 0 && o->st == TPS_ON && !o->choir && tape != TP_CHOIR;
    if (v->env > 0 && o->st == TPS_ON && o->choir && tape == TP_CHOIR) {   /* a singer goes on singing: the waves stay */
        o->blocks = 0;
        return;
    }
    if (live) {                                         /* the key again while it sounds: what it plays now becomes the
                                                         * first wave, and glides into the tape's start */
        int16_t *a = o->u.w[o->a];
        const int16_t *b = o->u.w[o->b];
        int32_t g = (int32_t)(o->pos >> 1);
        for (i = 0; i <= TP_N; i++)
            a[i] = (int16_t)(a[i] + (((b[i] - a[i]) * g) >> 15));
    } else {
        o->a = 0; o->b = 1; o->c = 2;
        v->ph[0] = 0;
        o->fade = 0;
        if (tape == TP_CHOIR)                           /* the others are singing: this one joins their wobble */
            for (i = 0; i < NVOICE; i++)
                if (i != k && t->v[i].active && tpmem_of(t)->v[i].choir && tpmem_of(t)->v[i].fade > o->fade)
                    o->fade = tpmem_of(t)->v[i].fade;
    }
    o->late = (uint8_t)live;
    o->choir = tape == TP_CHOIR;
    o->tape = (uint8_t)(o->choir ? 0u : tape);
    o->st = TPS_PREP;
    o->pos = 0;
    o->blocks = 0;
    o->seed = tp_hash(v->age * 0x9E3779B9u + k);
    o->bh = 0;
    o->fr = (uint8_t)(s0 * (int32_t)(TAPE[o->tape].n - 22u) / 127);
    if (live)
        o->fr = (uint8_t)tp_next(&TAPE[o->tape], o->fr);
    o->bto = live ? o->b : o->a;
    for (i = 0; i < 4u; i++) {
        uint32_t r = tp_hash(o->seed + i * 77u);
        o->cph[i] = 0u;
        o->vph[i] = r;
        o->drift[i] = (int16_t)((int32_t)(r & 127u) - 64);
        o->gain[i] = 0;
    }
}

/* once a block and part: the breath, white noise between ~300 Hz and ~4 kHz, only while something sounds */
static OW_RF void tp_block(track_t *t)
{
    tpmem_t *m = tpmem_of(t);
    uint32_t i;
    int32_t l0 = m->lp[0], l1 = m->lp[1], h0 = m->hp[0], h1 = m->hp[1];
    for (i = 0; i < NVOICE && !t->v[i].active; i++)
        ;
    if (i == NVOICE || !t->p[P_E0 + TP_AIR])
        return;
    if (!m->st)
        m->st = 0x2545F491;
    for (i = 0; i < CTL; i++) {
        int32_t x = (int32_t)(noise32(&m->st) >> 16) - 32768;
        l0 += ((x - l0) * 13107) >> 15;
        l1 += ((l0 - l1) * 13107) >> 15;
        h0 += ((l1 - h0) * 1147) >> 15;
        x = l1 - h0;
        h1 += ((x - h1) * 1147) >> 15;
        m->air[i] = x - h1;
    }
    m->lp[0] = l0; m->lp[1] = l1;
    m->hp[0] = h0; m->hp[1] = h1;
}

static inline __attribute__((always_inline)) int32_t tp_read(const int16_t *w, uint32_t ph, uint32_t sh)
{
    uint32_t i = ph >> sh;
    int32_t f = (int32_t)((ph << (32u - sh)) >> 17), a = w[i];
    return a + (((w[i + 1u] - a) * f) >> 15);
}

/* the two loops, in the fastest memory (they call nothing). A tape voice: two waves, the glide between them, the breath;
 * the first ramp f0 .. f1 (Q15; 32768: none). The choir: four singers on two waves */
typedef struct {
    const int16_t *wa, *wb;
    const int32_t *nz;
    uint32_t inc[4], ph[4], card;
    int32_t g, dg, k, f0, f1, lvl, gn[4];
} tp_job_t;
static SK_HOT void tp_loop(tp_job_t *j, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *wa = j->wa, *wb = j->wb;
    const int32_t *nz = j->nz;
    uint32_t i, ph = j->ph[0], inc = j->inc[0], card = j->card;
    int32_t g = j->g, dg = j->dg, k = j->k, f0 = j->f0, f1 = j->f1, lvl = j->lvl;
    for (i = 0; i < n; i++) {
        int32_t a = tp_read(wa, ph, 25), b = tp_read(wb, ph, 25), s;
        s = a + (((b - a) * g) >> 15);
        s += (nz[(i + card * 9u) & (CTL - 1u)] * k) >> 15;
        ph += inc;
        g += dg;
        if (f0 != 32768)
            s = (s * (f0 + (((f1 - f0) * (int32_t)i) >> 5))) >> 15;
        out[i] += voice_amp((s * lvl) >> 13, m, i);
    }
    j->ph[0] = ph;
}
static SK_HOT void tp_loop4(tp_job_t *j, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *wa = j->wa, *wb = j->wb;
    const int32_t *nz = j->nz;
    uint32_t i, p0 = j->ph[0], p1 = j->ph[1], p2 = j->ph[2], p3 = j->ph[3], card = j->card;
    uint32_t i0 = j->inc[0], i1 = j->inc[1], i2 = j->inc[2], i3 = j->inc[3];
    int32_t g0 = j->gn[0], g1 = j->gn[1], g2 = j->gn[2], g3 = j->gn[3], k = j->k, lvl = j->lvl;
    for (i = 0; i < n; i++) {
        int32_t s = tp_read(wa, p0, 24) * g0 + tp_read(wa, p1, 24) * g1 + tp_read(wb, p2, 24) * g2 + tp_read(wb, p3, 24) * g3;
        p0 += i0; p1 += i1; p2 += i2; p3 += i3;
        s = (s >> 13) + ((nz[(i + card * 9u) & (CTL - 1u)] * k) >> 13);
        out[i] += voice_amp((s * lvl) >> 13, m, i);
    }
    j->ph[0] = p0; j->ph[1] = p1; j->ph[2] = p2; j->ph[3] = p3;
}

static OW_RF void tp_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    tp_job_t j;
    tpmem_t *mm = tpmem_of(t);
    uint32_t card = (uint32_t)(v - t->v) % NVOICE, i, q, inc = m->inc;
    tp_v_t *o = &mm->v[card];
    const int16_t *p = t->p;
    int32_t bl, ends = clamp(p[P_E0 + TP_ENDS], 0, 12), age = clamp(p[P_E0 + TP_AGE], 0, 127), al = clamp(p[P_E0 + TP_AIR], 0, 127);
    int32_t lvl = 32767;
    float tilt = tp_tilt(t, m->cutoff), note = (float)m->pitch16 * (1.0f / 16.0f);
    if (!o->st)
        return;
    j.nz = mm->air;
    j.card = card;
    if (ends && v->gate && ++o->blocks > (uint32_t)ends * (FS / CTL) && v->stage != 3u && v->stage != 4u) {
        v->gate = 0;                                    /* the tape has run out: the note's own release */
        v->stage = 3;
    }
    if (age) {                                          /* AGE: this key's own offsets, always the same: +-14 cents, -4 dB */
        uint32_t r = tp_hash((uint32_t)v->note * 2654435u + o->tape + 1u);
        int32_t c = ((int32_t)(r & 255u) - 128) * age;  /* +-16256: cents x 1161 */
        inc += (uint32_t)((int32_t)(inc >> 12) * (c >> 4) >> 5);
        lvl -= (int32_t)((r >> 8) & 255u) * age * 12000 / (255 * 127);
    }
    if (o->choir) {
        if (o->st == TPS_PREP) {
            float hz = (float)inc * ((float)FS / 4294967296.0f);
            for (i = 0; i < 3u; i++)                    /* (up to 100 steps for a low note: 24 ms, under the slow start) */
                if (tp_sing(t, o, hz, tilt)) {
                    o->f0 = o->f1 = hz;
                    o->st = TPS_ON;
                    break;
                }
            if (o->st == TPS_PREP)
                return;
        } else {
            float hz = (float)inc * ((float)FS / 4294967296.0f);
            if (o->bh == 0xFFu && (hz > o->f0 * 1.03f || hz < o->f0 * 0.97f)) { o->f1 = hz; o->bh = 0; }
            for (i = 0; i < 3u && o->bh != 0xFFu; i++)
                tp_move(t, o, tilt);
        }
        {
            static const int8_t OFF[4] = {-120, 40, -40, 120};              /* 1/16 cent: the four round the note */
            static const uint16_t RATE[4] = {4900, 5700, 5200, 5450}, DEP[4] = {180, 130, 210, 150};   /* mHz, 1/16 cent */
            int32_t dep = (int32_t)o->fade;
            if (o->fade < 255u && !(++o->late & 3u))    /* the vibrato grows over ~0.75 s */
                o->fade++;
            for (q = 0; q < 4u; q++) {
                int32_t c, e = 32767;
                o->vph[q] += (uint32_t)RATE[q] * 3117u;   /* (2^32 CTL / FS / 1000) */
                if (!(tp_hash(o->vph[q]) & 15u))
                    o->drift[q] = (int16_t)clamp(o->drift[q] + ((tp_hash(o->vph[q] + q) & 16u) ? 2 : -2), -96, 96);
                c = OFF[q] + o->drift[q] + ((((osc_sine(o->vph[q]) * DEP[q]) >> 15) * dep) >> 8);
                j.ph[q] = o->cph[q];
                j.inc[q] = inc + (uint32_t)(((int32_t)(inc >> 14) * c * 151) >> 8);   /* (2^(1/19200) - 1 = 151 / 2^22) */
                e = (int32_t)o->gain[q] + 460 - (int32_t)q * 60;                  /* .. each comes up at its own pace, 50 .. 80 ms */
                e = e > 32767 ? 32767 : e;
                j.gn[q] = e >> 3;
                o->gain[q] = (uint16_t)e;
            }
            j.wa = o->u.c[0];
            j.wb = o->u.c[1];
            j.k = al * al * 15 >> 9;                    /* (Dec 31: 4 dB less, as the tapes) */
            j.lvl = lvl >> 2;
            SK_FAR(tp_loop4)(&j, out, n, m);
            for (q = 0; q < 4u; q++)
                o->cph[q] = j.ph[q];
        }
        return;
    }
    bl = clamp(p[P_E0 + TP_BLEND] + ((m->shape - (64 << 8)) >> 8), 0, 127);
    if (o->st == TPS_PREP) {                            /* the first two waves, a few harmonics a block: ~3 ms */
        for (i = 0; i < 4u && o->st == TPS_PREP; i++)
            if (tp_build(t, o, m, tilt, bl)) {
                o->bh = 0;
                if (o->bto == o->a) {
                    o->bto = o->b;
                    o->fr = (uint8_t)tp_next(&TAPE[o->tape], o->fr);
                } else {
                    o->bto = o->c;
                    o->fr = (uint8_t)tp_next(&TAPE[o->tape], o->fr);
                    o->st = TPS_ON;
                }
            }
        if (o->st == TPS_PREP && !o->late)
            return;
    } else if (o->bh != 0xFFu) {
        tp_build(t, o, m, tilt, bl);
    }
    {
        const tape_t *T = &TAPE[o->tape];
        uint32_t st;
        j.g = (int32_t)(o->pos >> 1);
        if (o->st == TPS_PREP) {                        /* (a key again: the old sound holds while the new is built) */
            st = 0;
            j.g = 0;
        } else {
            st = (uint32_t)(int32_t)(TP_FRAME * sy_fexp2((note - T->root) * (1.0f / 24.0f)));
            if (o->pos + st > 65535u)
                st = 65535u - o->pos;                   /* (the frame's last block lands on the next wave) */
        }
        j.dg = (int32_t)st / (2 * (int32_t)CTL);
        j.f0 = 32768;
        j.f1 = 32768;
        if (!o->late && o->fade < 4u) {                 /* the first waves come in over four blocks */
            j.f0 = o->fade * 8192;
            j.f1 = j.f0 + 8192;
            o->fade++;
        }
        j.wa = o->u.w[o->a];
        j.wb = o->u.w[o->b];
        j.k = (int32_t)T->air * al * 17 >> 10;          /* (AIR 64: 4 dB under the recordings' own; Dec 31: 27 was as recorded, too much hiss) */
        j.lvl = lvl >> 2;
        j.ph[0] = v->ph[0];
        j.inc[0] = inc;
        SK_FAR(tp_loop)(&j, out, n, m);
        v->ph[0] = j.ph[0];
        o->pos += st;
        if (o->pos >= 65535u) {                         /* on to the next frame */
            uint8_t x = o->a;
            while (o->bh != 0xFFu)                      /* (far above the tape's pitch: the rest at once) */
                if (tp_build(t, o, m, tilt, bl))
                    break;
            o->a = o->b;
            o->b = o->c;
            o->c = o->bto = x;
            o->bh = 0;
            o->pos = 0;
            o->late = 0;
            if ((uint32_t)p[P_E0 + TP_TAPE] < TAPE_N)   /* (TAPE turned while it sounds: from the next frame on) */
                o->tape = (uint8_t)p[P_E0 + TP_TAPE];
            o->fr = (uint8_t)tp_next(&TAPE[o->tape], o->fr);
        }
    }
}

static const char *const N_TAPES[] = {"FLUTE", "STRING", "CELLOS", "HORNS", "CHOIR"};   /* (a knob shows six letters) */
static const char *const N_ENDS[] = {"OFF", "1s", "2s", "3s", "4s", "5s", "6s", "7s", "8s", "9s", "10s", "11s", "12s"};
static const param_desc_t *tp_desc(const track_t *t, uint32_t k)
{
    static const param_desc_t NONE = {"-", F_ENUM, 0, TAPE_N - 1, 1, N_TAPES, 0}, VOWEL = {"VOWEL", F_PCT, 0, 127, 0, 0, 0};
    if (t->p[P_E0 + TP_TAPE] != (int16_t)TP_CHOIR)
        return 0;
    return k == TP_TAPE2 ? &NONE : k == TP_BLEND ? &VOWEL : 0;
}

/* TAPE TAPE2 BLEND TONE START AIR AGE ENDS; the envelope: 8 ms up, held, gone in ~0.6 s */
static const engine_t ENG_TAPES = {
    .name = "TAPES",
    .page_title = {"TAPE", "WEAR"},
    .edit = {
        {"TAPE", F_ENUM, 0, TP_CHOIR, 0, N_TAPES, 0},
        {"TAPE 2", F_ENUM, 0, TAPE_N - 1, 1, N_TAPES, 0},
        {"BLEND", F_PCT, 0, 127, 0, 0, 0},
        {"TONE", F_BIPCT, -64, 63, 0, 0, 0},
        {"START", F_PCT, 0, 127, 0, 0, 0},
        {"AIR", F_PCT, 0, 127, 64, 0, 0},
        {"AGE", F_PCT, 0, 127, 0, 0, 0},
        {"ENDS", F_ENUM, 0, 12, 0, N_ENDS, 0},
    },
    .presets = RM_TP,
    .npresets = NELEM(RM_TP),
    .note_on = tp_note_on,
    .render = tp_render,
    .knob = {P_E0 + TP_BLEND, P_E0 + TP_TONE, P_E0 + TP_START, P_E0 + TP_AIR},
    .desc = tp_desc,
    .block = tp_block,
    .mem = sizeof(tpmem_t),
};
