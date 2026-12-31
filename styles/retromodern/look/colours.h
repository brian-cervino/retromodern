/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern's look (0.9, Dec 22, 2026): the colours. A song's VISUAL (hold SEQ, KNOB 4) brings one colour family, and every page
 * takes it: six families of ten colours, one in use (lk). ow_ui.c includes this in place of Hyperlands' colours (STYLE_LOOK) and
 * asks for them by the same names. Since 0.9.1 every
 * ground is black. */
#define PC_N 10
enum { PG, PK, PR, PB, PN, PY, PW, PP, PS, PV };             /* ground, ink, hot, cool, .., warm, light, soft, .. (by picture) */
enum { PIC_LANES, PIC_PIVOT, PIC_DOTS, PIC_ARCS, PIC_FOLD, PIC_LIST, PIC_COUNT, PIC_INTRO = PIC_COUNT };
#define PX(h) {(h) >> 16 & 255, (h) >> 8 & 255, (h) & 255}
/* (0.9.1) every ground is black; a visual's family is in what is drawn on it.
 * Measured: letters 9:1 or more on black, tracks 6:1 or more (look/contrast.py) */
static const uint8_t PC_COL[PIC_COUNT + 1][PC_N][3] = {
    {PX(0x000000), PX(0xfbf0dc), PX(0xf0592f), PX(0x2fa99c), PX(0x3c1a10), PX(0xf5b338), PX(0xfff6e6), PX(0x4a3a30), PX(0xf2b59a), PX(0xf4862c)},
    {PX(0x000000), PX(0xfbf0dc), PX(0xf0592f), PX(0x4fc0b2), PX(0x1c4a46), PX(0xf5b338), PX(0xfff6e6), PX(0x31474a), PX(0xfbf0dc), PX(0x2a8a80)},
    {PX(0x000000), PX(0xfbf0dc), PX(0xf0592f), PX(0x2a8a80), PX(0x1c4a46), PX(0xf5b338), PX(0xfff6e6), PX(0x5a2216), PX(0x3fb0a4), PX(0xf9cf7a)},
    {PX(0x000000), PX(0xfbf0dc), PX(0xf0592f), PX(0x3fb0a4), PX(0xfbf0dc), PX(0xf5b338), PX(0xfff6e6), PX(0x54422a), PX(0x3fb0a4), PX(0x000000)},
    {PX(0x000000), PX(0xfbf0dc), PX(0xf5b338), PX(0xf0592f), PX(0xfbf0dc), PX(0xf6a58c), PX(0xfff6e6), PX(0x6a2416), PX(0xf0592f), PX(0x000000)},
    {PX(0x000000), PX(0xfbf0dc), PX(0xf0592f), PX(0x4fc0b2), PX(0xfbf0dc), PX(0xf5b338), PX(0xfff6e6), PX(0x4a453e), PX(0xc3a9dc), PX(0x000000)},
    /* the start-up's (intro.h): the colours DOTS had when it was made */
    {PX(0x000000), PX(0xfbf0dc), PX(0xf0592f), PX(0xf5b338), PX(0xfbf0dc), PX(0xf5b338), PX(0xfffaf0), PX(0x59466e), PX(0xc3a9dc), PX(0x000000)}};
/* (Dec 31) GLO > SCREEN > B & W: the same roles in greys, by hand. The brightest part of a colour (ow_bw.h) makes tomato,
 * cream and marigold one white, and the lanes would run together: here two that touch are far apart. Letters and tracks white */
#define GX(v) {v, v, v}
static const uint8_t PC_GREY[PIC_COUNT + 1][PC_N][3] = {
    /*      PG      PK       PR       PB       PN      PY       PW       PP      PS       PV */
    {GX(0), GX(255), GX(148), GX(107), GX(40), GX(206), GX(255), GX(66), GX(181), GX(222)},     /* LANES */
    {GX(0), GX(255), GX(255), GX(255), GX(66), GX(255), GX(255), GX(66), GX(255), GX(148)},     /* PIVOT */
    {GX(0), GX(255), GX(255), GX(165), GX(66), GX(255), GX(255), GX(66), GX(255), GX(222)},     /* DOTS */
    {GX(0), GX(255), GX(165), GX(123), GX(255), GX(214), GX(255), GX(66), GX(123), GX(0)},      /* ARCS */
    {GX(0), GX(255), GX(156), GX(99), GX(255), GX(214), GX(255), GX(58), GX(99), GX(0)},        /* FOLD */
    {GX(0), GX(255), GX(255), GX(255), GX(255), GX(255), GX(255), GX(66), GX(255), GX(0)},      /* the track list */
    {GX(0), GX(255), GX(181), GX(255), GX(255), GX(255), GX(255), GX(74), GX(148), GX(0)}};     /* the start-up */
#define PC_C(id, c) ((ow_bw ? PC_GREY : PC_COL)[id][c])
static const uint8_t PG_T[PIC_COUNT][4] = {                  /* tracks 1 .. 4: one colour each, on every page (DOTS: its columns') */
    {PY, PR, PW, PS}, {PY, PR, PB, PW}, {PR, PY, PS, PK}, {PR, PB, PW, PY}, {PR, PW, PB, PY}, {PY, PR, PB, PS}};
/* the bars above and below; the second ink (labels); a touch of colour (SOLO, chords); a warning's box and its letters */
#define LK_W PX(0xc9bda9)
#define LK_RC PX(0xf5532c), PX(0x120c08)
static const uint8_t LK_X[PIC_COUNT][5][3] = {
    {PX(0x1c1410), LK_W, PX(0xf5b338), LK_RC}, {PX(0x101a1a), LK_W, PX(0x4fc0b2), LK_RC}, {PX(0x18121f), LK_W, PX(0xf5b338), LK_RC},
    {PX(0x1c160c), LK_W, PX(0xf5b338), LK_RC}, {PX(0x20110d), LK_W, PX(0xf5b338), LK_RC}, {PX(0x191715), LK_W, PX(0xf5b338), LK_RC}};
static struct {
    uint16_t ground, ink, bar, sel, ink2, acc, rec, recon, trk[4], on[4];   /* on: the letters on a track's colour */
    uint16_t inks[LY_N], dims[LY_N], grounds[LY_N];             /* (the core asks by a sound's family: here all one ink) */
    int id;
    uint8_t bw;                                              /* made for B & W */
} lk;
static uint16_t lk_c16(const uint8_t *p) { return OW_RGB(p[0], p[1], p[2]); }
static uint16_t pg_c16(int c) { return lk_c16(PC_C(lk.id, c)); }
static void lk_set(int id)
{
    uint32_t k;
    lk.id = id;
    lk.bw = ow_bw;
    ux.mono = 0;                                             /* (first: MONO greys what ux_mix makes) */
    lk.ground = pg_c16(PG); lk.ink = pg_c16(PK);
    lk.bar = lk_c16(LK_X[id][0]); lk.ink2 = lk_c16(LK_X[id][1]); lk.acc = lk_c16(LK_X[id][2]);
    lk.sel = ux_mix(lk.ground, lk.acc, 26);                  /* a chosen row */
    if (ow_bw)                                               /* (true black bars; what is chosen: a grey behind it) */
        lk.bar = 0, lk.acc = lk.ink, lk.sel = OW_RGB(0x31, 0x31, 0x31);
    lk.rec = ow_bw ? lk.ink : lk_c16(LK_X[id][3]); lk.recon = ow_bw ? 0u : lk_c16(LK_X[id][4]);
    for (k = 0; k < 4u; k++) {
        lk.trk[k] = ow_bw ? lk.ink : pg_c16(PG_T[id][k]);
        lk.on[k] = ow_bw ? 0u : OW_RGB(0x12, 0x0c, 0x08);                 /* (every track's colour is bright: dark letters on it) */
    }
    for (k = 0; k < LY_N; k++) {
        lk.inks[k] = lk.ink;
        lk.dims[k] = lk.ink2;
        lk.grounds[k] = lk.ground;
    }
    /* what Felucca draws (the count-in, its dialogs, a name's letters, update mode) takes them too */
    ux.bg = lk.ground; ux.text = ux.theme = ux.accent = lk.ink; ux.ink = lk.ground; ux.rec = lk.rec; ux.ok = lk.acc;
    ux.mid = lk.ink2;
    ux.dim = ux_mix(lk.ground, lk.ink, 45);
    ux.line = ux_mix(lk.ground, lk.ink, 25);
    ux.sel = ux.key = lk.ink;
    ux.surf = ux.lane = ux.tint = lk.bar;
    ux.raise = ux.grid = ux_mix(lk.bar, lk.ink, 20);
    ux.light = 0;                                            /* (a dark screen) */
    ux.gen++;
}
/* the song's visual (the numbers songs have kept since 0.7: OW_WOFF the track list, 9 16 24 25, any other LANES) */
static int lk_song(void)
{
    uint32_t w = (uint32_t)song.g[G_ENGGO];
    return w == 15u ? PIC_LIST : w == 9u ? PIC_PIVOT : w == 16u ? PIC_DOTS : w == 24u ? PIC_ARCS : w == 25u ? PIC_FOLD : PIC_LANES;
}
static void lk_follow(void)                                  /* before anything is drawn: another visual, the whole screen again */
{
    int id = lk_song();
    if (lk.ink && id == lk.id && ux.bg == lk.ground && !ux.mono && lk.bw == ow_bw)
        return;
    lk_set(id);
    ui.force = 1;
}
#define LY_COL lk.inks
#define LY_LIGHT lk.inks
#define LY_DIM lk.dims
#define LY_BG lk.grounds
#define OW_SELBG(l) lk.sel                                   /* a chosen row */
#define OW_GREEN lk.acc
#define OW_YELLOW lk.trk[0]
#define OW_MUTE lk.ink
#define OW_MUTED OW_RGB(0xcc, 0x1f, 0x2c)                     /* a muted track in an ARRANGE row: a red darker than any track's, letters 5:1 */
#define OW_REC lk.rec
#define HW_BAR lk.bar
#define HW_PHOS lk.ink2
#define HW_WHITE lk.ink
#define HW_DIMT lk.ink2
#define OW_BLACK lk.ground                                   /* a page's ground */
#define OW_FULL lk.ink                                       /* the strongest */
#define OW_GR(r, g, b) ux_mix(lk.ground, lk.ink, (g) > 0x38 ? ((g) * 82 / 255 + 18) : (g) * 100 / 255)   /* one of the core's greys: as far from the ground, letters a little more */
#define OW_KNOB_W 54
#define OW_MID lk.ink2
#define OW_ROW_W lk.ground                                   /* the piano roll: the lower keys' rows, the upper keys', C and beats, steps */
#define OW_ROW_B lk.bar
#define OW_ROW_C ux_mix(lk.ground, lk.ink, 30)
#define OW_ROW_S ux_mix(lk.ground, lk.ink, 9)
#if BOARD_SMK37                                              /* (from 8 on a part's own colour, its pad's too: smk_board.h) */
#define pg_trk(k) ((k) >= 8u ? SMK_PAL[SMK_C_PART + ((k) & 7u)] : lk.trk[(k) & 3u])
#else
#define pg_trk(k) (lk.trk[(k) & 3u])
#endif
#define pg_trk_lit(k) lk_c16(PC_COL[lk.id][PG_T[lk.id][(k) & 3u]])   /* a track's colour for a light: B & W is the screen's only (the SMK-37's pads) */
#define pg_on(k) (lk.on[(k) & 3u])
#define pg_pic() (lk.id)
/* the drawing the pages share (draw.h) */
static int32_t pg_chip(int32_t x, int32_t y, const char *s, uint16_t bg, uint16_t fg);
static void pg_pill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, uint16_t bg);
static void pg_dot(int32_t x16, int32_t y16, int32_t r16, uint16_t c, uint16_t bg);
static void pg_ltr(int32_t x, int32_t y, char ch, uint32_t k);
static uint32_t pg_sec(uint32_t i);
static void pg_thumb(int32_t bx, int32_t by);
/* (0.9.2) a colour a sound bank, the same whatever the visual: the kits, library.py's
 * sixteen in their order, your own sounds. Shown as a small square before a sound's name, and in the box that names the bank. Told apart by
 * measurement: any two at least 10 apart (OKLab), one bank from the next 17; 4.9:1 or more on black */
#define PG_NBK 18
#define PG_BKW (ow_bw ? 0 : 12)                              /* the square and its gap (B & W: it would say nothing) */
static const uint8_t PG_BK[PG_NBK][3] = {
    PX(0xfbf0dc), PX(0xf0592f), PX(0xb9b673), PX(0xe5315f), PX(0xffd23f), PX(0xff8800), PX(0x90e72e), PX(0x28b638), PX(0xf4b3ff),
    PX(0x9b6cd6), PX(0xff75b0), PX(0x9b8801), PX(0x86cfff), PX(0x7effcb), PX(0x2fb8ad), PX(0x2c96fb), PX(0xb39cbc), PX(0xe538da)};
static uint16_t pg_bank(uint32_t c) { return ow_bw ? lk.ink : lk_c16(PG_BK[c < PG_NBK - 1u ? c : PG_NBK - 1u]); }   /* (c: ow_trk_cat's: 0 the kits, 1.. the banks) */
static void pg_bank_box(int32_t x, int32_t y, uint32_t c, const char *nm);
