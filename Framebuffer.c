/* Fexox OS Project, EULA GPLv2 */
 


#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "Framebuffer.h"
#include "FexoxDriverDisplay.h"
#include "jpeg.h"
#include "png.h"
#include "debug_out.h"
#include "AcpiControl.h"
#include "Resources/fxapp.h"
#include "USBHID.h"

 


extern void *kmalloc(uint64_t size);
extern void  kfree(void *ptr);

 

extern size_t strlcpy(char *dst, const char *src, size_t n);
extern char  *strncat(char *dst, const char *src, size_t n);
extern size_t strlen(const char *s);
extern int    strcmp(const char *a, const char *b);
extern char  *strrchr(const char *s, int c);

 

#define DIRECT_MAP_OFFSET 0xFFFF880000000000ULL

 
extern void *memset(void *dst, int c, size_t n);
extern void *memcpy(void *dst, const void *src, size_t n);

 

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

 


typedef struct {
    int      mode;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint8_t  bpp;
    uint8_t  bytes_pp;

     





    uint32_t native_width;
    uint32_t native_height;

    uint8_t *front;
    uint8_t *back;
    uint64_t phys_addr;    

    uint8_t  r_shift;
    uint8_t  g_shift;
    uint8_t  b_shift;
} fb_state_t;

static fb_state_t g_fb;

static uint8_t mask_to_shift(uint32_t mask) {
    if (!mask) return 0;
    uint8_t s = 0;
    while ((mask & 1) == 0) { mask >>= 1; s++; }
    return s;
}

static inline uint32_t rgb_to_native(fb_color_t c) {
    uint8_t r = (c >> 16) & 0xFF;
    uint8_t g = (c >>  8) & 0xFF;
    uint8_t b = (c      ) & 0xFF;
    return ((uint32_t)r << g_fb.r_shift) |
           ((uint32_t)g << g_fb.g_shift) |
           ((uint32_t)b << g_fb.b_shift);
}

static inline uint8_t *draw_buf(void) {
    return g_fb.back ? g_fb.back : g_fb.front;
}

 


int fb_init(const fb_info_t *info) {
    for (int i = 0; i < (int)sizeof(fb_state_t); i++)
        ((uint8_t *)&g_fb)[i] = 0;

    if (!info || info->mode == FB_MODE_VGA || info->mode == FB_MODE_NONE) {
        g_fb.mode = FB_MODE_VGA;
        DBG_MSG("FB", "VGA text mode fallback");
        return FB_MODE_VGA;
    }

    if (info->mode == FB_MODE_LINEAR && info->phys_addr && info->width && info->height) {
        g_fb.mode      = FB_MODE_LINEAR;
        g_fb.width     = info->width;
        g_fb.height    = info->height;
        g_fb.native_width  = info->width;
        g_fb.native_height = info->height;
        g_fb.pitch     = info->pitch  ? info->pitch  : info->width * (info->bpp / 8);
        g_fb.bpp       = info->bpp    ? info->bpp    : 32;
        g_fb.bytes_pp  = g_fb.bpp / 8;

        g_fb.front      = (uint8_t *)(uintptr_t)(info->phys_addr + DIRECT_MAP_OFFSET);
        g_fb.phys_addr  = info->phys_addr;
        (void)fdd_init(info, g_fb.front);      /* FexoxDriverDisplay: physical side */

        if (info->red_mask || info->green_mask || info->blue_mask) {
            g_fb.r_shift = mask_to_shift(info->red_mask);
            g_fb.g_shift = mask_to_shift(info->green_mask);
            g_fb.b_shift = mask_to_shift(info->blue_mask);
        } else {
            g_fb.r_shift = 16;
            g_fb.g_shift = 8;
            g_fb.b_shift = 0;
        }

        DBG_MSG("FB", "linear framebuffer init");
        DBG_VAL("FB", "width",  g_fb.width);
        DBG_VAL("FB", "height", g_fb.height);
        DBG_VAL("FB", "pitch",  g_fb.pitch);
        DBG_VAL("FB", "front",  (uint64_t)(uintptr_t)g_fb.front);

        return FB_MODE_LINEAR;
    }

    g_fb.mode = FB_MODE_VGA;
    return FB_MODE_VGA;
}

int      fb_get_mode(void)   { return g_fb.mode; }
uint32_t fb_width(void)      { return g_fb.width; }
uint32_t fb_height(void)     { return g_fb.height; }

 



uint64_t fb_phys_addr(void)  { return (g_fb.mode == FB_MODE_LINEAR) ? g_fb.phys_addr : 0; }
void *fb_front_ptr(void) { return g_fb.front; }

uint32_t fb_pitch(void)      { return (g_fb.mode == FB_MODE_LINEAR) ? g_fb.pitch     : 0; }
uint8_t  fb_bpp(void)        { return (g_fb.mode == FB_MODE_LINEAR) ? g_fb.bpp       : 0; }

 







void fb_get_channel_shifts(uint8_t *r_shift, uint8_t *g_shift, uint8_t *b_shift) {
    if (r_shift) *r_shift = g_fb.r_shift;
    if (g_shift) *g_shift = g_fb.g_shift;
    if (b_shift) *b_shift = g_fb.b_shift;
}

 


int fb_enable_double_buffer(void) {
    if (g_fb.mode != FB_MODE_LINEAR) return -1;
    if (g_fb.back) return 0;

    /* FexoxDriverDisplay: the back buffer is the LOGICAL surface; pitch is fixed for the whole run
       (a pointer already given to a user process stays valid when the resolution changes). */
    uint8_t *fdd_surf = fdd_alloc_surface();
    if (fdd_surf) {
        g_fb.back   = fdd_surf;
        g_fb.pitch  = fdd_surface_pitch();
        g_fb.width  = fdd_logical_w();
        g_fb.height = fdd_logical_h();
        DBG_MSG("FB", "double-buffer enabled (FDD logical surface)");
        return 0;
    }

    uint64_t size = (uint64_t)g_fb.pitch * g_fb.height;
    g_fb.back = (uint8_t *)kmalloc(size);
    if (!g_fb.back) { DBG_MSG("FB", "double-buffer: kmalloc failed"); return -1; }

     


    memset(g_fb.back, 0, size);
    DBG_MSG("FB", "double-buffer enabled");
    return 0;
}

void fb_disable_double_buffer(void) {
    if (g_fb.back && g_fb.back != fdd_surface()) { kfree(g_fb.back); g_fb.back = 0; }
}

 













static void memcpy_nt(void *dst, const void *src, size_t n) {
    uint64_t       *d = (uint64_t *)dst;
    const uint64_t *s = (const uint64_t *)src;
    size_t count = n / 8;

    for (size_t i = 0; i < count; i++) {
        __asm__ volatile (
            "movnti %1, %0"
            : "=m"(d[i])
            : "r"(s[i])
            :
        );
    }

     
    __asm__ volatile ("sfence" ::: "memory");

     
    size_t tail = n & 7u;
    if (tail) {
        uint8_t       *db = (uint8_t *)(d + count);
        const uint8_t *sb = (const uint8_t *)(s + count);
        for (size_t i = 0; i < tail; i++) db[i] = sb[i];
    }
}

void fb_refresh_screen(void) {
    if (fdd_active()) { fdd_invalidate(); fdd_present(); return; }
    fb_flip();
}

void fb_flip(void) {
    if (fdd_active()) { fdd_present(); return; }
    if (!g_fb.back || !g_fb.front) return;
     


    memcpy_nt(g_fb.front, g_fb.back, (size_t)g_fb.pitch * g_fb.height);
}

 















static bool fb_apply_virtual_resolution(uint32_t w, uint32_t h) {
    if (g_fb.mode != FB_MODE_LINEAR) return false;
    if (!w || !h) return false;
    if (fdd_active()) {            /* real run-time mode switch through FexoxDriverDisplay */
        if (fdd_set_mode(w, h, fdd_rotation(), fdd_filter(), fdd_fit()) != 0) return false;
        g_fb.width  = fdd_logical_w();
        g_fb.height = fdd_logical_h();
        return true;
    }
    if (w > g_fb.native_width)  w = g_fb.native_width;
    if (h > g_fb.native_height) h = g_fb.native_height;

     



    g_fb.width  = g_fb.native_width;
    g_fb.height = g_fb.native_height;
    fb_clear(FB_BLACK);
    fb_flip();

    g_fb.width  = w;
    g_fb.height = h;
    return true;
}

 


















void fb_flip_rect(int32_t x, int32_t y, uint32_t w, uint32_t h) {
    if (fdd_active()) { fdd_present_rect(x, y, w, h); return; }
    if (!g_fb.back || !g_fb.front) return;
    if (w == 0 || h == 0) return;

    if (x < 0) { if ((uint32_t)(-x) >= w) return; w += (uint32_t)x; x = 0; }
    if (y < 0) { if ((uint32_t)(-y) >= h) return; h += (uint32_t)y; y = 0; }
    if ((uint32_t)x >= g_fb.width || (uint32_t)y >= g_fb.height) return;
    if ((uint64_t)x + w > g_fb.width)  w = g_fb.width  - (uint32_t)x;
    if ((uint64_t)y + h > g_fb.height) h = g_fb.height - (uint32_t)y;

    size_t row_bytes = (size_t)w * g_fb.bytes_pp;
    for (uint32_t row = 0; row < h; row++) {
        uint8_t *dst = (uint8_t *)g_fb.front + (uint64_t)(y + row) * g_fb.pitch + (uint64_t)x * g_fb.bytes_pp;
        uint8_t *src = (uint8_t *)g_fb.back  + (uint64_t)(y + row) * g_fb.pitch + (uint64_t)x * g_fb.bytes_pp;
        memcpy_nt(dst, src, row_bytes);
    }
}

void *fb_back_ptr(void) { return g_fb.back; }

 



void ui_flip_userspace_windows(void);

 



void fb_put_pixel(int32_t x, int32_t y, fb_color_t color) {
    if (g_fb.mode != FB_MODE_LINEAR) return;
    if ((uint32_t)x >= g_fb.width || (uint32_t)y >= g_fb.height) return;

    uint32_t native = rgb_to_native(color);
    uint8_t *dst = draw_buf() + (uint64_t)y * g_fb.pitch + (uint64_t)x * g_fb.bytes_pp;

    switch (g_fb.bytes_pp) {
        case 4: dst[3] = (uint8_t)(native >> 24);  
        case 3: dst[2] = (uint8_t)(native >> 16);  
        case 2: dst[1] = (uint8_t)(native >>  8);  
        case 1: dst[0] = (uint8_t)(native      ); break;
    }
}

fb_color_t fb_get_pixel(int32_t x, int32_t y) {
    if (g_fb.mode != FB_MODE_LINEAR) return 0;
    if ((uint32_t)x >= g_fb.width || (uint32_t)y >= g_fb.height) return 0;

    const uint8_t *src = draw_buf() + (uint64_t)y * g_fb.pitch + (uint64_t)x * g_fb.bytes_pp;
    uint32_t native = 0;
    switch (g_fb.bytes_pp) {
        case 4: native |= (uint32_t)src[3] << 24;  
        case 3: native |= (uint32_t)src[2] << 16;  
        case 2: native |= (uint32_t)src[1] <<  8;  
        case 1: native |= (uint32_t)src[0];       break;
    }
    uint8_t r = (uint8_t)((native >> g_fb.r_shift) & 0xFF);
    uint8_t g = (uint8_t)((native >> g_fb.g_shift) & 0xFF);
    uint8_t b = (uint8_t)((native >> g_fb.b_shift) & 0xFF);
    return ((fb_color_t)r << 16) | ((fb_color_t)g << 8) | b;
}

void fb_hline(int32_t x, int32_t y, uint32_t len, fb_color_t color) {
    if (g_fb.mode != FB_MODE_LINEAR) return;
    if ((uint32_t)y >= g_fb.height) return;
    if (x < 0) { if ((uint32_t)(-x) >= len) return; len += x; x = 0; }
    if ((uint32_t)x + len > g_fb.width) len = g_fb.width - (uint32_t)x;
    if (!len) return;

    uint32_t native = rgb_to_native(color);
    uint8_t *row = draw_buf() + (uint64_t)y * g_fb.pitch + (uint64_t)x * g_fb.bytes_pp;

    if (g_fb.bytes_pp == 4) {
        uint32_t *p = (uint32_t *)row;
        for (uint32_t i = 0; i < len; i++) p[i] = native;
    } else {
        for (uint32_t i = 0; i < len; i++) {
            uint8_t *p = row + i * g_fb.bytes_pp;
            switch (g_fb.bytes_pp) {
                case 3: p[2] = (uint8_t)(native >> 16);  
                case 2: p[1] = (uint8_t)(native >>  8);  
                case 1: p[0] = (uint8_t)(native      ); break;
            }
        }
    }
}

void fb_vline(int32_t x, int32_t y, uint32_t len, fb_color_t color) {
    if (g_fb.mode != FB_MODE_LINEAR) return;
    if ((uint32_t)x >= g_fb.width) return;
    if (y < 0) { if ((uint32_t)(-y) >= len) return; len += y; y = 0; }
    if ((uint32_t)y + len > g_fb.height) len = g_fb.height - (uint32_t)y;
    for (uint32_t i = 0; i < len; i++)
        fb_put_pixel(x, (int32_t)((uint32_t)y + i), color);
}

void fb_fill_rect(int32_t x, int32_t y, uint32_t w, uint32_t h, fb_color_t color) {
    if (g_fb.mode != FB_MODE_LINEAR) return;
    if (x < 0) { if ((uint32_t)(-x) >= w) return; w += x; x = 0; }
    if (y < 0) { if ((uint32_t)(-y) >= h) return; h += y; y = 0; }
    if ((uint32_t)x >= g_fb.width || (uint32_t)y >= g_fb.height) return;
    if ((uint32_t)x + w > g_fb.width)  w = g_fb.width  - (uint32_t)x;
    if ((uint32_t)y + h > g_fb.height) h = g_fb.height - (uint32_t)y;
    if (!w || !h) return;

    for (uint32_t row = 0; row < h; row++)
        fb_hline(x, (int32_t)((uint32_t)y + row), w, color);
}

void fb_draw_rect(int32_t x, int32_t y, uint32_t w, uint32_t h,
                  fb_color_t color, uint32_t t) {
    if (!t) t = 1;
    fb_fill_rect(x,                  y,                  w, t, color);
    fb_fill_rect(x,                  y + (int32_t)(h-t), w, t, color);
    fb_fill_rect(x,                  y,                  t, h, color);
    fb_fill_rect(x + (int32_t)(w-t), y,                  t, h, color);
}

void fb_clear(fb_color_t color) {
    fb_fill_rect(0, 0, g_fb.width, g_fb.height, color);
}

void fb_blit(int32_t dx, int32_t dy, int32_t sx, int32_t sy, uint32_t w, uint32_t h) {
    if (g_fb.mode != FB_MODE_LINEAR) return;
    uint8_t *buf = draw_buf();
    for (uint32_t row = 0; row < h; row++) {
        int32_t sr = (int32_t)((uint32_t)sy + row);
        int32_t dr = (int32_t)((uint32_t)dy + row);
        if ((uint32_t)sr >= g_fb.height || (uint32_t)dr >= g_fb.height) continue;
        uint8_t *sp = buf + (uint64_t)(uint32_t)sr * g_fb.pitch + (uint64_t)(uint32_t)sx * g_fb.bytes_pp;
        uint8_t *dp = buf + (uint64_t)(uint32_t)dr * g_fb.pitch + (uint64_t)(uint32_t)dx * g_fb.bytes_pp;
        uint64_t nbytes = (uint64_t)w * g_fb.bytes_pp;
        extern void *memmove(void *, const void *, size_t);
        memmove(dp, sp, (size_t)nbytes);
    }
}

void fb_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, fb_color_t color) {
    int32_t dx =  (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int32_t dy = -((y1 > y0) ? (y1 - y0) : (y0 - y1));
    int32_t sx = (x0 < x1) ? 1 : -1;
    int32_t sy = (y0 < y1) ? 1 : -1;
    int32_t err = dx + dy;

    while (1) {
        fb_put_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int32_t e2 = err * 2;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

 


void fb_draw_char(int32_t x, int32_t y, char c, fb_color_t fg, fb_color_t bg) {
    if (g_fb.mode != FB_MODE_LINEAR) return;

    uint8_t idx = (uint8_t)c;
    if (idx < 0x20 || idx > 0x7F) idx = '?';
    const uint8_t *glyph = g_font8x16[idx - 0x20];

    bool transparent = (bg == FB_TRANSPARENT_BG);

    for (int row = 0; row < FB_FONT_H; row++) {
        uint8_t bits = glyph[row];
        for (int col = 0; col < FB_FONT_W; col++) {
            bool set = (bits >> (7 - col)) & 1;
            if (set)
                fb_put_pixel(x + col, y + row, fg);
            else if (!transparent)
                fb_put_pixel(x + col, y + row, bg);
        }
    }
}

int32_t fb_draw_string(int32_t x, int32_t y, const char *str,
                       fb_color_t fg, fb_color_t bg) {
    while (*str) {
        fb_draw_char(x, y, *str, fg, bg);
        x += FB_FONT_W;
        str++;
    }
    return x;
}

 


typedef struct {
    uint32_t   ox, oy;
    uint32_t   ow, oh;
    uint32_t   cols;
    uint32_t   rows;
    uint32_t   cur_col;
    uint32_t   cur_row;
    fb_color_t fg, bg;
} fbcon_t;

static fbcon_t g_con;

void fbcon_init(uint32_t x, uint32_t y, uint32_t w, uint32_t h,
                fb_color_t fg, fb_color_t bg) {
    g_con.ox      = x;
    g_con.oy      = y;
    g_con.ow      = w;
    g_con.oh      = h;
    g_con.cols    = w / FB_FONT_W;
    g_con.rows    = h / FB_FONT_H;
    g_con.cur_col = 0;
    g_con.cur_row = 0;
    g_con.fg      = fg;
    g_con.bg      = bg;

    if (g_fb.mode == FB_MODE_LINEAR)
        fb_fill_rect((int32_t)x, (int32_t)y, w, h, bg);
}

void fbcon_set_colors(fb_color_t fg, fb_color_t bg) {
    g_con.fg = fg;
    g_con.bg = bg;
}

void fbcon_clear(void) {
    if (g_fb.mode == FB_MODE_LINEAR)
        fb_fill_rect((int32_t)g_con.ox, (int32_t)g_con.oy,
                     g_con.ow, g_con.oh, g_con.bg);
    g_con.cur_col = 0;
    g_con.cur_row = 0;
}

static void fbcon_scroll(void) {
    if (g_fb.mode != FB_MODE_LINEAR) return;
    fb_blit((int32_t)g_con.ox,
            (int32_t)g_con.oy,
            (int32_t)g_con.ox,
            (int32_t)(g_con.oy + FB_FONT_H),
            g_con.ow,
            g_con.oh - (uint32_t)FB_FONT_H);
    fb_fill_rect((int32_t)g_con.ox,
                 (int32_t)(g_con.oy + g_con.oh - (uint32_t)FB_FONT_H),
                 g_con.ow, (uint32_t)FB_FONT_H, g_con.bg);
}

void fbcon_putc(char c) {
    if (g_fb.mode == FB_MODE_VGA) {
        dbg_putc(c);
        return;
    }

    if (c == '\r') { g_con.cur_col = 0; return; }

    if (c == '\n') {
        g_con.cur_col = 0;
        g_con.cur_row++;
        if (g_con.cur_row >= g_con.rows) {
            fbcon_scroll();
            g_con.cur_row = g_con.rows - 1;
        }
        return;
    }

    if (c == '\b') {
        if (g_con.cur_col > 0) {
            g_con.cur_col--;
            fb_fill_rect(
                (int32_t)(g_con.ox + g_con.cur_col * FB_FONT_W),
                (int32_t)(g_con.oy + g_con.cur_row * FB_FONT_H),
                FB_FONT_W, FB_FONT_H, g_con.bg);
        }
        return;
    }

    fb_draw_char(
        (int32_t)(g_con.ox + g_con.cur_col * FB_FONT_W),
        (int32_t)(g_con.oy + g_con.cur_row * FB_FONT_H),
        c, g_con.fg, g_con.bg);

    g_con.cur_col++;
    if (g_con.cur_col >= g_con.cols) {
        g_con.cur_col = 0;
        g_con.cur_row++;
        if (g_con.cur_row >= g_con.rows) {
            fbcon_scroll();
            g_con.cur_row = g_con.rows - 1;
        }
    }
}

void fbcon_puts(const char *str) {
    while (*str) fbcon_putc(*str++);
}

 



 
static inline uint8_t cmos_read(uint8_t reg) {
    dbg_outb(0x70, reg);
    for (volatile int i = 0; i < 64; i++) (void)dbg_inb(0x80);
    return dbg_inb(0x71);
}

static inline int bcd_to_bin(uint8_t v) {
    return (v & 0x0F) + ((v >> 4) * 10);
}

/* Minutes added to the RTC value.  0 = show exactly what the BIOS/UEFI clock says (the usual case:
   the RTC holds local time).  Only needed when the RTC is kept in UTC (QEMU default, Linux dual boot):
   put e.g. "3" or "+5:30" or "-4" into /etc/timezone.cfg. */
static int g_tz_min = 0;

static void rtc_get_msk(int *out_h, int *out_m, int *out_s) {
     






    uint8_t ss, mm, hh, ss2, mm2, hh2;
    int guard;
    do {
        guard = 1000000;
        while ((cmos_read(0x0A) & 0x80) && guard-- > 0) ;
        ss = cmos_read(0x00);
        mm = cmos_read(0x02);
        hh = cmos_read(0x04);

        guard = 1000000;
        while ((cmos_read(0x0A) & 0x80) && guard-- > 0) ;
        ss2 = cmos_read(0x00);
        mm2 = cmos_read(0x02);
        hh2 = cmos_read(0x04);
    } while (ss != ss2 || mm != mm2 || hh != hh2);

    uint8_t sb = cmos_read(0x0B);

    bool pm = false;
    if (!(sb & 0x02)) {                       /* 12-hour mode: bit 7 of the hour is PM, take it off first */
        pm = (hh & 0x80) != 0;
        hh &= 0x7F;
    }
    if (!(sb & 0x04)) {                       /* BCD */
        ss = (uint8_t)bcd_to_bin(ss);
        mm = (uint8_t)bcd_to_bin(mm);
        hh = (uint8_t)bcd_to_bin(hh);
    }
    if (!(sb & 0x02)) {
        if (pm && hh != 12) hh += 12;
        else if (!pm && hh == 12) hh = 0;
    }

    int tot = ((int)hh * 60 + (int)mm + g_tz_min) % 1440;
    if (tot < 0) tot += 1440;

    *out_h = tot / 60;
    *out_m = tot % 60;
    *out_s = (int)ss;
}

static void fb_draw_digit2(int32_t x, int32_t y, int val,
                            fb_color_t fg, fb_color_t bg) {
    char buf[3];
    buf[0] = (char)('0' + (val / 10) % 10);
    buf[1] = (char)('0' + val % 10);
    buf[2] = '\0';
    fb_draw_string(x, y, buf, fg, bg);
}

 

#define TASKBAR_H            46u
 


static fb_color_t TASKBAR_BG = 0xE3E4E9U;

 



#define MENU_BTN_X      0    
#define TB_PIN_COUNT    2
#define TB_PIN_SLOT_W   56u
#define TB_PIN_AREA_W   (TB_PIN_COUNT * TB_PIN_SLOT_W)
#define MENU_BTN_W      68u            /* start image hit area */
#define MENU_BTN_H      TASKBAR_H
#define MENU_BTN_RADIUS  16    
 
static fb_color_t MENU_BTN_BG = 0xFF9F40U;
#define MENU_BTN_FG     0x202020U
#define WALLPAPER_COLOR 0x6C9FCEU
static fb_color_t CLOCK_FG = 0x1B1C20U;
#define CLOCK_BG        TASKBAR_BG

 











typedef struct {
    const char *name;
    const char *wallpaper_file;
    fb_color_t  taskbar_bg, menu_btn_bg, app_btn_bg, win_titlebar_bg;
    fb_color_t  fg;                              /* text on the taskbar */
    fb_color_t  popup_bg, popup_border, item_bg, item_hover, item_fg;   /* start menu */
} ui_theme_t;

#define UI_THEME_FEXOX   0
#define UI_THEME_COSMIC  1
#define UI_THEME_COUNT   2

static const ui_theme_t g_themes[UI_THEME_COUNT] = {
    /* name           wallpaper              taskbar    menu_btn   app_btn    title bar  text       popup      border     item       hover      item text */
    { "Fexox",       "WallpaperLight.png", 0xE3E4E9U, 0xD9DADFU, 0xD3D5DCU, 0x2B2D33U, 0x1B1C20U, 0xEDEEF2U, 0xB4B7C0U, 0xFFFFFFU, 0xD3DBEBU, 0x202020U },
    { "Cosmic-Dark", "Space.jpg",            0x181A20U, 0x23262EU, 0x2A2D37U, 0x1E2026U, 0xE8EAF0U, 0x20232BU, 0x3A3E4AU, 0x2A2D37U, 0x3A4052U, 0xE8EAF0U },
};

static int g_theme_idx = UI_THEME_FEXOX;
static void apply_theme(int idx);    

 










#define MENU_POPUP_W        190u
#define MENU_POPUP_H         98u
#define MENU_POPUP_GAP        0    
static fb_color_t MENU_POPUP_BG = 0xEDEEF2U;    
static fb_color_t MENU_POPUP_BORDER = 0xB4B7C0U;    
#define MENU_ITEM_W          (MENU_POPUP_W - 20u)
#define MENU_ITEM_H           36u
#define MENU_ITEM_GAP          8
static fb_color_t MENU_ITEM_BG = 0xFFFFFFU;   
static fb_color_t MENU_ITEM_BG_HOVER = 0xD3DBEBU;   
static fb_color_t MENU_ITEM_FG = 0x202020U;

static bool       g_menu_open  = false;
static int        g_menu_hover = -1;       
static uint8_t    g_prev_buttons = 0;
static fb_color_t *g_menu_saved_bg = NULL;

static void ui_system_shutdown(void);
static void ui_system_reboot(void);

 












#define FXAPP_ICON_W          48u
#define FXAPP_ICON_H          48u
#define FXAPP_ICON_MARGIN     16    
#define FXAPP_ICON_HALO_PAD    6    
#define FXAPP_ICON_HALO_COLOR  0x9B59B6U    
#define FXAPP_ICON_HALO_ALPHA  90U          

#define FXAPP_ICON_FILE_MAXSZ  (1024u * 1024u)

#define FXAPP_WIN_CLOSE_SZ     20u     
#define FXAPP_WIN_W           420u     

#define FXAPP_WIN_H           360u     
 



static png_image_t g_fxapp_icon_img;               
static int          g_fxapp_icon_loaded  = 0;
static png_image_t g_fxapp_close_img;              
static int          g_fxapp_close_loaded = 0;
static png_image_t g_fxapp_expand_img;              
static int          g_fxapp_expand_loaded = 0;
static png_image_t g_fxapp_minimize_img;            
static int          g_fxapp_minimize_loaded = 0;

static char g_fxapp_title[FXAPP_NAME_MAX] = "My Computer";
static char g_fxapp_icon_rel[FXAPP_ICON_MAX] = "MyPC.png";

static fb_color_t *g_fxapp_icon_clean_bg = NULL;    
static bool         g_fxapp_icon_hover = false;

 



static int g_fxapp_win_id = -1;  

 





static int g_theme_win_id = -1;  
static void theme_win_draw(int win_id);

 






static png_image_t g_calc_icon_img;                 
static int          g_calc_icon_loaded = 0;
static char g_calc_title[FXAPP_NAME_MAX] = "Calculator";
static char g_calc_icon_rel[FXAPP_ICON_MAX] = "calc.png";
static char g_calc_elf_path[FXAPP_PATH_MAX] = "/APPS/calc.elf";   




static fb_color_t *g_calc_icon_clean_bg = NULL;
static bool         g_calc_icon_hover = false;
static int32_t      g_calc_running_tid = -1;   
extern bool sched_task_alive(uint32_t tid);    

 




static png_image_t g_syslogs_icon_img;              
static int          g_syslogs_icon_loaded = 0;
static char g_syslogs_title[FXAPP_NAME_MAX] = "System Logs";
static char g_syslogs_icon_rel[FXAPP_ICON_MAX] = "SysLogs.png";
static char g_syslogs_elf_path[FXAPP_PATH_MAX] = "/APPS/syslogs.elf";   

static fb_color_t *g_syslogs_icon_clean_bg = NULL;
static bool         g_syslogs_icon_hover = false;
static int32_t      g_syslogs_running_tid = -1;   

 





static png_image_t g_browser_icon_img;              
static int          g_browser_icon_loaded = 0;
static char g_browser_title[FXAPP_NAME_MAX] = "Browser";
static char g_browser_icon_rel[FXAPP_ICON_MAX] = "Browser.png";
static char g_browser_elf_path[FXAPP_PATH_MAX] = "/APPS/browser.elf";   

static fb_color_t *g_browser_icon_clean_bg = NULL;
static bool         g_browser_icon_hover = false;
static int32_t      g_browser_running_tid = -1;   

                                                                                    
static png_image_t g_musl_icon_img;
static int          g_musl_icon_loaded = 0;
static char g_musl_title[FXAPP_NAME_MAX] = "Musl Test";
static char g_musl_icon_rel[FXAPP_ICON_MAX] = "libcmuslstart.png";
static char g_musl_elf_path[FXAPP_PATH_MAX] = "/APPS/musltest.elf";
static fb_color_t *g_musl_icon_clean_bg = NULL;
static bool         g_musl_icon_hover = false;
static int32_t      g_musl_running_tid = -1;

static void di_pos(int idx, int32_t *x, int32_t *y);
#define DI_BASE_COUNT 5                 /* My Computer, Calculator, SysLogs, Browser, MuslTest */
#define DI_EXTRA_MAX  27                /* extra apps found in /APPS, g_dx_static or created as shortcuts */
#define DI_MAX        (DI_BASE_COUNT + DI_EXTRA_MAX)
static int g_di_n = DI_BASE_COUNT;      /* icons actually on the desktop */
static bool g_di_hidden[DI_MAX];        /* "Delete icon": slot kept (stable order), not drawn / not clickable */
extern void ui_cursor_set_shape(int shape);   /* ui_extra.c: 0 = arrow, 1 = resize.png */
static void browser_capture_icon_bg(void);
static void icon_rect(int32_t *ix, int32_t *iy);
static void calc_icon_rect(int32_t *ix, int32_t *iy);
static void syslogs_icon_rect(int32_t *ix, int32_t *iy);
static void browser_icon_rect(int32_t *ix, int32_t *iy);
static void musl_icon_rect(int32_t *ix, int32_t *iy);
static void fxapp_ensure_assets_loaded(void);
static void fxapp_capture_icon_bg(void);
static void fxapp_draw_icon(bool hovered);
static void calc_capture_icon_bg(void);
static void calc_draw_icon(bool hovered);
static void syslogs_capture_icon_bg(void);
static void syslogs_draw_icon(bool hovered);
static void browser_draw_icon(bool hovered);
static void musl_capture_icon_bg(void);
static void musl_draw_icon(bool hovered);

 






#define UI_MAX_WINDOWS        8u

#define UI_WIN_TITLEBAR_H     28u
#define UI_WIN_CLOSE_SZ       20u
#define UI_WIN_EXPAND_SZ      20u
#define UI_WIN_MIN_SZ         20u
#define UI_WIN_BTN_GAP         4u
/* window resize by dragging an edge / corner */
#define UI_WIN_RESIZE_GRAB     5     /* grab zone width, px, inside the window border */
#define UI_WIN_MIN_W         160u    /* fits the 3 titlebar buttons */
#define UI_WIN_MIN_H         (UI_WIN_TITLEBAR_H + 48u)
#define UI_RS_L 1u
#define UI_RS_R 2u
#define UI_RS_T 4u
#define UI_RS_B 8u    
 
static fb_color_t UI_WIN_TITLEBAR_BG = 0x2B2D33U;
#define UI_WIN_TITLEBAR_FG    FB_WHITE
#define UI_WIN_BODY_BG        FB_WHITE
#define UI_WIN_BORDER         0x404040U

 

#define TASKBAR_APP_BTN_GAP        8u     

#define TASKBAR_APP_BTN_W         150u    
#define TASKBAR_APP_BTN_H         (MENU_BTN_H)
 

static fb_color_t TASKBAR_APP_BTN_BG = 0xD3D5DCU;
static fb_color_t TASKBAR_APP_BTN_FG = 0x1B1C20U;
#define TASKBAR_APP_BTN_TEXT_PAD   8

typedef struct {
    bool     used;           
    bool     open;           
    char     title[UI_WIN_TITLE_MAX];
    uint32_t w, h;            
    int32_t  x, y;
    int32_t  owner_pid;       

    uint8_t    *saved_bg;     
    uint8_t    *content_bak;  





    bool        dragging;
    bool        resizing;                 /* edge drag in progress */
    uint8_t     rs_edge;                  /* UI_RS_* mask of the grabbed edge(s) */
    int32_t     rs_mx, rs_my;             /* mouse position at grab */
    int32_t     rs_x, rs_y;               /* window rect at grab */
    uint32_t    rs_w, rs_h;
    int32_t     drag_off_x, drag_off_y;

    bool        minimized;    


    bool        maximized;    

    int32_t     rest_x, rest_y;
    uint32_t    rest_w, rest_h;

     








    uint32_t    redraw_gen;
    bool        ub_on;                    /* compositor: the app draws into its own buffer (see ui_win_ub_*) */
} ui_window_t;

static ui_window_t g_windows[UI_MAX_WINDOWS];

 









static int g_focus_win = -1;

static void ui_focus_set(int id) {
    if (id == g_focus_win) return;
    DBG_VAL("FOCUS", "focus win id (0xFFFF.. = none)", (uint64_t)(int64_t)id);    
    g_focus_win = id;
    usb_hid_kbd_flush();    
}

 

static void ui_focus_release(int id) {
    if (g_focus_win != id) return;
    int next = -1;
    for (int i = (int)UI_MAX_WINDOWS - 1; i >= 0; i--) {
        if (i == id) continue;
        const ui_window_t *w = &g_windows[i];
        if (!w->used || !w->open || w->minimized) continue;
        next = i; break;
    }
    g_focus_win = next;
    usb_hid_kbd_flush();
}

 
int ui_kbd_dbg_focus(int32_t *owner, int *minimized) {
    if (owner) *owner = -99;
    if (minimized) *minimized = 0;
    if (g_focus_win < 0 || g_focus_win >= (int)UI_MAX_WINDOWS) return -1;
    const ui_window_t *w = &g_windows[g_focus_win];
    if (owner) *owner = (w->used && w->open) ? w->owner_pid : -98;
    if (minimized) *minimized = w->minimized;
    return g_focus_win;
}

 
bool ui_kbd_focus_owned_by(int32_t pid) {
    if (pid <= 0 || g_focus_win < 0 || g_focus_win >= (int)UI_MAX_WINDOWS) return false;
    const ui_window_t *w = &g_windows[g_focus_win];
    return w->used && w->open && !w->minimized && w->owner_pid == pid;
}

 



























void ui_flip_userspace_windows(void) {
    for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
        ui_window_t *win = &g_windows[i];
        if (!win->used || !win->open || win->minimized) continue;
        if (win->owner_pid < 0) continue;  
        fb_flip_rect(win->x, win->y, win->w, win->h);
    }
}

static void ui_win_draw(int id);
static void ui_win_save_bg(int id, int32_t wx, int32_t wy);
static void ui_win_restore_bg(int id, int32_t wx, int32_t wy);

/* ---------------------------------------------------------------------------------------------
 *  Ghost sweep.  User-space windows draw straight into the shared surface.  When the kernel moves,
 *  resizes, minimizes or closes such a window it puts the saved desktop back under the old rectangle,
 *  but an app that was interrupted in the middle of a frame (timer tick, or running on another CPU)
 *  finishes that frame afterwards - at the OLD position and size - and leaves a "ghost" nobody repaints.
 *  So the clean background of the old rectangle is kept for a few ticks and put back again, outside the
 *  window's present rectangle, once the app has noticed the new geometry.
 * --------------------------------------------------------------------------------------------- */
#define UI_GHOSTS 96
typedef struct { bool used; int win; int32_t x, y; uint32_t w, h; uint8_t *bg; uint8_t age; } ui_ghost_t;
static ui_ghost_t g_ghosts[UI_GHOSTS];

/* Takes over win->saved_bg (the clean background of the old rectangle); call right after ui_win_restore_bg(). */
static void ui_ghost_take(int id, int32_t ox, int32_t oy, uint32_t ow, uint32_t oh) {
    ui_window_t *win = &g_windows[id];
    if (win->owner_pid < 0 || win->ub_on) return;                 /* kernel windows are drawn by the kernel; buffer windows never write to the screen */
    bool covered = false;                                         /* is another window under the old rectangle? */
    for (int k = 0; k < (int)UI_MAX_WINDOWS; k++) {
        const ui_window_t *o = &g_windows[k];
        if (k == id || !o->used || !o->open || o->minimized) continue;
        if (ox < o->x + (int32_t)o->w && ox + (int32_t)ow > o->x && oy < o->y + (int32_t)o->h && oy + (int32_t)oh > o->y) { covered = true; break; }
    }
    for (int i = 0; i < UI_GHOSTS; i++) {
        if (g_ghosts[i].used) continue;
        g_ghosts[i].used = true; g_ghosts[i].win = id;
        g_ghosts[i].x = ox; g_ghosts[i].y = oy; g_ghosts[i].w = ow; g_ghosts[i].h = oh;
        g_ghosts[i].age = 0;
        if (covered && win->saved_bg) { g_ghosts[i].bg = win->saved_bg; win->saved_bg = NULL; }   /* needed to bring the other window back */
        else g_ghosts[i].bg = NULL;                                                              /* free desktop: the wallpaper cache is enough */
        return;
    }
}

static void ui_ghost_tick(void);

 



static void ui_win_btn_rects(const ui_window_t *win,
                             int32_t *close_x, int32_t *close_y,
                             int32_t *expand_x, int32_t *expand_y,
                             int32_t *min_x, int32_t *min_y) {
    int32_t wx = win->x, wy = win->y;
    *close_x  = wx + (int32_t)win->w - (int32_t)UI_WIN_CLOSE_SZ - 4;
    *close_y  = wy + (int32_t)((UI_WIN_TITLEBAR_H - UI_WIN_CLOSE_SZ) / 2u);

    *expand_x = *close_x - (int32_t)UI_WIN_BTN_GAP - (int32_t)UI_WIN_EXPAND_SZ;
    *expand_y = wy + (int32_t)((UI_WIN_TITLEBAR_H - UI_WIN_EXPAND_SZ) / 2u);

    *min_x    = *expand_x - (int32_t)UI_WIN_BTN_GAP - (int32_t)UI_WIN_MIN_SZ;
    *min_y    = wy + (int32_t)((UI_WIN_TITLEBAR_H - UI_WIN_MIN_SZ) / 2u);
}
static void tb_fill_bg(int32_t x, int32_t y, uint32_t w, uint32_t h);
static void ui_taskbar_draw_app_buttons(int32_t panel_y);
static void ui_taskbar_app_btn_rect(int slot_idx, int32_t panel_y,
                                    int32_t *bx, int32_t *by, uint32_t *bw, uint32_t *bh);

 







#include "VFS.h"

 

extern int elf64_spawn(const char *path, const char *name, int prio);

 







static inline uint64_t fm_io_cli(void) {
    uint64_t flags;
    __asm__ volatile ("pushfq; pop %0; cli" : "=r"(flags) :: "memory");
    return flags;
}
static inline void fm_io_sti(uint64_t flags) {
    __asm__ volatile ("push %0; popfq" :: "r"(flags) : "memory", "cc");
}

#ifndef UI_O_RDONLY
#  define UI_O_RDONLY O_RDONLY
#endif

 






#define WALLPAPER_PNG_MAXSZ (16u * 1024u * 1024u)    

 




volatile int32_t fexox_os_dbg_wp_reason  = 0;
volatile int32_t fexox_os_dbg_wp_rc      = 0;
volatile int32_t fexox_os_dbg_spawn_rc   = 0;


/* ---- JPEG wallpapers: streamed decode at the smallest scale that still covers the screen ---- */
static int wp_jpeg_read(void *ctx, uint8_t *buf, uint32_t max) {
    int64_t got = vfs_read(*(int *)ctx, buf, max);
    return got < 0 ? -1 : (int)got;
}
static bool wp_is_jpeg_name(const char *n) {
    size_t l = strlen(n);
    if (l >= 4 && (n[l-4]=='.') && (n[l-3]|32)=='j' && (n[l-2]|32)=='p' && (n[l-1]|32)=='g') return true;
    return l >= 5 && n[l-5]=='.' && (n[l-4]|32)=='j' && (n[l-3]|32)=='p' && (n[l-2]|32)=='e' && (n[l-1]|32)=='g';
}
/* "cover": scale the picture to fill dst_w x dst_h, crop the overflow evenly (bilinear) */
static uint8_t *wp_cover(const png_image_t *im, uint32_t dst_w, uint32_t dst_h) {
    uint8_t *out = (uint8_t *)kmalloc((uint64_t)dst_w * dst_h * 4u);
    int32_t *x0 = (int32_t *)kmalloc((uint64_t)dst_w * 4u);
    if (!out || !x0) { if (out) kfree(out); if (x0) kfree(x0); return NULL; }
    uint32_t iw = im->width, ih = im->height, cw = iw, ch = ih, ox = 0, oy = 0;
    if ((uint64_t)iw * dst_h > (uint64_t)ih * dst_w) { cw = (uint32_t)((uint64_t)ih * dst_w / dst_h); ox = (iw - cw) / 2u; }
    else                                             { ch = (uint32_t)((uint64_t)iw * dst_h / dst_w); oy = (ih - ch) / 2u; }
    if (!cw) cw = 1;
    if (!ch) ch = 1;
    uint8_t *wts = (uint8_t *)kmalloc(dst_w);
    if (!wts) { kfree(out); kfree(x0); return NULL; }
    for (uint32_t dx = 0; dx < dst_w; dx++) {
        int64_t sx = (int64_t)(((uint64_t)(2u * dx + 1u) * cw * 65536u) / (2ull * dst_w)) - 32768 + (int64_t)ox * 65536;
        int64_t mx = (int64_t)(iw - 1u) * 65536;
        if (sx < 0) sx = 0;
        if (sx > mx) sx = mx;
        x0[dx] = (int32_t)(sx >> 16);
        wts[dx] = (uint8_t)((sx >> 8) & 255);
    }
    for (uint32_t dy = 0; dy < dst_h; dy++) {
        int64_t sy = (int64_t)(((uint64_t)(2u * dy + 1u) * ch * 65536u) / (2ull * dst_h)) - 32768 + (int64_t)oy * 65536;
        int64_t my = (int64_t)(ih - 1u) * 65536;
        if (sy < 0) sy = 0;
        if (sy > my) sy = my;
        uint32_t y0 = (uint32_t)(sy >> 16), y1 = y0 + 1u < ih ? y0 + 1u : y0, wy = (uint32_t)((sy >> 8) & 255);
        const uint8_t *r0 = im->pixels + (size_t)y0 * iw * 4u, *r1 = im->pixels + (size_t)y1 * iw * 4u;
        uint8_t *o = out + (size_t)dy * dst_w * 4u;
        for (uint32_t dx = 0; dx < dst_w; dx++, o += 4) {
            uint32_t xa = (uint32_t)x0[dx], xb = xa + 1u < iw ? xa + 1u : xa, wxv = wts[dx];
            for (int c = 0; c < 3; c++) {
                uint32_t top = ((uint32_t)r0[xa * 4 + c] * (256u - wxv) + (uint32_t)r0[xb * 4 + c] * wxv) >> 8;
                uint32_t bot = ((uint32_t)r1[xa * 4 + c] * (256u - wxv) + (uint32_t)r1[xb * 4 + c] * wxv) >> 8;
                o[c] = (uint8_t)((top * (256u - wy) + bot * wy) >> 8);
            }
            o[3] = 255;
        }
    }
    kfree(wts); kfree(x0);
    return out;
}

static bool ui_load_wallpaper(uint32_t taskbar_y) {
    if (g_fb.mode != FB_MODE_LINEAR) return false;

     

    char path_a[96] = "UI/";
    char path_b[96] = "/UI/";
    strncat(path_a, g_themes[g_theme_idx].wallpaper_file, sizeof(path_a) - 4);
    strncat(path_b, g_themes[g_theme_idx].wallpaper_file, sizeof(path_b) - 5);

    fexox_os_dbg_wp_reason = 0; fexox_os_dbg_wp_rc = 0;
    int fd = vfs_open(path_a, UI_O_RDONLY);
    if (fd < 0) fd = vfs_open(path_b, UI_O_RDONLY);
    if (fd < 0) {
        DBG_MSG("UI", "wallpaper PNG not found");
        fexox_os_dbg_wp_reason = 1; fexox_os_dbg_wp_rc = fd;
        return false;
    }
    png_image_t img = {0};
    if (wp_is_jpeg_name(g_themes[g_theme_idx].wallpaper_file)) {
        uint32_t want_w = g_fb.width, want_h = g_fb.height;      /* full screen: the taskbar is translucent */
        png_image_t jimg = {0};
        int jrc = jpeg_decode_stream(wp_jpeg_read, &fd, want_w, want_h, &jimg);
        vfs_close(fd);
        if (jrc != JPEG_OK) {
            DBG_VAL("UI", "wallpaper JPEG decode failed rc", (uint64_t)(int64_t)jrc);
            fexox_os_dbg_wp_reason = 4; fexox_os_dbg_wp_rc = jrc;
            return false;
        }
        uint8_t *cov = wp_cover(&jimg, want_w, want_h);
        kfree(jimg.pixels);
        if (!cov) { fexox_os_dbg_wp_reason = 2; return false; }
        img.width = want_w; img.height = want_h; img.pixels = cov;
        goto wallpaper_have_image;
    }

     
    uint8_t *png_buf = (uint8_t *)kmalloc(WALLPAPER_PNG_MAXSZ);
    if (!png_buf) { vfs_close(fd); fexox_os_dbg_wp_reason = 2; return false; }

    size_t total = 0;
    for (;;) {
        int64_t got = vfs_read(fd, png_buf + total,
                               (uint64_t)(WALLPAPER_PNG_MAXSZ - total));
        if (got <= 0) break;
        total += (size_t)got;
        if (total >= WALLPAPER_PNG_MAXSZ) break;
    }
    vfs_close(fd);

    if (total < 8) {
        DBG_MSG("UI", "wallpaper: file too small");
        kfree(png_buf);
        fexox_os_dbg_wp_reason = 3; fexox_os_dbg_wp_rc = (int32_t)total;
        return false;
    }

     
    int rc = png_decode(png_buf, total, &img);
    kfree(png_buf);

    if (rc != PNG_OK) {
        DBG_VAL("UI", "wallpaper PNG decode failed rc", (uint64_t)(int64_t)rc);
        fexox_os_dbg_wp_reason = 4; fexox_os_dbg_wp_rc = rc;
        return false;
    }

wallpaper_have_image:
    DBG_VAL("UI", "wallpaper w", img.width);
    DBG_VAL("UI", "wallpaper h", img.height);

     







    uint32_t dst_w = g_fb.width;
    uint32_t dst_h = (img.width == g_fb.width && img.height == g_fb.height) ? g_fb.height : taskbar_y;    

    for (uint32_t dy = 0; dy < dst_h; dy++) {
         
        uint32_t sy = (uint32_t)((uint64_t)dy * img.height / dst_h);
        if (sy >= img.height) sy = img.height - 1;

        uint8_t *dst_row = draw_buf() + (uint64_t)dy * g_fb.pitch;
        const uint8_t *src_row = img.pixels + (uint64_t)sy * img.width * 4u;

        if (g_fb.bytes_pp == 4) {
            uint32_t *dst32 = (uint32_t *)dst_row;
            for (uint32_t dx = 0; dx < dst_w; dx++) {
                uint32_t sx = (uint32_t)((uint64_t)dx * img.width / dst_w);
                if (sx >= img.width) sx = img.width - 1;
                const uint8_t *px = src_row + sx * 4u;
                dst32[dx] = rgb_to_native(fb_rgb(px[0], px[1], px[2]));
            }
        } else {
            for (uint32_t dx = 0; dx < dst_w; dx++) {
                uint32_t sx = (uint32_t)((uint64_t)dx * img.width / dst_w);
                if (sx >= img.width) sx = img.width - 1;
                const uint8_t *px = src_row + sx * 4u;
                uint32_t native = rgb_to_native(fb_rgb(px[0], px[1], px[2]));
                uint8_t *p = dst_row + (uint64_t)dx * g_fb.bytes_pp;
                switch (g_fb.bytes_pp) {
                    case 3: p[2] = (uint8_t)(native >> 16);  
                    case 2: p[1] = (uint8_t)(native >>  8);  
                    case 1: p[0] = (uint8_t)(native      ); break;
                }
            }
        }
    }

    kfree(img.pixels);
    return (dst_h > 0);
}

 


static void ui_draw_taskbar_clock(int32_t panel_y) {
    int hh, mm, ss;
    rtc_get_msk(&hh, &mm, &ss);
    int32_t cw = 8 * FB_FONT_W;
    int32_t cx = (int32_t)g_fb.width - cw - 8;
    int32_t cy = panel_y + (int32_t)((TASKBAR_H - FB_FONT_H) / 2);
    tb_fill_bg(cx - 4, panel_y, (uint32_t)cw + 12, TASKBAR_H);
    fb_draw_digit2(cx,               cy, hh, CLOCK_FG, FB_TRANSPARENT_BG);
    fb_draw_char  (cx + 16,          cy, ':', CLOCK_FG, FB_TRANSPARENT_BG);
    fb_draw_digit2(cx + 16 + 8,      cy, mm, CLOCK_FG, FB_TRANSPARENT_BG);
    fb_draw_char  (cx + 16 + 8 + 16, cy, ':', CLOCK_FG, FB_TRANSPARENT_BG);
    fb_draw_digit2(cx + 16 + 8 + 24, cy, ss, CLOCK_FG, FB_TRANSPARENT_BG);
}

 




void fb_flip_clock_area(void) {
    uint32_t panel_y = (g_fb.height >= TASKBAR_H) ? g_fb.height - TASKBAR_H : 0;
    fb_flip_rect(0, (int32_t)panel_y, g_fb.width, TASKBAR_H);
}

void ui_redraw_clock(void) {
    if (g_fb.mode != FB_MODE_LINEAR) return;
    if (!g_fb.width || !g_fb.height) return;

    uint32_t panel_y = (g_fb.height >= TASKBAR_H) ? g_fb.height - TASKBAR_H : 0;
    int32_t cw = 8 * FB_FONT_W;
    int32_t cx = (int32_t)g_fb.width - cw - 8;

    tb_fill_bg(cx, (int32_t)panel_y, (uint32_t)cw + 8, TASKBAR_H);
    ui_draw_taskbar_clock((int32_t)panel_y);
    fb_flip();
}

 










int ui_clock_tick(void) {
    if (g_fb.mode != FB_MODE_LINEAR) return 0;
    if (!g_fb.width || !g_fb.height) return 0;

    static int last_h = -1, last_m = -1, last_s = -1;
    static unsigned s_div = 0;
    if ((s_div++ % 10u) != 0) return 0;              /* the seconds only change once a second: poll at 10 Hz */
    int hh, mm, ss;
    rtc_get_msk(&hh, &mm, &ss);

    if (hh == last_h && mm == last_m && ss == last_s) return 0;
    last_h = hh; last_m = mm; last_s = ss;

    uint32_t panel_y = (g_fb.height >= TASKBAR_H) ? g_fb.height - TASKBAR_H : 0;
    int32_t cw = 8 * FB_FONT_W;
    int32_t cx = (int32_t)g_fb.width - cw - 8;

    tb_fill_bg(cx, (int32_t)panel_y, (uint32_t)cw + 8, TASKBAR_H);
    ui_draw_taskbar_clock((int32_t)panel_y);
     

    return 1;
}

 

static uint32_t isqrt32(uint32_t n) {
    if (n == 0) return 0;
    uint32_t x = n, y = (x + 1) / 2;
    while (y < x) { x = y; y = (x + n / x) / 2; }
    return x;
}

 





static void fb_round_right_corners(int32_t bx, int32_t by, uint32_t bw, uint32_t bh,
                                   int32_t r, fb_color_t bg_under) {
    if (r <= 0) return;
    int32_t rx = bx + (int32_t)bw - r;    

    for (int32_t row = 0; row < r; row++) {
         
        int32_t dy = r - 1 - row;
        int32_t cut = r - (int32_t)isqrt32((uint32_t)(r * r - dy * dy));
        if (cut < 0) cut = 0;
        if (cut > r) cut = r;

         
        fb_hline(rx + (r - cut), by + row, (uint32_t)cut, bg_under);
         
        fb_hline(rx + (r - cut), by + (int32_t)bh - 1 - row, (uint32_t)cut, bg_under);
    }
}

 


static bool fxapp_load_png_asset(const char *rel_name, uint32_t max_w, uint32_t max_h, png_image_t *out);
/* ---------------- small drawing helpers for the taskbar ---------------- */
static fb_color_t ui_mix_white(fb_color_t c, uint32_t pct) {          /* pct % towards white */
    uint32_t r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
    r += (255 - r) * pct / 100; g += (255 - g) * pct / 100; b += (255 - b) * pct / 100;
    return fb_rgb((uint8_t)r, (uint8_t)g, (uint8_t)b);
}
static fb_color_t ui_mix_black(fb_color_t c, uint32_t pct) {
    uint32_t r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
    r -= r * pct / 100; g -= g * pct / 100; b -= b * pct / 100;
    return fb_rgb((uint8_t)r, (uint8_t)g, (uint8_t)b);
}
/* filled rounded rectangle, 4x4 supersampled corners */
static void ui_fill_round(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t r, fb_color_t col) {
    if (w < 2 || h < 2) return;
    if (r * 2u > w) r = w / 2u;
    if (r * 2u > h) r = h / 2u;
    if (r > 16u) r = 16u;
    if (!r) { fb_fill_rect(x, y, w, h, col); return; }
    fb_fill_rect(x + (int32_t)r, y, w - 2u * r, h, col);
    fb_fill_rect(x, y + (int32_t)r, r, h - 2u * r, col);
    fb_fill_rect(x + (int32_t)w - (int32_t)r, y + (int32_t)r, r, h - 2u * r, col);
    uint32_t cr = (col >> 16) & 255, cg = (col >> 8) & 255, cb = col & 255;
    for (uint32_t j = 0; j < r; j++)
        for (uint32_t i = 0; i < r; i++) {
            uint32_t hit = 0;
            for (uint32_t sy = 0; sy < 4; sy++)
                for (uint32_t sx = 0; sx < 4; sx++) {
                    int32_t dx = (int32_t)(r * 8u) - (int32_t)((i * 4u + sx) * 2u + 1u);
                    int32_t dy = (int32_t)(r * 8u) - (int32_t)((j * 4u + sy) * 2u + 1u);
                    if (dx * dx + dy * dy <= (int32_t)(r * 8u) * (int32_t)(r * 8u)) hit++;
                }
            if (!hit) continue;
            int32_t px[4] = { x + (int32_t)i, x + (int32_t)w - 1 - (int32_t)i, x + (int32_t)i, x + (int32_t)w - 1 - (int32_t)i };
            int32_t py[4] = { y + (int32_t)j, y + (int32_t)j, y + (int32_t)h - 1 - (int32_t)j, y + (int32_t)h - 1 - (int32_t)j };
            for (int k = 0; k < 4; k++) {
                if (hit == 16) { fb_put_pixel(px[k], py[k], col); continue; }
                fb_color_t bg = fb_get_pixel(px[k], py[k]);
                uint32_t br = (bg >> 16) & 255, bgc = (bg >> 8) & 255, bb = bg & 255;
                fb_put_pixel(px[k], py[k], fb_rgb((uint8_t)((cr * hit + br * (16 - hit)) / 16),
                                                  (uint8_t)((cg * hit + bgc * (16 - hit)) / 16),
                                                  (uint8_t)((cb * hit + bb * (16 - hit)) / 16)));
            }
        }
}
/* translucent rounded rectangle laid OVER what is already drawn (alpha 0..255) */
static void ui_overlay_round(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t r, fb_color_t col, uint32_t alpha) {
    if (w < 2 || h < 2 || !alpha) return;
    if (r * 2u > w) r = w / 2u;
    if (r * 2u > h) r = h / 2u;
    if (r > 16u) r = 16u;
    uint32_t cr = (col >> 16) & 255, cg = (col >> 8) & 255, cb = col & 255;
    for (uint32_t j = 0; j < h; j++) {
        for (uint32_t i = 0; i < w; i++) {
            uint32_t cov = 16;                                   /* 0..16 coverage of the rounded shape */
            uint32_t ci = i < r ? i : (i >= w - r ? w - 1u - i : r);
            uint32_t cj = j < r ? j : (j >= h - r ? h - 1u - j : r);
            if (ci < r && cj < r) {
                cov = 0;
                for (uint32_t sy = 0; sy < 4; sy++)
                    for (uint32_t sx = 0; sx < 4; sx++) {
                        int32_t dx = (int32_t)(r * 8u) - (int32_t)((ci * 4u + sx) * 2u + 1u);
                        int32_t dy = (int32_t)(r * 8u) - (int32_t)((cj * 4u + sy) * 2u + 1u);
                        if (dx * dx + dy * dy <= (int32_t)(r * 8u) * (int32_t)(r * 8u)) cov++;
                    }
                if (!cov) continue;
            }
            uint32_t a = alpha * cov / 16u;
            fb_color_t bg = fb_get_pixel(x + (int32_t)i, y + (int32_t)j);
            uint32_t br = (bg >> 16) & 255, bgc = (bg >> 8) & 255, bb = bg & 255;
            fb_put_pixel(x + (int32_t)i, y + (int32_t)j,
                         fb_rgb((uint8_t)((cr * a + br * (255 - a)) / 255),
                                (uint8_t)((cg * a + bgc * (255 - a)) / 255),
                                (uint8_t)((cb * a + bb * (255 - a)) / 255)));
        }
    }
}
#define TB_OPACITY 222u                       /* taskbar opacity 0..255: the wallpaper shows through a little */
static fb_color_t *g_tb_strip = NULL;          /* wallpaper behind the taskbar, captured when the desktop is drawn */
static uint32_t    g_tb_strip_w = 0;
static bool ui_theme_dark(void) {
    uint32_t r = (TASKBAR_BG >> 16) & 255, g = (TASKBAR_BG >> 8) & 255, b = TASKBAR_BG & 255;
    return (r * 30u + g * 59u + b * 11u) / 100u < 110u;
}
static fb_color_t tb_edge_color(void) { return ui_theme_dark() ? ui_mix_white(TASKBAR_BG, 14) : ui_mix_black(TASKBAR_BG, 14); }
static void tb_capture_strip(int32_t panel_y) {
    if (g_tb_strip) { kfree(g_tb_strip); g_tb_strip = NULL; }
    g_tb_strip_w = g_fb.width;
    g_tb_strip = (fb_color_t *)kmalloc((uint64_t)g_tb_strip_w * TASKBAR_H * sizeof(fb_color_t));
    if (!g_tb_strip) return;
    for (uint32_t j = 0; j < TASKBAR_H; j++)
        for (uint32_t i = 0; i < g_tb_strip_w; i++)
            g_tb_strip[j * g_tb_strip_w + i] = fb_get_pixel((int32_t)i, panel_y + (int32_t)j);
}
/* taskbar background over the saved wallpaper strip; the top row of the panel is a thin edge line */
static void tb_fill_bg(int32_t x, int32_t y, uint32_t w, uint32_t h) {
    int32_t py = (int32_t)((g_fb.height >= TASKBAR_H) ? g_fb.height - TASKBAR_H : 0);
    fb_color_t edge = tb_edge_color();
    for (uint32_t j = 0; j < h; j++) {
        int32_t row = y + (int32_t)j, rel = row - py;
        fb_color_t base = (rel == 0) ? edge : TASKBAR_BG;
        if (!g_tb_strip || rel < 0 || rel >= (int32_t)TASKBAR_H) { fb_fill_rect(x, row, w, 1, base); continue; }
        uint32_t br = (base >> 16) & 255, bg = (base >> 8) & 255, bb = base & 255;
        for (uint32_t i = 0; i < w; i++) {
            int32_t col = x + (int32_t)i;
            if (col < 0 || (uint32_t)col >= g_tb_strip_w) continue;
            fb_color_t wp = g_tb_strip[(uint32_t)rel * g_tb_strip_w + (uint32_t)col];
            uint32_t wr = (wp >> 16) & 255, wg = (wp >> 8) & 255, wb = wp & 255;
            fb_put_pixel(col, row, fb_rgb((uint8_t)((br * TB_OPACITY + wr * (255u - TB_OPACITY)) / 255u),
                                          (uint8_t)((bg * TB_OPACITY + wg * (255u - TB_OPACITY)) / 255u),
                                          (uint8_t)((bb * TB_OPACITY + wb * (255u - TB_OPACITY)) / 255u)));
        }
    }
}

/* ---------------- taskbar: start image + pinned applications ---------------- */
#define TB_ICON_SZ      36u
#define TB_START_SZ     42u
#define TB_HOVER_START  100
#define TB_HOVER_NET    101
#define TB_NET_SLOT_W   44u
#define TB_NET_ICON_SZ  22u
static png_image_t g_tb_start_img;
static png_image_t g_tb_start_dark_img;             /* FexoxStartDark.png for dark themes */
static png_image_t g_tb_pin_img[TB_PIN_COUNT];
static int         g_tb_assets = 0;                 /* 0 = not tried yet */
static int         g_tb_hover = -1;                 /* -1 none, 0..TB_PIN_COUNT-1 pinned, TB_HOVER_START */
static int32_t     g_mypc_tid = -1;
static png_image_t g_tb_net_img[2];                 /* [0] Net.png (offline), [1] NetConnect.png (online) */
static int         g_net_connected = 0;
static int         g_tb_btn_hover = -1;             /* taskbar window button under the cursor (slot) */
static const char *const g_tb_pin_file[TB_PIN_COUNT] = { "MyPC.png", "calc.png" };
static const char *const g_tb_pin_elf[TB_PIN_COUNT]  = { "/APPS/mypc.elf", "/APPS/calc.elf" };

static void tb_load_assets(void) {
    if (g_tb_assets) return;
    g_tb_assets = 1;
    g_tb_start_img.pixels = NULL;
    if (!fxapp_load_png_asset("FexoxStart.png", 1024, 1024, &g_tb_start_img)) g_tb_start_img.pixels = NULL;
    g_tb_start_dark_img.pixels = NULL;
    if (!fxapp_load_png_asset("FexoxStartDark.png", 1024, 1024, &g_tb_start_dark_img)) g_tb_start_dark_img.pixels = NULL;
    g_tb_net_img[0].pixels = g_tb_net_img[1].pixels = NULL;
    if (!fxapp_load_png_asset("Net.png", 1024, 1024, &g_tb_net_img[0])) g_tb_net_img[0].pixels = NULL;
    if (!fxapp_load_png_asset("NetConnect.png", 1024, 1024, &g_tb_net_img[1])) g_tb_net_img[1].pixels = NULL;
    for (int i = 0; i < TB_PIN_COUNT; i++) {
        g_tb_pin_img[i].pixels = NULL;
        if (!fxapp_load_png_asset(g_tb_pin_file[i], 1024, 1024, &g_tb_pin_img[i])) g_tb_pin_img[i].pixels = NULL;
    }
}

static void tb_put_rgba(int32_t px, int32_t py, uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
    if (a >= 250) { fb_put_pixel(px, py, fb_rgb((uint8_t)r, (uint8_t)g, (uint8_t)b)); return; }
    if (!a) return;
    fb_color_t bg = fb_get_pixel(px, py);
    uint32_t br = (bg >> 16) & 255, bgc = (bg >> 8) & 255, bb = bg & 255;
    fb_put_pixel(px, py, fb_rgb((uint8_t)((r * a + br * (255 - a)) / 255),
                                (uint8_t)((g * a + bgc * (255 - a)) / 255),
                                (uint8_t)((b * a + bb * (255 - a)) / 255)));
}

/* Alpha-blended scaled blit of an RGBA image onto whatever is already drawn.
   Enlarging uses bilinear interpolation (no blocky pixels), shrinking a box filter. */
static void tb_blit_scaled(const png_image_t *im, int32_t x, int32_t y, uint32_t w, uint32_t h) {
    if (!im || !im->pixels || !im->width || !im->height || !w || !h) return;
    const uint32_t iw = im->width, ih = im->height;
    if (w >= iw || h >= ih) {                                   /* ---- bilinear ---- */
        for (uint32_t dy = 0; dy < h; dy++) {
            int64_t sy = (int64_t)(((uint64_t)(2u * dy + 1u) * ih * 256u) / (2ull * h)) - 128;
            if (sy < 0) sy = 0;
            if (sy > (int64_t)(ih - 1u) * 256) sy = (int64_t)(ih - 1u) * 256;
            uint32_t y0 = (uint32_t)(sy >> 8), y1 = y0 + 1u < ih ? y0 + 1u : y0, fy = (uint32_t)(sy & 255);
            for (uint32_t dx = 0; dx < w; dx++) {
                int64_t sx = (int64_t)(((uint64_t)(2u * dx + 1u) * iw * 256u) / (2ull * w)) - 128;
                if (sx < 0) sx = 0;
                if (sx > (int64_t)(iw - 1u) * 256) sx = (int64_t)(iw - 1u) * 256;
                uint32_t x0 = (uint32_t)(sx >> 8), x1 = x0 + 1u < iw ? x0 + 1u : x0, fx = (uint32_t)(sx & 255);
                const uint8_t *p[4] = { im->pixels + ((size_t)y0 * iw + x0) * 4, im->pixels + ((size_t)y0 * iw + x1) * 4,
                                        im->pixels + ((size_t)y1 * iw + x0) * 4, im->pixels + ((size_t)y1 * iw + x1) * 4 };
                uint32_t wt[4] = { (256 - fx) * (256 - fy), fx * (256 - fy), (256 - fx) * fy, fx * fy };
                uint64_t A = 0, R = 0, G = 0, B = 0;
                for (int k = 0; k < 4; k++) {
                    uint64_t wa = (uint64_t)wt[k] * p[k][3];
                    A += wa; R += wa * p[k][0]; G += wa * p[k][1]; B += wa * p[k][2];
                }
                if (!A) continue;
                tb_put_rgba(x + (int32_t)dx, y + (int32_t)dy, (uint32_t)(R / A), (uint32_t)(G / A), (uint32_t)(B / A),
                            (uint32_t)(A / 65536u));
            }
        }
        return;
    }
    for (uint32_t dy = 0; dy < h; dy++) {                       /* ---- box filter ---- */
        uint32_t sy0 = (uint32_t)((uint64_t)dy * ih / h), sy1 = (uint32_t)((uint64_t)(dy + 1) * ih / h);
        if (sy1 <= sy0) sy1 = sy0 + 1;
        if (sy1 > ih) sy1 = ih;
        for (uint32_t dx = 0; dx < w; dx++) {
            uint32_t sx0 = (uint32_t)((uint64_t)dx * iw / w), sx1 = (uint32_t)((uint64_t)(dx + 1) * iw / w);
            if (sx1 <= sx0) sx1 = sx0 + 1;
            if (sx1 > iw) sx1 = iw;
            uint64_t sr = 0, sg = 0, sb = 0, sa = 0, cnt = 0;
            for (uint32_t sy = sy0; sy < sy1; sy++)
                for (uint32_t sx = sx0; sx < sx1; sx++) {
                    const uint8_t *q = im->pixels + ((size_t)sy * iw + sx) * 4;
                    sr += (uint64_t)q[0] * q[3]; sg += (uint64_t)q[1] * q[3]; sb += (uint64_t)q[2] * q[3];
                    sa += q[3]; cnt++;
                }
            if (!cnt || !sa) continue;
            tb_put_rgba(x + (int32_t)dx, y + (int32_t)dy, (uint32_t)(sr / sa), (uint32_t)(sg / sa), (uint32_t)(sb / sa),
                        (uint32_t)(sa / cnt));
        }
    }
}

static void tb_pin_slot_rect(int i, int32_t panel_y, int32_t *x, int32_t *y, uint32_t *w, uint32_t *h) {
    *x = MENU_BTN_X + (int32_t)MENU_BTN_W + i * (int32_t)TB_PIN_SLOT_W;
    *y = panel_y; *w = TB_PIN_SLOT_W; *h = TASKBAR_H;
}

static void tb_draw_pinned(int32_t panel_y) {
    for (int i = 0; i < TB_PIN_COUNT; i++) {
        int32_t sx, sy; uint32_t sw, sh;
        tb_pin_slot_rect(i, panel_y, &sx, &sy, &sw, &sh);
        tb_fill_bg(sx, sy, sw, sh);
        int32_t ix = sx + (int32_t)(sw - TB_ICON_SZ) / 2, iy = sy + (int32_t)(sh - TB_ICON_SZ) / 2 + 1;
        if (g_tb_pin_img[i].pixels) tb_blit_scaled(&g_tb_pin_img[i], ix, iy, TB_ICON_SZ, TB_ICON_SZ);
        else {                                         /* no icon file: a letter in a rounded box */
            ui_fill_round(ix, iy, TB_ICON_SZ, TB_ICON_SZ, 8, 0xB8BBC6U);
            fb_draw_char(sx + (int32_t)(sw - FB_FONT_W) / 2, sy + (int32_t)(sh - FB_FONT_H) / 2 + 1,
                         i == 0 ? 'M' : 'C', 0x202020U, 0xB8BBC6U);
        }
        if (g_tb_hover == i)                           /* translucent white laid over the icon */
            ui_overlay_round(ix - 5, iy - 5, TB_ICON_SZ + 10u, TB_ICON_SZ + 10u, 10, 0xFFFFFFU, 120);
    }
}

/* network icon at the right end of the taskbar (left of the clock) */
static int32_t tb_net_slot_x(void) { return (int32_t)g_fb.width - (8 * FB_FONT_W) - 16 - 12 - (int32_t)TB_NET_SLOT_W; }
static void tb_net_slot_rect(int32_t panel_y, int32_t *x, int32_t *y, uint32_t *w, uint32_t *h) {
    *x = tb_net_slot_x(); *y = panel_y; *w = TB_NET_SLOT_W; *h = TASKBAR_H;
}
static void tb_draw_net(int32_t panel_y) {
    tb_load_assets();
    int32_t sx, sy; uint32_t sw, sh;
    tb_net_slot_rect(panel_y, &sx, &sy, &sw, &sh);
    tb_fill_bg(sx, sy, sw, sh);
    int32_t ix = sx + (int32_t)(sw - TB_NET_ICON_SZ) / 2, iy = sy + (int32_t)(sh - TB_NET_ICON_SZ) / 2 + 1;
    const png_image_t *im = &g_tb_net_img[g_net_connected ? 1 : 0];
    if (im->pixels) tb_blit_scaled(im, ix, iy, TB_NET_ICON_SZ, TB_NET_ICON_SZ);
    else {                                             /* no PNG: three signal bars */
        fb_color_t on = g_net_connected ? 0x2E9E58U : 0x8A8E99U;
        for (int k = 0; k < 3; k++)
            ui_fill_round(ix + 3 + k * 10, iy + 20 - k * 8, 7, 8 + (uint32_t)k * 8u, 2, on);
    }
    if (g_tb_hover == TB_HOVER_NET)
        ui_overlay_round(ix - 5, iy - 5, TB_NET_ICON_SZ + 10u, TB_NET_ICON_SZ + 10u, 10, 0xFFFFFFU, 120);
}

static void ui_draw_menu_button(int32_t panel_y) {
    tb_load_assets();
    int32_t bx = MENU_BTN_X, by = panel_y;
    uint32_t bw = MENU_BTN_W, bh = MENU_BTN_H;
    tb_fill_bg(bx, by, bw, bh);
    const png_image_t *simg = (ui_theme_dark() && g_tb_start_dark_img.pixels) ? &g_tb_start_dark_img : &g_tb_start_img;
    if (simg->pixels) {
        uint32_t ih = TB_START_SZ;
        uint32_t iw = (uint32_t)((uint64_t)simg->width * ih / simg->height);
        if (iw > bw - 12u) { iw = bw - 12u; ih = (uint32_t)((uint64_t)simg->height * iw / simg->width); }
        tb_blit_scaled(simg, bx + (int32_t)(bw - iw) / 2, by + (int32_t)(bh - ih) / 2 + 1, iw, ih);
    } else {
        int32_t tx = bx + (int32_t)(bw / 2u) - (int32_t)(4u * FB_FONT_W / 2u);
        int32_t ty = by + (int32_t)((bh - FB_FONT_H) / 2u);
        fb_draw_string(tx, ty, "Menu", MENU_BTN_FG, TASKBAR_BG);
    }
    if (g_menu_open || g_tb_hover == TB_HOVER_START)
        ui_overlay_round(bx + 6, by + 5, bw - 12, bh - 10, 10, 0xFFFFFFU, g_menu_open ? 170 : 120);
    tb_draw_pinned(panel_y);
}

/* A launch is in progress (elf64_spawn takes a while and runs from the timer interrupt):
   a second launch request that arrives meanwhile is dropped instead of spawning another copy. */
static volatile int g_launch_busy = 0;
/* ---- deferred jobs ----------------------------------------------------------------------
   ui_tick() runs inside the 100 Hz timer interrupt (sched_tick).  Spawning a program or writing
   /etc/desktop.cfg there does file I/O: if the interrupted thread (fhfs-sync, the main thread...)
   holds the FS / block-device lock, the interrupt waits for it forever and nothing launches any more.
   So the interrupt only POSTS the job; the kernel thread "ui-jobs" runs it in normal context. */
extern int  sched_create_kthread(void (*fn)(void *), void *arg, const char *name, int prio);
extern void sched_sleep_ns(uint64_t ns);
enum { UIJ_PINNED = 1, UIJ_SPAWN, UIJ_SAVE, UIJ_SAVE2 };
typedef struct { int kind, i; int32_t py; const char *tag, *path, *title; int32_t *tidp; } ui_job_t;
#define UI_JOBQ 8
static ui_job_t g_jobq[UI_JOBQ];
static volatile uint32_t g_job_head = 0, g_job_tail = 0;
static volatile int g_job_worker_up = 0;
static void tb_launch_pinned_now(int i, int32_t panel_y);
static void di_spawn_now(const char *tag, const char *path, const char *title, int32_t *tidp);
static void di_save_now(void);
static void di_lists_save_now(void);
static void ui_job_run(const ui_job_t *j) {
    switch (j->kind) {
    case UIJ_PINNED: tb_launch_pinned_now(j->i, j->py); break;
    case UIJ_SPAWN:  di_spawn_now(j->tag, j->path, j->title, j->tidp); break;
    case UIJ_SAVE:   { uint64_t fl = fm_io_cli(); di_save_now(); fm_io_sti(fl); } break;
    case UIJ_SAVE2:  { uint64_t fl = fm_io_cli(); di_lists_save_now(); fm_io_sti(fl); } break;
    default: break;
    }
}
static void ui_job_post(const ui_job_t *j) {
    if (!g_job_worker_up) { ui_job_run(j); return; }           /* early boot: no scheduler yet */
    if (g_job_head - g_job_tail >= UI_JOBQ) { DBG_MSG("UI", "job queue full, request dropped"); return; }
    g_jobq[g_job_head % UI_JOBQ] = *j;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    g_job_head++;
}
static void ui_job_post_pinned(int i, int32_t py) { ui_job_t j = { UIJ_PINNED, i, py, 0, 0, 0, 0 }; ui_job_post(&j); }
static void ui_job_post_spawn(const char *tag, const char *path, const char *title, int32_t *tidp) {
    ui_job_t j = { UIJ_SPAWN, 0, 0, tag, path, title, tidp }; ui_job_post(&j);
}
static void ui_job_post_save(void) { ui_job_t j = { UIJ_SAVE, 0, 0, 0, 0, 0, 0 }; ui_job_post(&j); }
static void ui_job_post_lists(void) { ui_job_t j = { UIJ_SAVE2, 0, 0, 0, 0, 0, 0 }; ui_job_post(&j); }
static void ui_job_worker(void *arg) {
    (void)arg;
    for (;;) {
        while (g_job_tail != g_job_head) {
            ui_job_t j = g_jobq[g_job_tail % UI_JOBQ];
            g_job_tail++;
            ui_job_run(&j);
        }
        sched_sleep_ns(5000000ULL);
    }
}
/* call once after sched_init() */
void ui_jobs_start(void) {
    if (g_job_worker_up) return;
    if (sched_create_kthread(ui_job_worker, NULL, "ui-jobs", 0) >= 0) g_job_worker_up = 1;
    else DBG_MSG("UI", "ui-jobs thread not started, launching from the interrupt as before");
}
#define tb_launch_pinned(i, py)  ui_job_post_pinned((i), (py))
#define di_spawn(...)            ui_job_post_spawn(__VA_ARGS__)
#define di_save()                ui_job_post_save()

static void tb_launch_pinned_now(int i, int32_t panel_y) {
    if (i < 0 || i >= TB_PIN_COUNT) return;
    int32_t *tidp = (i == 0) ? &g_mypc_tid : &g_calc_running_tid;
    if (*tidp >= 0 && sched_task_alive((uint32_t)*tidp)) { DBG_VAL("UI", "launch skipped: already running, tid", (uint64_t)(int64_t)*tidp); return; }
    if (g_launch_busy) { DBG_VAL("UI", "launch ignored: another launch is in progress, busy", (uint64_t)g_launch_busy); return; }
    g_launch_busy = 1;
    dbg_puts("[UI] taskbar: launch "); dbg_puts(g_tb_pin_elf[i]); dbg_puts("\n");
    uint64_t fl = fm_io_cli();
    int tid = elf64_spawn(g_tb_pin_elf[i], i == 0 ? "My Computer" : g_calc_title, 0);
    fm_io_sti(fl);
    g_launch_busy = 0;
    *tidp = tid;
    fexox_os_dbg_spawn_rc = tid;
    DBG_RC("UI", "pinned app: elf64_spawn rc", tid);
    ui_draw_menu_button(panel_y);
    fb_flip_rect(0, panel_y, MENU_BTN_W + TB_PIN_AREA_W, TASKBAR_H);
}

 


static void menu_popup_rect(int32_t panel_y, int32_t *mx, int32_t *my) {
    *mx = MENU_BTN_X;
    *my = panel_y - (int32_t)MENU_POPUP_H - MENU_POPUP_GAP;
    if (*my < 0) *my = 0;
}

static void menu_item_rect(int idx, int32_t mx, int32_t my,
                            int32_t *ix, int32_t *iy, uint32_t *iw, uint32_t *ih) {
    *ix = mx + 10;
    *iy = my + 10 + idx * (int32_t)(MENU_ITEM_H + MENU_ITEM_GAP);
    *iw = MENU_ITEM_W;
    *ih = MENU_ITEM_H;
}

static bool point_in_rect(int32_t px, int32_t py,
                           int32_t x, int32_t y, uint32_t w, uint32_t h) {
    return px >= x && py >= y && px < x + (int32_t)w && py < y + (int32_t)h;
}

static void menu_save_bg(int32_t mx, int32_t my) {
    if (!g_menu_saved_bg) {
        g_menu_saved_bg = (fb_color_t *)kmalloc(
            (uint64_t)MENU_POPUP_W * MENU_POPUP_H * sizeof(fb_color_t));
    }
    if (!g_menu_saved_bg) return;
    for (uint32_t row = 0; row < MENU_POPUP_H; row++)
        for (uint32_t col = 0; col < MENU_POPUP_W; col++)
            g_menu_saved_bg[row * MENU_POPUP_W + col] =
                fb_get_pixel(mx + (int32_t)col, my + (int32_t)row);
}

static void menu_restore_bg(int32_t mx, int32_t my) {
    if (!g_menu_saved_bg) return;
    for (uint32_t row = 0; row < MENU_POPUP_H; row++)
        for (uint32_t col = 0; col < MENU_POPUP_W; col++)
            fb_put_pixel(mx + (int32_t)col, my + (int32_t)row,
                        g_menu_saved_bg[row * MENU_POPUP_W + col]);
    fb_flip();
}

static void ui_draw_start_menu(int32_t panel_y) {
    int32_t mx, my;
    menu_popup_rect(panel_y, &mx, &my);

     
    fb_fill_rect(mx, my, MENU_POPUP_W, MENU_POPUP_H, MENU_POPUP_BG);
    fb_draw_rect(mx, my, MENU_POPUP_W, MENU_POPUP_H, MENU_POPUP_BORDER, 1);

    static const char *labels[2] = { "Shutdown", "Reboot" };

    for (int i = 0; i < 2; i++) {
        int32_t ix, iy; uint32_t iw, ih;
        menu_item_rect(i, mx, my, &ix, &iy, &iw, &ih);

        fb_color_t bg = (g_menu_hover == i) ? MENU_ITEM_BG_HOVER : MENU_ITEM_BG;
        fb_fill_rect(ix, iy, iw, ih, bg);
        fb_draw_rect(ix, iy, iw, ih, MENU_POPUP_BORDER, 1);

        int32_t tw = (int32_t)fb_text_width(labels[i]);
        int32_t tx = ix + (int32_t)((iw - (uint32_t)tw) / 2u);
        int32_t ty = iy + (int32_t)((ih - FB_FONT_H) / 2u);
        fb_draw_string(tx, ty, labels[i], MENU_ITEM_FG, bg);
    }

    fb_flip();
}

 




static inline uint8_t fxapp_blend_chan(uint8_t src, uint8_t dst, uint8_t a) {
    return (uint8_t)(((uint32_t)src * a + (uint32_t)dst * (255 - a)) / 255);
}

 
static void icon_rect(int32_t *ix, int32_t *iy)          { di_pos(0, ix, iy); }   /* My Computer */
static void calc_icon_rect(int32_t *ix, int32_t *iy)     { di_pos(1, ix, iy); }   /* Calculator  */
static void syslogs_icon_rect(int32_t *ix, int32_t *iy)  { di_pos(2, ix, iy); }
static void browser_icon_rect(int32_t *ix, int32_t *iy)  { di_pos(3, ix, iy); }
static void musl_icon_rect(int32_t *ix, int32_t *iy)     { di_pos(4, ix, iy); }
static int ui_desktop_icon_at(int32_t x, int32_t y) {
    for (int i = 0; i < g_di_n; i++) {
        if (g_di_hidden[i]) continue;
        int32_t icx, icy;
        di_pos(i, &icx, &icy);
        if (point_in_rect(x, y, icx - FXAPP_ICON_HALO_PAD, icy - FXAPP_ICON_HALO_PAD,
                          FXAPP_ICON_W + 2u * FXAPP_ICON_HALO_PAD, FXAPP_ICON_H + 2u * FXAPP_ICON_HALO_PAD))
            return i;
    }
    return -1;
}
static bool ui_point_over_any_desktop_icon(int32_t x, int32_t y) {
    return ui_desktop_icon_at(x, y) >= 0;
}
static void fxapp_blit_png(int32_t x, int32_t y, const png_image_t *img) {
    uint32_t w = img->width, h = img->height;
    for (uint32_t row = 0; row < h; row++) {
        for (uint32_t col = 0; col < w; col++) {
            const uint8_t *px = img->pixels + (((size_t)row * w + col) * 4);
            uint8_t r = px[0], g = px[1], b = px[2], a = px[3];
            if (a == 0) continue;

            int32_t sx = x + (int32_t)col;
            int32_t sy = y + (int32_t)row;

            if (a == 255) {
                fb_put_pixel(sx, sy, fb_rgb(r, g, b));
            } else {
                fb_color_t bg = fb_get_pixel(sx, sy);
                uint8_t br  = (uint8_t)((bg >> 16) & 0xFF);
                uint8_t bgc = (uint8_t)((bg >> 8)  & 0xFF);
                uint8_t bb  = (uint8_t)(bg & 0xFF);
                fb_put_pixel(sx, sy, fb_rgb(fxapp_blend_chan(r, br, a),
                                            fxapp_blend_chan(g, bgc, a),
                                            fxapp_blend_chan(b, bb, a)));
            }
        }
    }
}

 

static bool fxapp_load_png_asset(const char *rel_name, uint32_t max_w, uint32_t max_h,
                                  png_image_t *out) {
    char path_a[FXAPP_PATH_MAX] = "UI/";
    char path_b[FXAPP_PATH_MAX] = "/UI/";
    strncat(path_a, rel_name, sizeof(path_a) - 4);
    strncat(path_b, rel_name, sizeof(path_b) - 5);

    int fd = vfs_open(path_a, UI_O_RDONLY);
    if (fd < 0) fd = vfs_open(path_b, UI_O_RDONLY);
    if (fd < 0) {
        dbg_puts("[FXA] icon asset not found: "); dbg_puts(rel_name); dbg_puts("\n");
        return false;
    }

    uint8_t *buf = (uint8_t *)kmalloc(FXAPP_ICON_FILE_MAXSZ);
    if (!buf) { vfs_close(fd); return false; }

    size_t total = 0;
    for (;;) {
        int64_t got = vfs_read(fd, buf + total, (uint64_t)(FXAPP_ICON_FILE_MAXSZ - total));
        if (got <= 0) break;
        total += (size_t)got;
        if (total >= FXAPP_ICON_FILE_MAXSZ) break;
    }
    vfs_close(fd);

    if (total < 8 || buf[0] != 0x89 || buf[1] != 'P' || buf[2] != 'N' || buf[3] != 'G') {
        dbg_puts("[FXA] icon asset: not a PNG: "); dbg_puts(rel_name); dbg_puts("\n");
        kfree(buf);
        return false;
    }

    int rc = png_decode(buf, total, out);
    kfree(buf);

    if (rc != PNG_OK) {
        DBG_VAL("FXA", "icon asset decode failed, rc", (uint64_t)(int64_t)rc);
        return false;
    }
    if (out->width > max_w || out->height > max_h) {
        DBG_MSG("FXA", "icon asset too large, using fallback");
        kfree(out->pixels);
        out->pixels = NULL;
        return false;
    }
    return true;
}

 




static void fxapp_ensure_assets_loaded(void) {
    static bool tried = false;
    if (tried) return;
    tried = true;

    fxapp_t app;
    if (fxapp_load("APPS/MyComputer.fxapp", &app) == 0 ||
        fxapp_load("/APPS/MyComputer.fxapp", &app) == 0) {
        if (app.header.name[0] != '\0')
            strlcpy(g_fxapp_title, app.header.name, sizeof(g_fxapp_title));
        if (app.header.icon[0] != '\0')
            strlcpy(g_fxapp_icon_rel, app.header.icon, sizeof(g_fxapp_icon_rel));
        DBG_MSG("FXA", "MyComputer.fxapp manifest loaded");
    } else {
        DBG_MSG("FXA", "MyComputer.fxapp manifest not found, using defaults");
    }

    g_fxapp_icon_img.pixels = NULL;
    if (fxapp_load_png_asset(g_fxapp_icon_rel, 512, 512, &g_fxapp_icon_img))
        g_fxapp_icon_loaded = 1;

    g_fxapp_close_img.pixels = NULL;
    if (fxapp_load_png_asset("close.png", FXAPP_WIN_CLOSE_SZ, FXAPP_WIN_CLOSE_SZ, &g_fxapp_close_img))
        g_fxapp_close_loaded = 1;

    g_fxapp_expand_img.pixels = NULL;
    if (fxapp_load_png_asset("expand.png", UI_WIN_EXPAND_SZ, UI_WIN_EXPAND_SZ, &g_fxapp_expand_img))
        g_fxapp_expand_loaded = 1;

    g_fxapp_minimize_img.pixels = NULL;
    if (fxapp_load_png_asset("minimize.png", UI_WIN_MIN_SZ, UI_WIN_MIN_SZ, &g_fxapp_minimize_img))
        g_fxapp_minimize_loaded = 1;

     



    fxapp_t capp;
    if (fxapp_load("APPS/Calculator.fxapp", &capp) == 0 ||
        fxapp_load("/APPS/Calculator.fxapp", &capp) == 0) {
        if (capp.header.name[0] != '\0')
            strlcpy(g_calc_title, capp.header.name, sizeof(g_calc_title));
        if (capp.header.icon[0] != '\0')
            strlcpy(g_calc_icon_rel, capp.header.icon, sizeof(g_calc_icon_rel));
        if (capp.header.elf_path[0] != '\0')
            strlcpy(g_calc_elf_path, capp.header.elf_path, sizeof(g_calc_elf_path));
        DBG_MSG("FXA", "Calculator.fxapp manifest loaded");
    } else {
        DBG_MSG("FXA", "Calculator.fxapp manifest not found, using defaults");
    }

    g_calc_icon_img.pixels = NULL;
    if (fxapp_load_png_asset(g_calc_icon_rel, 512, 512, &g_calc_icon_img))
        g_calc_icon_loaded = 1;

     


    fxapp_t lapp;
    if (fxapp_load("APPS/SysLogs.fxapp", &lapp) == 0 ||
        fxapp_load("/APPS/SysLogs.fxapp", &lapp) == 0) {
        if (lapp.header.name[0] != '\0')
            strlcpy(g_syslogs_title, lapp.header.name, sizeof(g_syslogs_title));
        if (lapp.header.icon[0] != '\0')
            strlcpy(g_syslogs_icon_rel, lapp.header.icon, sizeof(g_syslogs_icon_rel));
        if (lapp.header.elf_path[0] != '\0')
            strlcpy(g_syslogs_elf_path, lapp.header.elf_path, sizeof(g_syslogs_elf_path));
        DBG_MSG("FXA", "SysLogs.fxapp manifest loaded");
    } else {
        DBG_MSG("FXA", "SysLogs.fxapp manifest not found, using defaults");
    }

    g_syslogs_icon_img.pixels = NULL;
    if (fxapp_load_png_asset(g_syslogs_icon_rel, 512, 512, &g_syslogs_icon_img))
        g_syslogs_icon_loaded = 1;

     


    fxapp_t bapp;
    if (fxapp_load("APPS/Browser.fxapp", &bapp) == 0 ||
        fxapp_load("/APPS/Browser.fxapp", &bapp) == 0) {
        if (bapp.header.name[0] != '\0')
            strlcpy(g_browser_title, bapp.header.name, sizeof(g_browser_title));
        if (bapp.header.icon[0] != '\0')
            strlcpy(g_browser_icon_rel, bapp.header.icon, sizeof(g_browser_icon_rel));
        if (bapp.header.elf_path[0] != '\0')
            strlcpy(g_browser_elf_path, bapp.header.elf_path, sizeof(g_browser_elf_path));
        DBG_MSG("FXA", "Browser.fxapp manifest loaded");
    } else {
        DBG_MSG("FXA", "Browser.fxapp manifest not found, using defaults");
    }

    g_browser_icon_img.pixels = NULL;
    if (fxapp_load_png_asset(g_browser_icon_rel, 512, 512, &g_browser_icon_img))
        g_browser_icon_loaded = 1;

                                                    
    g_musl_icon_img.pixels = NULL;
    if (fxapp_load_png_asset(g_musl_icon_rel, 512, 512, &g_musl_icon_img))
        g_musl_icon_loaded = 1;
}

 





static void fxapp_capture_icon_bg_generic(int32_t icx, int32_t icy, fb_color_t **bg_slot) {
    int32_t  hx = icx - FXAPP_ICON_HALO_PAD;
    int32_t  hy = icy - FXAPP_ICON_HALO_PAD;
    uint32_t hw = FXAPP_ICON_W + 2u * FXAPP_ICON_HALO_PAD;
    uint32_t hh = FXAPP_ICON_H + 2u * FXAPP_ICON_HALO_PAD;

    if (!*bg_slot) {
        *bg_slot = (fb_color_t *)kmalloc((uint64_t)hw * hh * sizeof(fb_color_t));
    }
    if (!*bg_slot) return;

    for (uint32_t row = 0; row < hh; row++)
        for (uint32_t col = 0; col < hw; col++)
            (*bg_slot)[row * hw + col] = fb_get_pixel(hx + (int32_t)col, hy + (int32_t)row);
}

 




static void fxapp_draw_icon_generic(int32_t icx, int32_t icy, fb_color_t *clean_bg,
                                    bool hovered, bool loaded, const png_image_t *img,
                                    const char *fallback_text, const char *label) {
    int32_t  hx = icx - FXAPP_ICON_HALO_PAD;
    int32_t  hy = icy - FXAPP_ICON_HALO_PAD;
    uint32_t hw = FXAPP_ICON_W + 2u * FXAPP_ICON_HALO_PAD;
    uint32_t hh = FXAPP_ICON_H + 2u * FXAPP_ICON_HALO_PAD;

    if (clean_bg) {
        for (uint32_t row = 0; row < hh; row++)
            for (uint32_t col = 0; col < hw; col++)
                fb_put_pixel(hx + (int32_t)col, hy + (int32_t)row, clean_bg[row * hw + col]);
    }

    if (loaded && img && img->pixels) {
        tb_blit_scaled(img, icx, icy, FXAPP_ICON_W, FXAPP_ICON_H);
    } else {
         
        fb_fill_rect(icx, icy, FXAPP_ICON_W, FXAPP_ICON_H, FB_LIGHT_GRAY);
        fb_draw_rect(icx, icy, FXAPP_ICON_W, FXAPP_ICON_H, FB_DARK_GRAY, 2);
        int32_t tw = (int32_t)fb_text_width(fallback_text);
        fb_draw_string(icx + (int32_t)((FXAPP_ICON_W - (uint32_t)(tw > 0 ? tw : 0)) / 2),
                       icy + (int32_t)(FXAPP_ICON_H / 2u) - 8,
                       fallback_text, FB_BLACK, FB_LIGHT_GRAY);
    }

     

    {
        int32_t lw = (int32_t)fb_text_width(label);
        int32_t lx = icx + (int32_t)((FXAPP_ICON_W - (uint32_t)(lw > 0 ? lw : 0)) / 2);
        int32_t ly = icy + (int32_t)FXAPP_ICON_H + FXAPP_ICON_HALO_PAD + 4;
        fb_draw_string(lx + 1, ly + 1, label, 0x000000U, FB_TRANSPARENT_BG);      /* soft shadow keeps it readable on photos */
        fb_draw_string(lx, ly, label, FB_WHITE, FB_TRANSPARENT_BG);
    }
    if (hovered) ui_overlay_round(hx, hy, hw, hh, 9, 0xFFFFFFU, 105);             /* translucent white over the icon */
}

 
static void fxapp_capture_icon_bg(void) {
    int32_t icx, icy;
    icon_rect(&icx, &icy);
    fxapp_capture_icon_bg_generic(icx, icy, &g_fxapp_icon_clean_bg);
}

static void fxapp_draw_icon(bool hovered) {
    int32_t icx, icy;
    icon_rect(&icx, &icy);
    fxapp_draw_icon_generic(icx, icy, g_fxapp_icon_clean_bg, hovered,
                            g_fxapp_icon_loaded, &g_fxapp_icon_img, "PC", g_fxapp_title);
}

 
static void calc_capture_icon_bg(void) {
    int32_t icx, icy;
    calc_icon_rect(&icx, &icy);
    fxapp_capture_icon_bg_generic(icx, icy, &g_calc_icon_clean_bg);
}

static void calc_draw_icon(bool hovered) {
    int32_t icx, icy;
    calc_icon_rect(&icx, &icy);
    fxapp_draw_icon_generic(icx, icy, g_calc_icon_clean_bg, hovered,
                            g_calc_icon_loaded, &g_calc_icon_img, "+-", g_calc_title);
}

 
static void syslogs_capture_icon_bg(void) {
    int32_t icx, icy;
    syslogs_icon_rect(&icx, &icy);
    fxapp_capture_icon_bg_generic(icx, icy, &g_syslogs_icon_clean_bg);
}

static void syslogs_draw_icon(bool hovered) {
    int32_t icx, icy;
    syslogs_icon_rect(&icx, &icy);
    fxapp_draw_icon_generic(icx, icy, g_syslogs_icon_clean_bg, hovered,
                            g_syslogs_icon_loaded, &g_syslogs_icon_img, "LG", g_syslogs_title);
}

 
static void browser_capture_icon_bg(void) {
    int32_t icx, icy;
    browser_icon_rect(&icx, &icy);
    fxapp_capture_icon_bg_generic(icx, icy, &g_browser_icon_clean_bg);
}

static void browser_draw_icon(bool hovered) {
    int32_t icx, icy;
    browser_icon_rect(&icx, &icy);
     



    fxapp_draw_icon_generic(icx, icy, g_browser_icon_clean_bg, hovered,
                            g_browser_icon_loaded, &g_browser_icon_img, "WWW", "");
}

static void musl_capture_icon_bg(void) {
    int32_t icx, icy;
    musl_icon_rect(&icx, &icy);
    fxapp_capture_icon_bg_generic(icx, icy, &g_musl_icon_clean_bg);
}

static void musl_draw_icon(bool hovered) {
    int32_t icx, icy;
    musl_icon_rect(&icx, &icy);
    fxapp_draw_icon_generic(icx, icy, g_musl_icon_clean_bg, hovered,
                            g_musl_icon_loaded, &g_musl_icon_img, "LIBC", g_musl_title);
}

 









#define FM_ICON_W        64u
#define FM_ICON_H        64u
#define FM_CELL_W          96    
#define FM_CELL_H          96    
#define FM_GRID_PAD          8   
#define FM_PATH_MAX        256
#define FM_MAX_ENTRIES      32   
#define FM_LABEL_MAX_CH     11   

typedef enum {
    FM_KIND_DRIVE = 0,    
    FM_KIND_DIR,          
    FM_KIND_FILE,         
    FM_KIND_UP,           
} fm_kind_t;

typedef struct {
    fm_kind_t kind;
    char      label[VFS_MAX_NAME + 1];    
    char      drive_path[FM_PATH_MAX];    
} fm_entry_t;

typedef enum { FM_VIEW_DRIVES, FM_VIEW_DIR } fm_view_t;

static fm_view_t   g_fm_view       = FM_VIEW_DRIVES;
static char        g_fm_cur_path[FM_PATH_MAX]   = "/";
static char        g_fm_drive_root[FM_PATH_MAX] = "/";   


static fm_entry_t  g_fm_entries[FM_MAX_ENTRIES];
static int         g_fm_entry_count = 0;

static png_image_t g_fm_icon_disk;    static int g_fm_icon_disk_loaded   = 0;
static png_image_t g_fm_icon_folder;  static int g_fm_icon_folder_loaded = 0;
static png_image_t g_fm_icon_file;    static int g_fm_icon_file_loaded   = 0;

 

static void fm_path_join(const char *base, const char *name, char *out, size_t out_sz) {
    strlcpy(out, base, out_sz);
    size_t n = strlen(out);
    if (n == 0 || out[n - 1] != '/') {
        if (n + 1 < out_sz) { out[n] = '/'; out[n + 1] = '\0'; }
    }
    size_t cur = strlen(out);
    if (cur < out_sz) strncat(out, name, out_sz - cur - 1);
}

 
static void fm_path_up(char *path) {
    size_t n = strlen(path);
    while (n > 1 && path[n - 1] == '/') path[--n] = '\0';
    char *slash = strrchr(path, '/');
    if (!slash) { path[0] = '/'; path[1] = '\0'; return; }
    if (slash == path) { path[1] = '\0'; return; }    
    *slash = '\0';
}

 










static void fm_ensure_assets_loaded(void) {
    static bool ok = false;
    if (ok) return;

    bool all_ok = true;

    if (!g_fm_icon_disk_loaded) {
        g_fm_icon_disk.pixels = NULL;
        if (fxapp_load_png_asset("disk.png", FM_ICON_W, FM_ICON_H, &g_fm_icon_disk))
            g_fm_icon_disk_loaded = 1;
        else
            all_ok = false;
    }

    if (!g_fm_icon_folder_loaded) {
        g_fm_icon_folder.pixels = NULL;
        if (fxapp_load_png_asset("folder.png", FM_ICON_W, FM_ICON_H, &g_fm_icon_folder))
            g_fm_icon_folder_loaded = 1;
        else
            all_ok = false;
    }

    if (!g_fm_icon_file_loaded) {
        g_fm_icon_file.pixels = NULL;
        if (fxapp_load_png_asset("file.png", FM_ICON_W, FM_ICON_H, &g_fm_icon_file))
            g_fm_icon_file_loaded = 1;
        else
            all_ok = false;
    }

     

    if (all_ok) ok = true;
    else DBG_MSG("FXA", "my computer: some icons (disk/folder/file.png) failed to load, will retry");
}

 
static void fm_reload_drives(void) {
    g_fm_entry_count = 0;

    int n = vfs_mount_count();
    for (int i = 0; i < n && g_fm_entry_count < FM_MAX_ENTRIES; i++) {
        char path[FM_PATH_MAX];
        char dev[32];
        if (!vfs_mount_info(i, path, sizeof(path), dev, sizeof(dev))) continue;

        fm_entry_t *e = &g_fm_entries[g_fm_entry_count++];
        e->kind = FM_KIND_DRIVE;
        strlcpy(e->drive_path, path, sizeof(e->drive_path));
         

        strlcpy(e->label, dev[0] ? dev : path, sizeof(e->label));
    }
    DBG_VAL("FXA", "my computer: vfs mounts", (uint64_t)n);
    DBG_VAL("FXA", "my computer: drives found", (uint64_t)g_fm_entry_count);
}

 

static void fm_reload_dir(const char *path) {
    g_fm_entry_count = 0;

    if (g_fm_entry_count < FM_MAX_ENTRIES) {
        fm_entry_t *up = &g_fm_entries[g_fm_entry_count++];
        up->kind = FM_KIND_UP;
        strlcpy(up->label, "..", sizeof(up->label));
    }

    int fd = vfs_open(path, O_DIRECTORY);
    if (fd < 0) {
        DBG_VAL("FXA", "my computer: vfs_open(dir) failed, rc", (uint64_t)(int64_t)fd);
        return;
    }

    for (uint32_t idx = 0; g_fm_entry_count < FM_MAX_ENTRIES; idx++) {
        vfs_dirent_t de;
        if (vfs_readdir(fd, idx, &de) != VFS_OK) break;

        fm_entry_t *e = &g_fm_entries[g_fm_entry_count++];
        e->kind = (de.type == VFS_TYPE_DIR) ? FM_KIND_DIR : FM_KIND_FILE;
        strlcpy(e->label, de.name, sizeof(e->label));
         
        dbg_puts("[FXA]   entry '"); dbg_puts(de.name);
        dbg_puts(de.type == VFS_TYPE_DIR ? "' DIR\n" : "' FILE\n");
    }
    vfs_close(fd);
    dbg_puts("[FXA] my computer: dir '"); dbg_puts(path); dbg_puts("'\n");
    DBG_VAL("FXA", "my computer: dir entries", (uint64_t)g_fm_entry_count);
}

 










static volatile bool g_fm_busy = false;

 

static void fm_reset(void) {
    if (g_fm_busy) {
        DBG_MSG("FXA", "my computer: reset ignored (reentrant, I/O in progress)");
        return;
    }
    g_fm_busy = true;
    uint64_t fm_flags = fm_io_cli();

    g_fm_view = FM_VIEW_DRIVES;
    strlcpy(g_fm_cur_path,   "/", sizeof(g_fm_cur_path));
    strlcpy(g_fm_drive_root, "/", sizeof(g_fm_drive_root));
    fm_ensure_assets_loaded();
    fm_reload_drives();

    fm_io_sti(fm_flags);
    g_fm_busy = false;
}

static int fm_cols(uint32_t content_w) {
    int c = (int)((content_w - 2u * FM_GRID_PAD) / FM_CELL_W);
    return (c > 0) ? c : 1;
}

 

static void fm_cell_origin(int idx, uint32_t content_w, int32_t *cx, int32_t *cy) {
    int cols = fm_cols(content_w);
    int col = idx % cols;
    int row = idx / cols;
    *cx = FM_GRID_PAD + col * FM_CELL_W;
    *cy = FM_GRID_PAD + row * FM_CELL_H;
}

static void fm_draw_entry_icon(fm_kind_t kind, int32_t x, int32_t y) {
    png_image_t *img = NULL;
    int loaded = 0;

    switch (kind) {
        case FM_KIND_DRIVE:
            img = &g_fm_icon_disk;   loaded = g_fm_icon_disk_loaded;   break;
        case FM_KIND_DIR:
        case FM_KIND_UP:
            img = &g_fm_icon_folder; loaded = g_fm_icon_folder_loaded; break;
        case FM_KIND_FILE:
        default:
            img = &g_fm_icon_file;   loaded = g_fm_icon_file_loaded;   break;
    }

    if (loaded && img->pixels) {
        fxapp_blit_png(x, y, img);
    } else {
         


        fb_color_t bg;
        const char *hint;
        switch (kind) {
            case FM_KIND_DRIVE: bg = 0xB0C4DEU; hint = "D"; break;   
            case FM_KIND_FILE:  bg = FB_LIGHT_GRAY; hint = "F"; break;
            case FM_KIND_UP:    bg = 0xE8D080U; hint = "^"; break;   
            case FM_KIND_DIR:
            default:            bg = 0xE8D080U; hint = "/"; break;  
        }
        fb_fill_rect(x, y, FM_ICON_W, FM_ICON_H, bg);
        fb_draw_rect(x, y, FM_ICON_W, FM_ICON_H, FB_DARK_GRAY, 1);
        fb_draw_string(x + (int32_t)(FM_ICON_W / 2u) - 4, y + (int32_t)(FM_ICON_H / 2u) - 8,
                       hint, FB_BLACK, bg);
    }
}

 

static void fm_label_fit(const char *name, char *out, size_t out_sz) {
    size_t n = strlen(name);
    if (n >= out_sz) n = out_sz - 1;
    for (size_t i = 0; i < n; i++) out[i] = name[i];
    out[n] = '\0';
    if (n >= FM_LABEL_MAX_CH && out_sz > FM_LABEL_MAX_CH) {
        out[FM_LABEL_MAX_CH - 1] = '.';
        out[FM_LABEL_MAX_CH] = '\0';
    }
}

 



static void fm_draw(int win_id) {
    ui_window_t *win = &g_windows[win_id];
    int32_t  base_x   = win->x;
    int32_t  base_y   = win->y + (int32_t)UI_WIN_TITLEBAR_H;
    uint32_t content_w = win->w;
    uint32_t content_h = win->h - UI_WIN_TITLEBAR_H;

    if (g_fm_entry_count == 0) {
        const char *msg = (g_fm_view == FM_VIEW_DRIVES) ? "No disks" : "Folder is empty";
        int32_t tw = (int32_t)fb_text_width(msg);
        int32_t tx = base_x + (int32_t)((content_w - (uint32_t)(tw > 0 ? tw : 0)) / 2u);
        int32_t ty = base_y + (int32_t)((content_h - FB_FONT_H) / 2u);
        fb_draw_string(tx, ty, msg, FB_GRAY, FB_WHITE);
        return;
    }

    for (int i = 0; i < g_fm_entry_count; i++) {
        int32_t ox, oy;
        fm_cell_origin(i, content_w, &ox, &oy);
        if ((uint32_t)(oy + FM_CELL_H) > content_h) break;   

        int32_t icon_x = base_x + ox + (int32_t)((FM_CELL_W - (int32_t)FM_ICON_W) / 2);
        int32_t icon_y = base_y + oy;
        fm_draw_entry_icon(g_fm_entries[i].kind, icon_x, icon_y);

        char label[FM_LABEL_MAX_CH + 1];
        fm_label_fit(g_fm_entries[i].label, label, sizeof(label));
        int32_t lw = (int32_t)fb_text_width(label);
        int32_t label_x = base_x + ox + (int32_t)((FM_CELL_W - (uint32_t)(lw > 0 ? lw : 0)) / 2);
        int32_t label_y = icon_y + (int32_t)FM_ICON_H + 4;
        fb_draw_string(label_x, label_y, label, FB_BLACK, FB_WHITE);
    }
}

 




static void fm_handle_click(int win_id, int32_t x, int32_t y) {
     







    if (g_fm_busy) {
        DBG_MSG("FXA", "my computer: click ignored (reentrant, I/O in progress)");
        return;
    }
    g_fm_busy = true;
    uint64_t fm_flags = fm_io_cli();

    ui_window_t *win = &g_windows[win_id];

    int32_t lx = x - win->x - FM_GRID_PAD;
    int32_t ly = y - win->y - (int32_t)UI_WIN_TITLEBAR_H - FM_GRID_PAD;
    bool handled = false;

    if (lx >= 0 && ly >= 0) {
        int cols = fm_cols(win->w);
        int col = lx / FM_CELL_W;
        int row = ly / FM_CELL_H;

        if (col >= 0 && col < cols) {
            int idx = row * cols + col;

            if (idx >= 0 && idx < g_fm_entry_count) {
                fm_entry_t *e = &g_fm_entries[idx];

                switch (e->kind) {
                    case FM_KIND_DRIVE:
                        g_fm_view = FM_VIEW_DIR;
                        strlcpy(g_fm_cur_path,   e->drive_path, sizeof(g_fm_cur_path));
                        strlcpy(g_fm_drive_root, e->drive_path, sizeof(g_fm_drive_root));
                        fm_reload_dir(g_fm_cur_path);
                        handled = true;
                        break;

                    case FM_KIND_UP:
                        if (strcmp(g_fm_cur_path, g_fm_drive_root) == 0) {
                             
                            g_fm_view = FM_VIEW_DRIVES;
                            fm_reload_drives();
                        } else {
                            fm_path_up(g_fm_cur_path);
                            fm_reload_dir(g_fm_cur_path);
                        }
                        handled = true;
                        break;

                    case FM_KIND_DIR: {
                        char child[FM_PATH_MAX];
                        fm_path_join(g_fm_cur_path, e->label, child, sizeof(child));
                        strlcpy(g_fm_cur_path, child, sizeof(g_fm_cur_path));
                        fm_reload_dir(g_fm_cur_path);
                        handled = true;
                        break;
                    }

                    case FM_KIND_FILE:
                    default:
                        break;    
                }
            }
        }
    }

    if (handled) {
        ui_win_draw(win_id);
        fm_draw(win_id);
        fb_flip();
    }

    fm_io_sti(fm_flags);
    g_fm_busy = false;
}

 



















#define FMDLG_WIN_W          300u
#define FMDLG_WIN_H          150u
#define FMDLG_NAME_MAX       VFS_MAX_NAME    

#define FMDLG_LABEL_X          16
#define FMDLG_LABEL_Y           8

#define FMDLG_INPUT_X          16
#define FMDLG_INPUT_Y          30
#define FMDLG_INPUT_H          28u
#define FMDLG_INPUT_BG      FB_WHITE
#define FMDLG_INPUT_BORDER  0x808080U
#define FMDLG_INPUT_FG      FB_BLACK

#define FMDLG_BTN_W             90u
#define FMDLG_BTN_H             32u
#define FMDLG_BTN_MARGIN        16
#define FMDLG_BTN_BG        0x2266CCU    
#define FMDLG_BTN_FG        FB_WHITE

typedef enum { FMDLG_NONE = 0, FMDLG_FOLDER, FMDLG_FILE } fmdlg_kind_t;

static int          g_fmdlg_win_id     = -1;
static fmdlg_kind_t g_fmdlg_kind       = FMDLG_NONE;
static char         g_fmdlg_target[FM_PATH_MAX] = "/";   
static int          g_fmdlg_target_win = -1;              
static char         g_fmdlg_text[VFS_MAX_NAME + 1] = "";
static int          g_fmdlg_text_len   = 0;

static void fmdlg_input_rect(int win_id, int32_t *ix, int32_t *iy, uint32_t *iw, uint32_t *ih) {
    ui_window_t *win = &g_windows[win_id];
    *ix = win->x + FMDLG_INPUT_X;
    *iy = win->y + (int32_t)UI_WIN_TITLEBAR_H + FMDLG_INPUT_Y;
    *iw = win->w - 2u * (uint32_t)FMDLG_INPUT_X;
    *ih = FMDLG_INPUT_H;
}

static void fmdlg_btn_rect(int win_id, int32_t *bx, int32_t *by, uint32_t *bw, uint32_t *bh) {
    ui_window_t *win = &g_windows[win_id];
    *bw = FMDLG_BTN_W;
    *bh = FMDLG_BTN_H;
    *bx = win->x + (int32_t)win->w - (int32_t)FMDLG_BTN_W - FMDLG_BTN_MARGIN;
    *by = win->y + (int32_t)win->h - (int32_t)FMDLG_BTN_H - FMDLG_BTN_MARGIN;
}

 

static void fmdlg_draw(int win_id) {
    if (win_id < 0 || win_id >= (int)UI_MAX_WINDOWS) return;
    ui_window_t *win = &g_windows[win_id];
    if (!win->used) return;

    int32_t  base_x    = win->x;
    int32_t  base_y    = win->y + (int32_t)UI_WIN_TITLEBAR_H;
    uint32_t content_h = (win->h > UI_WIN_TITLEBAR_H) ? win->h - UI_WIN_TITLEBAR_H : 0;
    fb_fill_rect(base_x, base_y, win->w, content_h, UI_WIN_BODY_BG);

    fb_draw_string(base_x + FMDLG_LABEL_X, base_y + FMDLG_LABEL_Y,
                   "Name:", FB_BLACK, UI_WIN_BODY_BG);

    int32_t ix, iy; uint32_t iw, ih;
    fmdlg_input_rect(win_id, &ix, &iy, &iw, &ih);
    fb_fill_rect(ix, iy, iw, ih, FMDLG_INPUT_BG);
    fb_draw_rect(ix, iy, iw, ih, FMDLG_INPUT_BORDER, 1);

     

    int32_t tx = ix + 6;
    int32_t ty = iy + (int32_t)((ih - FB_FONT_H) / 2u);
    int max_chars = (int)((iw > 12u ? iw - 12u : 0) / FB_FONT_W);
    if (max_chars < 1) max_chars = 1;
    const char *show = g_fmdlg_text;
    if (g_fmdlg_text_len > max_chars) show = g_fmdlg_text + (g_fmdlg_text_len - max_chars);
    fb_draw_string(tx, ty, show, FMDLG_INPUT_FG, FMDLG_INPUT_BG);

    int32_t bx, by; uint32_t bw, bh;
    fmdlg_btn_rect(win_id, &bx, &by, &bw, &bh);
    fb_fill_rect(bx, by, bw, bh, FMDLG_BTN_BG);
    const char *label = "Create";
    int32_t lw = (int32_t)fb_text_width(label);
    fb_draw_string(bx + (int32_t)((bw - (uint32_t)(lw > 0 ? lw : 0)) / 2u),
                   by + (int32_t)((bh - FB_FONT_H) / 2u), label, FMDLG_BTN_FG, FMDLG_BTN_BG);
}

 


static void fmdlg_open(fmdlg_kind_t kind, int target_win_id) {
    if (g_fmdlg_win_id >= 0 && g_windows[g_fmdlg_win_id].used) {
        ui_win_close(g_fmdlg_win_id);
        g_fmdlg_win_id = -1;
    }

    g_fmdlg_kind       = kind;
    g_fmdlg_target_win = target_win_id;
    strlcpy(g_fmdlg_target, g_fm_cur_path, sizeof(g_fmdlg_target));
    g_fmdlg_text[0]    = '\0';
    g_fmdlg_text_len   = 0;

    const char *title = (kind == FMDLG_FOLDER) ? "Create Folder" : "Create File";
    g_fmdlg_win_id = ui_win_create(title, FMDLG_WIN_W, FMDLG_WIN_H, -1);
    if (g_fmdlg_win_id >= 0) {
        fmdlg_draw(g_fmdlg_win_id);
        fb_flip();
    }
}

 


static void fmdlg_do_create(void) {
    if (g_fmdlg_win_id < 0 || g_fmdlg_kind == FMDLG_NONE) return;
    if (g_fmdlg_text_len == 0) return;    

    char path[FM_PATH_MAX];
    fm_path_join(g_fmdlg_target, g_fmdlg_text, path, sizeof(path));

    if (g_fmdlg_kind == FMDLG_FOLDER) {
         



        int mr = vfs_mkdir(path);
        if (mr < 0) {
            DBG_RC("FXA", "vfs_mkdir failed, rc", mr);
            return;    
        }
    } else {
        int fd = vfs_open(path, O_WRONLY | O_CREAT | O_TRUNC);
        if (fd < 0) {
            DBG_RC("FXA", "create file failed, rc", fd);
            return;
        }
        vfs_close(fd);
    }
    dbg_puts("[FXA] created '"); dbg_puts(path);
    dbg_puts(g_fmdlg_kind == FMDLG_FOLDER ? "' (folder)\n" : "' (file)\n");

    int target_win = g_fmdlg_target_win;
    int win_id     = g_fmdlg_win_id;
    g_fmdlg_win_id  = -1;
    g_fmdlg_kind    = FMDLG_NONE;
    ui_win_close(win_id);
    if (target_win >= 0 && g_windows[target_win].used && g_windows[target_win].open)
        ui_focus_set(target_win);

    if (target_win >= 0 && target_win == g_fxapp_win_id &&
        g_windows[target_win].used && g_windows[target_win].open &&
        g_fm_view == FM_VIEW_DIR && strcmp(g_fm_cur_path, g_fmdlg_target) == 0) {
        fm_reload_dir(g_fm_cur_path);
        ui_win_draw(target_win);
        fm_draw(target_win);
    }
    fb_flip();
}

 


static void fmdlg_handle_click(int win_id, int32_t x, int32_t y) {
    int32_t bx, by; uint32_t bw, bh;
    fmdlg_btn_rect(win_id, &bx, &by, &bw, &bh);
    if (point_in_rect(x, y, bx, by, bw, bh)) fmdlg_do_create();
}

 




static void ui_kbd_drain_unclaimed(void) {
    if (g_focus_win >= 0 && g_focus_win < (int)UI_MAX_WINDOWS) {
        const ui_window_t *w = &g_windows[g_focus_win];
        if (w->used && w->open && !w->minimized) {
            if (w->owner_pid > 0) return;
            if (g_focus_win == g_fmdlg_win_id) return;
        }
    }
    char ch;
    while (usb_hid_kbd_read_char(&ch)) { }
}

 



static void fmdlg_poll_keyboard(void) {
    if (g_fmdlg_win_id < 0 || !g_windows[g_fmdlg_win_id].used || !g_windows[g_fmdlg_win_id].open)
        return;
    if (g_focus_win != g_fmdlg_win_id) return;    

    char ch;
    bool changed = false;
    while (usb_hid_kbd_read_char(&ch)) {
        if (ch == '\n') {
            fmdlg_do_create();
            return;    
        } else if (ch == '\b') {
            if (g_fmdlg_text_len > 0) {
                g_fmdlg_text[--g_fmdlg_text_len] = '\0';
                changed = true;
            }
        } else if (ch == '\t') {
             
        } else if (g_fmdlg_text_len < (int)FMDLG_NAME_MAX) {
            g_fmdlg_text[g_fmdlg_text_len++] = ch;
            g_fmdlg_text[g_fmdlg_text_len] = '\0';
            changed = true;
        }
    }

    if (changed) {
        fmdlg_draw(g_fmdlg_win_id);
        fb_flip();
    }
}

 







#define FMCTX_W               170u
#define FMCTX_ITEM_H           28u
#define FMCTX_PAD               6
#define FMCTX_H        (2u * FMCTX_PAD + 2u * FMCTX_ITEM_H)    
#define FMCTX_BG            0x2B2B2BU
#define FMCTX_BORDER        0x000000U
#define FMCTX_ITEM_BG_HOVER 0x454545U
#define FMCTX_ITEM_FG       0xE8E8E8U

static bool        g_fmctx_open   = false;
static int         g_fmctx_hover  = -1;    
 

static int         g_fmctx_mode   = 0;
static int         g_fmctx_n      = 2;     
static char        g_fmctx_dir[FM_PATH_MAX];             
static char        g_fmctx_name[VFS_MAX_NAME + 1];       
static bool        g_fmctx_is_dir = false;
static int32_t     g_fmctx_x = 0, g_fmctx_y = 0;
static int         g_fmctx_win_id = -1;    
static fb_color_t *g_fmctx_saved_bg = NULL;

static uint32_t fmctx_h(void) {
    return 2u * (uint32_t)FMCTX_PAD + (uint32_t)g_fmctx_n * FMCTX_ITEM_H;
}

static void fmctx_item_rect(int idx, int32_t mx, int32_t my,
                            int32_t *ix, int32_t *iy, uint32_t *iw, uint32_t *ih) {
    *ix = mx + FMCTX_PAD;
    *iy = my + FMCTX_PAD + idx * (int32_t)FMCTX_ITEM_H;
    *iw = FMCTX_W - 2u * FMCTX_PAD;
    *ih = FMCTX_ITEM_H;
}

static void fmctx_save_bg(int32_t mx, int32_t my) {
    if (!g_fmctx_saved_bg) {
        g_fmctx_saved_bg = (fb_color_t *)kmalloc(
            (uint64_t)FMCTX_W * FMCTX_H * sizeof(fb_color_t));
    }
    if (!g_fmctx_saved_bg) return;
    for (uint32_t row = 0; row < fmctx_h(); row++)
        for (uint32_t col = 0; col < FMCTX_W; col++)
            g_fmctx_saved_bg[row * FMCTX_W + col] =
                fb_get_pixel(mx + (int32_t)col, my + (int32_t)row);
}

static void fmctx_restore_bg(int32_t mx, int32_t my) {
    if (!g_fmctx_saved_bg) return;
    for (uint32_t row = 0; row < fmctx_h(); row++)
        for (uint32_t col = 0; col < FMCTX_W; col++)
            fb_put_pixel(mx + (int32_t)col, my + (int32_t)row,
                        g_fmctx_saved_bg[row * FMCTX_W + col]);
    fb_flip();
}

static void fmctx_draw(void) {
    int32_t mx = g_fmctx_x, my = g_fmctx_y;
    fb_fill_rect(mx, my, FMCTX_W, fmctx_h(), FMCTX_BG);
    fb_draw_rect(mx, my, FMCTX_W, fmctx_h(), FMCTX_BORDER, 1);

    static const char *labels_create[2] = { "Create Folder", "Create File" };
    static const char *labels_entry[1]  = { "Delete" };
    const char **labels = (g_fmctx_mode == 1) ? labels_entry : labels_create;
    for (int i = 0; i < g_fmctx_n; i++) {
        int32_t ix, iy; uint32_t iw, ih;
        fmctx_item_rect(i, mx, my, &ix, &iy, &iw, &ih);
        fb_color_t bg = (g_fmctx_hover == i) ? FMCTX_ITEM_BG_HOVER : FMCTX_BG;
        fb_fill_rect(ix, iy, iw, ih, bg);
        int32_t tx = ix + 8;
        int32_t ty = iy + (int32_t)((ih - FB_FONT_H) / 2u);
        fb_draw_string(tx, ty, labels[i], FMCTX_ITEM_FG, bg);
    }
    fb_flip();
}

 


static int fm_hit_test(int win_id, int32_t x, int32_t y) {
    ui_window_t *win = &g_windows[win_id];
    int32_t lx = x - win->x - FM_GRID_PAD;
    int32_t ly = y - win->y - (int32_t)UI_WIN_TITLEBAR_H - FM_GRID_PAD;
    if (lx < 0 || ly < 0) return -1;

    int cols = fm_cols(win->w);
    int col = lx / FM_CELL_W;
    int row = ly / FM_CELL_H;
    if (col >= cols) return -1;

    int idx = row * cols + col;
    if (idx < 0 || idx >= g_fm_entry_count) return -1;

    int32_t ox, oy;
    fm_cell_origin(idx, win->w, &ox, &oy);
    if ((uint32_t)(oy + FM_CELL_H) > win->h - UI_WIN_TITLEBAR_H) return -1;
    return idx;
}

 









#define FM_DEL_MAX_DEPTH 8
static int fm_delete_path(const char *path, bool is_dir, int depth) {
    if (!is_dir) return vfs_unlink(path);
    if (depth >= FM_DEL_MAX_DEPTH) return VFS_ERR_BUSY;

    uint32_t skip = 0;
    for (uint32_t guard = 0; guard < 4096; guard++) {
        int fd = vfs_open(path, O_DIRECTORY);
        if (fd < 0) return fd;

        vfs_dirent_t de;
        int rr = vfs_readdir(fd, skip, &de);
        vfs_close(fd);
        if (rr != VFS_OK) break;

        char child[FM_PATH_MAX];
        fm_path_join(path, de.name, child, sizeof(child));
        int cr = fm_delete_path(child, de.type == VFS_TYPE_DIR, depth + 1);
        if (cr < 0) {
            DBG_RC("FXA", "delete child failed, rc", cr);
            skip++;
        }
    }
    return vfs_rmdir(path);
}

 

static void fmctx_do_delete(void) {
    int win_id = g_fmctx_win_id;
    if (win_id < 0 || win_id >= (int)UI_MAX_WINDOWS) return;
    if (!g_windows[win_id].used || !g_windows[win_id].open) return;
    if (g_fm_busy) {
        DBG_MSG("FXA", "my computer: delete ignored (reentrant, I/O in progress)");
        return;
    }
    g_fm_busy = true;
    uint64_t fm_flags = fm_io_cli();

    char path[FM_PATH_MAX];
    fm_path_join(g_fmctx_dir, g_fmctx_name, path, sizeof(path));

    int r = fm_delete_path(path, g_fmctx_is_dir, 0);
    if (r < 0) {
        DBG_RC("FXA", "delete failed, rc", r);
    } else {
        dbg_puts("[FXA] deleted '"); dbg_puts(path);
        dbg_puts(g_fmctx_is_dir ? "' (folder)\n" : "' (file)\n");
    }

     

    if (g_fm_view == FM_VIEW_DIR && strcmp(g_fm_cur_path, g_fmctx_dir) == 0)
        fm_reload_dir(g_fm_cur_path);

    ui_win_draw(win_id);
    fm_draw(win_id);
    fb_flip();

    fm_io_sti(fm_flags);
    g_fm_busy = false;
}

 







 







static void ui_win_save_bg(int id, int32_t wx, int32_t wy) {
    ui_window_t *win = &g_windows[id];
    if (g_fb.mode != FB_MODE_LINEAR) return;

    uint64_t row_bytes = (uint64_t)win->w * g_fb.bytes_pp;
    if (!win->saved_bg) {
        win->saved_bg = (uint8_t *)kmalloc(row_bytes * win->h);
    }
    if (!win->saved_bg) return;

    const uint8_t *buf = draw_buf();
    for (uint32_t row = 0; row < win->h; row++) {
        const uint8_t *src = buf + (uint64_t)(wy + (int32_t)row) * g_fb.pitch
                                  + (uint64_t)wx * g_fb.bytes_pp;
        memcpy(win->saved_bg + (uint64_t)row * row_bytes, src, row_bytes);
    }
}

static void ui_win_restore_bg(int id, int32_t wx, int32_t wy) {
    ui_window_t *win = &g_windows[id];
    if (g_fb.mode != FB_MODE_LINEAR) return;
    if (!win->saved_bg) return;

    uint64_t row_bytes = (uint64_t)win->w * g_fb.bytes_pp;
    uint8_t *buf = draw_buf();
    for (uint32_t row = 0; row < win->h; row++) {
        uint8_t *dst = buf + (uint64_t)(wy + (int32_t)row) * g_fb.pitch
                            + (uint64_t)wx * g_fb.bytes_pp;
        memcpy(dst, win->saved_bg + (uint64_t)row * row_bytes, row_bytes);
    }
}

 











static void ui_win_capture(int id, int32_t wx, int32_t wy) {
    ui_window_t *win = &g_windows[id];
    if (g_fb.mode != FB_MODE_LINEAR) return;

    uint64_t row_bytes = (uint64_t)win->w * g_fb.bytes_pp;
    if (!win->content_bak) {
        win->content_bak = (uint8_t *)kmalloc(row_bytes * win->h);
    }
    if (!win->content_bak) return;

    const uint8_t *buf = draw_buf();
    for (uint32_t row = 0; row < win->h; row++) {
        const uint8_t *src = buf + (uint64_t)(wy + (int32_t)row) * g_fb.pitch
                                  + (uint64_t)wx * g_fb.bytes_pp;
        memcpy(win->content_bak + (uint64_t)row * row_bytes, src, row_bytes);
    }
}

static void ui_win_blit_captured(int id, int32_t wx, int32_t wy) {
    ui_window_t *win = &g_windows[id];
    if (g_fb.mode != FB_MODE_LINEAR) return;
    if (!win->content_bak) { ui_win_draw(id); return; }  

    uint64_t row_bytes = (uint64_t)win->w * g_fb.bytes_pp;
    uint8_t *buf = draw_buf();
    for (uint32_t row = 0; row < win->h; row++) {
        uint8_t *dst = buf + (uint64_t)(wy + (int32_t)row) * g_fb.pitch
                            + (uint64_t)wx * g_fb.bytes_pp;
        memcpy(dst, win->content_bak + (uint64_t)row * row_bytes, row_bytes);
    }
}

 




/* ---------------------------------------------------------------------------------------------
 *  Window compositor, step 1: private pixel buffers for user-space windows.
 *
 *  A window that asked for a buffer (SYS_WIN_GET_BUFFER) draws into memory of its own, never into the
 *  shared screen surface, so it can no longer scribble over the desktop, over a window that lies above it
 *  or over a hidden window.  When the app says "frame done" (SYS_WIN_PRESENT) - and whenever the kernel
 *  redraws the window - the kernel copies the buffer into the surface, skipping everything that a window
 *  with a higher slot number covers.  Pitch and capacity of the buffer are fixed for the life of the slot,
 *  so a resize only changes how much of it is used and the app's mapping never moves.
 *  Windows that did not ask for a buffer keep the old direct-surface behaviour.
 * --------------------------------------------------------------------------------------------- */
#define UI_UB_MAX_BYTES (16u * 1024u * 1024u)
typedef struct { uint8_t *ptr; uint32_t pitch, cap_w, cap_h; uint64_t bytes; int32_t mapped_pid; } ui_ub_t;
static ui_ub_t g_ub[UI_MAX_WINDOWS];

typedef struct { uint8_t *ptr; uint32_t pitch, cap_w, cap_h; uint64_t bytes; } ui_ub_info_t;

/* Makes sure slot `id` has its buffer (allocated on first use, recycled between windows of the slot). */
int ui_win_ub_acquire(int id, ui_ub_info_t *out) {
    if (id < 0 || id >= (int)UI_MAX_WINDOWS || !out) return -1;
    ui_window_t *win = &g_windows[id];
    if (!win->used || !win->open || g_fb.bytes_pp != 4) return -1;
    ui_ub_t *u = &g_ub[id];
    if (!u->ptr) {
        uint32_t cw = g_fb.width < 1024u ? 1024u : (g_fb.width > 4096u ? 4096u : g_fb.width);
        uint32_t ch = g_fb.height < 768u ? 768u : g_fb.height;
        uint32_t pitch = cw * 4u, rows = UI_UB_MAX_BYTES / pitch;
        if (ch > rows) ch = rows;
        uint64_t bytes = (uint64_t)pitch * ch;
        uint8_t *p = (uint8_t *)kmalloc(bytes);
        if (!p) return -1;
        memset(p, 0, bytes);
        u->ptr = p; u->pitch = pitch; u->cap_w = cw; u->cap_h = ch; u->bytes = bytes; u->mapped_pid = 0;
    }
    win->ub_on = true;
    out->ptr = u->ptr; out->pitch = u->pitch; out->cap_w = u->cap_w; out->cap_h = u->cap_h; out->bytes = u->bytes;
    return 0;
}
int ui_win_ub_info(int id, uint64_t *kva, uint32_t *pitch, uint32_t *cap_w, uint32_t *cap_h, uint64_t *bytes) {
    ui_ub_info_t i;
    if (ui_win_ub_acquire(id, &i) != 0) return -1;
    *kva = (uint64_t)(uintptr_t)i.ptr; *pitch = i.pitch; *cap_w = i.cap_w; *cap_h = i.cap_h; *bytes = i.bytes;
    return 0;
}
int32_t ui_win_ub_mapped_pid(int id) { return (id >= 0 && id < (int)UI_MAX_WINDOWS) ? g_ub[id].mapped_pid : 0; }
void    ui_win_ub_set_mapped(int id, int32_t pid) { if (id >= 0 && id < (int)UI_MAX_WINDOWS) g_ub[id].mapped_pid = pid; }
bool    ui_win_ub_active(int id) { return id >= 0 && id < (int)UI_MAX_WINDOWS && g_windows[id].used && g_windows[id].ub_on; }

/* run of pixels starting at x on row sy that is (not) covered by a window ABOVE slot `self` */
static int32_t ub_run(int32_t x, int32_t sy, int self, bool *covered) {
    int32_t end = 0x7FFFFFFF; bool cov = false;
    for (int i = self + 1; i < (int)UI_MAX_WINDOWS; i++) {
        const ui_window_t *w = &g_windows[i];
        if (!w->used || !w->open || w->minimized) continue;
        if (sy < w->y || sy >= w->y + (int32_t)w->h) continue;
        int32_t l = w->x, r = w->x + (int32_t)w->w;
        if (x >= l && x < r) { cov = true; if (r < end) end = r; }
        else if (l > x && l < end) end = l;
    }
    *covered = cov;
    return end;
}

/* Copies a rectangle (client coordinates) of the window's buffer to the screen surface. */
void ui_win_ub_present(int id, int32_t rx, int32_t ry, int32_t rw, int32_t rh) {
    if (id < 0 || id >= (int)UI_MAX_WINDOWS) return;
    ui_window_t *win = &g_windows[id];
    ui_ub_t *u = &g_ub[id];
    if (!win->used || !win->open || win->minimized || !win->ub_on || !u->ptr) return;
    if (g_fb.mode != FB_MODE_LINEAR || g_fb.bytes_pp != 4) return;
    int32_t cx = win->x, cy = win->y + (int32_t)UI_WIN_TITLEBAR_H;
    int32_t cw = (int32_t)win->w, ch = (int32_t)win->h - (int32_t)UI_WIN_TITLEBAR_H;
    if (cw > (int32_t)u->cap_w) cw = (int32_t)u->cap_w;
    if (ch > (int32_t)u->cap_h) ch = (int32_t)u->cap_h;
    if (rx < 0) { rw += rx; rx = 0; }
    if (ry < 0) { rh += ry; ry = 0; }
    if (rw > cw - rx) rw = cw - rx;
    if (rh > ch - ry) rh = ch - ry;
    if (rw <= 0 || rh <= 0) return;
    uint8_t *dst = draw_buf();
    int32_t sw = (int32_t)g_fb.width, sh = (int32_t)g_fb.height;
    int32_t fx0 = 0x7FFFFFFF, fy0 = 0x7FFFFFFF, fx1 = -1, fy1 = -1;
    /* the timer interrupt moves / resizes windows: it must not do that half-way through this copy */
    uint64_t irq_fl; __asm__ volatile ("pushfq; popq %0; cli" : "=r"(irq_fl) :: "memory");
    for (int32_t row = 0; row < rh; row++) {
        int32_t sy = cy + ry + row;
        if (sy < 0 || sy >= sh) continue;
        int32_t x = cx + rx, xe = cx + rx + rw;
        if (x < 0) x = 0;
        if (xe > sw) xe = sw;
        while (x < xe) {
            bool cov; int32_t e = ub_run(x, sy, id, &cov); if (e > xe) e = xe;
            if (!cov) {
                memcpy(dst + (uint64_t)sy * g_fb.pitch + (uint64_t)x * 4u,
                       u->ptr + (uint64_t)(ry + row) * u->pitch + (uint64_t)(x - cx) * 4u, (uint64_t)(e - x) * 4u);
                if (x < fx0) fx0 = x;
                if (e > fx1) fx1 = e;
                if (sy < fy0) fy0 = sy;
                if (sy + 1 > fy1) fy1 = sy + 1;
            }
            x = e;
        }
    }
    if (irq_fl & 0x200u) __asm__ volatile ("sti" ::: "memory");
    if (fx1 > fx0 && fy1 > fy0) fb_flip_rect(fx0, fy0, (uint32_t)(fx1 - fx0), (uint32_t)(fy1 - fy0));
}

static void ui_win_draw(int id) {
    ui_window_t *win = &g_windows[id];
    int32_t wx = win->x, wy = win->y;

    fb_fill_rect(wx, wy, win->w, win->h, UI_WIN_BODY_BG);
    fb_draw_rect(wx, wy, win->w, win->h, UI_WIN_BORDER, 1);

    fb_fill_rect(wx, wy, win->w, UI_WIN_TITLEBAR_H, UI_WIN_TITLEBAR_BG);
    fb_draw_rect(wx, wy, win->w, UI_WIN_TITLEBAR_H, UI_WIN_BORDER, 1);

    int32_t tx = wx + 8;
    int32_t ty = wy + (int32_t)((UI_WIN_TITLEBAR_H - FB_FONT_H) / 2u);
    fb_draw_string(tx, ty, win->title, UI_WIN_TITLEBAR_FG, UI_WIN_TITLEBAR_BG);

    int32_t cx, cy, ex, ey, mx, my;
    ui_win_btn_rects(win, &cx, &cy, &ex, &ey, &mx, &my);

    if (g_fxapp_close_loaded && g_fxapp_close_img.pixels) {
        fxapp_blit_png(cx, cy, &g_fxapp_close_img);
    } else {
        fb_fill_rect(cx, cy, UI_WIN_CLOSE_SZ, UI_WIN_CLOSE_SZ, 0xC04040U);
        fb_draw_rect(cx, cy, UI_WIN_CLOSE_SZ, UI_WIN_CLOSE_SZ, UI_WIN_BORDER, 1);
        fb_draw_string(cx + (int32_t)((UI_WIN_CLOSE_SZ - FB_FONT_W) / 2u),
                       cy + (int32_t)((UI_WIN_CLOSE_SZ - FB_FONT_H) / 2u),
                       "X", FB_WHITE, 0xC04040U);
    }

    if (g_fxapp_expand_loaded && g_fxapp_expand_img.pixels) {
        fxapp_blit_png(ex, ey, &g_fxapp_expand_img);
    } else {
        fb_fill_rect(ex, ey, UI_WIN_EXPAND_SZ, UI_WIN_EXPAND_SZ, 0x606060U);
        fb_draw_rect(ex, ey, UI_WIN_EXPAND_SZ, UI_WIN_EXPAND_SZ, UI_WIN_BORDER, 1);
         
        const char *glyph = win->maximized ? "><" : "[]";
        fb_draw_string(ex + (int32_t)((UI_WIN_EXPAND_SZ - 2u * FB_FONT_W) / 2u),
                       ey + (int32_t)((UI_WIN_EXPAND_SZ - FB_FONT_H) / 2u),
                       glyph, FB_WHITE, 0x606060U);
    }

    if (g_fxapp_minimize_loaded && g_fxapp_minimize_img.pixels) {
        fxapp_blit_png(mx, my, &g_fxapp_minimize_img);
    } else {
        fb_fill_rect(mx, my, UI_WIN_MIN_SZ, UI_WIN_MIN_SZ, 0x606060U);
        fb_draw_rect(mx, my, UI_WIN_MIN_SZ, UI_WIN_MIN_SZ, UI_WIN_BORDER, 1);
        fb_draw_string(mx + (int32_t)((UI_WIN_MIN_SZ - FB_FONT_W) / 2u),
                       my + (int32_t)((UI_WIN_MIN_SZ - FB_FONT_H) / 2u),
                       "_", FB_WHITE, 0x606060U);
    }
    if (win->ub_on) ui_win_ub_present(id, 0, 0, 0x7FFFFFFF, 0x7FFFFFFF);   /* the app's own pixels, clipped by windows above */
}

static void ui_taskbar_app_btn_rect(int slot_idx, int32_t panel_y,
                                    int32_t *bx, int32_t *by, uint32_t *bw, uint32_t *bh) {
    int32_t base_x = MENU_BTN_X + (int32_t)MENU_BTN_W + (int32_t)TB_PIN_AREA_W + (int32_t)TASKBAR_APP_BTN_GAP;
    *bx = base_x + slot_idx * (int32_t)(TASKBAR_APP_BTN_W + TASKBAR_APP_BTN_GAP);
    *by = panel_y + 7;
    *bw = TASKBAR_APP_BTN_W;
    *bh = TASKBAR_H - 14u;
}

 
static void ui_taskbar_btn_label(const char *title, uint32_t max_px, char *out, size_t out_sz) {
    size_t n = strlen(title);
    if (n >= out_sz) n = out_sz - 1;
     
    for (size_t i = 0; i < n; i++) out[i] = title[i];
    out[n] = '\0';

    if (fb_text_width(out) <= max_px) return;

     
    while (n > 0) {
        n--;
        out[n] = '\0';
        char tmp[UI_WIN_TITLE_MAX + 4];
        size_t m = (n < sizeof(tmp) - 4) ? n : sizeof(tmp) - 4;
        for (size_t i = 0; i < m; i++) tmp[i] = out[i];
        tmp[m] = '.'; tmp[m+1] = '.'; tmp[m+2] = '.'; tmp[m+3] = '\0';
        if (fb_text_width(tmp) <= max_px || n == 0) {
            for (size_t i = 0; i <= m + 3; i++) out[i] = tmp[i];
            return;
        }
    }
}

 

static void ui_taskbar_draw_one_app_button(int id, int slot_idx, int32_t panel_y) {
    int32_t bx, by; uint32_t bw, bh;
    ui_taskbar_app_btn_rect(slot_idx, panel_y, &bx, &by, &bw, &bh);
    fb_color_t bg = (slot_idx == g_tb_btn_hover) ? ui_mix_white(TASKBAR_APP_BTN_BG, ui_theme_dark() ? 16 : 75) : TASKBAR_APP_BTN_BG;
    ui_fill_round(bx, by, bw, bh, 7, bg);
    char label[UI_WIN_TITLE_MAX + 4];
    ui_taskbar_btn_label(g_windows[id].title, bw - 2u * TASKBAR_APP_BTN_TEXT_PAD, label, sizeof(label));
    int32_t tx = bx + TASKBAR_APP_BTN_TEXT_PAD;
    int32_t ty = by + (int32_t)((bh - FB_FONT_H) / 2u);
    fb_draw_string(tx, ty, label, TASKBAR_APP_BTN_FG, bg);
}

 


static bool ui_tb_slot_fits(int slot, int32_t panel_y) {      /* the net icon owns the right end */
    int32_t bx, by; uint32_t bw, bh;
    ui_taskbar_app_btn_rect(slot, panel_y, &bx, &by, &bw, &bh);
    return bx + (int32_t)bw <= tb_net_slot_x() - 6;
}

static void ui_taskbar_draw_app_buttons(int32_t panel_y) {
    int32_t area_x = MENU_BTN_X + (int32_t)MENU_BTN_W + (int32_t)TB_PIN_AREA_W + (int32_t)TASKBAR_APP_BTN_GAP;
    int32_t clock_x = (int32_t)g_fb.width - (8 * FB_FONT_W) - 16;
    int32_t area_w = clock_x - area_x;
    if (area_w > 0) tb_fill_bg(area_x, panel_y, (uint32_t)area_w, TASKBAR_H);
    int slot = 0;
    for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
        if (!g_windows[i].used || !g_windows[i].open) continue;
        if (!ui_tb_slot_fits(slot, panel_y)) break;
        ui_taskbar_draw_one_app_button(i, slot, panel_y);
        slot++;
    }
    tb_draw_net(panel_y);
}

/* online / offline state for the network icon (set by the kernel heartbeat) */
void ui_set_net_state(int connected) {
    connected = connected ? 1 : 0;
    if (connected == g_net_connected) return;
    g_net_connected = connected;
    if (g_fb.mode != FB_MODE_LINEAR || !g_fb.width || !g_fb.height) return;
    int32_t py = (int32_t)((g_fb.height >= TASKBAR_H) ? g_fb.height - TASKBAR_H : 0);
    tb_draw_net(py);
    int32_t sx, sy; uint32_t sw, sh;
    tb_net_slot_rect(py, &sx, &sy, &sw, &sh);
    fb_flip_rect(sx, sy, sw, sh);
}

static int32_t ui_taskbar_panel_y(void) {
    return (int32_t)((g_fb.height >= TASKBAR_H) ? g_fb.height - TASKBAR_H : 0);
}

int ui_win_create(const char *title, uint32_t w, uint32_t h, int32_t owner_pid) {
    if (!title || w == 0 || h == 0) return UI_WIN_INVALID;

    int id = -1;
    for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
        if (!g_windows[i].used) { id = i; break; }
    }
    if (id < 0) {
        DBG_MSG("WIN", "ui_win_create: no free window slots");
        return UI_WIN_INVALID;
    }

    ui_window_t *win = &g_windows[id];
    memset(win, 0, sizeof(*win));
    if (g_ub[id].ptr) { memset(g_ub[id].ptr, 0, g_ub[id].bytes); g_ub[id].mapped_pid = 0; }
    win->used = true;
    win->owner_pid = owner_pid;
    win->w = w;
    win->h = h;
    win->redraw_gen = 1;    




    size_t n = strlen(title);
    if (n >= UI_WIN_TITLE_MAX) n = UI_WIN_TITLE_MAX - 1;
    for (size_t i = 0; i < n; i++) win->title[i] = title[i];
    win->title[n] = '\0';

    int32_t panel_y = ui_taskbar_panel_y();
     





    int32_t base_x = 0, base_y = 0;
    bool placed = false;
    {
        const int32_t gap = 12;
        int32_t max_y = panel_y;
         


        int32_t max_x = (int32_t)g_fb.width - FXAPP_ICON_MARGIN - (int32_t)FXAPP_ICON_W
                        - FXAPP_ICON_HALO_PAD - 12;
        int32_t cx[2 * UI_MAX_WINDOWS + 1], cy[2 * UI_MAX_WINDOWS + 1];
        int nc = 0;
        cx[nc] = gap; cy[nc] = gap; nc++;
        for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
            const ui_window_t *o = &g_windows[i];
            if (i == id || !o->used || !o->open || o->minimized) continue;
            cx[nc] = o->x + (int32_t)o->w + gap; cy[nc] = o->y; nc++;       
            cx[nc] = o->x; cy[nc] = o->y + (int32_t)o->h + gap; nc++;       
        }
        for (int k = 0; k < nc && !placed; k++) {
            int32_t px = cx[k], py = cy[k];
            if (px < 0 || py < 0) continue;
            if (px + (int32_t)w > max_x || py + (int32_t)h > max_y) continue;
            bool clash = false;
            for (int i = 0; i < (int)UI_MAX_WINDOWS && !clash; i++) {
                const ui_window_t *o = &g_windows[i];
                if (i == id || !o->used || !o->open || o->minimized) continue;
                if (px < o->x + (int32_t)o->w + 4 && px + (int32_t)w + 4 > o->x &&
                    py < o->y + (int32_t)o->h + 4 && py + (int32_t)h + 4 > o->y)
                    clash = true;
            }
            if (!clash) { base_x = px; base_y = py; placed = true; }
        }
    }
    if (!placed) {
        static int32_t cascade = 0;
        base_x = ((int32_t)g_fb.width - (int32_t)w) / 2 + (cascade % 5) * 24;
        base_y = (panel_y - (int32_t)h) / 2 + (cascade % 5) * 24;
        cascade++;
    }
    if (base_x < 0) base_x = 0;
    if (base_y < 0) base_y = 0;
    if (base_x + (int32_t)w > (int32_t)g_fb.width) base_x = (int32_t)g_fb.width - (int32_t)w;
    if (base_y + (int32_t)h > panel_y) base_y = panel_y - (int32_t)h;
    if (base_x < 0) base_x = 0;
    if (base_y < 0) base_y = 0;
    win->x = base_x;
    win->y = base_y;
    win->open = true;

    ui_win_save_bg(id, win->x, win->y);
    ui_win_draw(id);
    ui_taskbar_draw_app_buttons(panel_y);
    ui_focus_set(id);    
    fb_flip();

    DBG_VAL("WIN", "ui_win_create: id", (uint64_t)id);
    return id;
}

 


















 






 





#define UI_EXIT_REQ_MAX 256
static volatile uint8_t g_exit_req[UI_EXIT_REQ_MAX];

static volatile uint16_t g_exit_age[UI_EXIT_REQ_MAX];    
extern int sched_kill(uint32_t tid);

void ui_request_exit(int32_t tid) {
    if (tid > 0 && tid < UI_EXIT_REQ_MAX) { g_exit_req[tid] = 1; g_exit_age[tid] = 0; }
}

 


#define UI_EXIT_GRACE_TICKS 20
void ui_exit_watchdog(void) {
    for (int tid = 1; tid < UI_EXIT_REQ_MAX; tid++) {
        if (!g_exit_req[tid]) continue;
        if (++g_exit_age[tid] < UI_EXIT_GRACE_TICKS) continue;
        g_exit_req[tid] = 0;
        g_exit_age[tid] = 0;
        ui_win_close_all_owned_by((int32_t)tid);
        int rc = sched_kill((uint32_t)tid);
        dbg_puts("[WIN] exit watchdog: process "); dbg_dec64((uint64_t)tid);
        dbg_puts(rc == 1 ? " did not exit by itself -> killed\n"
               : rc == 0 ? " already gone\n" : " cannot be killed\n");
    }
}
bool ui_exit_requested(int32_t tid) {
    return tid > 0 && tid < UI_EXIT_REQ_MAX && g_exit_req[tid] != 0;
}
void ui_exit_request_clear(int32_t tid) {
    if (tid > 0 && tid < UI_EXIT_REQ_MAX) g_exit_req[tid] = 0;
}

int32_t ui_win_owner_pid(int win_id) {
    if (win_id < 0 || win_id >= (int)UI_MAX_WINDOWS) return -1;
    const ui_window_t *win = &g_windows[win_id];
    if (!win->used || !win->open) return -1;
    return win->owner_pid;
}

bool ui_win_get_rect(int win_id, int32_t *out_x, int32_t *out_y,
                     uint32_t *out_w, uint32_t *out_h, uint32_t *out_redraw_gen) {
    if (win_id < 0 || win_id >= (int)UI_MAX_WINDOWS) return false;
    ui_window_t *win = &g_windows[win_id];
    if (!win->used || !win->open) return false;
    if (win->h <= UI_WIN_TITLEBAR_H) return false;

    /* A minimized window must not be drawn into: the user process writes straight into the shared
       surface, and the kernel does not present (or repair) tiles of a hidden window.  Report an
       empty rectangle; apps skip drawing while w == 0 and redraw when it comes back. */
    /* While the user drags or resizes the window the kernel moves/redraws it itself: an app that keeps drawing
       frames at an ever older rectangle is what leaves ghosts behind (a frame can take longer than a tick). */
    bool hidden = win->minimized || ((win->dragging || win->resizing) && !win->ub_on);
    if (out_x) *out_x = win->x;
    if (out_y) *out_y = win->y + (int32_t)UI_WIN_TITLEBAR_H;
    if (out_w) *out_w = hidden ? 0u : win->w;
    if (out_h) *out_h = hidden ? 0u : win->h - UI_WIN_TITLEBAR_H;
    if (out_redraw_gen) *out_redraw_gen = win->redraw_gen;
    return true;
}

int ui_win_close(int win_id) {
    if (win_id < 0 || win_id >= (int)UI_MAX_WINDOWS) return -1;
    ui_window_t *win = &g_windows[win_id];
    if (!win->used || !win->open) return -1;

    DBG_VAL("WIN", "ui_win_close: id", (uint64_t)win_id);
    DBG_RC("WIN", "ui_win_close: owner_pid", win->owner_pid);
    ui_win_restore_bg(win_id, win->x, win->y);
    ui_ghost_take(win_id, win->x, win->y, win->w, win->h);
    ui_focus_release(win_id);
    win->open = false;
    win->dragging = false;
    win->resizing = false;
    if (win->saved_bg) { kfree(win->saved_bg); win->saved_bg = NULL; }
    if (win->content_bak) { kfree(win->content_bak); win->content_bak = NULL; }
    win->used = false;

    ui_taskbar_draw_app_buttons(ui_taskbar_panel_y());
    fb_flip();
    return 0;
}

 







static int ui_win_move_ex(int win_id, int32_t x, int32_t y, bool do_flip) {
    if (win_id < 0 || win_id >= (int)UI_MAX_WINDOWS) return -1;
    ui_window_t *win = &g_windows[win_id];
    if (!win->used || !win->open) return -1;

    ui_win_capture(win_id, win->x, win->y);    
    ui_win_restore_bg(win_id, win->x, win->y);
    ui_ghost_take(win_id, win->x, win->y, win->w, win->h);
    win->x = x;
    win->y = y;
    ui_win_save_bg(win_id, win->x, win->y);
    ui_win_blit_captured(win_id, win->x, win->y);   
    if (win_id == g_fxapp_win_id) fm_draw(win_id);    
    if (win_id == g_theme_win_id) theme_win_draw(win_id);
    if (win_id == g_fmdlg_win_id) fmdlg_draw(win_id);
    if (do_flip) fb_flip();
    return 0;
}

int ui_win_move(int win_id, int32_t x, int32_t y) {
    return ui_win_move_ex(win_id, x, y, true);
}

 





static void ui_win_minimize(int id) {
    if (id < 0 || id >= (int)UI_MAX_WINDOWS) return;
    ui_window_t *win = &g_windows[id];
    if (!win->used || !win->open || win->minimized) return;

     









    ui_win_capture(id, win->x, win->y);
    ui_win_restore_bg(id, win->x, win->y);
    ui_ghost_take(id, win->x, win->y, win->w, win->h);
    win->minimized = true;
    win->dragging = false;
    ui_focus_release(id);
    fb_flip();
}

 




static void ui_win_restore_from_taskbar(int id) {
    if (id < 0 || id >= (int)UI_MAX_WINDOWS) return;
    ui_window_t *win = &g_windows[id];
    if (!win->used || !win->open || !win->minimized) return;

    win->minimized = false;
    ui_win_save_bg(id, win->x, win->y);
     




    ui_win_blit_captured(id, win->x, win->y);
    if (id == g_fxapp_win_id) fm_draw(id);
    if (id == g_theme_win_id) theme_win_draw(id);
    if (id == g_fmdlg_win_id) fmdlg_draw(id);
    fb_flip();
}

 










static void ui_win_toggle_maximize(int id) {
    if (id < 0 || id >= (int)UI_MAX_WINDOWS) return;
    ui_window_t *win = &g_windows[id];
    if (!win->used || !win->open || win->minimized) return;

    int32_t panel_y = ui_taskbar_panel_y();

    ui_win_restore_bg(id, win->x, win->y);
    ui_ghost_take(id, win->x, win->y, win->w, win->h);
    if (win->saved_bg) { kfree(win->saved_bg); win->saved_bg = NULL; }
    if (win->content_bak) { kfree(win->content_bak); win->content_bak = NULL; }
     






    win->redraw_gen++;

    if (!win->maximized) {
        win->rest_x = win->x; win->rest_y = win->y;
        win->rest_w = win->w; win->rest_h = win->h;

        win->x = 0;
        win->y = 0;
        win->w = (uint32_t)g_fb.width;
        win->h = (uint32_t)panel_y;
        win->maximized = true;
    } else {
        win->x = win->rest_x;
        win->y = win->rest_y;
        win->w = win->rest_w;
        win->h = win->rest_h;
        win->maximized = false;
    }

    ui_win_save_bg(id, win->x, win->y);
    ui_win_draw(id);
    if (id == g_fxapp_win_id) fm_draw(id);
    if (id == g_theme_win_id) theme_win_draw(id);
    if (id == g_fmdlg_win_id) fmdlg_draw(id);
    fb_flip();
}

/* ------------------------- resize by dragging an edge ------------------------- */

/* every normal window can be resized (kernel windows keep their layout anchored to the top-left) */
static bool ui_win_resizable(int id) {
    const ui_window_t *w = &g_windows[id];
    if (!w->used || !w->open || w->minimized || w->maximized) return false;
    return true;
}

/* which edge(s) of window `id` are under (x,y); 0 = none.  Titlebar buttons win over the edge. */
static uint8_t ui_win_edge_at(int id, int32_t x, int32_t y) {
    const ui_window_t *w = &g_windows[id];
    const int32_t g = UI_WIN_RESIZE_GRAB;
    const int32_t r = w->x + (int32_t)w->w, b = w->y + (int32_t)w->h;
    if (x < w->x || y < w->y || x >= r || y >= b) return 0;

    int32_t cx, cy, ex, ey, mx, my;
    ui_win_btn_rects(w, &cx, &cy, &ex, &ey, &mx, &my);
    if (point_in_rect(x, y, cx, cy, UI_WIN_CLOSE_SZ,  UI_WIN_CLOSE_SZ))  return 0;
    if (point_in_rect(x, y, ex, ey, UI_WIN_EXPAND_SZ, UI_WIN_EXPAND_SZ)) return 0;
    if (point_in_rect(x, y, mx, my, UI_WIN_MIN_SZ,    UI_WIN_MIN_SZ))    return 0;

    uint8_t e = 0;
    if      (x <  w->x + g) e |= UI_RS_L;
    else if (x >= r - g)    e |= UI_RS_R;
    if      (y <  w->y + g) e |= UI_RS_T;
    else if (y >= b - g)    e |= UI_RS_B;
    return e;
}

/* same job as ui_win_toggle_maximize: give the window a new rect, rebuild bg copies, redraw.
   User-space windows see the new size through SYS_WIN_GET_RECT (w/h + redraw_gen) and repaint. */
static void ui_win_set_geometry(int id, int32_t nx, int32_t ny, uint32_t nw, uint32_t nh) {
    ui_window_t *win = &g_windows[id];
    ui_win_restore_bg(id, win->x, win->y);
    ui_ghost_take(id, win->x, win->y, win->w, win->h);
    if (win->saved_bg)    { kfree(win->saved_bg);    win->saved_bg = NULL; }
    if (win->content_bak) { kfree(win->content_bak); win->content_bak = NULL; }

    win->x = nx; win->y = ny; win->w = nw; win->h = nh;
    win->redraw_gen++;

    ui_win_save_bg(id, win->x, win->y);
    ui_win_draw(id);
    if (id == g_fxapp_win_id) fm_draw(id);
    if (id == g_theme_win_id) theme_win_draw(id);
    if (id == g_fmdlg_win_id) fmdlg_draw(id);
    /* no fb_flip() here: ui_tick() flips every frame while the button is held */
}

/* Called every mouse tick before the titlebar/drag logic.  Returns true when the event was
   consumed by a resize (grab, drag or release), so the caller must not start a window drag. */
static bool ui_win_resize_handle(int32_t x, int32_t y, bool left_now, bool left_click, int32_t panel_y) {
    /* a resize in progress */
    for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
        ui_window_t *w = &g_windows[i];
        if (!w->resizing) continue;
        if (!w->used || !w->open || w->minimized || w->maximized) { w->resizing = false; return false; }
        ui_cursor_set_shape(1);

        int32_t dx = x - w->rs_mx, dy = y - w->rs_my;
        int32_t nx = w->rs_x, ny = w->rs_y;
        int32_t nr = w->rs_x + (int32_t)w->rs_w, nb = w->rs_y + (int32_t)w->rs_h;
        const int32_t minw = (int32_t)UI_WIN_MIN_W, minh = (int32_t)UI_WIN_MIN_H;
        const int32_t fbw = (int32_t)g_fb.width;

        if (w->rs_edge & UI_RS_L) { nx += dx; if (nx < 0) nx = 0; if (nr - nx < minw) nx = nr - minw; }
        if (w->rs_edge & UI_RS_R) { nr += dx; if (nr > fbw) nr = fbw; if (nr - nx < minw) nr = nx + minw; }
        if (w->rs_edge & UI_RS_T) { ny += dy; if (ny < 0) ny = 0; if (nb - ny < minh) ny = nb - minh; }
        if (w->rs_edge & UI_RS_B) { nb += dy; if (nb > panel_y) nb = panel_y; if (nb - ny < minh) nb = ny + minh; }

        bool changed = (nx != w->x || ny != w->y || (uint32_t)(nr - nx) != w->w || (uint32_t)(nb - ny) != w->h);
        if (!left_now) {                                   /* released: put the final size on screen */
            w->resizing = false;
            if (changed) ui_win_set_geometry(i, nx, ny, (uint32_t)(nr - nx), (uint32_t)(nb - ny));
            fb_flip();
            return true;
        }
        if (changed) {
            /* every step copies the window twice and the app repaints it: ~50 steps/s are plenty */
            static uint32_t s_rs_tick = 0;
            if ((s_rs_tick++ & 1u) == 0)
                ui_win_set_geometry(i, nx, ny, (uint32_t)(nr - nx), (uint32_t)(nb - ny));
        }
        return true;
    }

    /* hover / start a resize: prefer the focused window, then the highest slot */
    if (left_now && !left_click) { ui_cursor_set_shape(0); return false; }   /* button held elsewhere */
    int pick = -1; uint8_t edge = 0;
    if (g_focus_win >= 0 && g_focus_win < (int)UI_MAX_WINDOWS && ui_win_resizable(g_focus_win)) {
        edge = ui_win_edge_at(g_focus_win, x, y);
        if (edge) pick = g_focus_win;
    }
    for (int i = (int)UI_MAX_WINDOWS - 1; i >= 0 && pick < 0; i--) {
        if (!ui_win_resizable(i)) continue;
        edge = ui_win_edge_at(i, x, y);
        if (edge) pick = i;
    }
    ui_cursor_set_shape(pick >= 0 ? 1 : 0);          /* resize.png while the pointer sits on an edge */
    if (pick < 0 || !left_click) return false;

    ui_window_t *w = &g_windows[pick];
    w->resizing = true;
    w->dragging = false;
    w->rs_edge = edge;
    w->rs_mx = x; w->rs_my = y;
    w->rs_x = w->x; w->rs_y = w->y; w->rs_w = w->w; w->rs_h = w->h;
    ui_focus_set(pick);
    return true;
}

void ui_win_close_all_owned_by(int32_t owner_pid) {
    for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
        if (g_windows[i].used && g_windows[i].open && g_windows[i].owner_pid == owner_pid)
            ui_win_close(i);
    }
}

 






#define UI_RES_MAX 24
typedef struct {
    uint32_t w, h;
    char     label[14];
} ui_resolution_t;

static ui_resolution_t g_resolutions[UI_RES_MAX] = {
    { 1280, 800,  "1280x800"  },
    { 1366, 768,  "1366x768"  },
    { 1680, 1050, "1680x1050" },
    { 1920, 1080, "1920x1080" },
};
static int g_res_count = 4;

static int g_res_idx     = 0;    
static int g_res_cur_idx = 0;    

static int res_find(uint32_t w, uint32_t h) {
    for (int i = 0; i < g_res_count; i++)
        if (g_resolutions[i].w == w && g_resolutions[i].h == h) return i;
    return -1;
}

static void res_make_label(char *dst, uint32_t w, uint32_t h) {
    char t[12]; int n = 0, o = 0;
    uint32_t v = w;
    if (v == 0) t[n++] = '0';
    while (v > 0 && n < 6) { t[n++] = (char)('0' + v % 10); v /= 10; }
    while (n > 0) dst[o++] = t[--n];
    dst[o++] = 'x';
    v = h;
    if (v == 0) t[n++] = '0';
    while (v > 0 && n < 6) { t[n++] = (char)('0' + v % 10); v /= 10; }
    while (n > 0) dst[o++] = t[--n];
    dst[o] = '\0';
}

static int res_add(uint32_t w, uint32_t h) {
    int i = res_find(w, h);
    if (i >= 0) return i;
    if (g_res_count >= UI_RES_MAX) return -1;
    g_resolutions[g_res_count].w = w;
    g_resolutions[g_res_count].h = h;
    res_make_label(g_resolutions[g_res_count].label, w, h);
    return g_res_count++;
}

 

static void res_sort(void) {
    for (int i = 1; i < g_res_count; i++) {
        ui_resolution_t key = g_resolutions[i];
        uint64_t ka = (uint64_t)key.w * key.h;
        int j = i - 1;
        while (j >= 0 && (uint64_t)g_resolutions[j].w * g_resolutions[j].h > ka) {
            g_resolutions[j + 1] = g_resolutions[j];
            j--;
        }
        g_resolutions[j + 1] = key;
    }
}

 





















 
static bool ui_persist_display_cfg(const char *label) {
    int fd = vfs_open("/display.cfg", O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) {
        DBG_MSG("UI", "display.cfg: vfs_open(write) failed");
        return false;
    }
    size_t len = strlen(label);
    int64_t w1 = vfs_write(fd, label, len);
    int64_t w2 = vfs_write(fd, "\n", 1);
    vfs_close(fd);
    return (w1 == (int64_t)len && w2 == 1);
}

 

static void ui_load_mode_list(void) {
    int fd = vfs_open("/modes.txt", O_RDONLY);
    if (fd < 0) return;    

    char buf[768];
    int64_t got = vfs_read(fd, buf, sizeof(buf) - 1);
    vfs_close(fd);
    if (got <= 0) return;
    buf[got] = '\0';

    ui_resolution_t tmp[UI_RES_MAX];
    int tn = 0;
    int64_t i = 0;
    while (i < got && tn < UI_RES_MAX) {
        uint32_t a = 0, b = 0; bool ha = false, hb = false;
        while (i < got && buf[i] >= '0' && buf[i] <= '9') { a = a * 10 + (uint32_t)(buf[i] - '0'); i++; ha = true; }
        if (i < got && (buf[i] == 'x' || buf[i] == 'X')) {
            i++;
            while (i < got && buf[i] >= '0' && buf[i] <= '9') { b = b * 10 + (uint32_t)(buf[i] - '0'); i++; hb = true; }
        }
        if (ha && hb && a >= 640 && b >= 480 && a <= 16384 && b <= 16384) {
            bool dup = false;
            for (int k = 0; k < tn; k++) if (tmp[k].w == a && tmp[k].h == b) dup = true;
            if (!dup) { tmp[tn].w = a; tmp[tn].h = b; tn++; }
        }
        while (i < got && buf[i] != '\n') i++;    
        i++;
    }
    if (tn == 0) return;

    g_res_count = 0;
    for (int k = 0; k < tn; k++) res_add(tmp[k].w, tmp[k].h);
}

 



/* ---- FexoxDriverDisplay glue: saved mode, rotation/scaling labels, relayout after a mode change ---- */
#define FDD_CFG_PATH "/etc/fdd.cfg"
extern void ui_set_mouse_pos(int32_t x, int32_t y);
extern void ui_get_mouse_pos(int32_t *out_x, int32_t *out_y);

static void fdd_cfg_save(void) {
    if (!fdd_active()) return;
    uint32_t v[5] = { fdd_logical_w(), fdd_logical_h(), (uint32_t)fdd_rotation(),
                      (uint32_t)fdd_filter(), (uint32_t)fdd_fit() };
    char b[64]; int n = 0;
    for (int k = 0; k < 5; k++) {
        char t[12]; int tn = 0; uint32_t x = v[k];
        if (!x) t[tn++] = '0';
        while (x) { t[tn++] = (char)('0' + x % 10); x /= 10; }
        while (tn) b[n++] = t[--tn];
        b[n++] = (k < 4) ? ' ' : '\n';
    }
    int fd = vfs_open(FDD_CFG_PATH, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) fd = vfs_open("/fdd.cfg", O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) { DBG_MSG("FDD", "fdd.cfg: cannot write"); return; }
    (void)vfs_write(fd, b, (uint64_t)n);
    vfs_close(fd);
}

/* applies "W H rot filter fit" from fdd.cfg; returns true when a mode was applied */
static bool fdd_cfg_load(void) {
    if (!fdd_active()) return false;
    int fd = vfs_open(FDD_CFG_PATH, O_RDONLY);
    if (fd < 0) fd = vfs_open("/fdd.cfg", O_RDONLY);
    if (fd < 0) return false;
    char b[64];
    int64_t got = vfs_read(fd, b, sizeof(b) - 1);
    vfs_close(fd);
    if (got <= 0) return false;
    b[got] = '\0';
    uint32_t v[5] = {0, 0, 0, 0, 0}; int k = 0; int64_t i = 0;
    while (i < got && k < 5) {
        while (i < got && (b[i] == ' ' || b[i] == '\n' || b[i] == '\r')) i++;
        if (i >= got || b[i] < '0' || b[i] > '9') break;
        uint32_t x = 0;
        while (i < got && b[i] >= '0' && b[i] <= '9') { x = x * 10u + (uint32_t)(b[i] - '0'); i++; }
        v[k++] = x;
    }
    if (k < 5) return false;
    if (fdd_set_mode(v[0], v[1], (int)v[2], (int)v[3], (int)v[4]) != 0) return false;
    g_fb.width = fdd_logical_w();
    g_fb.height = fdd_logical_h();
    (void)res_add(g_fb.width, g_fb.height);
    return true;
}

static const char *fdd_rot_label(void) {
    static const char *const l[4] = { "0 deg", "90 deg", "180 deg", "270 deg" };
    return l[fdd_rotation() & 3];
}
static int fdd_scale_idx(void) {
    return (fdd_filter() == FDD_FILTER_BILINEAR ? 0 : 1) + (fdd_fit() == FDD_FIT_STRETCH ? 2 : 0);
}
static const char *fdd_scale_label(void) {
    static const char *const l[4] = { "Smooth", "Sharp", "Smooth fill", "Sharp fill" };
    return l[fdd_scale_idx() & 3];
}
static void fdd_apply_scale_idx(int i) {
    (void)fdd_set_filter((i & 1) ? FDD_FILTER_NEAREST : FDD_FILTER_BILINEAR,
                         (i & 2) ? FDD_FIT_STRETCH : FDD_FIT_LETTERBOX);
}

/* After the logical resolution / rotation changed: keep windows and the pointer on screen, redraw. */
static void ui_after_mode_change(void) {
    g_fb.width  = fdd_logical_w();
    g_fb.height = fdd_logical_h();
    int32_t usable_h = (int32_t)((g_fb.height > TASKBAR_H) ? g_fb.height - TASKBAR_H : g_fb.height);
    for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
        ui_window_t *w = &g_windows[i];
        if (!w->used || !w->open) continue;
        if (w->x + (int32_t)w->w > (int32_t)g_fb.width) w->x = (int32_t)g_fb.width - (int32_t)w->w;
        if (w->y + (int32_t)w->h > usable_h)            w->y = usable_h - (int32_t)w->h;
        if (w->x < 0) w->x = 0;
        if (w->y < 0) w->y = 0;
        w->redraw_gen++;                       /* user-space windows repaint themselves */
    }
    int32_t mx, my;
    ui_get_mouse_pos(&mx, &my);
    ui_set_mouse_pos(mx, my);                  /* clamps to the new logical size */
    ui_draw_desktop();
}

static void ui_load_persisted_resolution(void) {
    ui_load_mode_list();
    (void)res_add(g_fb.native_width, g_fb.native_height);
    if (fdd_active()) {
        uint32_t sm[16][2];
        int n = fdd_standard_modes(sm, 16);
        for (int i = 0; i < n; i++) (void)res_add(sm[i][0], sm[i][1]);
        uint32_t mw, mh; fdd_surface_max(&mw, &mh);
        int o = 0;                              /* drop modes the surface cannot hold */
        for (int i = 0; i < g_res_count; i++) {
            const ui_resolution_t *r = &g_resolutions[i];
            if (r->w < FDD_MIN_W || r->h < FDD_MIN_H || r->w > mw || r->h > mh) continue;
            if (o != i) g_resolutions[o] = g_resolutions[i];
            o++;
        }
        g_res_count = o;
        (void)fdd_cfg_load();
        res_sort();
        int cur = res_find(g_fb.width, g_fb.height);
        g_res_cur_idx = (cur >= 0) ? cur : 0;
        g_res_idx     = g_res_cur_idx;
        return;
    }
    res_sort();
    int cur = res_find(g_fb.native_width, g_fb.native_height);
    g_res_cur_idx = (cur >= 0) ? cur : 0;
    g_res_idx     = g_res_cur_idx;
}


 







static void apply_theme(int idx) {
    if (idx < 0 || idx >= UI_THEME_COUNT) return;
    g_theme_idx = idx;

    const ui_theme_t *t = &g_themes[idx];
    TASKBAR_BG         = t->taskbar_bg;
    MENU_BTN_BG        = t->menu_btn_bg;
    TASKBAR_APP_BTN_BG = t->app_btn_bg;
    UI_WIN_TITLEBAR_BG = t->win_titlebar_bg;
    CLOCK_FG = TASKBAR_APP_BTN_FG = t->fg;
    MENU_POPUP_BG = t->popup_bg; MENU_POPUP_BORDER = t->popup_border;
    MENU_ITEM_BG = t->item_bg; MENU_ITEM_BG_HOVER = t->item_hover; MENU_ITEM_FG = t->item_fg;

    DBG_VAL("UI", "theme changed to idx", (uint64_t)idx);
    ui_draw_desktop();
}

 












extern void usb_delay_ms(uint32_t ms);

static void res_show_message(const char *msg) {
    uint32_t sw = g_fb.width, sh = g_fb.height;
    uint32_t tw = (uint32_t)fb_text_width(msg);
    uint32_t bw = tw + 40, bh = 60;
    if (bw > sw || bh > sh) return;
    int32_t bx = (int32_t)((sw - bw) / 2u), by = (int32_t)((sh - bh) / 2u);
    fb_fill_rect(bx, by, bw, bh, FB_BLACK);
    fb_draw_rect(bx, by, bw, bh, 0xFFFFFFU, 2);
    fb_draw_string(bx + 20, by + (int32_t)((bh - FB_FONT_H) / 2u), msg, FB_WHITE, FB_BLACK);
    fb_flip();
}

static void apply_resolution_legacy(int idx) {
    if (idx < 0 || idx >= g_res_count) return;
    const ui_resolution_t *r = &g_resolutions[idx];

     

    if (r->w == g_fb.native_width && r->h == g_fb.native_height) {
        g_res_idx = g_res_cur_idx = idx;
        fb_apply_virtual_resolution(r->w, r->h);
        ui_draw_desktop();
        return;
    }

    char msg[64] = "Applying ";
    size_t n = strlen(msg);
    for (const char *q = r->label; *q && n < 40; q++) msg[n++] = *q;
    const char *tail = " - restarting...";
    for (const char *q = tail; *q && n < 62; q++) msg[n++] = *q;
    msg[n] = '\0';

    if (ui_persist_display_cfg(r->label)) {
        DBG_VAL("UI", "resolution saved, rebooting, idx", (uint64_t)idx);
        res_show_message(msg);
        usb_delay_ms(800);           
        ui_system_reboot();          
        return;
    }

     
    DBG_MSG("UI", "display.cfg write failed - virtual resolution fallback");
    g_res_idx = g_res_cur_idx = idx;
    fb_apply_virtual_resolution(r->w, r->h);
    ui_draw_desktop();
}
static void apply_resolution(int idx) {
    if (idx < 0 || idx >= g_res_count) return;
    if (!fdd_active()) { apply_resolution_legacy(idx); return; }
    const ui_resolution_t *r = &g_resolutions[idx];
    if (fdd_set_mode(r->w, r->h, fdd_rotation(), fdd_filter(), fdd_fit()) != 0) {
        DBG_MSG("UI", "resolution: FDD refused the mode");
        return;
    }
    g_res_idx = g_res_cur_idx = idx;
    ui_after_mode_change();
    fdd_cfg_save();
}

int fb_set_display_mode(uint32_t w, uint32_t h, int rotation, int filter, int fit) {
    if (!fdd_active()) return -1;
    int rc = fdd_set_mode(w, h, rotation, filter, fit);
    if (rc != 0) return rc;
    if (res_find(w, h) < 0) { (void)res_add(w, h); res_sort(); }
    int idx = res_find(w, h);
    if (idx >= 0) { g_res_idx = g_res_cur_idx = idx; }
    ui_after_mode_change();
    fdd_cfg_save();
    return 0;
}

 











/* ---- API for the user-mode Settings app (Syscall.c: SYS_DISPLAY_MODE_AT / SYS_THEME_GET / SYS_THEME_SET) ---- */
int fb_mode_at(int idx, uint32_t *w, uint32_t *h) {
    if (idx < 0 || idx >= g_res_count || !w || !h) return -1;
    *w = g_resolutions[idx].w;
    *h = g_resolutions[idx].h;
    return 0;
}
int fb_theme_count(void)   { return UI_THEME_COUNT; }
int fb_theme_current(void) { return g_theme_idx; }
int fb_theme_info(int idx, char *name, size_t n, uint32_t *taskbar, uint32_t *title, uint32_t *popup, uint32_t *text) {
    if (idx < 0 || idx >= UI_THEME_COUNT || !name || n == 0) return -1;
    const ui_theme_t *t = &g_themes[idx];
    size_t i = 0;
    for (; t->name[i] && i + 1 < n; i++) name[i] = t->name[i];
    name[i] = '\0';
    *taskbar = (uint32_t)t->taskbar_bg;
    *title   = (uint32_t)t->win_titlebar_bg;
    *popup   = (uint32_t)t->popup_bg;
    *text    = (uint32_t)t->fg;
    return 0;
}
int fb_theme_set(int idx) {
    if (idx < 0 || idx >= UI_THEME_COUNT) return -1;
    apply_theme(idx);
    for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {          /* user-space windows repaint themselves */
        ui_window_t *w = &g_windows[i];
        if (w->used && w->open) w->redraw_gen++;
    }
    return 0;
}

#define THEME_WIN_W          300u
#define THEME_WIN_H          276u

#define THEME_ROW_THEME          0
#define THEME_ROW_DISPLAY        1
#define THEME_ROW_ROTATE         3
#define THEME_ROW_SCALE          4
#define THEME_ROW_COUNT          5

#define THEME_LABEL_X          16
#define THEME_ROW_Y             16    
#define THEME_BOX_W            104u
#define THEME_BOX_H             30u
#define THEME_BOX_GAP           14    
#define THEME_ARROW_W           30u
#define THEME_ARROW_H           30u
#define THEME_BOX_BG        FB_BLACK
#define THEME_BOX_FG        FB_WHITE
#define THEME_BOX_BORDER    0x606060U
#define THEME_ARROW_BG      0x303030U
#define THEME_ARROW_FG      FB_WHITE

 


static const char *theme_row_label(int row) {
    if (row == THEME_ROW_ROTATE) return "Rotate";
    if (row == THEME_ROW_SCALE)  return "Scaling";
    return (row == THEME_ROW_DISPLAY) ? "Display" : "Theme";
}

 


static void theme_row_positions(int win_id, int row,
                                int32_t *label_x, int32_t *box_x, int32_t *box_y) {
    ui_window_t *win = &g_windows[win_id];
    int32_t base_x = win->x;
    int32_t base_y = win->y + (int32_t)UI_WIN_TITLEBAR_H;

    *label_x = base_x + THEME_LABEL_X;
    *box_x   = *label_x + (int32_t)fb_text_width("Display") + THEME_BOX_GAP;
    *box_y   = base_y + THEME_ROW_Y + row * (int32_t)(THEME_BOX_H + THEME_BOX_GAP);
}

 

static void theme_arrow_rect(int win_id, int row, int32_t *ax, int32_t *ay,
                             uint32_t *aw, uint32_t *ah) {
    int32_t label_x, box_x, box_y;
    theme_row_positions(win_id, row, &label_x, &box_x, &box_y);
    *ax = box_x + (int32_t)THEME_BOX_W + THEME_BOX_GAP;
    *ay = box_y;
    *aw = THEME_ARROW_W;
    *ah = THEME_ARROW_H;
}

 
static void theme_apply_rect(int win_id, int32_t *bx, int32_t *by, uint32_t *bw, uint32_t *bh) {
    int32_t label_x, box_x, box_y;
    theme_row_positions(win_id, THEME_ROW_DISPLAY, &label_x, &box_x, &box_y);
    *bx = box_x;
    *by = box_y + (int32_t)THEME_BOX_H + THEME_BOX_GAP;
    *bw = THEME_BOX_W + (uint32_t)THEME_BOX_GAP + THEME_ARROW_W;
    *bh = THEME_BOX_H;
}

 

static void theme_row_draw(int win_id, int row, const char *value) {
    int32_t label_x, box_x, box_y;
    theme_row_positions(win_id, row, &label_x, &box_x, &box_y);

    int32_t label_y = box_y + (int32_t)((THEME_BOX_H - FB_FONT_H) / 2u);
    fb_draw_string(label_x, label_y, theme_row_label(row), FB_BLACK, UI_WIN_BODY_BG);

    fb_fill_rect(box_x, box_y, THEME_BOX_W, THEME_BOX_H, THEME_BOX_BG);
    fb_draw_rect(box_x, box_y, THEME_BOX_W, THEME_BOX_H, THEME_BOX_BORDER, 1);

    int32_t tw = (int32_t)fb_text_width(value);
    int32_t tx = box_x + (int32_t)((THEME_BOX_W - (uint32_t)(tw > 0 ? tw : 0)) / 2u);
    int32_t ty = box_y + (int32_t)((THEME_BOX_H - FB_FONT_H) / 2u);
    fb_draw_string(tx, ty, value, THEME_BOX_FG, THEME_BOX_BG);

    int32_t ax, ay; uint32_t aw, ah;
    theme_arrow_rect(win_id, row, &ax, &ay, &aw, &ah);
    fb_fill_rect(ax, ay, aw, ah, THEME_ARROW_BG);
    fb_draw_rect(ax, ay, aw, ah, THEME_BOX_BORDER, 1);
    fb_draw_string(ax + (int32_t)((aw - FB_FONT_W) / 2u),
                   ay + (int32_t)((ah - FB_FONT_H) / 2u),
                   ">", THEME_ARROW_FG, THEME_ARROW_BG);
}

static void theme_win_draw(int win_id) {
    if (win_id < 0 || win_id >= (int)UI_MAX_WINDOWS) return;
    ui_window_t *win = &g_windows[win_id];
    if (!win->used) return;

    int32_t  base_x    = win->x;
    int32_t  base_y    = win->y + (int32_t)UI_WIN_TITLEBAR_H;
    uint32_t content_h = (win->h > UI_WIN_TITLEBAR_H) ? win->h - UI_WIN_TITLEBAR_H : 0;

     

    fb_fill_rect(base_x, base_y, win->w, content_h, UI_WIN_BODY_BG);

    theme_row_draw(win_id, THEME_ROW_THEME,   g_themes[g_theme_idx].name);
    theme_row_draw(win_id, THEME_ROW_DISPLAY, g_resolutions[g_res_idx].label);
    if (fdd_active()) {
        theme_row_draw(win_id, THEME_ROW_ROTATE, fdd_rot_label());
        theme_row_draw(win_id, THEME_ROW_SCALE,  fdd_scale_label());
    }

     

    int32_t bx, by; uint32_t bw, bh;
    theme_apply_rect(win_id, &bx, &by, &bw, &bh);
    bool pending = (g_res_idx != g_res_cur_idx);
    fb_color_t bg = pending ? 0x2266CCU : 0xB0B0B0U;
    const char *txt = pending ? (fdd_active() ? "Apply" : "Apply & restart") : "Current mode";
    fb_fill_rect(bx, by, bw, bh, bg);
    fb_draw_rect(bx, by, bw, bh, THEME_BOX_BORDER, 1);
    int32_t ttw = (int32_t)fb_text_width(txt);
    fb_draw_string(bx + (int32_t)((bw - (uint32_t)(ttw > 0 ? ttw : 0)) / 2u),
                   by + (int32_t)((bh - FB_FONT_H) / 2u), txt,
                   pending ? FB_WHITE : 0x505050U, bg);
}

 

static void theme_win_handle_click(int win_id, int32_t x, int32_t y) {
    int32_t ax, ay; uint32_t aw, ah;

    theme_arrow_rect(win_id, THEME_ROW_THEME, &ax, &ay, &aw, &ah);
    if (point_in_rect(x, y, ax, ay, aw, ah)) {
        apply_theme((g_theme_idx + 1) % UI_THEME_COUNT);
        return;
    }
    if (fdd_active()) {
        theme_arrow_rect(win_id, THEME_ROW_ROTATE, &ax, &ay, &aw, &ah);
        if (point_in_rect(x, y, ax, ay, aw, ah)) {
            if (fdd_set_rotation((fdd_rotation() + 1) & 3) == 0) { ui_after_mode_change(); fdd_cfg_save(); }
            return;
        }
        theme_arrow_rect(win_id, THEME_ROW_SCALE, &ax, &ay, &aw, &ah);
        if (point_in_rect(x, y, ax, ay, aw, ah)) {
            fdd_apply_scale_idx((fdd_scale_idx() + 1) & 3);
            ui_after_mode_change(); fdd_cfg_save();
            return;
        }
    }

    theme_arrow_rect(win_id, THEME_ROW_DISPLAY, &ax, &ay, &aw, &ah);
    if (point_in_rect(x, y, ax, ay, aw, ah)) {
         
        g_res_idx = (g_res_idx + 1) % (g_res_count > 0 ? g_res_count : 1);
        theme_win_draw(win_id);
        fb_flip();
        return;
    }

    int32_t bx, by; uint32_t bw, bh;
    theme_apply_rect(win_id, &bx, &by, &bw, &bh);
    if (point_in_rect(x, y, bx, by, bw, bh) && g_res_idx != g_res_cur_idx) {
        apply_resolution(g_res_idx);
    }
}

 

static void ui_open_theme_window(void) {
    if (g_theme_win_id < 0 || !g_windows[g_theme_win_id].used || !g_windows[g_theme_win_id].open) {
        g_theme_win_id = ui_win_create("Desktop settings", THEME_WIN_W, THEME_WIN_H, -1);
        if (g_theme_win_id >= 0) {
            theme_win_draw(g_theme_win_id);
            fb_flip();
        }
    } else if (g_windows[g_theme_win_id].minimized) {
        ui_win_restore_from_taskbar(g_theme_win_id);
    }
}

/* "Desktop settings" is the user-mode program /APPS/settings.elf (SysApps/Settings.c).  Called from the
   timer interrupt, so the spawn is only POSTED to the ui-jobs thread; a second click while it runs does nothing.
   The old built-in window above stays in the code but is not opened any more. */
static int32_t g_settings_tid = -1;
static void ui_open_settings(void) {
    di_spawn("settings", "/APPS/settings.elf", "Desktop Settings", &g_settings_tid);
}

 








#define CTXMENU_W               180u
#define CTXMENU_PAD               8
#define CTXMENU_ITEM_H           32u
#define CTXMENU_H        (2u * CTXMENU_PAD + CTXMENU_ITEM_H)
#define CTXMENU_BG           0x2B2B2BU
#define CTXMENU_BORDER       0x000000U
#define CTXMENU_ITEM_BG_HOVER 0x454545U
#define CTXMENU_ITEM_FG      0xE8E8E8U

static bool        g_ctxmenu_open  = false;
static bool        g_ctxmenu_hover = false;
static int         g_ctxmenu_icon  = -1;        /* >= 0: menu of that desktop icon ("Delete icon"), -1: desktop menu */
static int32_t     g_ctxmenu_x = 0, g_ctxmenu_y = 0;
static fb_color_t *g_ctxmenu_saved_bg = NULL;

static void ctxmenu_item_rect(int32_t mx, int32_t my,
                              int32_t *ix, int32_t *iy, uint32_t *iw, uint32_t *ih) {
    *ix = mx + CTXMENU_PAD;
    *iy = my + CTXMENU_PAD;
    *iw = CTXMENU_W - 2u * CTXMENU_PAD;
    *ih = CTXMENU_ITEM_H;
}

static void ctxmenu_save_bg(int32_t mx, int32_t my) {
    if (!g_ctxmenu_saved_bg) {
        g_ctxmenu_saved_bg = (fb_color_t *)kmalloc(
            (uint64_t)CTXMENU_W * CTXMENU_H * sizeof(fb_color_t));
    }
    if (!g_ctxmenu_saved_bg) return;
    for (uint32_t row = 0; row < CTXMENU_H; row++)
        for (uint32_t col = 0; col < CTXMENU_W; col++)
            g_ctxmenu_saved_bg[row * CTXMENU_W + col] =
                fb_get_pixel(mx + (int32_t)col, my + (int32_t)row);
}

static void ctxmenu_restore_bg(int32_t mx, int32_t my) {
    if (!g_ctxmenu_saved_bg) return;
    for (uint32_t row = 0; row < CTXMENU_H; row++)
        for (uint32_t col = 0; col < CTXMENU_W; col++)
            fb_put_pixel(mx + (int32_t)col, my + (int32_t)row,
                        g_ctxmenu_saved_bg[row * CTXMENU_W + col]);
    fb_flip();
}

static void ui_draw_ctxmenu(void) {
    int32_t mx = g_ctxmenu_x, my = g_ctxmenu_y;
    fb_fill_rect(mx, my, CTXMENU_W, CTXMENU_H, CTXMENU_BG);
    fb_draw_rect(mx, my, CTXMENU_W, CTXMENU_H, CTXMENU_BORDER, 1);

    int32_t ix, iy; uint32_t iw, ih;
    ctxmenu_item_rect(mx, my, &ix, &iy, &iw, &ih);
    fb_color_t bg = g_ctxmenu_hover ? CTXMENU_ITEM_BG_HOVER : CTXMENU_BG;
    fb_fill_rect(ix, iy, iw, ih, bg);

    int32_t tx = ix + 8;
    int32_t ty = iy + (int32_t)((ih - FB_FONT_H) / 2u);
    fb_draw_string(tx, ty, g_ctxmenu_icon >= 0 ? "Delete icon" : "Desktop settings", CTXMENU_ITEM_FG, bg);

    fb_flip();
}

 





 







static inline uint64_t dbg_win_rdtsc(void) {
    uint32_t lo, hi;
    __asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}
static inline uint64_t dbg_win_tsc_to_ns(uint64_t tsc) {
    return tsc / 3ULL;    
}

/* ================= desktop icons: movable, snapping to an invisible grid ================= */
#define DI_COUNT    DI_MAX
#define DI_CELL_W   104
#define DI_CELL_H   112
#define DI_MARGIN   12
#define DI_DRAG_PX  5
#define DI_CFG_PATH "/etc/desktop.cfg"
typedef struct { void (*capture)(void); void (*draw)(bool); bool *hover; } di_def_t;
static di_def_t g_di_def[DI_COUNT] = {
    { fxapp_capture_icon_bg,    fxapp_draw_icon,    &g_fxapp_icon_hover   },
    { calc_capture_icon_bg,     calc_draw_icon,     &g_calc_icon_hover    },
    { syslogs_capture_icon_bg,  syslogs_draw_icon,  &g_syslogs_icon_hover },
    { browser_capture_icon_bg,  browser_draw_icon,  &g_browser_icon_hover },
    { musl_capture_icon_bg,     musl_draw_icon,     &g_musl_icon_hover    },
};
/* ======================= extra desktop apps =======================
   How to add an application to the desktop (no more copy-pasting code):
     a) drop  APPS/<Name>.fxapp  (name / icon / elf_path, same format as Calculator.fxapp),
        the .elf and the icon PNG (UI/) onto the data image: it shows up on the next boot, or
     b) add one line to g_dx_static[] below.
   Up to DI_EXTRA_MAX extra icons.  They can be dragged around like the others (positions are
   saved in /etc/desktop.cfg in order: the 5 built-in icons first, then the extras A..Z). */
typedef struct {
    bool hover, icon_loaded;
    char title[FXAPP_NAME_MAX], icon_rel[FXAPP_ICON_MAX], elf[FXAPP_PATH_MAX];
    png_image_t img;
    fb_color_t *clean_bg;
    int32_t tid;
} di_extra_t;
static di_extra_t g_dx[DI_EXTRA_MAX];
static int g_dx_cnt = 0;

static const struct { const char *title, *icon, *elf; } g_dx_static[] = {
    /* { "My App", "myapp.png", "/APPS/myapp.elf" }, */
    { "MuslDyn", "", "/APPS/musltest_dyn.elf" },
    { "ZlibTest", "zlib.png", "/APPS/zlibtest.elf" },      /* icon: UI/zlib.png (optional, else letters) */
    { "ZlibDyn", "zlib.png", "/APPS/zlibtest_dyn.elf" },      /* MuslTest linked against ld-musl (dynamic) */
    { 0, 0, 0 }
};

static void dx_capture(int k) {
    int32_t x, y; di_pos(DI_BASE_COUNT + k, &x, &y);
    fxapp_capture_icon_bg_generic(x, y, &g_dx[k].clean_bg);
}
static void dx_draw(int k, bool hovered) {
    int32_t x, y; di_pos(DI_BASE_COUNT + k, &x, &y);
    char fbk[3] = { '?', 0, 0 };
    const char *t = g_dx[k].title;
    if (t[0]) { fbk[0] = t[0]; if (t[1]) fbk[1] = t[1]; }
    for (int i = 0; i < 2; i++) if (fbk[i] >= 'a' && fbk[i] <= 'z') fbk[i] = (char)(fbk[i] - 32);
    fxapp_draw_icon_generic(x, y, g_dx[k].clean_bg, hovered, g_dx[k].icon_loaded, &g_dx[k].img, fbk, g_dx[k].title);
}
#define DX_FN(n) static void dx_cap_##n(void) { dx_capture(n); } \
                 static void dx_drw_##n(bool h) { dx_draw(n, h); }
DX_FN(0) DX_FN(1) DX_FN(2) DX_FN(3) DX_FN(4) DX_FN(5) DX_FN(6) DX_FN(7) DX_FN(8) DX_FN(9) DX_FN(10)
DX_FN(11) DX_FN(12) DX_FN(13) DX_FN(14) DX_FN(15) DX_FN(16) DX_FN(17) DX_FN(18) DX_FN(19) DX_FN(20)
DX_FN(21) DX_FN(22) DX_FN(23) DX_FN(24) DX_FN(25) DX_FN(26)
static void (*const g_dx_cap[DI_EXTRA_MAX])(void) =
    { dx_cap_0, dx_cap_1, dx_cap_2, dx_cap_3, dx_cap_4, dx_cap_5, dx_cap_6, dx_cap_7, dx_cap_8, dx_cap_9, dx_cap_10,
      dx_cap_11, dx_cap_12, dx_cap_13, dx_cap_14, dx_cap_15, dx_cap_16, dx_cap_17, dx_cap_18, dx_cap_19, dx_cap_20,
      dx_cap_21, dx_cap_22, dx_cap_23, dx_cap_24, dx_cap_25, dx_cap_26 };
static void (*const g_dx_drw[DI_EXTRA_MAX])(bool) =
    { dx_drw_0, dx_drw_1, dx_drw_2, dx_drw_3, dx_drw_4, dx_drw_5, dx_drw_6, dx_drw_7, dx_drw_8, dx_drw_9, dx_drw_10,
      dx_drw_11, dx_drw_12, dx_drw_13, dx_drw_14, dx_drw_15, dx_drw_16, dx_drw_17, dx_drw_18, dx_drw_19, dx_drw_20,
      dx_drw_21, dx_drw_22, dx_drw_23, dx_drw_24, dx_drw_25, dx_drw_26 };

static char dx_lc(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }
static int  dx_cmp_ci(const char *a, const char *b) {
    while (*a && dx_lc(*a) == dx_lc(*b)) { a++; b++; }
    return (int)(unsigned char)dx_lc(*a) - (int)(unsigned char)dx_lc(*b);
}
static bool dx_has_ext(const char *n) { size_t l = strlen(n); return l > 6 && dx_cmp_ci(n + l - 6, ".fxapp") == 0; }

/* add one extra icon; false = ignored (full, no elf, already on the desktop) */
static bool dx_add(const char *title, const char *icon, const char *elf) {
    if (g_dx_cnt >= DI_EXTRA_MAX || !elf || !elf[0]) return false;
    if (!strcmp(elf, g_calc_elf_path) || !strcmp(elf, g_syslogs_elf_path) ||
        !strcmp(elf, g_browser_elf_path) || !strcmp(elf, g_musl_elf_path) || !strcmp(elf, "/APPS/mypc.elf")) return false;
    for (int i = 0; i < g_dx_cnt; i++) if (!strcmp(g_dx[i].elf, elf)) return false;
    di_extra_t *x = &g_dx[g_dx_cnt];
    x->hover = false; x->icon_loaded = false; x->clean_bg = NULL; x->tid = -1; x->img.pixels = NULL;
    strlcpy(x->title, (title && title[0]) ? title : "App", sizeof(x->title));
    strlcpy(x->icon_rel, icon ? icon : "", sizeof(x->icon_rel));
    strlcpy(x->elf, elf, sizeof(x->elf));
    if (x->icon_rel[0] && fxapp_load_png_asset(x->icon_rel, 512, 512, &x->img)) x->icon_loaded = true;
    g_di_def[DI_BASE_COUNT + g_dx_cnt].capture = g_dx_cap[g_dx_cnt];
    g_di_def[DI_BASE_COUNT + g_dx_cnt].draw    = g_dx_drw[g_dx_cnt];
    g_di_def[DI_BASE_COUNT + g_dx_cnt].hover   = &x->hover;
    g_dx_cnt++;
    return true;
}


/* ---- user shortcuts (Explorer -> "Create shortcut") and deleted ("hidden") icons ----
   /etc/shortcuts.cfg      one line per shortcut:  <elf path> TAB <title>   (append-only: icons are only hidden)
   /etc/desktop_hidden.cfg one line per hidden icon: <elf path>
   A shortcut is just one more extra slot, so it can be dragged and launched like any other icon.
   Deleting an icon never touches the program itself, the slot stays (positions in desktop.cfg stay valid). */
#define SC_CFG_PATH   "/etc/shortcuts.cfg"
#define HID_CFG_PATH  "/etc/desktop_hidden.cfg"
#define DI_KEY_MAX    128
#define DI_TITLE_MAX  40
static struct { char elf[DI_KEY_MAX]; char title[DI_TITLE_MAX]; } g_usc[DI_EXTRA_MAX];
static int  g_usc_cnt = 0;
static char g_hid_keys[DI_MAX][DI_KEY_MAX];
static int  g_hid_cnt = 0;
static char g_lists_buf[DI_MAX * (DI_KEY_MAX + DI_TITLE_MAX + 8)];

static const char *di_key(int idx) {
    switch (idx) {
    case 0: return g_tb_pin_elf[0];
    case 1: return g_tb_pin_elf[1];
    case 2: return g_syslogs_elf_path;
    case 3: return g_browser_elf_path;
    case 4: return g_musl_elf_path;
    default: break;
    }
    if (idx >= DI_BASE_COUNT && idx < DI_BASE_COUNT + g_dx_cnt) return g_dx[idx - DI_BASE_COUNT].elf;
    return "";
}
static int di_find_elf(const char *elf) {
    for (int i = 0; i < g_di_n; i++) if (dx_cmp_ci(di_key(i), elf) == 0) return i;
    return -1;
}
static void di_copyn(char *d, size_t dn, const char *s, int n) {
    size_t k = 0;
    while (n-- > 0 && k + 1 < dn) d[k++] = *s++;
    d[k] = 0;
}
static int di_cfg_read(const char *a, const char *b, char *buf, int cap) {
    int fd = vfs_open(a, O_RDONLY);
    if (fd < 0) fd = vfs_open(b, O_RDONLY);
    if (fd < 0) return 0;
    int n = 0;
    for (;;) {
        int64_t got = vfs_read(fd, buf + n, (uint64_t)(cap - 1 - n));
        if (got <= 0) break;
        n += (int)got;
        if (n >= cap - 1) break;
    }
    vfs_close(fd);
    buf[n] = 0;
    return n;
}
static void di_cfg_write(const char *a, const char *b, const char *buf, int n) {
    int fd = vfs_open(a, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) fd = vfs_open(b, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) return;
    if (n > 0) (void)vfs_write(fd, buf, (uint64_t)n);
    vfs_close(fd);
}
/* /etc/timezone.cfg: "3", "+3", "-5", "+5:30" -> minutes.  Missing file = 0 (plain RTC time). */
static void ui_tz_load(void) {
    char b[32];
    int n = di_cfg_read("/etc/timezone.cfg", "/timezone.cfg", b, (int)sizeof(b));
    int i = 0, sign = 1, h = 0, m = 0;
    while (i < n && (b[i] == ' ' || b[i] == '\t')) i++;
    if (i < n && (b[i] == '+' || b[i] == '-')) { if (b[i] == '-') sign = -1; i++; }
    while (i < n && b[i] >= '0' && b[i] <= '9') { h = h * 10 + (b[i] - '0'); i++; }
    if (i < n && b[i] == ':') { i++; while (i < n && b[i] >= '0' && b[i] <= '9') { m = m * 10 + (b[i] - '0'); i++; } }
    if (h > 14) h = 14;
    if (m > 59) m = 0;
    g_tz_min = sign * (h * 60 + m);
}
static void di_lists_load(void) {
    g_usc_cnt = 0; g_hid_cnt = 0;
    int n = di_cfg_read(SC_CFG_PATH, "/shortcuts.cfg", g_lists_buf, (int)sizeof(g_lists_buf));
    for (int i = 0; i < n && g_usc_cnt < DI_EXTRA_MAX; ) {
        int s0 = i; while (i < n && g_lists_buf[i] != '\n') i++;
        int e = i; if (i < n) i++;
        while (e > s0 && g_lists_buf[e - 1] == '\r') e--;
        int t = s0; while (t < e && g_lists_buf[t] != '\t') t++;
        int pl = t - s0;
        if (pl <= 0 || pl >= DI_KEY_MAX) continue;
        di_copyn(g_usc[g_usc_cnt].elf, sizeof(g_usc[0].elf), g_lists_buf + s0, pl);
        if (t < e) di_copyn(g_usc[g_usc_cnt].title, sizeof(g_usc[0].title), g_lists_buf + t + 1, e - t - 1);
        else       g_usc[g_usc_cnt].title[0] = 0;
        g_usc_cnt++;
    }
    n = di_cfg_read(HID_CFG_PATH, "/desktop_hidden.cfg", g_lists_buf, (int)sizeof(g_lists_buf));
    for (int i = 0; i < n && g_hid_cnt < DI_MAX; ) {
        int s0 = i; while (i < n && g_lists_buf[i] != '\n') i++;
        int e = i; if (i < n) i++;
        while (e > s0 && g_lists_buf[e - 1] == '\r') e--;
        if (e - s0 <= 0 || e - s0 >= DI_KEY_MAX) continue;
        di_copyn(g_hid_keys[g_hid_cnt++], DI_KEY_MAX, g_lists_buf + s0, e - s0);
    }
}
static int di_put(char *b, int n, int cap, const char *s) {
    while (*s && n < cap - 1) b[n++] = *s++;
    return n;
}
static void di_lists_save_now(void) {
    int cap = (int)sizeof(g_lists_buf), n = 0;
    for (int i = 0; i < g_usc_cnt; i++) {
        n = di_put(g_lists_buf, n, cap, g_usc[i].elf);
        n = di_put(g_lists_buf, n, cap, "\t");
        n = di_put(g_lists_buf, n, cap, g_usc[i].title);
        n = di_put(g_lists_buf, n, cap, "\n");
    }
    di_cfg_write(SC_CFG_PATH, "/shortcuts.cfg", g_lists_buf, n);
    n = 0;
    for (int i = 0; i < g_di_n; i++) {
        if (!g_di_hidden[i]) continue;
        n = di_put(g_lists_buf, n, cap, di_key(i));
        n = di_put(g_lists_buf, n, cap, "\n");
    }
    di_cfg_write(HID_CFG_PATH, "/desktop_hidden.cfg", g_lists_buf, n);
}

#define DX_SCAN_MAX 24
#define DX_NAME_MAX 64
static char    g_dx_names[DX_SCAN_MAX][DX_NAME_MAX];
static fxapp_t g_dx_manifest;
static void di_scan_extra_apps(void) {
    static const char *const builtin[] = { "MyComputer.fxapp", "Calculator.fxapp", "SysLogs.fxapp", "Browser.fxapp" };
    for (int i = 0; g_dx_static[i].title; i++) dx_add(g_dx_static[i].title, g_dx_static[i].icon, g_dx_static[i].elf);

    int fd = vfs_open("/APPS", O_DIRECTORY);
    if (fd < 0) fd = vfs_open("APPS", O_DIRECTORY);
    if (fd >= 0) {
        int nn = 0;
        for (uint32_t idx = 0; nn < DX_SCAN_MAX; idx++) {
            vfs_dirent_t de;
            if (vfs_readdir(fd, idx, &de) != VFS_OK) break;
            if (de.type == VFS_TYPE_DIR || !dx_has_ext(de.name) || strlen(de.name) >= DX_NAME_MAX) continue;
            bool skip = false;
            for (unsigned b = 0; b < sizeof(builtin) / sizeof(builtin[0]); b++)
                if (dx_cmp_ci(de.name, builtin[b]) == 0) skip = true;
            if (!skip) strlcpy(g_dx_names[nn++], de.name, DX_NAME_MAX);
        }
        vfs_close(fd);
        for (int i = 1; i < nn; i++) {                              /* stable order -> stable icon slots */
            char tmp[DX_NAME_MAX]; strlcpy(tmp, g_dx_names[i], DX_NAME_MAX);
            int j = i - 1;
            while (j >= 0 && dx_cmp_ci(g_dx_names[j], tmp) > 0) { strlcpy(g_dx_names[j + 1], g_dx_names[j], DX_NAME_MAX); j--; }
            strlcpy(g_dx_names[j + 1], tmp, DX_NAME_MAX);
        }
        for (int i = 0; i < nn; i++) {
            char path[96] = "/APPS/";
            strncat(path, g_dx_names[i], sizeof(path) - 8);
            if (fxapp_load(path, &g_dx_manifest) != 0) continue;
            char title[FXAPP_NAME_MAX];
            if (g_dx_manifest.header.name[0]) strlcpy(title, g_dx_manifest.header.name, sizeof(title));
            else { strlcpy(title, g_dx_names[i], sizeof(title)); title[strlen(title) - 6] = 0; }
            if (dx_add(title, g_dx_manifest.header.icon, g_dx_manifest.header.elf_path)) {
                dbg_puts("[DI] extra app: "); dbg_puts(title); dbg_puts("\n");
            }
        }
    }
    di_lists_load();
    for (int i = 0; i < g_usc_cnt; i++) dx_add(g_usc[i].title, "", g_usc[i].elf);
    g_di_n = DI_BASE_COUNT + g_dx_cnt;
    for (int i = 0; i < g_hid_cnt; i++) { int k = di_find_elf(g_hid_keys[i]); if (k >= 0) g_di_hidden[k] = true; }
    DBG_VAL("DI", "desktop icons", (uint64_t)g_di_n);
}

static int      g_di_col[DI_COUNT], g_di_row[DI_COUNT];
static bool     g_di_loaded = false;
static int      g_di_ref_cols = 0;             /* grid width (columns) the saved/current cells were laid out for */
static int      g_di_press = -1;               /* icon the button went down on */
static int32_t  g_di_press_x, g_di_press_y;
static int      g_di_drag = -1;                /* icon being dragged */
static bool     g_di_drag_on = false;
static int32_t  g_di_ox, g_di_oy, g_di_grab_x, g_di_grab_y;
static fb_color_t *g_wp_cache = NULL;          /* clean wallpaper (no icons), to repaint behind a moving icon */
static uint32_t g_wp_cache_w = 0, g_wp_cache_h = 0;

static int di_cols(void) { int c = ((int)g_fb.width - 2 * DI_MARGIN) / DI_CELL_W; return c < 1 ? 1 : c; }
static int di_rows(void) {
    int32_t desk = (int32_t)g_fb.height - (int32_t)TASKBAR_H;
    int r = (desk - DI_MARGIN) / DI_CELL_H;
    return r < 1 ? 1 : r;
}
static void di_cell_origin(int col, int row, int32_t *x, int32_t *y) {
    *x = DI_MARGIN + col * DI_CELL_W + (DI_CELL_W - (int)FXAPP_ICON_W) / 2;
    *y = DI_MARGIN + row * DI_CELL_H + 8;
}
static void di_pos(int idx, int32_t *x, int32_t *y) {
    if (!g_di_loaded) { *x = (int32_t)g_fb.width - FXAPP_ICON_MARGIN - (int32_t)FXAPP_ICON_W; *y = FXAPP_ICON_MARGIN; return; }
    if (idx == g_di_drag && g_di_drag_on) { *x = g_di_ox; *y = g_di_oy; return; }
    di_cell_origin(g_di_col[idx], g_di_row[idx], x, y);
}
static bool di_cell_taken(int col, int row, int self) {
    for (int i = 0; i < g_di_n; i++) if (i != self && !g_di_hidden[i] && g_di_col[i] == col && g_di_row[i] == row) return true;
    return false;
}
/* closest free cell to (col,row), searching in growing squares */
static void di_nearest_free(int *col, int *row, int self) {
    int cols = di_cols(), rows = di_rows();
    int bc = *col, br = *row;
    if (bc < 0) bc = 0;
    if (bc >= cols) bc = cols - 1;
    if (br < 0) br = 0;
    if (br >= rows) br = rows - 1;
    if (!di_cell_taken(bc, br, self)) { *col = bc; *row = br; return; }
    for (int d = 1; d < cols + rows + 2; d++) {
        int bestc = -1, bestr = -1, bestd = 1 << 30;
        for (int dc = -d; dc <= d; dc++)
            for (int dr = -d; dr <= d; dr++) {
                if ((dc < 0 ? -dc : dc) != d && (dr < 0 ? -dr : dr) != d) continue;
                int c = bc + dc, r = br + dr;
                if (c < 0 || r < 0 || c >= cols || r >= rows || di_cell_taken(c, r, self)) continue;
                int dist = dc * dc + dr * dr;
                if (dist < bestd) { bestd = dist; bestc = c; bestr = r; }
            }
        if (bestc >= 0) { *col = bestc; *row = bestr; return; }
    }
}
static void di_default_layout(void) {
    int cols = di_cols(), rows = di_rows(), c = cols - 1, r = 0;
    for (int i = 0; i < g_di_n; i++) {
        g_di_col[i] = c; g_di_row[i] = r++;
        if (r >= rows) { r = 0; if (c > 0) c--; }
    }
}
/* The grid is anchored at the left edge, so after a resolution change icons that sat at the right
   edge would stay where the old (narrower/wider) screen ended.  Keep the right half of the icons
   at the same distance from the RIGHT edge, the left half at the same distance from the left. */
static void di_reflow(void) {
    int cols = di_cols();
    if (g_di_ref_cols > 0 && g_di_ref_cols != cols) {
        int d = cols - g_di_ref_cols, half = (g_di_ref_cols + 1) / 2;
        for (int i = 0; i < g_di_n; i++)
            if (g_di_col[i] >= half) g_di_col[i] += d;
    }
    g_di_ref_cols = cols;
}
static void di_normalize(void) {
    int cols = di_cols(), rows = di_rows();
    for (int i = 0; i < g_di_n; i++) {
        if (g_di_col[i] < 0) g_di_col[i] = 0;
        if (g_di_col[i] >= cols) g_di_col[i] = cols - 1;
        if (g_di_row[i] < 0) g_di_row[i] = 0;
        if (g_di_row[i] >= rows) g_di_row[i] = rows - 1;
        int c = g_di_col[i], r = g_di_row[i];
        if (!g_di_hidden[i])
            for (int j = 0; j < i; j++) if (!g_di_hidden[j] && g_di_col[j] == c && g_di_row[j] == r) { di_nearest_free(&c, &r, i); break; }
        g_di_col[i] = c; g_di_row[i] = r;
    }
}
static void di_save_now(void) {
    char b[384]; int n = 0;
    for (int i = 0; i < g_di_n; i++) {
        int v[2] = { g_di_col[i], g_di_row[i] };
        for (int k = 0; k < 2; k++) {
            char t[12]; int tn = 0; unsigned x = (unsigned)(v[k] < 0 ? 0 : v[k]);
            if (!x) t[tn++] = '0';
            while (x) { t[tn++] = (char)('0' + x % 10u); x /= 10u; }
            while (tn) b[n++] = t[--tn];
            b[n++] = ' ';
        }
    }
    {   /* trailer: number of grid columns these cells were laid out for */
        char t[12]; int tn = 0; unsigned x = (unsigned)(g_di_ref_cols < 0 ? 0 : g_di_ref_cols);
        if (!x) t[tn++] = '0';
        while (x) { t[tn++] = (char)('0' + x % 10u); x /= 10u; }
        while (tn) b[n++] = t[--tn];
        b[n++] = '\n';
    }
    int fd = vfs_open(DI_CFG_PATH, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) fd = vfs_open("/desktop.cfg", O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) return;
    (void)vfs_write(fd, b, (uint64_t)n);
    vfs_close(fd);
}
static bool di_load(void) {
    int fd = vfs_open(DI_CFG_PATH, O_RDONLY);
    if (fd < 0) fd = vfs_open("/desktop.cfg", O_RDONLY);
    if (fd < 0) return false;
    char b[448];
    int64_t got = vfs_read(fd, b, sizeof(b) - 1);
    vfs_close(fd);
    if (got <= 0) return false;
    b[got] = 0;
    int vals[DI_COUNT * 2], k = 0;
    for (int64_t i = 0; i < got && k < DI_COUNT * 2; ) {
        while (i < got && (b[i] == ' ' || b[i] == '\n' || b[i] == '\r')) i++;
        if (i >= got || b[i] < '0' || b[i] > '9') break;
        int x = 0;
        while (i < got && b[i] >= '0' && b[i] <= '9') { x = x * 10 + (b[i] - '0'); i++; }
        vals[k++] = x;
    }
    if (k < DI_BASE_COUNT * 2) return false;
    for (int i = 0; i < g_di_n && 2 * i + 1 < k; i++) { g_di_col[i] = vals[2 * i]; g_di_row[i] = vals[2 * i + 1]; }
    if (k == 2 * g_di_n + 1 && vals[k - 1] > 0) g_di_ref_cols = vals[k - 1];   /* old files: no trailer -> no reflow */
    return true;
}

/* clean-wallpaper cache */
static void wp_cache_capture(uint32_t desk_h) {
    if (g_wp_cache) { kfree(g_wp_cache); g_wp_cache = NULL; }
    g_wp_cache_w = g_fb.width; g_wp_cache_h = desk_h;
    g_wp_cache = (fb_color_t *)kmalloc((uint64_t)g_wp_cache_w * g_wp_cache_h * sizeof(fb_color_t));
    if (!g_wp_cache) return;
    for (uint32_t y = 0; y < g_wp_cache_h; y++)
        for (uint32_t x = 0; x < g_wp_cache_w; x++)
            g_wp_cache[(size_t)y * g_wp_cache_w + x] = fb_get_pixel((int32_t)x, (int32_t)y);
}
static void wp_restore(int32_t x, int32_t y, int32_t w, int32_t h) {
    int32_t x1 = x + w, y1 = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > (int32_t)g_wp_cache_w) x1 = (int32_t)g_wp_cache_w;
    if (y1 > (int32_t)g_wp_cache_h) y1 = (int32_t)g_wp_cache_h;
    for (int32_t yy = y; yy < y1; yy++)
        for (int32_t xx = x; xx < x1; xx++)
            fb_put_pixel(xx, yy, g_wp_cache ? g_wp_cache[(size_t)yy * g_wp_cache_w + (size_t)xx] : WALLPAPER_COLOR);
}

/* the area an icon occupies: halo + label */
static void di_full_rect(int32_t ix, int32_t iy, int32_t *x, int32_t *y, int32_t *w, int32_t *h) {
    *x = ix + (int32_t)FXAPP_ICON_W / 2 - DI_CELL_W / 2;
    *y = iy - (int32_t)FXAPP_ICON_HALO_PAD;
    *w = DI_CELL_W;
    *h = (int32_t)FXAPP_ICON_H + 2 * (int32_t)FXAPP_ICON_HALO_PAD + 4 + 20;
}
static bool di_rect_hits_window(int32_t x, int32_t y, int32_t w, int32_t h) {
    for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
        const ui_window_t *win = &g_windows[i];
        if (!win->used || !win->open || win->minimized) continue;
        if (x < win->x + (int32_t)win->w && x + w > win->x && y < win->y + (int32_t)win->h && y + h > win->y) return true;
    }
    return false;
}
static bool di_overlap(int32_t ax, int32_t ay, int32_t aw, int32_t ah, int32_t bx, int32_t by, int32_t bw, int32_t bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}
static void di_redraw_others_in(int32_t x, int32_t y, int32_t w, int32_t h, int skip) {
    for (int i = 0; i < g_di_n; i++) {
        if (i == skip || g_di_hidden[i]) continue;
        int32_t ix, iy, fx, fy, fw, fh;
        di_pos(i, &ix, &iy);
        di_full_rect(ix, iy, &fx, &fy, &fw, &fh);
        if (di_overlap(x, y, w, h, fx, fy, fw, fh)) g_di_def[i].draw(*g_di_def[i].hover);
    }
}

/* ---- ghost sweep, part 2 (needs the wallpaper cache and the icon helpers above) ---- */
/* class of the run that starts at pixel x of row sy: 0 = the swept window itself (the app owns it),
   1 = under another window, 2 = free desktop.  Returns the end of the run. */
static int32_t ghost_run(int32_t x, int32_t sy, int self, int *cls) {
    int32_t end = 0x7FFFFFFF; bool in_self = false, in_other = false;
    for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
        const ui_window_t *w = &g_windows[i];
        if (!w->used || !w->open || w->minimized) continue;
        if (sy < w->y || sy >= w->y + (int32_t)w->h) continue;
        int32_t l = w->x, r = w->x + (int32_t)w->w;
        if (x >= l && x < r) { if (i == self) in_self = true; else in_other = true; if (r < end) end = r; }
        else if (l > x && l < end) end = l;
    }
    *cls = in_self ? 0 : in_other ? 1 : 2;
    return end;
}

/* Puts the desktop back under a rectangle an interrupted app may have scribbled on.  Free desktop comes from
   the CLEAN wallpaper cache (the remembered background can itself contain pixels of the app: it was copied from
   the live surface), places under another window come from the remembered background. */
static void ui_ghost_sweep(const ui_ghost_t *g) {
    if (g_fb.mode != FB_MODE_LINEAR) return;
    uint8_t *buf = draw_buf();
    uint64_t bpp = g_fb.bytes_pp, row_bytes = (uint64_t)g->w * bpp;
    int32_t sw = (int32_t)g_fb.width, sh = (int32_t)g_fb.height;
    int32_t wp_w = g_wp_cache ? (int32_t)g_wp_cache_w : 0, wp_h = g_wp_cache ? (int32_t)g_wp_cache_h : 0;
    int32_t x0 = g->x < 0 ? 0 : g->x, x1 = g->x + (int32_t)g->w; if (x1 > sw) x1 = sw;
    for (uint32_t row = 0; row < g->h; row++) {
        int32_t sy = g->y + (int32_t)row;
        if (sy < 0 || sy >= sh) continue;
        int32_t x = x0;
        while (x < x1) {
            int cls; int32_t end = ghost_run(x, sy, g->win, &cls); if (end > x1) end = x1;
            if (cls == 2 && sy < wp_h && x < wp_w) {
                int32_t e2 = end < wp_w ? end : wp_w;
                for (int32_t xx = x; xx < e2; xx++) fb_put_pixel(xx, sy, g_wp_cache[(size_t)sy * g_wp_cache_w + (size_t)xx]);
                if (end > e2 && g->bg) memcpy(buf + (uint64_t)sy * g_fb.pitch + (uint64_t)e2 * bpp,
                                     g->bg + (uint64_t)row * row_bytes + (uint64_t)(e2 - g->x) * bpp, (uint64_t)(end - e2) * bpp);
            } else if (cls != 0 && g->bg) {
                memcpy(buf + (uint64_t)sy * g_fb.pitch + (uint64_t)x * bpp,
                       g->bg + (uint64_t)row * row_bytes + (uint64_t)(x - g->x) * bpp, (uint64_t)(end - x) * bpp);
            }
            x = end;
        }
    }
    for (int i = 0; i < g_di_n; i++) {                                   /* desktop icons that were underneath */
        if (g_di_hidden[i]) continue;
        int32_t ix, iy, fx, fy, fw, fh;
        di_pos(i, &ix, &iy);
        di_full_rect(ix, iy, &fx, &fy, &fw, &fh);
        if (di_overlap(g->x, g->y, (int32_t)g->w, (int32_t)g->h, fx, fy, fw, fh) && !di_rect_hits_window(fx, fy, fw, fh))
            g_di_def[i].draw(*g_di_def[i].hover);
    }
    fb_flip_rect(g->x, g->y, g->w, g->h);
}

static void ui_ghost_tick(void) {
    for (int i = 0; i < UI_GHOSTS; i++) {
        ui_ghost_t *g = &g_ghosts[i];
        if (!g->used) continue;
        g->age++;
        /* the app may still be finishing a frame it started before the change: sweep again and again, with growing gaps */
        if (g->age == 3 || g->age == 6 || g->age == 12 || g->age == 25 || g->age == 50 || g->age == 90) ui_ghost_sweep(g);
        if (g->age >= 90) { if (g->bg) kfree(g->bg); g->bg = NULL; g->used = false; }
    }
}

/* called from the 100 Hz scheduler tick (boot CPU, big kernel lock held) */
void ui_ghost_poll(void) { ui_ghost_tick(); }

static void di_spawn_now(const char *tag, const char *path, const char *title, int32_t *tidp) {
    if (*tidp >= 0 && sched_task_alive((uint32_t)*tidp)) { DBG_MSG("FXA", "icon: already running, repeated spawn skipped"); return; }
    if (g_launch_busy) { DBG_MSG("FXA", "icon: launch ignored, another launch is in progress"); return; }
    g_launch_busy = 1;
    dbg_puts("[FXA] click on icon '"); dbg_puts(tag); dbg_puts("' -> spawn\n");
    uint64_t fl = fm_io_cli();
    int tid = elf64_spawn(path, title, 0);
    fm_io_sti(fl);
    g_launch_busy = 0;
    *tidp = tid;
    fexox_os_dbg_spawn_rc = tid;
    DBG_RC("FXA", "icon: elf64_spawn rc", tid);
}
static void di_launch(int idx, int32_t panel_y) {
    switch (idx) {
    case 0: tb_launch_pinned(0, panel_y); break;                      /* My Computer (user-mode /APPS/mypc.elf) */
    case 1: tb_launch_pinned(1, panel_y); break;                      /* Calculator */
    case 2: di_spawn("syslogs", g_syslogs_elf_path, g_syslogs_title, &g_syslogs_running_tid); break;
    case 3: di_spawn("browser", g_browser_elf_path, g_browser_title, &g_browser_running_tid); break;
    case 4: di_spawn("musltest", g_musl_elf_path, g_musl_title, &g_musl_running_tid); break;
    default:
        if (idx >= DI_BASE_COUNT && idx < g_di_n) {
            di_extra_t *x = &g_dx[idx - DI_BASE_COUNT];
            di_spawn(x->title, x->elf, x->title, &x->tid);
        }
        break;
    }
}


/* repaint the area an icon used to / will occupy (never paints over a window: full redraw then) */
static void di_repaint_area(int32_t fx, int32_t fy, int32_t fw, int32_t fh, int skip) {
    if (di_rect_hits_window(fx, fy, fw, fh)) { ui_draw_desktop(); return; }
    wp_restore(fx, fy, fw, fh);
    di_redraw_others_in(fx, fy, fw, fh, skip);
    if (fx < 0) { fw += fx; fx = 0; }
    if (fy < 0) { fh += fy; fy = 0; }
    if (fw > 0 && fh > 0) fb_flip_rect(fx, fy, (uint32_t)fw, (uint32_t)fh);
}
/* "Delete icon": the icon leaves the desktop, the program stays where it is */
static void di_hide(int idx) {
    if (idx < 0 || idx >= g_di_n || g_di_hidden[idx]) return;
    int32_t ix, iy, fx, fy, fw, fh;
    di_pos(idx, &ix, &iy);
    di_full_rect(ix, iy, &fx, &fy, &fw, &fh);
    g_di_hidden[idx] = true;
    *g_di_def[idx].hover = false;
    if (g_di_press == idx) g_di_press = -1;
    di_repaint_area(fx, fy, fw, fh, idx);
    ui_job_post_lists();
}
/* new shortcut / restored icon: top-right corner, nearest free cell */
static void di_show(int idx) {
    g_di_hidden[idx] = false;
    int c = di_cols() - 1, r = 0;
    di_nearest_free(&c, &r, idx);
    g_di_col[idx] = c; g_di_row[idx] = r;
    int32_t ix, iy, fx, fy, fw, fh;
    di_cell_origin(c, r, &ix, &iy);
    di_full_rect(ix, iy, &fx, &fy, &fw, &fh);
    if (di_rect_hits_window(fx, fy, fw, fh)) {
        ui_draw_desktop();
    } else {
        wp_restore(fx, fy, fw, fh);
        di_redraw_others_in(fx, fy, fw, fh, idx);
        g_di_def[idx].capture();
        g_di_def[idx].draw(false);
        if (fx < 0) { fw += fx; fx = 0; }
        if (fy < 0) { fh += fy; fy = 0; }
        if (fw > 0 && fh > 0) fb_flip_rect(fx, fy, (uint32_t)fw, (uint32_t)fh);
    }
    di_save();
    ui_job_post_lists();
}

/* Shortcut requests come from a system call (process context); the icon list is owned by the UI
   code that runs in the timer interrupt, so the request is queued and executed there. */
typedef struct { char elf[DI_KEY_MAX]; char title[DI_TITLE_MAX]; } di_req_t;
static di_req_t g_dreq[4];
static volatile uint32_t g_dreq_head = 0, g_dreq_tail = 0;

/* 0 = queued, 1 = already on the desktop, <0 = -errno */
int ui_desktop_add_shortcut(const char *elf, const char *title) {
    if (!elf || !elf[0]) return -22;                                   /* EINVAL */
    size_t l = strlen(elf);
    if (l >= DI_KEY_MAX || l >= sizeof(g_dx[0].elf)) return -36;       /* ENAMETOOLONG */
    if (!g_di_loaded) return -16;                                      /* EBUSY: desktop not up yet */
    int idx = di_find_elf(elf);
    if (idx >= 0 && !g_di_hidden[idx]) return 1;
    if (idx < 0 && g_dx_cnt >= DI_EXTRA_MAX) return -28;               /* ENOSPC */
    di_req_t r;
    di_copyn(r.elf, sizeof(r.elf), elf, (int)l);
    if (title && title[0]) {
        di_copyn(r.title, sizeof(r.title), title, (int)strlen(title));
    } else {                                                           /* name without folder and ".elf" */
        const char *b = elf;
        for (const char *q = elf; *q; q++) if (*q == '/') b = q + 1;
        int bl = (int)strlen(b);
        if (bl > 4 && dx_cmp_ci(b + bl - 4, ".elf") == 0) bl -= 4;
        di_copyn(r.title, sizeof(r.title), b, bl);
    }
    uint64_t fl = fm_io_cli();
    if (g_dreq_head - g_dreq_tail >= 4) { fm_io_sti(fl); return -11; }  /* EAGAIN */
    g_dreq[g_dreq_head % 4] = r;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    g_dreq_head++;
    fm_io_sti(fl);
    return 0;
}
static void di_requests_poll(void) {
    while (g_dreq_tail != g_dreq_head) {
        di_req_t r = g_dreq[g_dreq_tail % 4];
        g_dreq_tail++;
        int idx = di_find_elf(r.elf);
        if (idx >= 0) { if (g_di_hidden[idx]) di_show(idx); continue; }
        if (!dx_add(r.title, "", r.elf)) continue;
        if (g_usc_cnt < DI_EXTRA_MAX) {
            di_copyn(g_usc[g_usc_cnt].elf, sizeof(g_usc[0].elf), r.elf, (int)strlen(r.elf));
            di_copyn(g_usc[g_usc_cnt].title, sizeof(g_usc[0].title), r.title, (int)strlen(r.title));
            g_usc_cnt++;
        }
        g_di_n = DI_BASE_COUNT + g_dx_cnt;
        di_show(g_di_n - 1);
    }
}

static void di_drag_move(int32_t px, int32_t py, int32_t panel_y) {
    int32_t nx = px - g_di_grab_x, ny = py - g_di_grab_y;
    int32_t maxx = (int32_t)g_fb.width - (int32_t)FXAPP_ICON_W - 4;
    int32_t maxy = panel_y - (int32_t)FXAPP_ICON_H - 28;
    if (nx < 4) nx = 4;
    if (nx > maxx) nx = maxx;
    if (ny < (int32_t)FXAPP_ICON_HALO_PAD + 2) ny = (int32_t)FXAPP_ICON_HALO_PAD + 2;
    if (ny > maxy) ny = maxy;
    if (nx == g_di_ox && ny == g_di_oy) return;
    int32_t nfx, nfy, nfw, nfh, ofx, ofy, ofw, ofh;
    di_full_rect(nx, ny, &nfx, &nfy, &nfw, &nfh);
    if (di_rect_hits_window(nfx, nfy, nfw, nfh)) return;                 /* never paint over a window */
    di_full_rect(g_di_ox, g_di_oy, &ofx, &ofy, &ofw, &ofh);
    wp_restore(ofx, ofy, ofw, ofh);
    di_redraw_others_in(ofx, ofy, ofw, ofh, g_di_drag);
    g_di_ox = nx; g_di_oy = ny;
    g_di_def[g_di_drag].capture();
    g_di_def[g_di_drag].draw(false);
    int32_t ux = ofx < nfx ? ofx : nfx, uy = ofy < nfy ? ofy : nfy;
    int32_t ux1 = (ofx + ofw) > (nfx + nfw) ? ofx + ofw : nfx + nfw;
    int32_t uy1 = (ofy + ofh) > (nfy + nfh) ? ofy + ofh : nfy + nfh;
    if (ux < 0) ux = 0;
    if (uy < 0) uy = 0;
    fb_flip_rect(ux, uy, (uint32_t)(ux1 - ux), (uint32_t)(uy1 - uy));
}

static void di_drop(void) {
    int idx = g_di_drag;
    int32_t ofx, ofy, ofw, ofh;
    di_full_rect(g_di_ox, g_di_oy, &ofx, &ofy, &ofw, &ofh);
    int col = (g_di_ox - DI_MARGIN - (DI_CELL_W - (int)FXAPP_ICON_W) / 2 + DI_CELL_W / 2);
    int row = (g_di_oy - DI_MARGIN - 8 + DI_CELL_H / 2);
    col = col < 0 ? 0 : col / DI_CELL_W;
    row = row < 0 ? 0 : row / DI_CELL_H;
    di_nearest_free(&col, &row, idx);
    wp_restore(ofx, ofy, ofw, ofh);
    di_redraw_others_in(ofx, ofy, ofw, ofh, idx);
    g_di_drag = -1; g_di_drag_on = false;
    g_di_col[idx] = col; g_di_row[idx] = row;
    *g_di_def[idx].hover = false;
    int32_t nx, ny, nfx, nfy, nfw, nfh;
    di_cell_origin(col, row, &nx, &ny);
    di_full_rect(nx, ny, &nfx, &nfy, &nfw, &nfh);
    wp_restore(nfx, nfy, nfw, nfh);
    di_redraw_others_in(nfx, nfy, nfw, nfh, idx);
    g_di_def[idx].capture();
    g_di_def[idx].draw(false);
    int32_t ux = ofx < nfx ? ofx : nfx, uy = ofy < nfy ? ofy : nfy;
    int32_t ux1 = (ofx + ofw) > (nfx + nfw) ? ofx + ofw : nfx + nfw;
    int32_t uy1 = (ofy + ofh) > (nfy + nfh) ? ofy + ofh : nfy + nfh;
    if (ux < 0) ux = 0;
    if (uy < 0) uy = 0;
    fb_flip_rect(ux, uy, (uint32_t)(ux1 - ux), (uint32_t)(uy1 - uy));
    di_save();
}

/* hover, click-to-launch (on release) and drag-and-drop for the desktop icons */
static void di_handle(int32_t x, int32_t y, bool left_now, bool left_click, bool over_window, int32_t panel_y) {
    if (!g_di_loaded) return;
    if (g_di_drag >= 0) {                                    /* ---- dragging ---- */
        if (left_now) di_drag_move(x, y, panel_y); else di_drop();
        return;
    }
    if (g_di_press >= 0) {                                   /* ---- pressed, not yet moved ---- */
        if (left_now) {
            int32_t dx = x - g_di_press_x, dy = y - g_di_press_y;
            if (dx * dx + dy * dy >= DI_DRAG_PX * DI_DRAG_PX) {
                int idx = g_di_press; g_di_press = -1;
                int32_t ix, iy;
                di_cell_origin(g_di_col[idx], g_di_row[idx], &ix, &iy);
                g_di_drag = idx; g_di_drag_on = true;
                g_di_ox = ix; g_di_oy = iy;
                g_di_grab_x = g_di_press_x - ix; g_di_grab_y = g_di_press_y - iy;
                *g_di_def[idx].hover = false;
                di_drag_move(x, y, panel_y);
            }
            return;
        }
        int idx = g_di_press; g_di_press = -1;               /* released: a plain click */
        int32_t ix, iy;
        di_pos(idx, &ix, &iy);
        if (point_in_rect(x, y, ix - FXAPP_ICON_HALO_PAD, iy - FXAPP_ICON_HALO_PAD,
                          FXAPP_ICON_W + 2u * FXAPP_ICON_HALO_PAD, FXAPP_ICON_H + 2u * FXAPP_ICON_HALO_PAD))
        {
            DBG_VAL("DI", "release = plain click, launch icon", (uint64_t)idx);
            DBG_VAL("DI", "  press x", (uint64_t)(int64_t)g_di_press_x);
            DBG_VAL("DI", "  release x", (uint64_t)(int64_t)x);
            di_launch(idx, panel_y);
        }
        return;
    }
    for (int i = 0; i < g_di_n; i++) {                     /* ---- hover / press ---- */
        if (g_di_hidden[i]) continue;
        int32_t ix, iy;
        di_pos(i, &ix, &iy);
        int32_t hx = ix - FXAPP_ICON_HALO_PAD, hy = iy - FXAPP_ICON_HALO_PAD;
        uint32_t hw = FXAPP_ICON_W + 2u * FXAPP_ICON_HALO_PAD, hh = FXAPP_ICON_H + 2u * FXAPP_ICON_HALO_PAD;
        bool now = !over_window && y < panel_y && point_in_rect(x, y, hx, hy, hw, hh);
        if (now != *g_di_def[i].hover) {
            *g_di_def[i].hover = now;
            g_di_def[i].draw(now);
            fb_flip_rect(hx, hy, hw, hh);
        }
        if (now && left_click) { g_di_press = i; g_di_press_x = x; g_di_press_y = y; }
    }
}

void ui_desktop_handle_mouse(int32_t x, int32_t y, uint8_t buttons) {
    if (g_fb.mode != FB_MODE_LINEAR) return;
    if (!g_fb.width || !g_fb.height) return;

     


    fmdlg_poll_keyboard();
    ui_kbd_drain_unclaimed();
    if (g_di_loaded && g_di_drag < 0) di_requests_poll();

    int32_t panel_y = (int32_t)((g_fb.height >= TASKBAR_H) ? g_fb.height - TASKBAR_H : 0);

    bool left_now  = (buttons & 0x01) != 0;
    bool left_was  = (g_prev_buttons & 0x01) != 0;
    bool left_click = left_now && !left_was;    

     
    {   /* taskbar hover + pinned apps */
        int hb = -1;
        if (y >= panel_y) {
            int slot = 0;
            for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
                if (!g_windows[i].used || !g_windows[i].open) continue;
                if (!ui_tb_slot_fits(slot, panel_y)) break;
                int32_t bx, by; uint32_t bw, bh;
                ui_taskbar_app_btn_rect(slot, panel_y, &bx, &by, &bw, &bh);
                if (point_in_rect(x, y, bx, by, bw, bh)) { hb = slot; break; }
                slot++;
            }
        }
        if (hb != g_tb_btn_hover) {
            g_tb_btn_hover = hb;
            ui_taskbar_draw_app_buttons(panel_y);
            fb_flip_rect(0, panel_y, g_fb.width, TASKBAR_H);
        }
        int hv = -1;
        if (y >= panel_y) {
            int32_t nx, ny; uint32_t nw, nh;
            tb_net_slot_rect(panel_y, &nx, &ny, &nw, &nh);
            if (point_in_rect(x, y, nx, ny, nw, nh)) hv = TB_HOVER_NET;
            else if (x >= MENU_BTN_X && x < MENU_BTN_X + (int32_t)MENU_BTN_W) hv = TB_HOVER_START;
            else for (int i = 0; i < TB_PIN_COUNT; i++) {
                int32_t sx, sy; uint32_t sw, sh;
                tb_pin_slot_rect(i, panel_y, &sx, &sy, &sw, &sh);
                if (point_in_rect(x, y, sx, sy, sw, sh)) { hv = i; break; }
            }
        }
        if (hv != g_tb_hover) {
            g_tb_hover = hv;
            ui_draw_menu_button(panel_y);
            tb_draw_net(panel_y);
            fb_flip_rect(0, panel_y, g_fb.width, TASKBAR_H);
        }
        if (left_click && hv >= 0 && hv < TB_PIN_COUNT) {
            tb_launch_pinned(hv, panel_y);
            g_prev_buttons = buttons;
            return;
        }
    }
    int32_t mbx = MENU_BTN_X;
    int32_t mby = panel_y;    
    if (left_click && point_in_rect(x, y, mbx, mby, MENU_BTN_W, MENU_BTN_H)) {
        if (g_ctxmenu_open) {
            ctxmenu_restore_bg(g_ctxmenu_x, g_ctxmenu_y);
            g_ctxmenu_open = false;
        }
        int32_t mx, my;
        menu_popup_rect(panel_y, &mx, &my);
        if (g_menu_open) {
            menu_restore_bg(mx, my);
            g_menu_open = false;
        } else {
            menu_save_bg(mx, my);
            g_menu_open = true;
            g_menu_hover = -1;
            ui_draw_start_menu(panel_y);
        }
        g_prev_buttons = buttons;
        return;
    }

    if (g_menu_open) {
        int32_t mx, my;
        menu_popup_rect(panel_y, &mx, &my);

        int new_hover = -1;
        for (int i = 0; i < 2; i++) {
            int32_t ix, iy; uint32_t iw, ih;
            menu_item_rect(i, mx, my, &ix, &iy, &iw, &ih);
            if (point_in_rect(x, y, ix, iy, iw, ih)) { new_hover = i; break; }
        }
        if (new_hover != g_menu_hover) {
            g_menu_hover = new_hover;
            ui_draw_start_menu(panel_y);
        }

        if (left_click && new_hover >= 0) {
            if (new_hover == 0) ui_system_shutdown();
            else                ui_system_reboot();
             

        } else if (left_click && new_hover < 0 &&
                   !point_in_rect(x, y, mx, my, MENU_POPUP_W, MENU_POPUP_H)) {
             
            menu_restore_bg(mx, my);
            g_menu_open = false;
        }
    }

     



    bool right_now   = (buttons & 0x02) != 0;
    bool right_was   = (g_prev_buttons & 0x02) != 0;
    bool right_click = right_now && !right_was;

    if (right_click) {
         




        if (g_fxapp_win_id >= 0 && g_windows[g_fxapp_win_id].used &&
            g_windows[g_fxapp_win_id].open && !g_windows[g_fxapp_win_id].minimized) {
            ui_window_t *fmw = &g_windows[g_fxapp_win_id];
            bool in_fm_body = y >= fmw->y + (int32_t)UI_WIN_TITLEBAR_H &&
                              point_in_rect(x, y, fmw->x, fmw->y, fmw->w, fmw->h);

            if (in_fm_body && g_fm_view == FM_VIEW_DIR) {
                if (g_ctxmenu_open) { ctxmenu_restore_bg(g_ctxmenu_x, g_ctxmenu_y); g_ctxmenu_open = false; }
                if (g_fmctx_open)   { fmctx_restore_bg(g_fmctx_x, g_fmctx_y);       g_fmctx_open = false; }

                 

                int hit = fm_hit_test(g_fxapp_win_id, x, y);
                if (hit >= 0 && (g_fm_entries[hit].kind == FM_KIND_DIR ||
                                 g_fm_entries[hit].kind == FM_KIND_FILE)) {
                    g_fmctx_mode   = 1;
                    g_fmctx_n      = 1;
                    g_fmctx_is_dir = (g_fm_entries[hit].kind == FM_KIND_DIR);
                    strlcpy(g_fmctx_name, g_fm_entries[hit].label, sizeof(g_fmctx_name));
                    strlcpy(g_fmctx_dir,  g_fm_cur_path,           sizeof(g_fmctx_dir));
                } else if (hit >= 0) {
                     
                    g_prev_buttons = buttons;
                    return;
                } else {
                    g_fmctx_mode = 0;
                    g_fmctx_n    = 2;
                }

                int32_t mx = x, my = y;
                if (mx + (int32_t)FMCTX_W > (int32_t)g_fb.width) mx = (int32_t)g_fb.width - (int32_t)FMCTX_W;
                if (my + (int32_t)fmctx_h() > panel_y) my = panel_y - (int32_t)fmctx_h();
                if (mx < 0) mx = 0;
                if (my < 0) my = 0;

                g_fmctx_x = mx; g_fmctx_y = my;
                g_fmctx_win_id = g_fxapp_win_id;
                g_fmctx_hover = -1;
                fmctx_save_bg(mx, my);
                fmctx_draw();
                g_fmctx_open = true;

                g_prev_buttons = buttons;
                return;
            } else if (in_fm_body) {
                 

                g_prev_buttons = buttons;
                return;
            }
        }

        bool over_taskbar = (y >= panel_y);
        bool over_icon = ui_point_over_any_desktop_icon(x, y);
        bool over_window = false;
        for (int wi = 0; wi < (int)UI_MAX_WINDOWS; wi++) {
            ui_window_t *w = &g_windows[wi];
            if (!w->used || !w->open || w->minimized) continue;
            if (point_in_rect(x, y, w->x, w->y, w->w, w->h)) { over_window = true; break; }
        }

        if (g_ctxmenu_open) {
            ctxmenu_restore_bg(g_ctxmenu_x, g_ctxmenu_y);
            g_ctxmenu_open = false;
        }

        if (!over_taskbar && !over_window && !g_menu_open) {
            g_ctxmenu_icon = over_icon ? ui_desktop_icon_at(x, y) : -1;
            int32_t mx = x, my = y;
            if (mx + (int32_t)CTXMENU_W > (int32_t)g_fb.width) mx = (int32_t)g_fb.width - (int32_t)CTXMENU_W;
            if (my + (int32_t)CTXMENU_H > panel_y) my = panel_y - (int32_t)CTXMENU_H;
            if (mx < 0) mx = 0;
            if (my < 0) my = 0;

            g_ctxmenu_x = mx;
            g_ctxmenu_y = my;
            g_ctxmenu_hover = false;
            ctxmenu_save_bg(mx, my);
            ui_draw_ctxmenu();
            g_ctxmenu_open = true;
        }

        g_prev_buttons = buttons;
        return;
    }

    if (g_ctxmenu_open) {
        int32_t ix, iy; uint32_t iw, ih;
        ctxmenu_item_rect(g_ctxmenu_x, g_ctxmenu_y, &ix, &iy, &iw, &ih);
        bool now_hover = point_in_rect(x, y, ix, iy, iw, ih);
        if (now_hover != g_ctxmenu_hover) {
            g_ctxmenu_hover = now_hover;
            ui_draw_ctxmenu();
        }

        if (left_click && now_hover) {
            ctxmenu_restore_bg(g_ctxmenu_x, g_ctxmenu_y);
            g_ctxmenu_open = false;
            if (g_ctxmenu_icon >= 0) { int ic = g_ctxmenu_icon; g_ctxmenu_icon = -1; di_hide(ic); }
            else                     ui_open_settings();
        } else if (left_click && !now_hover &&
                   !point_in_rect(x, y, g_ctxmenu_x, g_ctxmenu_y, CTXMENU_W, CTXMENU_H)) {
             
            ctxmenu_restore_bg(g_ctxmenu_x, g_ctxmenu_y);
            g_ctxmenu_open = false;
        }
    }

     

    if (g_fmctx_open) {
        int new_hover = -1;
        for (int i = 0; i < g_fmctx_n; i++) {
            int32_t ix, iy; uint32_t iw, ih;
            fmctx_item_rect(i, g_fmctx_x, g_fmctx_y, &ix, &iy, &iw, &ih);
            if (point_in_rect(x, y, ix, iy, iw, ih)) { new_hover = i; break; }
        }
        if (new_hover != g_fmctx_hover) {
            g_fmctx_hover = new_hover;
            fmctx_draw();
        }

        if (left_click && new_hover >= 0) {
            fmctx_restore_bg(g_fmctx_x, g_fmctx_y);
            g_fmctx_open = false;
            if (g_fmctx_mode == 1)
                fmctx_do_delete();
            else
                fmdlg_open(new_hover == 0 ? FMDLG_FOLDER : FMDLG_FILE, g_fmctx_win_id);
        } else if (left_click && new_hover < 0 &&
                   !point_in_rect(x, y, g_fmctx_x, g_fmctx_y, FMCTX_W, fmctx_h())) {
            fmctx_restore_bg(g_fmctx_x, g_fmctx_y);
            g_fmctx_open = false;
        }
    }

     



    if (left_click) {
        int slot = 0;
        for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
            if (!g_windows[i].used || !g_windows[i].open) continue;
            if (!ui_tb_slot_fits(slot, panel_y)) break;
            int32_t bx, by; uint32_t bw, bh;
            ui_taskbar_app_btn_rect(slot, panel_y, &bx, &by, &bw, &bh);
            if (point_in_rect(x, y, bx, by, bw, bh)) {
                if (g_windows[i].minimized) ui_win_restore_from_taskbar(i);
                ui_focus_set(i);
                break;
            }
            slot++;
        }
    }

     















    bool cursor_over_window = false;
    for (int wi = 0; wi < (int)UI_MAX_WINDOWS; wi++) {
        ui_window_t *w = &g_windows[wi];
        if (!w->used || !w->open || w->minimized) continue;
        if (point_in_rect(x, y, w->x, w->y, w->w, w->h)) { cursor_over_window = true; break; }
    }

    di_handle(x, y, left_now, left_click, cursor_over_window, panel_y);

    /* edge / corner resize (takes priority over titlebar drag and content clicks) */
    if (ui_win_resize_handle(x, y, left_now, left_click, panel_y)) {
        g_prev_buttons = buttons;
        return;
    }

     


    for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
        ui_window_t *win = &g_windows[i];
        if (!win->used || !win->open) continue;
        if (win->minimized) continue;    

        int32_t cx, cy, ex, ey, mnx, mny;
        ui_win_btn_rects(win, &cx, &cy, &ex, &ey, &mnx, &mny);

        if (left_click && point_in_rect(x, y, cx, cy, UI_WIN_CLOSE_SZ, UI_WIN_CLOSE_SZ)) {
            int32_t closed_owner = win->owner_pid;
            ui_win_close(i);
            if (closed_owner > 0) {
                ui_request_exit(closed_owner);    
                dbg_puts("[WIN] close button: exit requested for pid ");
                dbg_dec64((uint64_t)closed_owner); dbg_puts("\n");
            }
            if (i == g_fxapp_win_id) g_fxapp_win_id = -1;
            if (i == g_theme_win_id) g_theme_win_id = -1;
            if (i == g_fmdlg_win_id) { g_fmdlg_win_id = -1; g_fmdlg_kind = FMDLG_NONE; }
            continue;
        }

        if (left_click && point_in_rect(x, y, ex, ey, UI_WIN_EXPAND_SZ, UI_WIN_EXPAND_SZ)) {
            ui_win_toggle_maximize(i);
            continue;
        }

        if (left_click && point_in_rect(x, y, mnx, mny, UI_WIN_MIN_SZ, UI_WIN_MIN_SZ)) {
            ui_win_minimize(i);
            continue;
        }

         

        if (left_click && point_in_rect(x, y, win->x, win->y, win->w, win->h))
            ui_focus_set(i);

         

        if (i == g_fxapp_win_id && left_click &&
            y >= win->y + (int32_t)UI_WIN_TITLEBAR_H &&
            point_in_rect(x, y, win->x, win->y, win->w, win->h)) {
            DBG_MSG("FXA", "my computer: content click gate fired");
            fm_handle_click(i, x, y);
        }

         

        if (i == g_theme_win_id && left_click &&
            y >= win->y + (int32_t)UI_WIN_TITLEBAR_H &&
            point_in_rect(x, y, win->x, win->y, win->w, win->h)) {
            theme_win_handle_click(i, x, y);
        }

         

        if (i == g_fmdlg_win_id && left_click &&
            y >= win->y + (int32_t)UI_WIN_TITLEBAR_H &&
            point_in_rect(x, y, win->x, win->y, win->w, win->h)) {
            fmdlg_handle_click(i, x, y);
        }

        if (left_click && point_in_rect(x, y, win->x, win->y, win->w, UI_WIN_TITLEBAR_H)) {
             
            win->dragging = true;
            win->drag_off_x = x - win->x;
            win->drag_off_y = y - win->y;
        }

        if (!left_now) win->dragging = false;

        if (win->dragging && left_now) {
            int32_t nx = x - win->drag_off_x;
            int32_t ny = y - win->drag_off_y;
            if (nx < 0) nx = 0;
            if (ny < 0) ny = 0;
            if (nx + (int32_t)win->w > (int32_t)g_fb.width)
                nx = (int32_t)g_fb.width - (int32_t)win->w;
            if (ny + (int32_t)win->h > panel_y)
                ny = panel_y - (int32_t)win->h;
            if (ny < 0) ny = 0;

            if (nx != win->x || ny != win->y) {
                uint64_t t0 = dbg_win_rdtsc();
                ui_win_move_ex(i, nx, ny, false);
                uint64_t ns = dbg_win_tsc_to_ns(dbg_win_rdtsc() - t0);
                if (ns >= 500000ULL) {    
                    DBG_VAL("DRAG", "ui_win_move_ex SLOW, ns", ns);
                    DBG_VAL("DRAG", "  win w", win->w);
                    DBG_VAL("DRAG", "  win h", win->h);
                }
            }
        }
    }

    g_prev_buttons = buttons;
}

 











static void ui_system_shutdown(void) {
    DBG_MSG("UI", "shutdown requested");

    acpi_power_off();    

    DBG_MSG("UI", "shutdown: ACPI unavailable/failed, QEMU fallback");
    __asm__ volatile ("outw %0, %1" : : "a"((uint16_t)0x2000), "Nd"((uint16_t)0x604));
    __asm__ volatile ("outw %0, %1" : : "a"((uint16_t)0x2000), "Nd"((uint16_t)0xB004));

    for (;;) __asm__ volatile ("hlt");
}

 












static void ui_system_reboot(void) {
    DBG_MSG("UI", "reboot requested");

    acpi_reset();         

    DBG_MSG("UI", "reboot: ACPI reset unavailable, 8042 fallback");
    for (int i = 0; i < 100; i++) {
        uint8_t status;
        __asm__ volatile ("inb %1, %0" : "=a"(status) : "Nd"((uint16_t)0x64));
        if (!(status & 0x02)) break;
    }
    __asm__ volatile ("outb %0, %1" : : "a"((uint8_t)0xFE), "Nd"((uint16_t)0x64));

     
    for (volatile uint32_t i = 0; i < 10000000u; i++) { }

    DBG_MSG("UI", "reboot: 8042 failed, triple fault");
    cpu_triple_fault_reset();    
}

 


void ui_draw_desktop(void) {
    if (g_fb.mode != FB_MODE_LINEAR) return;

     



    static bool persisted_res_loaded = false;
    if (!persisted_res_loaded) {
        persisted_res_loaded = true;
        ui_load_persisted_resolution();
    }

    uint32_t w = g_fb.width;
    uint32_t h = g_fb.height;
    if (!w || !h) return;

    uint32_t panel_y = (h >= TASKBAR_H) ? h - TASKBAR_H : 0;

    DBG_MSG("UI", "draw_desktop: wallpaper...");

    bool wallpaper_ok = false;
    if (panel_y > 0) {
        wallpaper_ok = ui_load_wallpaper(panel_y);
    }
    if (!wallpaper_ok) {
        fb_fill_rect(0, 0, w, g_fb.height, WALLPAPER_COLOR);
        DBG_MSG("UI", "wallpaper fallback color");
    }
    tb_capture_strip((int32_t)panel_y);
    wp_cache_capture(panel_y);
    tb_fill_bg(0, (int32_t)panel_y, w, TASKBAR_H);
    ui_draw_menu_button((int32_t)panel_y);
    ui_draw_taskbar_clock((int32_t)panel_y);
    ui_taskbar_draw_app_buttons((int32_t)panel_y);

     



     

    fxapp_ensure_assets_loaded();
    if (!g_di_loaded) { ui_tz_load(); di_scan_extra_apps(); di_default_layout(); g_di_ref_cols = di_cols(); (void)di_load(); g_di_loaded = true; }
    di_reflow();
    di_normalize();
    for (int i = 0; i < g_di_n; i++) { if (g_di_hidden[i]) continue; g_di_def[i].capture(); g_di_def[i].draw(*g_di_def[i].hover); }

     


    for (int i = 0; i < (int)UI_MAX_WINDOWS; i++) {
        if (g_windows[i].used && g_windows[i].open) {
            ui_win_save_bg(i, g_windows[i].x, g_windows[i].y);
            ui_win_draw(i);
            if (i == g_fxapp_win_id) fm_draw(i);
            if (i == g_theme_win_id) theme_win_draw(i);
        }
    }

    fb_flip();

    DBG_MSG("UI", "draw_desktop: done");
}
