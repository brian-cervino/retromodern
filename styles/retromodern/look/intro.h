/* SPDX-License-Identifier: GPL-3.0-only */
/* RetroModern's start-up: a ripple crosses the dots and leaves the name behind it. t: ms since it began. The whole screen, in two
 * halves (oy: the first row of this half), with pictures.h's pencil */
static const uint8_t IN_F[7][7] = {{30, 17, 17, 30, 20, 18, 17}, {31, 16, 16, 30, 16, 16, 31}, {31, 4, 4, 4, 4, 4, 4}, {14, 17, 17, 17, 17, 17, 14},
    {17, 27, 21, 21, 17, 17, 17}, {30, 17, 17, 17, 17, 17, 30}, {17, 25, 21, 19, 17, 17, 17}};     /* R E T O M D N, 5 x 7 */
static float in_ease(float x) { x = clampf(x, 0, 1); x = 1 - x; return 1 - x * x * x; }
static int in_letter(int i, int j)                           /* the name in dots: RETRO over MODERN; 1, 2: which line */
{
    static const uint8_t W[2][6] = {{0, 1, 2, 0, 3, 9}, {4, 3, 5, 1, 0, 6}};
    int l = j >= 21 && j < 28 ? 1 : j >= 11 && j < 18 ? 0 : -1, c = i - 2;
    if (l < 0 || c < 0 || c >= 36 || c % 6 == 5 || W[l][c / 6] == 9)
        return 0;
    return IN_F[W[l][c / 6]][j - (l ? 21 : 11)] >> (4 - c % 6) & 1 ? l + 1 : 0;
}
static void in_dots(float t, float oy)                       /* a ripple crosses the dots, and leaves the name behind it */
{
    int i, j;
    for (j = 0; j < 40; j++)
        for (i = 0; i < 40; i++) {
            float x = 3 + 6 * (float)i, y = 3 + 6 * (float)j - oy, dx = x - 12, dy = y + oy - 228, d = sqrtfx(dx * dx + dy * dy),
                  a = t - d * 3.1f, w = a > 0 && a < 420 ? 1 - (a < 90 ? 1 - a / 90 : (a - 90) / 330) : 0, r = 0.55f * sat(t / 250), g;
            int n = in_letter(i, j), c = PP;
            if (y < -4 || y > 124)
                continue;
            if (w > 0) {
                r += 2.0f * w * w * (0.45f + 0.55f * phash((uint32_t)i, (uint32_t)j));
                c = w > 0.75f ? PW : w > 0.42f ? PY : w > 0.2f ? PR : PS;
            }
            if (n) {
                g = in_ease((a - 60) / 300);
                if (g > 0) {
                    r = 2.75f * g + 0.7f * w;
                    c = a < 330 ? (a < 170 ? PW : n == 1 ? PR : PY) : n == 1 ? PY : PK;
                }
            }
            pc_disc(x, y, r, c);
        }
}
static void in_frame(float t)
{
    int h, cr = (int)(sat((t - 1150) / 350) * 100);
    uint32_t r0, i;
    for (h = 0; h < 2; h++) {
        lcd_sync();
        pc_open(PIC_INTRO);
        in_dots(t, 120.0f * (float)h);
        for (r0 = 0; r0 < 120; r0 += 8) {
            uint16_t *o = HW_CH + (r0 / 8u & 1u) * HW_CR * FB_W;
            for (i = 0; i < 8 * PC_W; i++)
                o[i] = PC_PAL[PC_FB[r0 * PC_W + i]];
            lcd_blit(0, 120u * (uint32_t)h + r0, FB_W, 8, o);
        }
    }
    if (cr > 0) {
        uint16_t bg = lk_c16(PC_COL[PIC_INTRO][PG]);
        int32_t w = text_w(&AF_S, STYLE_CREDIT) + 2;
        cv_begin((uint32_t)w, 15, bg);
        cv_free_text(0, 1, &AF_S, STYLE_CREDIT, ux_mix(bg, lk_c16(PC_COL[PIC_INTRO][PS]), cr), bg, w);
        cv_blit((240u - (uint32_t)w) / 2u, 202u);
    }
}
