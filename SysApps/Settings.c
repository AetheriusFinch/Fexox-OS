/* Fexox OS Project, EULA GPLv2
 * Settings: user-mode "Desktop Settings" (musl libc).
 *
 *   left  ~25 %  : sidebar "Themes" / "Display" (icons /UI/Themes.png, /UI/Display.png);
 *                  the open page has a rounded blue frame
 *   right        : Themes  - Theme row
 *                  Display - Display (resolution + Apply), Rotate, Scaling
 *                  every row is "label  [value]  [>]" like the old built-in window
 *
 * Kernel syscalls used: 500 framebuffer, 530/531 display get/set, 535 image load,
 * 538 display mode list, 539/540 theme get/set, 600/603/604/605 window + input.
 * The font is the one the kernel uses (8x16), copied from Framebuffer.c.               */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include "fxui.h"

static const uint8_t g_font8x16[96][16] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x66,0x66,0x66,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x36,0x36,0x7F,0x36,0x36,0x36,0x7F,0x36,0x36,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x18,0x18,0x7C,0xC6,0xC2,0xC0,0x7C,0x06,0x06,0x86,0xC6,0x7C,0x18,0x18,0x00,0x00},
    {0x00,0x00,0xC2,0xC6,0x0C,0x18,0x30,0x60,0xC6,0x86,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x38,0x6C,0x6C,0x38,0x76,0xDC,0xCC,0xCC,0x76,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x30,0x30,0x30,0x60,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x0C,0x18,0x30,0x60,0x60,0x60,0x60,0x60,0x30,0x18,0x0C,0x00,0x00,0x00,0x00},
    {0x00,0x60,0x30,0x18,0x0C,0x0C,0x0C,0x0C,0x0C,0x18,0x30,0x60,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x18,0x18,0x18,0xFF,0x18,0x18,0x18,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x18,0x30,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x02,0x06,0x0C,0x18,0x30,0x60,0xC0,0x80,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x3C,0x66,0xC3,0xC3,0xDB,0xDB,0xC3,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x18,0x38,0x58,0x18,0x18,0x18,0x18,0x18,0x18,0x7E,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x7C,0xC6,0x06,0x0C,0x18,0x30,0x60,0xC0,0xC6,0xFE,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x7C,0xC6,0x06,0x06,0x3C,0x06,0x06,0x06,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x0C,0x1C,0x3C,0x6C,0xCC,0xFE,0x0C,0x0C,0x0C,0x1E,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xFE,0xC0,0xC0,0xC0,0xFC,0x06,0x06,0x06,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x38,0x60,0xC0,0xC0,0xFC,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xFE,0xC6,0x06,0x06,0x0C,0x18,0x30,0x30,0x30,0x30,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x7C,0xC6,0xC6,0xC6,0x7C,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x7C,0xC6,0xC6,0xC6,0x7E,0x06,0x06,0x06,0x0C,0x78,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x18,0x18,0x18,0x30,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x06,0x0C,0x18,0x30,0x60,0x30,0x18,0x0C,0x06,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0xFF,0x00,0x00,0xFF,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x60,0x30,0x18,0x0C,0x06,0x0C,0x18,0x30,0x60,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x7C,0xC6,0xC6,0x0C,0x18,0x18,0x18,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x7C,0xC6,0xC6,0xDE,0xDE,0xDE,0xDC,0xC0,0xC4,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x10,0x38,0x6C,0xC6,0xC6,0xFE,0xC6,0xC6,0xC6,0xC6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xFC,0x66,0x66,0x66,0x7C,0x66,0x66,0x66,0x66,0xFC,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x3C,0x66,0xC2,0xC0,0xC0,0xC0,0xC0,0xC2,0x66,0x3C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xF8,0x6C,0x66,0x66,0x66,0x66,0x66,0x66,0x6C,0xF8,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xFE,0x66,0x62,0x68,0x78,0x68,0x60,0x62,0x66,0xFE,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xFE,0x66,0x62,0x68,0x78,0x68,0x60,0x60,0x60,0xF0,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x3C,0x66,0xC2,0xC0,0xC0,0xDE,0xC6,0xC6,0x66,0x3A,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xC6,0xC6,0xC6,0xC6,0xFE,0xC6,0xC6,0xC6,0xC6,0xC6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0xCC,0xCC,0xCC,0x78,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xE6,0x66,0x6C,0x6C,0x78,0x78,0x6C,0x66,0x66,0xE6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xF0,0x60,0x60,0x60,0x60,0x60,0x60,0x62,0x66,0xFE,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xC6,0xEE,0xFE,0xFE,0xD6,0xC6,0xC6,0xC6,0xC6,0xC6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xC6,0xE6,0xF6,0xFE,0xDE,0xCE,0xC6,0xC6,0xC6,0xC6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x7C,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xFC,0x66,0x66,0x66,0x7C,0x60,0x60,0x60,0x60,0xF0,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x7C,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xD6,0xDE,0x7C,0x0C,0x0E,0x00,0x00,0x00},
    {0x00,0xFC,0x66,0x66,0x66,0x7C,0x6C,0x66,0x66,0x66,0xE6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x7C,0xC6,0xC6,0x60,0x38,0x0C,0x06,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xFF,0xDB,0x99,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0x6C,0x38,0x10,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xC6,0xC6,0xC6,0xC6,0xD6,0xD6,0xD6,0xFE,0xEE,0xC6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xC6,0xC6,0x6C,0x6C,0x38,0x38,0x6C,0x6C,0xC6,0xC6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xCC,0xCC,0xCC,0xCC,0x78,0x30,0x30,0x30,0x30,0x78,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xFE,0xC6,0x86,0x0C,0x18,0x30,0x60,0xC2,0xC6,0xFE,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x3C,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x3C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x80,0xC0,0x60,0x30,0x18,0x0C,0x06,0x02,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3C,0x00,0x00,0x00,0x00,0x00},
    {0x10,0x38,0x6C,0xC6,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0x00,0x00,0x00,0x00},
    {0x00,0x30,0x18,0x0C,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x78,0x0C,0x7C,0xCC,0xCC,0xCC,0x76,0x00,0x00,0x00,0x00,0x00},
    {0x00,0xE0,0x60,0x60,0x78,0x6C,0x66,0x66,0x66,0x66,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x7C,0xC6,0xC0,0xC0,0xC0,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x1C,0x0C,0x0C,0x3C,0x6C,0xCC,0xCC,0xCC,0xCC,0x76,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x7C,0xC6,0xFE,0xC0,0xC0,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x1C,0x36,0x32,0x30,0x78,0x30,0x30,0x30,0x30,0x78,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x76,0xCC,0xCC,0xCC,0xCC,0x7C,0x0C,0xCC,0x78,0x00,0x00,0x00},
    {0x00,0xE0,0x60,0x60,0x6C,0x76,0x66,0x66,0x66,0x66,0xE6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x18,0x18,0x00,0x38,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x06,0x06,0x00,0x0E,0x06,0x06,0x06,0x06,0x06,0x66,0x66,0x3C,0x00,0x00,0x00},
    {0x00,0xE0,0x60,0x60,0x66,0x6C,0x78,0x78,0x6C,0x66,0xE6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x38,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0xEC,0xFE,0xD6,0xD6,0xD6,0xD6,0xC6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0xDC,0x66,0x66,0x66,0x66,0x66,0x66,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x7C,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0xDC,0x66,0x66,0x66,0x66,0x7C,0x60,0x60,0xF0,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x76,0xCC,0xCC,0xCC,0xCC,0x7C,0x0C,0x0C,0x1E,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0xDC,0x76,0x66,0x60,0x60,0x60,0xF0,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x7C,0xC6,0x60,0x38,0x0C,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x10,0x30,0x30,0xFC,0x30,0x30,0x30,0x30,0x36,0x1C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0x76,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0xC6,0xC6,0xC6,0xC6,0xC6,0x6C,0x38,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0xC6,0xC6,0xC6,0xD6,0xD6,0xFE,0x6C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0xC6,0x6C,0x38,0x38,0x38,0x6C,0xC6,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0xCC,0xCC,0xCC,0xCC,0xCC,0x7C,0x0C,0xCC,0x78,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0xFE,0xCC,0x18,0x30,0x60,0xC6,0xFE,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x0E,0x18,0x18,0x18,0x70,0x18,0x18,0x18,0x18,0x0E,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x18,0x18,0x18,0x18,0x00,0x00,0x18,0x18,0x18,0x18,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x70,0x18,0x18,0x18,0x0E,0x18,0x18,0x18,0x18,0x70,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x76,0xDC,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
};

#define FX_SYS_GET_FRAMEBUFFER 500
#define FX_SYS_DISPLAY_GET     530
#define FX_SYS_DISPLAY_SET     531
#define FX_SYS_IMAGE_LOAD      535
#define FX_SYS_DISPLAY_MODE_AT 538
#define FX_SYS_THEME_GET       539
#define FX_SYS_THEME_SET       540
#define FX_SYS_WIN_CREATE      600
#define FX_SYS_WIN_GET_RECT    603
#define FX_SYS_INPUT_POLL      604
#define FX_SYS_KBD_READ_CHAR   605

#define KEEP 0xFFFFFFFFu                       /* SC_DISPLAY_KEEP */

typedef struct {
    uint64_t phys_addr, virt_addr;
    uint32_t width, height, pitch, bpp;
    uint8_t  mode, r_shift, g_shift, b_shift;
} fx_fb_t;
typedef struct { int32_t x, y; uint32_t w, h, redraw_gen; } fx_rect_t;
typedef struct { int32_t x, y; uint8_t buttons; }          fx_input_t;
typedef struct { uint32_t version, generation, width, height, phys_w, phys_h, max_w, max_h, pitch,
                 rotation, filter, fit, flags, reserved[4]; } fx_display_t;
typedef struct { uint32_t width, height, rotation, filter, fit; } fx_mode_t;
typedef struct { uint64_t pixels; uint32_t cap_w, cap_h, out_w, out_h; } fx_imgreq_t;
typedef struct { char name[24]; uint32_t taskbar_bg, titlebar_bg, popup_bg, text; } fx_theme_entry_t;
typedef struct { uint32_t count, current; fx_theme_entry_t t[8]; } fx_theme_info_t;

/* ---- layout ---- */
#define WIN_W_DEF   720                          /* size the window is created with */
#define WIN_H_DEF   440
#define TITLEBAR_H  28
#define ICON_SZ     32
#define FONT_H      16
#define MAX_MODES   64
#define MAX_EL      48

#define ROW_H       30
#define ROW_GAP     14
#define BOX_W       124
#define ARROW_W     30

#define RGB(r, g, b) (((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))

/* value boxes and arrows look like in the old built-in window */
#define BOX_BG      RGB(0, 0, 0)
#define BOX_FG      RGB(255, 255, 255)
#define BOX_BORDER  RGB(0x60, 0x60, 0x60)
#define BOX_HOT     RGB(0x1C, 0x1C, 0x1C)
#define ARROW_BG    RGB(0x30, 0x30, 0x30)
#define ARROW_HOT   RGB(0x48, 0x48, 0x48)
#define APPLY_BG    RGB(0x22, 0x66, 0xCC)
#define APPLY_HOT   RGB(0x33, 0x77, 0xDD)
#define IDLE_BG     RGB(0xB0, 0xB0, 0xB0)
#define IDLE_FG     RGB(0x50, 0x50, 0x50)

typedef struct { uint32_t bg, side, text, sub, card_hot, accent; } pal_t;
static pal_t P;
static void set_palette(bool dark) {
    if (dark) P = (pal_t){ RGB(30, 32, 38), RGB(38, 41, 49), RGB(232, 234, 240), RGB(150, 155, 165), RGB(54, 59, 72), RGB(60, 140, 245) };
    else      P = (pal_t){ RGB(250, 250, 252), RGB(236, 238, 243), RGB(30, 31, 35), RGB(110, 114, 122), RGB(222, 228, 240), RGB(30, 120, 230) };
}

static fx_fb_t   g_fb;
static int       g_w = WIN_W_DEF, g_h = WIN_H_DEF;     /* current client size (window is resizable) */
static fx_rect_t g_rect;

/* ---- window compositor: the app draws into the window's own buffer (window-relative coordinates);
        if the kernel cannot provide one, it falls back to drawing straight into the shared screen ---- */
#define FX_SYS_WIN_GET_BUFFER 606
#define FX_SYS_WIN_PRESENT    607
typedef struct { uint64_t virt_addr; uint32_t pitch, cap_w, cap_h, reserved; } fx_winbuf_t;
static fx_winbuf_t g_wb;
static bool        g_wb_ok;
static long        g_win = -1;
static void wb_init(long win) { g_win = win; g_wb_ok = (syscall(FX_SYS_WIN_GET_BUFFER, win, &g_wb) == 0); }
static void wb_present(int w, int h) { if (g_wb_ok) syscall(FX_SYS_WIN_PRESENT, g_win, 0L, 0L, (long)w, (long)h); }

/* ---- drawing ---- */
static inline uint32_t native(uint32_t rgb) {
    uint32_t r = (rgb >> 16) & 0xFF, g = (rgb >> 8) & 0xFF, b = rgb & 0xFF;
    return (r << g_fb.r_shift) | (g << g_fb.g_shift) | (b << g_fb.b_shift);
}

static void fill_rect(int x, int y, int w, int h, uint32_t rgb) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > g_w) w = g_w - x;
    if (y + h > g_h) h = g_h - y;
    if (w <= 0 || h <= 0) return;

    uint32_t px = native(rgb);
    if (g_wb_ok) {                                              /* window buffer: no clipping against the screen at all */
        if (x + w > (int)g_wb.cap_w) w = (int)g_wb.cap_w - x;
        for (int row = 0; row < h; row++) {
            if (y + row >= (int)g_wb.cap_h) break;
            volatile uint32_t *p = (volatile uint32_t *)(uintptr_t)(g_wb.virt_addr + (uint64_t)(y + row) * g_wb.pitch + (uint64_t)x * 4u);
            for (int n = w; n > 0; n--) *p++ = px;
        }
        return;
    }
    for (int row = 0; row < h; row++) {
        int ay = y + row + g_rect.y;
        if (ay < 0 || (uint32_t)ay >= g_fb.height) continue;
        int ax = x + g_rect.x;
        int n  = w;
        if (ax < 0) { n += ax; ax = 0; }
        if (ax + n > (int)g_fb.width) n = (int)g_fb.width - ax;
        if (n <= 0) continue;
        volatile uint32_t *p = (volatile uint32_t *)(uintptr_t)(g_fb.virt_addr +
                               (uint64_t)ay * g_fb.pitch + (uint64_t)ax * 4u);
        while (n--) *p++ = px;
    }
}
static void frame_rect(int x, int y, int w, int h, uint32_t rgb) {
    fill_rect(x, y, w, 1, rgb); fill_rect(x, y + h - 1, w, 1, rgb);
    fill_rect(x, y, 1, h, rgb); fill_rect(x + w - 1, y, 1, h, rgb);
}

static int isqrt_i(long v) {
    if (v <= 0) return 0;
    long r = 0;
    while ((r + 1) * (r + 1) <= v) r++;
    return (int)r;
}
/* how far the first row `d` (0 = outermost) of a rounded corner of radius r is cut in from the side */
static int corner_inset(int r, int d) {
    int dy2 = 2 * (r - d) - 1;
    int hw2 = isqrt_i(4L * r * r - (long)dy2 * dy2);
    return r - (hw2 + 1) / 2;
}
static void rrect_fill(int x, int y, int w, int h, int r, uint32_t rgb) {
    if (w <= 0 || h <= 0) return;
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    if (r < 0) r = 0;
    for (int row = 0; row < h; row++) {
        int d = row < r ? row : (row >= h - r ? h - 1 - row : r);
        int inset = d < r ? corner_inset(r, d) : 0;
        fill_rect(x + inset, y + row, w - 2 * inset, 1, rgb);
    }
}
/* rounded frame of thickness t: `frame` colour on the edge, `inner` colour inside */
static void rrect_frame(int x, int y, int w, int h, int r, int t, uint32_t frame, uint32_t inner) {
    rrect_fill(x, y, w, h, r, frame);
    rrect_fill(x + t, y + t, w - 2 * t, h - 2 * t, r > t ? r - t : 0, inner);
}

/* kernel font: 8x16, bit 7 = leftmost pixel */
static void draw_char(int x, int y, char c, uint32_t rgb) {
    unsigned char u = (unsigned char)c;
    if (u < 0x20 || u > 0x7F) u = '?';
    const uint8_t *gl = g_font8x16[u - 0x20];
    for (int row = 0; row < FONT_H; row++) {               /* one fill per run of set pixels */
        unsigned bits = gl[row];
        int col = 0;
        while (col < 8) {
            if (!((bits >> (7 - col)) & 1u)) { col++; continue; }
            int start = col;
            while (col < 8 && ((bits >> (7 - col)) & 1u)) col++;
            fill_rect(x + start, y + row, col - start, 1, rgb);
        }
    }
}
#define FX_PX 14                                         /* TrueType size for the old 8x16 cell */
static int text_w(const char *s) {
    int w = fxui_text_w(FX_PX, s);
    return w >= 0 ? w : (int)strlen(s) * 8;
}
static void draw_text(int x, int y, const char *s, uint32_t rgb) {
    if (g_wb_ok && fxui_draw((void *)(uintptr_t)g_wb.virt_addr, (int)g_wb.pitch, g_w, g_h, x, y, FONT_H, FX_PX, s, rgb,
                             g_fb.r_shift, g_fb.g_shift, g_fb.b_shift)) return;
    for (; *s; s++, x += 8) draw_char(x, y, *s, rgb);
}
static void draw_text_center(int x, int y, int w, int h, const char *s, uint32_t rgb) {
    draw_text(x + (w - text_w(s)) / 2, y + (h - FONT_H) / 2, s, rgb);
}

/* ---- icons: RGBA PNGs from /UI, alpha-blended onto the window ---- */
typedef struct { uint8_t px[ICON_SZ * ICON_SZ * 4]; uint32_t w, h; bool ok; } icon_t;
static icon_t g_icon_themes, g_icon_display;

static bool load_icon_try(icon_t *ic, const char *path) {
    fx_imgreq_t rq = { (uint64_t)(uintptr_t)ic->px, ICON_SZ, ICON_SZ, 0, 0 };
    if (syscall(FX_SYS_IMAGE_LOAD, path, &rq) == 0 && rq.out_w && rq.out_h) {
        ic->w = rq.out_w; ic->h = rq.out_h; ic->ok = true;
        return true;
    }
    return false;
}
static void load_icon(icon_t *ic, const char *p1, const char *p2) {
    if (!load_icon_try(ic, p1)) (void)load_icon_try(ic, p2);
}
static void blit_icon(const icon_t *ic, int x, int y) {
    for (uint32_t j = 0; j < ic->h; j++)
        for (uint32_t i = 0; i < ic->w; i++) {
            const uint8_t *p = ic->px + ((size_t)j * ic->w + i) * 4;
            if (!p[3]) continue;
            int lx = x + (int)i, ly = y + (int)j;
            if (lx < 0 || ly < 0 || lx >= g_w || ly >= g_h) continue;
            volatile uint32_t *d;
            if (g_wb_ok) {
                if (lx >= (int)g_wb.cap_w || ly >= (int)g_wb.cap_h) continue;
                d = (volatile uint32_t *)(uintptr_t)(g_wb.virt_addr + (uint64_t)ly * g_wb.pitch + (uint64_t)lx * 4u);
            } else {
                int ax = lx + g_rect.x, ay = ly + g_rect.y;
                if (ax < 0 || ay < 0 || (uint32_t)ax >= g_fb.width || (uint32_t)ay >= g_fb.height) continue;
                d = (volatile uint32_t *)(uintptr_t)(g_fb.virt_addr + (uint64_t)ay * g_fb.pitch + (uint64_t)ax * 4u);
            }
            if (p[3] == 255) { *d = native(RGB(p[0], p[1], p[2])); continue; }
            uint32_t bg = *d;
            uint32_t br = (bg >> g_fb.r_shift) & 255u, bgc = (bg >> g_fb.g_shift) & 255u, bb = (bg >> g_fb.b_shift) & 255u;
            uint32_t a = p[3];
            *d = native(RGB((p[0] * a + br * (255 - a)) / 255, (p[1] * a + bgc * (255 - a)) / 255, (p[2] * a + bb * (255 - a)) / 255));
        }
}
/* drawn only when a PNG is missing */
static void fallback_icon(int kind, int x, int y) {
    if (kind == 0) {                                    /* themes: palette */
        rrect_fill(x + 3, y + 4, 26, 24, 7, RGB(150, 154, 162));
        fill_rect(x + 8, y + 10, 5, 5, RGB(230, 90, 80));
        fill_rect(x + 17, y + 10, 5, 5, RGB(80, 190, 110));
        fill_rect(x + 12, y + 19, 5, 5, RGB(70, 130, 230));
    } else {                                            /* display: monitor */
        rrect_fill(x + 3, y + 5, 26, 17, 3, RGB(150, 154, 162));
        fill_rect(x + 6, y + 8, 20, 11, RGB(70, 130, 230));
        fill_rect(x + 12, y + 22, 8, 3, RGB(150, 154, 162));
        fill_rect(x + 8, y + 25, 16, 2, RGB(150, 154, 162));
    }
}

/* ---- state read from the kernel ---- */
enum { PAGE_THEMES = 0, PAGE_DISPLAY = 1 };
enum { R_THEME = 0, R_RES, R_ROT, R_SCALE };
static int             g_page = PAGE_THEMES;
static fx_display_t    g_di;
static bool            g_di_ok;
static fx_theme_info_t g_th;
static bool            g_th_ok;
static uint32_t        g_modes[MAX_MODES][2];
static int             g_nmodes;
static int             g_pending;                  /* resolution picked with ">" but not applied yet */

static bool theme_is_dark(void) {
    if (!g_th_ok || g_th.current >= g_th.count || g_th.current >= 8) return false;
    uint32_t c = g_th.t[g_th.current].popup_bg;
    uint32_t lum = (((c >> 16) & 255u) * 30u + ((c >> 8) & 255u) * 59u + (c & 255u) * 11u) / 100u;
    return lum < 110u;
}
static void refresh_theme(void) {
    fx_theme_info_t t; memset(&t, 0, sizeof t);
    if (syscall(FX_SYS_THEME_GET, &t) == 0 && t.count > 0) {
        if (t.count > 8) t.count = 8;
        g_th = t; g_th_ok = true;
    }
    set_palette(theme_is_dark());
}
static void refresh_display(void) {
    fx_display_t d; memset(&d, 0, sizeof d);
    g_di_ok = (syscall(FX_SYS_DISPLAY_GET, &d) == 0);
    if (g_di_ok) g_di = d;
}
static int current_mode_index(void) {
    if (!g_di_ok) return 0;
    for (int i = 0; i < g_nmodes; i++)
        if (g_modes[i][0] == g_di.width && g_modes[i][1] == g_di.height) return i;
    return 0;
}
static void refresh_modes(void) {
    g_nmodes = 0;
    for (int i = 0; i < MAX_MODES; i++) {
        uint32_t m[2] = { 0, 0 };
        if (syscall(FX_SYS_DISPLAY_MODE_AT, (long)i, m) != 0) break;
        g_modes[g_nmodes][0] = m[0]; g_modes[g_nmodes][1] = m[1]; g_nmodes++;
    }
    if (g_di_ok && g_nmodes < MAX_MODES) {              /* the running mode must always be in the list */
        bool have = false;
        for (int i = 0; i < g_nmodes; i++) if (g_modes[i][0] == g_di.width && g_modes[i][1] == g_di.height) have = true;
        if (!have) { g_modes[g_nmodes][0] = g_di.width; g_modes[g_nmodes][1] = g_di.height; g_nmodes++; }
    }
    for (int i = 1; i < g_nmodes; i++) {                /* ascending by width, then height */
        uint32_t w = g_modes[i][0], h = g_modes[i][1];
        int j = i - 1;
        while (j >= 0 && (g_modes[j][0] > w || (g_modes[j][0] == w && g_modes[j][1] > h))) {
            g_modes[j + 1][0] = g_modes[j][0]; g_modes[j + 1][1] = g_modes[j][1]; j--;
        }
        g_modes[j + 1][0] = w; g_modes[j + 1][1] = h;
    }
    g_pending = current_mode_index();
}

/* ---- widgets: one list is built per frame; drawing and hit testing both use it ---- */
enum { E_NOTE, E_LABEL, E_SIDE, E_BOX, E_ARROW, E_APPLY };
typedef struct { int kind, id; int x, y, w, h; char text[40]; bool sel; } el_t;
static el_t g_el[MAX_EL];
static int  g_nel;
static int  g_hover = -1;
static int  g_side_w;

static void add_el(int kind, int id, int x, int y, int w, int h, const char *t, bool sel) {
    if (g_nel >= MAX_EL) return;
    el_t *e = &g_el[g_nel++];
    e->kind = kind; e->id = id; e->x = x; e->y = y; e->w = w; e->h = h; e->sel = sel;
    snprintf(e->text, sizeof e->text, "%s", t ? t : "");
}

static const char *const ROT_LABEL[4]   = { "0 deg", "90 deg", "180 deg", "270 deg" };
static const char *const SCALE_LABEL[4] = { "Smooth", "Sharp", "Smooth fill", "Sharp fill" };
static int scale_idx(void) { return (g_di.filter == 1u ? 0 : 1) + (g_di.fit == 1u ? 2 : 0); }

/* one row: "label  [value]  [>]" */
static void add_row(int slot, int row, const char *label, const char *value, int px, int top) {
    int y = top + slot * (ROW_H + ROW_GAP);
    int box_x = px + text_w("Display") + 14;
    add_el(E_LABEL, row, px, y + (ROW_H - FONT_H) / 2, 0, FONT_H, label, false);
    add_el(E_BOX,   row, box_x, y, BOX_W, ROW_H, value, false);
    add_el(E_ARROW, row, box_x + BOX_W + 14, y, ARROW_W, ROW_H, ">", false);
}

static void layout(void) {
    g_nel = 0;
    g_side_w = g_w * 25 / 100;
    if (g_side_w < 120) g_side_w = 120;
    if (g_side_w > 230) g_side_w = 230;

    add_el(E_SIDE, PAGE_THEMES,  6, 10,      g_side_w - 12, 38, "Themes",  g_page == PAGE_THEMES);
    add_el(E_SIDE, PAGE_DISPLAY, 6, 10 + 44, g_side_w - 12, 38, "Display", g_page == PAGE_DISPLAY);

    int px = g_side_w + 24, top = 20;

    if (g_page == PAGE_THEMES) {
        if (!g_th_ok) { add_el(E_NOTE, 0, px, top, 0, FONT_H, "Theme control is not available.", false); return; }
        uint32_t cur = g_th.current < g_th.count ? g_th.current : 0;
        add_row(0, R_THEME, "Theme", g_th.t[cur].name, px, top);
        return;
    }

    if (!g_di_ok || !(g_di.flags & 1u) || g_nmodes == 0) {
        add_el(E_NOTE, 0, px, top, 0, FONT_H, "Display control is not available on this system.", false);
        return;
    }
    char res[24];
    int pend = (g_pending >= 0 && g_pending < g_nmodes) ? g_pending : 0;
    snprintf(res, sizeof res, "%ux%u", g_modes[pend][0], g_modes[pend][1]);
    add_row(0, R_RES, "Display", res, px, top);

    bool pending = (pend != current_mode_index());
    int box_x = px + text_w("Display") + 14;
    add_el(E_APPLY, 0, box_x, top + (ROW_H + ROW_GAP), BOX_W + 14 + ARROW_W, ROW_H,
           pending ? "Apply" : "Current mode", pending);

    add_row(2, R_ROT,   "Rotate",  ROT_LABEL[g_di.rotation & 3], px, top);
    add_row(3, R_SCALE, "Scaling", SCALE_LABEL[scale_idx() & 3], px, top);
}

static void draw_all_impl(void) {
    fill_rect(0, 0, g_w, g_h, P.bg);
    fill_rect(0, 0, g_side_w, g_h, P.side);            /* the sidebar is only a different colour, no line */

    for (int i = 0; i < g_nel; i++) {
        const el_t *e = &g_el[i];
        bool hot = (i == g_hover);
        switch (e->kind) {
        case E_NOTE:
            draw_text(e->x, e->y, e->text, P.sub);
            break;
        case E_LABEL:
            draw_text(e->x, e->y, e->text, P.text);
            break;
        case E_SIDE: {
            uint32_t inner = hot ? P.card_hot : P.side;
            if (e->sel) rrect_frame(e->x, e->y, e->w, e->h, 8, 2, P.accent, inner);
            else if (hot) rrect_fill(e->x, e->y, e->w, e->h, 8, inner);
            const icon_t *ic = e->id == PAGE_THEMES ? &g_icon_themes : &g_icon_display;
            int iw = ic->ok ? (int)ic->w : ICON_SZ, ih = ic->ok ? (int)ic->h : ICON_SZ;
            int gx = e->x + 12;                                        /* icon and label sit side by side, left aligned */
            int iy = e->y + (e->h - ih) / 2;
            if (ic->ok) blit_icon(ic, gx, iy);
            else        fallback_icon(e->id == PAGE_THEMES ? 0 : 1, gx, e->y + (e->h - ICON_SZ) / 2);
            draw_text(gx + iw + 8, e->y + (e->h - FONT_H) / 2, e->text, P.text);
            break;
        }
        case E_BOX:
            fill_rect(e->x, e->y, e->w, e->h, hot ? BOX_HOT : BOX_BG);
            frame_rect(e->x, e->y, e->w, e->h, BOX_BORDER);
            draw_text_center(e->x, e->y, e->w, e->h, e->text, BOX_FG);
            break;
        case E_ARROW:
            fill_rect(e->x, e->y, e->w, e->h, hot ? ARROW_HOT : ARROW_BG);
            frame_rect(e->x, e->y, e->w, e->h, BOX_BORDER);
            draw_text_center(e->x, e->y, e->w, e->h, e->text, BOX_FG);
            break;
        case E_APPLY: {
            uint32_t bg = e->sel ? (hot ? APPLY_HOT : APPLY_BG) : IDLE_BG;
            fill_rect(e->x, e->y, e->w, e->h, bg);
            frame_rect(e->x, e->y, e->w, e->h, BOX_BORDER);
            draw_text_center(e->x, e->y, e->w, e->h, e->text, e->sel ? RGB(255, 255, 255) : IDLE_FG);
            break;
        }
        default: break;
        }
    }
}

static int hit_test(int lx, int ly) {
    for (int i = 0; i < g_nel; i++) {
        const el_t *e = &g_el[i];
        if (e->kind == E_NOTE || e->kind == E_LABEL) continue;
        if (lx >= e->x && ly >= e->y && lx < e->x + e->w && ly < e->y + e->h) return i;
    }
    return -1;
}

static void set_mode(uint32_t w, uint32_t h, uint32_t rot, uint32_t filter, uint32_t fit) {
    fx_mode_t m = { w, h, rot, filter, fit };
    if (syscall(FX_SYS_DISPLAY_SET, &m) != 0) printf("[settings] display mode refused\n");
}

static void activate(const el_t *e) {
    switch (e->kind) {
    case E_SIDE:
        g_page = e->id;
        if (g_page == PAGE_DISPLAY) { refresh_display(); refresh_modes(); }
        break;
    case E_BOX:
    case E_ARROW:
        switch (e->id) {
        case R_THEME:
            if (g_th_ok && g_th.count > 0 &&
                syscall(FX_SYS_THEME_SET, (long)((g_th.current + 1) % g_th.count)) != 0)
                printf("[settings] theme refused\n");
            refresh_theme();
            break;
        case R_RES:
            if (g_nmodes > 0) g_pending = (g_pending + 1) % g_nmodes;
            break;
        case R_ROT:
            set_mode(KEEP, KEEP, (g_di.rotation + 1) & 3u, KEEP, KEEP);
            break;
        case R_SCALE: {
            int i = (scale_idx() + 1) & 3;
            set_mode(KEEP, KEEP, KEEP, (i & 1) ? 0u : 1u, (i & 2) ? 1u : 0u);
            break;
        }
        default: break;
        }
        break;
    case E_APPLY:
        if (e->sel && g_pending >= 0 && g_pending < g_nmodes)
            set_mode(g_modes[g_pending][0], g_modes[g_pending][1], KEEP, KEEP, KEEP);
        break;
    default: break;
    }
    refresh_display();
}

static void draw_all(void) { draw_all_impl(); wb_present(g_w, g_h); }

int main(void) {
    const char title[] = "Desktop Settings";
    long win = syscall(FX_SYS_WIN_CREATE, title, (long)strlen(title), (long)WIN_W_DEF, (long)(WIN_H_DEF + TITLEBAR_H));
    if (win < 0) { printf("[settings] cannot create window\n"); return 1; }

    if (syscall(FX_SYS_WIN_GET_RECT, win, &g_rect) < 0) return 1;
    wb_init(win);
    fxui_init();
    if (g_rect.w && g_rect.h) { g_w = (int)g_rect.w; g_h = (int)g_rect.h; }
    if (syscall(FX_SYS_GET_FRAMEBUFFER, &g_fb) < 0 || g_fb.mode != 1 || g_fb.bpp != 32) {
        printf("[settings] need a 32-bit linear framebuffer\n");
        return 1;
    }

    set_palette(false);
    load_icon(&g_icon_themes,  "/UI/Themes.png",  "/UI/themes.png");
    load_icon(&g_icon_display, "/UI/Display.png", "/UI/display.png");
    refresh_theme();
    refresh_display();
    refresh_modes();

    bool prev_lmb = false;
    int32_t last_x = g_rect.x, last_y = g_rect.y;
    uint32_t last_gen = g_rect.redraw_gen, last_disp_gen = g_di_ok ? g_di.generation : 0;
    int tick = 0;
    layout();
    draw_all();

    for (;;) {
        if (syscall(FX_SYS_WIN_GET_RECT, win, &g_rect) < 0) break;                 /* window closed */
        if (!g_rect.w || !g_rect.h) { last_gen = 0xFFFFFFFFu; usleep(30000); continue; }   /* minimized: do not touch the shared surface */
        bool dirty = false;

        fx_display_t di;
        if (syscall(FX_SYS_DISPLAY_GET, &di) == 0 && di.generation != last_disp_gen) {
            last_disp_gen = di.generation;                                          /* resolution / rotation changed */
            g_fb.width = di.width; g_fb.height = di.height;
            refresh_display();
            refresh_modes();
            dirty = true;
        }
        if ((int)g_rect.w != g_w || (int)g_rect.h != g_h) {                         /* window was resized */
            if (g_rect.w && g_rect.h) { g_w = (int)g_rect.w; g_h = (int)g_rect.h; }
            dirty = true;
        }
        if (g_rect.x != last_x || g_rect.y != last_y || g_rect.redraw_gen != last_gen) {
            last_x = g_rect.x; last_y = g_rect.y; last_gen = g_rect.redraw_gen;
            dirty = true;                                                           /* moved or covered: repaint */
        }
        if (++tick % 50 == 0) {                                                     /* theme changed by someone else? */
            uint32_t before = g_th.current;
            refresh_theme();
            if (g_th.current != before) dirty = true;
        }

        for (int n = 0; n < 8; n++) {                                               /* keyboard is not used here */
            char ch = 0;
            if (syscall(FX_SYS_KBD_READ_CHAR, &ch) != 1) break;
        }

        fx_input_t in;
        if (syscall(FX_SYS_INPUT_POLL, &in) == 0) {
            int lx = in.x - g_rect.x, ly = in.y - g_rect.y;
            bool inside = lx >= 0 && ly >= 0 && lx < g_w && ly < g_h;
            bool lmb = (in.buttons & 1) != 0;

            layout();
            int h = inside ? hit_test(lx, ly) : -1;
            if (h != g_hover) { g_hover = h; dirty = true; }

            if (lmb && !prev_lmb && h >= 0) {
                activate(&g_el[h]);
                g_hover = -1;
                dirty = true;
            }
            prev_lmb = lmb;
        }

        if (dirty) {
            layout();
            draw_all();
        }
        usleep(10000);
    }
    return 0;
}
