/* Fexox OS Project, EULA GPLv2
 * TextDemo: a window with FreeType text, drawn into the window's own buffer (compositor API).
 * Build:  musl-gcc -O2 -static -Ifreetype/include TextDemo.c libfreetype.a -lm -o TextDemo
 * Needs DejaVuSans.ttf in UI/ (Compile.sh copies Resources/freetype/fonts/DejaVuSans.ttf there). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/syscall.h>
#include "fxtext.h"

#define FX_SYS_GET_FRAMEBUFFER 500
#define FX_SYS_WIN_CREATE      600
#define FX_SYS_WIN_GET_RECT    603
#define FX_SYS_INPUT_POLL      604
#define FX_SYS_WIN_GET_BUFFER  606
#define FX_SYS_WIN_PRESENT     607

typedef struct { uint64_t phys_addr, virt_addr; uint32_t width, height, pitch, bpp; uint8_t mode, r_shift, g_shift, b_shift; } fx_fb_t;
typedef struct { int32_t x, y; uint32_t w, h, redraw_gen; } fx_rect_t;
typedef struct { uint64_t virt_addr; uint32_t pitch, cap_w, cap_h, reserved; } fx_winbuf_t;

#define WIN_W 520
#define WIN_H 300
#define TITLEBAR_H 28

static fx_fb_t g_fb;
static fx_winbuf_t g_wb;
static int g_w = WIN_W, g_h = WIN_H;

static uint32_t native(uint32_t rgb) {
    return (((rgb >> 16) & 255u) << g_fb.r_shift) | (((rgb >> 8) & 255u) << g_fb.g_shift) | ((rgb & 255u) << g_fb.b_shift);
}
static void fill(int x, int y, int w, int h, uint32_t rgb) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > g_w) w = g_w - x;
    if (y + h > g_h) h = g_h - y;
    if (x + w > (int)g_wb.cap_w) w = (int)g_wb.cap_w - x;
    if (y + h > (int)g_wb.cap_h) h = (int)g_wb.cap_h - y;
    uint32_t px = native(rgb);
    for (int r = 0; r < h; r++) {
        volatile uint32_t *p = (volatile uint32_t *)(uintptr_t)(g_wb.virt_addr + (uint64_t)(y + r) * g_wb.pitch + (uint64_t)x * 4u);
        for (int n = w; n > 0; n--) *p++ = px;
    }
}

static const char *find_font(void) {
    static const char *c[] = { "/UI/DejaVuSans.ttf", "/boot/UI/DejaVuSans.ttf", "/DejaVuSans.ttf", "/FONTS/DejaVuSans.ttf", NULL };
    for (int i = 0; c[i]; i++) { FILE *f = fopen(c[i], "rb"); if (f) { fclose(f); return c[i]; } }
    return NULL;
}

int main(void) {
    const char *fp = find_font();
    if (!fp) { printf("[TextDemo] no font: put DejaVuSans.ttf into UI/\n"); return 1; }
    fxt_font_t body, title, small;
    if (fxt_open(&body, fp, 16) || fxt_clone(&title, &body, 26) || fxt_clone(&small, &body, 12)) { printf("[TextDemo] cannot open the font\n"); return 1; }

    const char name[] = "FreeType demo";
    long win = syscall(FX_SYS_WIN_CREATE, name, (long)strlen(name), (long)WIN_W, (long)(WIN_H + TITLEBAR_H));
    if (win < 0) { printf("[TextDemo] cannot create a window\n"); return 1; }
    fx_rect_t rect;
    if (syscall(FX_SYS_WIN_GET_RECT, win, &rect) < 0) return 1;
    if (syscall(FX_SYS_GET_FRAMEBUFFER, &g_fb) < 0 || g_fb.bpp != 32) { printf("[TextDemo] need a 32-bit framebuffer\n"); return 1; }
    if (syscall(FX_SYS_WIN_GET_BUFFER, win, &g_wb) < 0) { printf("[TextDemo] the kernel has no window buffers\n"); return 1; }

    uint32_t last_gen = 0xFFFFFFFFu;
    int last_w = -1, last_h = -1;
    for (;;) {
        if (syscall(FX_SYS_WIN_GET_RECT, win, &rect) < 0) break;               /* window closed */
        if (!rect.w || !rect.h) { last_gen = 0xFFFFFFFFu; usleep(30000); continue; }   /* minimized */
        g_w = (int)rect.w; g_h = (int)rect.h;
        if (rect.redraw_gen != last_gen || g_w != last_w || g_h != last_h) {
            last_gen = rect.redraw_gen; last_w = g_w; last_h = g_h;
            int rs = g_fb.r_shift, gs = g_fb.g_shift, bs = g_fb.b_shift;
            fill(0, 0, g_w, g_h, 0x202124);
            fill(0, 0, g_w, 44, 0x2B2D31);
            int y = 8;
            fxt_draw(&title, (void *)(uintptr_t)g_wb.virt_addr, (int)g_wb.pitch, g_w, g_h, 14, y, "FreeType on Fexox OS", 0xFFFFFF, rs, gs, bs);
            y = 56;
            const char *lines[] = {
                "TrueType and OpenType fonts, anti-aliased,",
                "hinted by the font or by the auto-hinter.",
                "",
                "Кириллица, Latin, Ελληνικά, ñ ü ß €",
                "Fonts are read through the normal file API.",
            };
            for (unsigned i = 0; i < sizeof lines / sizeof *lines; i++) {
                fxt_draw(&body, (void *)(uintptr_t)g_wb.virt_addr, (int)g_wb.pitch, g_w, g_h, 14, y, lines[i], i == 3 ? 0x8AB4F8 : 0xEBEBEB, rs, gs, bs);
                y += body.height + 2;
            }
            char info[96];
            snprintf(info, sizeof info, "window %dx%d  |  font %s  |  line height %d px", g_w, g_h, fp, body.height);
            fxt_draw(&small, (void *)(uintptr_t)g_wb.virt_addr, (int)g_wb.pitch, g_w, g_h, 14, g_h - small.height - 8, info, 0x9AA0A6, rs, gs, bs);
            syscall(FX_SYS_WIN_PRESENT, win, 0L, 0L, (long)g_w, (long)g_h);
        }
        usleep(30000);
    }
    fxt_close(&title); fxt_close(&small); fxt_close(&body);
    return 0;
}
