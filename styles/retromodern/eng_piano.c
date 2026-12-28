/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern: PIANO, two grands, an upright, a harpsichord and a clavinet. Our own engine; no recording is in here.
 *
 * What makes a piano a piano, and FM an electric one: its overtones run a little sharp, more the higher they are, each
 * fades at its own pace, fast and then slowly, and a hammer knocks. So a voice is up to eleven groups of overtones
 * (piano_bank.h, learned from five notes of a real grand; piano/gen_piano.py): 1, 2, 3 and 4 a sine each, 5-6, 7-9 .. 43-64
 * a short wave each that holds the group's. Every group is read at its own slightly sharp pitch and has its own two
 * fades. High groups are over soon, and high keys have none above the hearing: such groups cost nothing.
 *
 * EDIT 1 (PIANO)   TYPE, TONE (darker / brighter), KNOCK (the hammer; the quill of HARPSI, the tap of CLAV), DECAY
 * EDIT 2 (STRINGS) BEAT (the strings of a key apart: 0 one string, 127 a honky-tonk), TOUCH (how much brighter a hard key
 *                  is), AGE (each key off by its own amount), FELT (a soft hammer: slower, duller)
 * LFO > FLT moves TONE for the next note. */
#include "sounds/piano_bank.h"

enum { PN_TYPE, PN_TONE, PN_KNOCK, PN_DECAY, PN_BEAT, PN_TOUCH, PN_AGE, PN_FELT };
enum { PNT_GRAND, PNT_UPRIGHT, PNT_CONCERT, PNT_HARPSI, PNT_CLAV, PNT_TINE };
#define PN_SIN 257u

typedef struct {
    uint32_t ph[PN_G], bt[PN_G];         /* each group's phase, its beat's */
    float r[PN_G];                       /* .. pitch against the key's */
    float a[PN_G], b[PN_G], da[PN_G], db[PN_G];   /* its two fades: where they are, and a block's step */
    float bs[PN_G];                      /* its beat's step a block, in cycles */
    int32_t g[PN_G];                     /* its level at the last block's end, Q23 */
    float rise, up, kn, kd, th, bd;      /* the hammer: how far it has pressed; its knock's level and fade; the thump; the beat's depth */
    uint32_t tph;
    int32_t lp, lp2, seed, kc;           /* the knock's filter */
    uint8_t n, type, gate, soft;               /* n: the groups this key has */
} pn_v_t;
typedef struct {
    pn_v_t v[NVOICE];
    int16_t sine[PN_SIN];
    int8_t w[PN_WAVES];                  /* the waves, here because the flash is slow to read */
    uint8_t ready;
} pnmem_t;
ENG_MEM_FITS("PIANO", sizeof(pnmem_t));
static pnmem_t *pnmem_of(const track_t *t) { return (pnmem_t *)ENG_MEM((uint32_t)(t - trk) % NPART); }

static inline uint32_t pn_hash(uint32_t x)
{
    x = (x ^ (x >> 15)) * 0x85EBCA6Bu;
    x = (x ^ (x >> 13)) * 0xC2B2AE35u;
    return x ^ (x >> 16);
}
static inline float pn_db(float d) { return sy_fexp2(d * (1.0f / 6.0206f)); }

/* TINE (Dec 26, 2026): an electric piano, worked out, no recording. A hammer strikes a thin steel rod, the tine, in front of a magnet's coil.
 * The rod swings as a sine; the coil hears how fast the field changes as it passes, and the field is a narrow hump: a soft key stays on one side of it
 * and is nearly a sine, a hard one swings through it and barks. A second, much higher swing of the rod is the ping at the start (6.27 times the
 * key's pitch, over in a moment). y = field'(o + d sin) x (cos + the ping's).
 * TONE: where the rod rests: aside (round) .. close to the middle (bright, an octave up joins). KNOCK the ping and the felt's thud. DECAY.
 * BEAT the tone bar beside the rod, a hair off. TOUCH how much a hard key barks. AGE each key set up by its own amount. FELT a soft hammer.
 * In a voice: ph[0] the rod, ph[1] the ping, ph[2] the bar; a[0] b[0] the rod's two fades, a[1] the ping's; bs[0] where it rests, bs[1] its swing */
static float tn_h(float u) { float c = 1.0f - u * u; return u > -1.0f && u < 1.0f ? -4.0f * u * c * c * c : 0.0f; }   /* the slope of the hump (1 - u^2)^4 */
static void tn_note_on(pn_v_t *o, const int16_t *p, const voice_t *v, uint32_t h, int live)
{
    float key = ((float)clamp((int32_t)v->note, 24, 103) - 60.0f) * (1.0f / 12.0f), vel = (float)v->vel * (1.0f / 100.0f);
    float age = (float)clamp(p[P_E0 + PN_AGE], 0, 127) * (1.0f / 127.0f), felt = (float)clamp(p[P_E0 + PN_FELT], 0, 127) * (1.0f / 127.0f);
    float tone = (float)clamp(p[P_E0 + PN_TONE], -64, 63) * (1.0f / 64.0f), touch = (float)clamp(p[P_E0 + PN_TOUCH], 0, 127) * (1.0f / 127.0f);
    float kn = (float)clamp(p[P_E0 + PN_KNOCK], 0, 127) * (1.0f / 64.0f), beat = (float)clamp(p[P_E0 + PN_BEAT], 0, 127) * (1.0f / 127.0f);
    float dec = sy_fexp2((float)clamp(p[P_E0 + PN_DECAY], -64, 63) * (-1.0f / 24.0f)) * ((float)CTL / (float)FS);
    float r1 = (float)((h >> 8) & 255u) * (1.0f / 128.0f) - 1.0f, r2 = (float)((h >> 16) & 255u) * (1.0f / 128.0f) - 1.0f, x, d, e, sum = 0.0f, g;
    uint32_t i;
    x = 0.21f - tone * (tone > 0.0f ? 0.12f : 0.07f) + r1 * age * 0.07f;          /* where the rod rests, in the hump's half width */
    vel = sy_fexp2((vel - 1.0f) * touch * 3.2f);
    d = 0.34f * sy_fexp2(tone * (tone > 0.0f ? 0.55f : 1.25f)) * (1.0f - 0.45f * felt) * (1.0f + r2 * age * 0.25f);   /* its swing */
    d *= key > 0.0f ? sy_fexp2(-0.40f * key) : sy_fexp2(-0.10f * key);            /* a short rod swings less */
    g = d;
    d *= vel;
    d = d > 0.8f ? 0.8f : d;
    for (i = 0; i < 32u; i++) {                          /* as strong as the other keys, whatever the knobs do */
        float a = (float)osc_sine(i << 27) * (1.0f / 32768.0f), c = (float)osc_sine((i << 27) + 0x40000000u) * (1.0f / 32768.0f);
        a = tn_h(x + d * a) * c;
        sum += a * a;
    }
    g = sum > 0.01f ? sy_fexp2(-0.5f * sy_flog2(sum * (1.0f / 32.0f))) * 7200.0f / g * sy_fexp2(-0.7f * sy_flog2(vel)) : 0.0f;
    g = g > 60000.0f ? 60000.0f : g;
    g *= 1.0f - r2 * age * 0.18f;
    e = 0.30f + 0.10f * beat;
    o->a[0] = 1.0f - 0.52f; o->b[0] = 0.52f;             /* the first bloom and the long note under it */
    o->da[0] = pn_db(-(26.0f + 9.0f * key) * dec * (1.0f + 0.4f * felt));
    o->db[0] = pn_db(-(5.2f + 2.6f * key) * dec);
    o->a[1] = kn * 0.62f * (1.0f - 0.8f * felt) * sy_fexp2(0.4f * sy_flog2(vel) - 0.55f * (key > 0.0f ? key : 0.25f * key));
    o->da[1] = pn_db(-(150.0f + 55.0f * (key > -1.0f ? key : -1.0f)) * dec);
    o->a[2] = e; o->da[2] = pn_db(-(17.0f + 6.0f * key) * dec);
    o->bs[0] = x; o->bs[1] = d; o->bs[2] = g * 0.25f;
    o->r[0] = 1.0f; o->r[1] = 6.267f + 0.05f * r1; o->r[2] = 1.0f + (0.0006f + 0.0030f * beat) * (key > 0.0f ? sy_fexp2(-key) : 1.0f);
    o->n = 3;
    if (!live)
        for (i = 0; i < 3u; i++)
            o->ph[i] = 0, o->g[i] = 0;
    if (o->g[4] == 0) o->g[3] = (int32_t)(x * 32768.0f), o->g[4] = (int32_t)(g * 0.25f);
}
static void pn_note_on(track_t *t, voice_t *v)
{
    static const float KN[6] = {.10f, .15f, .11f, .10f, .16f, .075f}, KT[6] = {.022f, .018f, .026f, .0035f, .006f, .012f};   /* the knock: level, seconds */
    pnmem_t *mm = pnmem_of(t);
    pn_v_t *o = &mm->v[(uint32_t)(v - t->v) % NVOICE];
    const int16_t *p = t->p;
    uint32_t ty = (uint32_t)clamp(p[P_E0 + PN_TYPE], 0, 5), i, k, h = pn_hash((uint32_t)v->note * 2654435u + ty + 1u);
    const piano_t *P = &PIANO[ty == PNT_TINE ? PNT_GRAND : ty];
    float key = (float)(clamp((int32_t)v->note, 24, 96) - 36) * (1.0f / 12.0f), x, B, f0, tilt, age, dec, sum = 0.0f, felt, beat, s0;
    int live = v->env > 0 && o->n && (o->type == PNT_TINE) == (ty == PNT_TINE);
    if (!mm->ready) {
        for (i = 0; i < PN_SIN; i++)
            mm->sine[i] = (int16_t)osc_sine(i << 24);
        for (i = 0; i < PN_WAVES; i++)
            mm->w[i] = PN_WAVE[i];
        mm->ready = 1;
    }
    if (ty == PNT_TINE)
        tn_note_on(o, p, v, h, live);
    age = (float)clamp(p[P_E0 + PN_AGE], 0, 127) * (1.0f / 127.0f);
    felt = (float)clamp(p[P_E0 + PN_FELT], 0, 127) * (1.0f / 127.0f);
    beat = (float)clamp(p[P_E0 + PN_BEAT], 0, 127) * (1.0f / 127.0f);
    k = key <= 0.0f ? 0u : key >= (float)(PN_KEYS - 1u) ? PN_KEYS - 2u : (uint32_t)(int32_t)key;   /* the two keys it lies between */
    x = key - (float)k;
    B = ((float)P->b[k] + ((float)P->b[k + 1u] - (float)P->b[k]) * (x < 0.0f ? 0.0f : x)) * 1e-6f;
    f0 = (float)pitch_inc((uint32_t)v->note << 4) * ((float)FS / 4294967296.0f);
    tilt = (float)clamp(p[P_E0 + PN_TONE], -64, 63) * (6.0f / 64.0f) - felt * 5.0f    /* dB an octave of overtones */
         + ((float)v->vel - 100.0f) * (float)clamp(p[P_E0 + PN_TOUCH], 0, 127) * (5.0f / (127.0f * 64.0f))
         + ((float)((h >> 8) & 255u) - 128.0f) * age * (1.6f / 128.0f);
    dec = sy_fexp2((float)clamp(p[P_E0 + PN_DECAY], -64, 63) * (-1.0f / 24.0f)) * ((float)CTL / (float)FS);
    s0 = 1.0f + B;
    if (ty == PNT_TINE)
        goto knock;
    o->n = 0;
    for (i = 0; i < PN_G; i++) {
        const uint8_t *a = P->r[k][i], *b = P->r[k + 1u][i];
        float l, d1, d2, m, g, y = x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x;
        if ((float)PN_TOP[i] * f0 > 15000.0f)
            break;
        l = -((float)a[0] + ((float)b[0] - (float)a[0]) * x) + tilt * sy_flog2(PN_MID[i]);
        d1 = ((float)a[1] + ((float)b[1] - (float)a[1]) * y) * dec;
        d2 = ((float)a[2] + ((float)b[2] - (float)a[2]) * y) * dec;
        m = -((float)a[3] + ((float)b[3] - (float)a[3]) * y);
        if (x > 1.0f) { d1 *= x; d2 *= x; }              /* (above the last key: shorter still) */
        g = pn_db(l > 0.0f ? 0.0f : l);
        sum += g * g;
        o->r[i] = sy_fexp2(0.5f * sy_flog2((1.0f + B * PN_MID[i] * PN_MID[i]) / s0)) * (i < 4u ? (float)(i + 1u) : 1.0f);
        m = pn_db(m);
        o->a[i] = g * (1.0f - m);
        o->b[i] = g * m;
        o->da[i] = pn_db(-d1);
        o->db[i] = pn_db(-d2);
        o->bs[i] = f0 * PN_MID[i] * (0.00018f + beat * beat * 0.0075f) * (1.0f + 0.25f * (float)((h >> (i & 15u)) & 1u)) * ((float)CTL / (float)FS);
        if (!live) {
            o->ph[i] = 0;
            o->g[i] = 0;
        }
        o->bt[i] = 0;
        o->n = (uint8_t)(i + 1u);
    }
    {
        float q = sum > 0.0f ? sy_fexp2(-0.5f * sy_flog2(sum)) * (felt > 0.5f ? 3800.0f + felt * 7600.0f : 7600.0f) * (1.0f - (float)((h >> 16) & 255u) * age * (0.3f / 255.0f)) : 0.0f;
        for (i = 0; i < o->n; i++) {                     /* every key as strong as the next, whatever TONE and TOUCH do */
            float z = i < 4u ? q : q * PN_WSC[i - 4u];
            o->a[i] *= z;
            o->b[i] *= z;
        }
    }
    for (; i < PN_G; i++)
        o->g[i] = 0;
knock:
    o->bd = beat > 0.0f ? 0.10f + beat * 0.36f : 0.0f;
    o->rise = live ? 1.0f : 0.0f;
    o->soft = live ? 200u : 0u;
    o->up = ty == PNT_TINE ? 0.62f - felt * 0.50f : ty >= PNT_HARPSI ? 0.75f : (0.62f - felt * 0.58f) * (key < 1.0f ? 0.7f : 1.0f);   /* the hammer's push: ~1 .. 18 ms */
    o->kn = KN[ty] * (float)clamp(p[P_E0 + PN_KNOCK], 0, 127) * (1.0f / 64.0f) * 32767.0f * (0.35f + 0.65f * (float)v->vel * (1.0f / 100.0f));
    o->kd = pn_db(-60.0f / 3.0f * ((float)CTL / (float)FS) / KT[ty]);
    o->th = ty == PNT_TINE ? o->kn * 1.1f : ty >= PNT_HARPSI ? 0.0f : o->kn * 0.55f;
    o->kc = ty == PNT_TINE ? 4200 : ty >= PNT_HARPSI ? 22000 : 5200 + (int32_t)(key * 1900.0f) - (int32_t)(felt * 3400.0f);
    o->kc = clamp(o->kc, 900, 26000);
    o->tph = 0;
    o->lp = o->lp2 = 0;
    o->seed = (int32_t)(pn_hash(v->age * 0x9E3779B9u + h) | 1u);
    o->type = (uint8_t)ty;
    o->gate = 1;
    if (age > 0.0f) {                                    /* AGE: this key's own pitch, always the same: +-12 cents */
        float c = ((float)(h & 255u) - 128.0f) * age * (12.0f / 128.0f);
        for (i = 0; i < o->n; i++)
            o->r[i] *= sy_fexp2(c * (1.0f / 1200.0f));
    }
}

/* the loops, in the fastest memory (they call nothing): one group into the block's sum */
static SK_HOT uint32_t pn_sine(const int16_t *w, int32_t *mix, uint32_t n, uint32_t ph, uint32_t inc, int32_t g, int32_t dg)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        uint32_t q = ph >> 24;
        int32_t a = w[q], f = (int32_t)((ph >> 9) & 32767u);
        a += ((w[q + 1u] - a) * f) >> 15;
        mix[i] += (a * (g >> 8)) >> 15;
        ph += inc;
        g += dg;
    }
    return ph;
}
static SK_HOT uint32_t pn_wave(const int8_t *w, uint32_t sh, int32_t *mix, uint32_t n, uint32_t ph, uint32_t inc, int32_t g, int32_t dg)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        uint32_t q = ph >> sh;
        int32_t a = w[q], f = (int32_t)((ph << (32u - sh)) >> 24);
        a = (a << 8) + (w[q + 1u] - a) * f;
        mix[i] += (a * (g >> 8)) >> 15;
        ph += inc;
        g += dg;
    }
    return ph;
}

/* a block of the rod before its coil; everything it needs comes in x */
typedef struct { uint32_t ph[3], inc[3]; int32_t o, d, dd, a, da, b, db, g; } tn_blk_t;
static __attribute__((noinline)) void tn_run(const int16_t *w, int32_t *mix, uint32_t n, tn_blk_t *q)
{
    uint32_t i, p0 = q->ph[0], p1 = q->ph[1], p2 = q->ph[2];
    int32_t d = q->d, a = q->a, b = q->b;
#define TN_S(p) (w[(p) >> 24] + (((w[((p) >> 24) + 1u] - w[(p) >> 24]) * (int32_t)(((p) >> 9) & 32767u)) >> 15))
    for (i = 0; i < n; i++) {
        uint32_t c = p0 + 0x40000000u;
        int32_t x = q->o + ((TN_S(p0) * (d >> 7)) >> 15) + ((TN_S(p2) * (a >> 7)) >> 15), f, y;    /* Q15; d a b: Q22 */
        x = x < -32767 ? -32767 : x > 32767 ? 32767 : x;
        f = 32767 - ((x * x) >> 15);
        f = (((f * f) >> 15) * f) >> 15;
        f = -((x * f) >> 15);                               /* the field's slope there: a quarter of it, Q15 */
        y = ((TN_S(c) * (d >> 8)) >> 15) + ((TN_S(p1) * (b >> 8)) >> 15);         /* how fast the rod goes: Q14 */
        mix[i] += (((f * (y >> 1)) >> 12) * q->g) >> 12;
        p0 += q->inc[0]; p1 += q->inc[1]; p2 += q->inc[2];
        d += q->dd; a += q->da; b += q->db;
    }
    q->ph[0] = p0; q->ph[1] = p1; q->ph[2] = p2;
}
static __attribute__((noinline)) void tn_block(pnmem_t *mm, pn_v_t *o, int32_t *mix, uint32_t n, float inc)
{
    tn_blk_t q;
    uint32_t i;
    float e = o->a[0] + o->b[0], d1 = o->bs[1] * e * o->rise, a1 = o->bs[1] * o->a[2] * o->rise * 0.5f, b1 = o->bs[1] * o->a[1] * o->rise;
    int32_t D, A, B;
    o->a[0] *= o->da[0]; o->b[0] *= o->db[0]; o->a[1] *= o->da[1]; o->a[2] *= o->da[2];
    d1 = d1 > 1.9f ? 1.9f : d1; b1 = b1 > 1.9f ? 1.9f : b1;
    D = (int32_t)(d1 * 4194304.0f); A = (int32_t)(a1 * 4194304.0f); B = (int32_t)(b1 * 4194304.0f);
    if (o->soft) {                                       /* struck again while it swings: from where it is */
        D = o->g[0] + (int32_t)((float)(D - o->g[0]) * o->up); A = o->g[2] + (int32_t)((float)(A - o->g[2]) * o->up); B = o->g[1] + (int32_t)((float)(B - o->g[1]) * o->up);
        o->g[3] += (int32_t)((o->bs[0] * 32768.0f - (float)o->g[3]) * 0.1f); o->g[4] += (int32_t)((o->bs[2] - (float)o->g[4]) * 0.1f);
    } else
        o->g[3] = (int32_t)(o->bs[0] * 32768.0f), o->g[4] = (int32_t)o->bs[2];
    q.o = o->g[3]; q.g = o->g[4];
    q.d = o->g[0]; q.dd = (D - o->g[0]) / (int32_t)CTL; q.a = o->g[2]; q.da = (A - o->g[2]) / (int32_t)CTL; q.b = o->g[1]; q.db = (B - o->g[1]) / (int32_t)CTL;
    for (i = 0; i < 3u; i++) {
        float s = inc * o->r[i];
        q.ph[i] = o->ph[i]; q.inc[i] = s < 1.9e9f ? (uint32_t)(int32_t)s : 0u;
    }
    if (!q.inc[1]) q.b = q.db = 0, B = 0;
    tn_run(mm->sine, mix, n, &q);
    for (i = 0; i < 3u; i++) o->ph[i] = q.ph[i];
    o->g[0] = D; o->g[1] = B; o->g[2] = A;
}
static OW_RF void pn_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    int32_t mix[CTL];
    pnmem_t *mm = pnmem_of(t);
    pn_v_t *o = &mm->v[(uint32_t)(v - t->v) % NVOICE];
    uint32_t i;
    float inc = (float)m->inc;
    if (!o->n)
        return;
    for (i = 0; i < n; i++)
        mix[i] = 0;
    o->rise += (1.0f - o->rise) * o->up;
    if (o->soft)
        o->soft--;
    if (o->type == PNT_TINE)
        SK_FAR(tn_block)(mm, o, mix, n, inc);
    else for (i = 0; i < o->n; i++) {
        float g = o->a[i] + o->b[i], s = inc * o->r[i];
        int32_t g1, g0 = o->g[i];
        o->a[i] *= o->da[i];
        o->b[i] *= o->db[i];
        if (o->bd > 0.0f) {                              /* two strings drifting apart and together again */
            o->bt[i] += (uint32_t)(int32_t)(o->bs[i] * 1048576.0f) << 12;
            g *= 1.0f - o->bd + o->bd * (float)osc_sine(o->bt[i] + 0x40000000u) * (1.0f / 32768.0f);
        }
        g1 = (int32_t)(g * o->rise * 256.0f);
        if (o->soft)                                     /* struck again while it sounds: eased in from where it is */
            g1 = g0 + (int32_t)((float)(g1 - g0) * o->up);
        if (g1 < 300 && g0 < 300) {                      /* (under -76 dB: over) */
            o->g[i] = 0;
            continue;
        }
        if (s > 2.0e9f)
            continue;
        o->g[i] = g1;
        o->ph[i] = i < 4u ? SK_FAR(pn_sine)(mm->sine, mix, n, o->ph[i], (uint32_t)(int32_t)s, g0, (g1 - g0) / (int32_t)CTL)
                          : SK_FAR(pn_wave)(mm->w + PN_WAT[i - 4u], i < 8u ? 23u : 22u, mix, n, o->ph[i], (uint32_t)(int32_t)s, g0, (g1 - g0) / (int32_t)CTL);
    }
    if (o->gate && !v->gate) {                           /* the key let go: the quill falls back past the string, the clavinet's pad lands */
        o->gate = 0;
        if (o->type == PNT_HARPSI || o->type == PNT_CLAV)
            o->kn = (o->type == PNT_CLAV ? 0.10f : 0.05f) * (float)clamp(t->p[P_E0 + PN_KNOCK], 0, 127) * (32767.0f / 64.0f);
    }
    if (o->kn > 6.0f) {                                  /* the knock: soft noise; the thump: the case, about 95 Hz */
        int32_t k = (int32_t)o->kn, th = (int32_t)(o->th * o->rise), lp = o->lp, l2 = o->lp2, c = o->kc, hi = o->type == PNT_HARPSI || o->type == PNT_CLAV;
        for (i = 0; i < n; i++) {
            int32_t x = ((int32_t)(noise32(&o->seed) >> 16) - 32768) >> 1;
            lp += ((x - lp) * (c >> 1)) >> 14;
            l2 += ((lp - l2) * (c >> 1)) >> 14;
            x = hi ? x - l2 : l2 * 2;
            mix[i] += ((x * k) >> 15) + (th ? ((int32_t)osc_sine(o->tph) * th) >> 15 : 0);
            o->tph += (uint32_t)(95.0f * 4294967296.0f / (float)FS);
        }
        o->lp = lp;
        o->lp2 = l2;
        o->kn *= o->kd;
        o->th *= o->kd;
    }
    for (i = 0; i < n; i++)
        out[i] += (voice_amp(soft_knee(mix[i], 22000), m, i) * 5) >> 2;   /* (the library's level, measured) */
}

static const char *const N_PIANO[] = {"GRAND", "UPRITE", "CONCRT", "HARPSI", "CLAV", "TINE"};
static const engine_t ENG_PIANO = {
    .name = "PIANO",
    .page_title = {"PIANO", "STRING"},
    .edit = {
        {"TYPE", F_ENUM, 0, 5, 0, N_PIANO, 0},
        {"TONE", F_BIPCT, -64, 63, 0, 0, 0},
        {"KNOCK", F_PCT, 0, 127, 64, 0, 0},
        {"DECAY", F_BIPCT, -64, 63, 0, 0, 0},
        {"BEAT", F_PCT, 0, 127, 24, 0, 0},
        {"TOUCH", F_PCT, 0, 127, 80, 0, 0},
        {"AGE", F_PCT, 0, 127, 0, 0, 0},
        {"FELT", F_PCT, 0, 127, 0, 0, 0},
    },
    .presets = RM_PN,
    .npresets = NELEM(RM_PN),
    .note_on = pn_note_on,
    .render = pn_render,
    .knob = {P_E0 + PN_TONE, P_E0 + PN_KNOCK, P_E0 + PN_DECAY, P_E0 + PN_BEAT},
    .mem = sizeof(pnmem_t),
};
