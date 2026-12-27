/* Fexox OS Project, EULA GPLv2
 * fxui.h - TrueType text for window apps with an automatic fallback to the built-in bitmap font.
 *
 * Build the app with  -DFX_USE_FREETYPE -IKernelOther -I<freetype>/include  and link -lfreetype to get TrueType text.
 * Without FX_USE_FREETYPE (or when no font file is found) every function here says "not available" and the app
 * keeps drawing with its own 8x8 / 8x16 font - the same source builds either way.
 *
 *   fxui_init();                                       // once, after the window buffer is available
 *   int w = fxui_text_w(px, "text");                   // width in pixels, -1 if TrueType is not available
 *   fxui_draw(buf, pitch, bw, bh, x, y, cell_h, px, "text", 0xRRGGBB, r_shift, g_shift, b_shift)
 *       // (x, y) = top-left of a text CELL of height cell_h; the line is centred vertically inside it, so an app
 *       // that laid its text out for an 8x16 cell keeps its alignment.
 */
#ifndef FXUI_H
#define FXUI_H
#include <stdint.h>

#ifdef FX_USE_FREETYPE
#include <stdio.h>
#include "fxtext.h"

#define FXUI_MAX_SIZES 6
static fxt_font_t g_fxui_base, g_fxui_sz[FXUI_MAX_SIZES];
static int        g_fxui_px[FXUI_MAX_SIZES], g_fxui_n, g_fxui_ready;

static int fxui_init(void) {
    static const char *c[] = { "/UI/DejaVuSans.ttf", "/boot/UI/DejaVuSans.ttf", "/DejaVuSans.ttf", NULL };
    if (g_fxui_ready) return 1;
    for (int i = 0; c[i]; i++) {
        FILE *f = fopen(c[i], "rb"); if (!f) continue; fclose(f);
        if (fxt_open(&g_fxui_base, c[i], 14) == 0) { g_fxui_ready = 1; return 1; }
    }
    return 0;
}
static __attribute__((unused)) int fxui_ready(void) { return g_fxui_ready; }

static fxt_font_t *fxui_font(int px) {                          /* one cached face per pixel size */
    for (int i = 0; i < g_fxui_n; i++) if (g_fxui_px[i] == px) return &g_fxui_sz[i];
    if (g_fxui_n >= FXUI_MAX_SIZES) return &g_fxui_sz[0];
    if (fxt_clone(&g_fxui_sz[g_fxui_n], &g_fxui_base, px)) return NULL;
    g_fxui_px[g_fxui_n] = px;
    return &g_fxui_sz[g_fxui_n++];
}
static int fxui_text_w(int px, const char *s) {
    fxt_font_t *f = g_fxui_ready ? fxui_font(px) : NULL;
    return f ? fxt_width(f, s) : -1;
}
static int fxui_draw(void *pix, int pitch, int bw, int bh, int x, int y, int cell_h, int px, const char *s,
                     uint32_t rgb, int rs, int gs, int bs) {
    fxt_font_t *f = g_fxui_ready ? fxui_font(px) : NULL;
    if (!f) return 0;
    fxt_draw(f, pix, pitch, bw, bh, x, y + (cell_h - f->height) / 2, s, rgb, rs, gs, bs);
    return 1;
}
#else   /* no FreeType in this build: the app keeps its bitmap font */
static int fxui_init(void) { return 0; }
static __attribute__((unused)) int fxui_ready(void) { return 0; }
static int fxui_text_w(int px, const char *s) { (void)px; (void)s; return -1; }
static int fxui_draw(void *pix, int pitch, int bw, int bh, int x, int y, int cell_h, int px, const char *s,
                     uint32_t rgb, int rs, int gs, int bs) {
    (void)pix; (void)pitch; (void)bw; (void)bh; (void)x; (void)y; (void)cell_h; (void)px; (void)s; (void)rgb; (void)rs; (void)gs; (void)bs;
    return 0;
}
#endif
#endif
