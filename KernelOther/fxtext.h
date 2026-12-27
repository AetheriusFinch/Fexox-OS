/* Fexox OS Project, EULA GPLv2
 * fxtext.h - TrueType text for Fexox apps (FreeType).  Header only; include it in ONE .c file.
 *
 *   fxt_font_t f;
 *   fxt_open(&f, "/UI/DejaVuSans.ttf", 15);                     // pixel height of the font
 *   fxt_clone(&g, &f, 24);                                   // another size of the same font (shares the file data)
 *   fxt_draw(&f, buf, pitch, w, h, x, y, "Привет, Fexox!", 0xEBEBEB, r_shift, g_shift, b_shift);
 *   int width = fxt_width(&f, "text");
 *
 * - UTF-8 in, 8-bit anti-aliased glyphs, alpha blended over whatever is in the buffer
 * - (x, y) is the top-left corner of the text line; the baseline is y + f.ascent
 * - the pixel buffer is the window buffer of SYS_WIN_GET_BUFFER (native format, 32 bit; r/g/b shifts come from
 *   SYS_GET_FRAMEBUFFER).  Pixels are blended per channel, so any channel order works.
 * - glyph bitmaps are cached per font (open addressing, FXT_CACHE entries); a font object is not thread safe.
 */
#ifndef FXTEXT_H
#define FXTEXT_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#define FXT_CACHE 512                                         /* power of two */
#define FXT_FN static __attribute__((unused))

typedef struct { uint32_t cp; int used, w, h, left, top, adv; uint8_t *bmp; } fxt_glyph_t;

typedef struct {
    FT_Library  lib;
    FT_Face     face;
    unsigned char *mem;                                       /* the font file (kept: FreeType reads from it) */
    int         owns;                                         /* 1: this object owns lib + mem (0: clone of another font) */
    int         px, ascent, descent, height;                  /* ascent/descent/height in pixels */
    fxt_glyph_t cache[FXT_CACHE];
} fxt_font_t;

FXT_FN int fxt_open_mem(fxt_font_t *f, const unsigned char *data, long size, int px)
{
    memset(f, 0, sizeof *f);
    if (FT_Init_FreeType(&f->lib)) return -1;
    f->mem = (unsigned char *)malloc((size_t)size);
    if (!f->mem) { FT_Done_FreeType(f->lib); return -1; }
    memcpy(f->mem, data, (size_t)size);
    if (FT_New_Memory_Face(f->lib, f->mem, size, 0, &f->face) || FT_Set_Pixel_Sizes(f->face, 0, (FT_UInt)px)) {
        free(f->mem); FT_Done_FreeType(f->lib); return -1;
    }
    f->owns    = 1;
    f->px      = px;
    f->ascent  = (int)((f->face->size->metrics.ascender + 63) >> 6);
    f->descent = (int)((-f->face->size->metrics.descender + 63) >> 6);
    f->height  = (int)((f->face->size->metrics.height + 63) >> 6);
    return 0;
}

/* Reads the whole file with stdio (works on every file system of the OS) and opens it. */
FXT_FN int fxt_open(fxt_font_t *f, const char *path, int px)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;
    fseek(fp, 0, SEEK_END); long sz = ftell(fp); fseek(fp, 0, SEEK_SET);
    if (sz <= 0) { fclose(fp); return -1; }
    unsigned char *buf = (unsigned char *)malloc((size_t)sz);
    if (!buf || fread(buf, 1, (size_t)sz, fp) != (size_t)sz) { free(buf); fclose(fp); return -1; }
    fclose(fp);
    int rc = fxt_open_mem(f, buf, sz, px);
    free(buf);
    return rc;
}

/* Another pixel size of an already opened font: shares the file data and the FreeType library, costs one face.
   Close every clone BEFORE the font it was made from. */
FXT_FN int fxt_clone(fxt_font_t *f, const fxt_font_t *src, int px)
{
    memset(f, 0, sizeof *f);
    if (!src->face) return -1;
    FT_Long size = 0;                                           /* the file size is not kept: ask the face's stream */
    size = (FT_Long)src->face->stream->size;
    if (FT_New_Memory_Face(src->lib, src->mem, size, 0, &f->face) || FT_Set_Pixel_Sizes(f->face, 0, (FT_UInt)px)) return -1;
    f->lib = src->lib; f->mem = src->mem; f->owns = 0;
    f->px      = px;
    f->ascent  = (int)((f->face->size->metrics.ascender + 63) >> 6);
    f->descent = (int)((-f->face->size->metrics.descender + 63) >> 6);
    f->height  = (int)((f->face->size->metrics.height + 63) >> 6);
    return 0;
}

FXT_FN void fxt_close(fxt_font_t *f)
{
    for (int i = 0; i < FXT_CACHE; i++) free(f->cache[i].bmp);
    if (f->face) FT_Done_Face(f->face);
    if (f->owns) { FT_Done_FreeType(f->lib); free(f->mem); }
    memset(f, 0, sizeof *f);
}

FXT_FN uint32_t fxt_next_cp(const unsigned char **s)             /* UTF-8 decoder; bad bytes give U+FFFD */
{
    const unsigned char *p = *s; uint32_t c = *p++;
    if (c < 0x80) { *s = p; return c; }
    int n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : -1;
    if (n < 0) { *s = p; return 0xFFFD; }
    c &= (0x3Fu >> n);
    for (int i = 0; i < n; i++) { if ((*p & 0xC0) != 0x80) { *s = p; return 0xFFFD; } c = (c << 6) | (*p++ & 0x3F); }
    *s = p; return c;
}

FXT_FN fxt_glyph_t *fxt_glyph(fxt_font_t *f, uint32_t cp)
{
    uint32_t h = (cp * 2654435761u) & (FXT_CACHE - 1);
    for (int probe = 0; probe < FXT_CACHE; probe++, h = (h + 1) & (FXT_CACHE - 1)) {
        fxt_glyph_t *g = &f->cache[h];
        if (g->used && g->cp == cp) return g;
        if (g->used) continue;
        FT_UInt idx = FT_Get_Char_Index(f->face, cp);
        if (!idx && cp != 0xFFFD) idx = FT_Get_Char_Index(f->face, 0xFFFD);
        g->used = 1; g->cp = cp;
        if (FT_Load_Glyph(f->face, idx, FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT)) { g->adv = f->px / 2; return g; }
        FT_GlyphSlot s = f->face->glyph;
        g->w = (int)s->bitmap.width; g->h = (int)s->bitmap.rows; g->left = s->bitmap_left; g->top = s->bitmap_top;
        g->adv = (int)((s->advance.x + 32) >> 6);
        if (g->w && g->h) {
            g->bmp = (uint8_t *)malloc((size_t)g->w * (size_t)g->h);
            if (g->bmp) for (int y = 0; y < g->h; y++) memcpy(g->bmp + (size_t)y * g->w, s->bitmap.buffer + (long)y * s->bitmap.pitch, (size_t)g->w);
        }
        return g;
    }
    return NULL;                                                /* cache full: the caller skips the glyph */
}

FXT_FN int fxt_width(fxt_font_t *f, const char *utf8)
{
    int w = 0;
    for (const unsigned char *p = (const unsigned char *)utf8; *p; ) { fxt_glyph_t *g = fxt_glyph(f, fxt_next_cp(&p)); if (g) w += g->adv; }
    return w;
}

/* Draws one line.  Returns the x position after the last glyph. */
FXT_FN int fxt_draw(fxt_font_t *f, void *pixels, int pitch_bytes, int bw, int bh, int x, int y,
                    const char *utf8, uint32_t rgb, int rs, int gs, int bs)
{
    uint32_t sr = (rgb >> 16) & 255, sg = (rgb >> 8) & 255, sb = rgb & 255;
    int base = y + f->ascent;
    for (const unsigned char *p = (const unsigned char *)utf8; *p; ) {
        fxt_glyph_t *g = fxt_glyph(f, fxt_next_cp(&p));
        if (!g) continue;
        for (int gy = 0; gy < g->h; gy++) {
            int py = base - g->top + gy;
            if (py < 0 || py >= bh) continue;
            uint32_t *row = (uint32_t *)((uint8_t *)pixels + (long)py * pitch_bytes);
            for (int gx = 0; gx < g->w; gx++) {
                int px = x + g->left + gx;
                uint32_t a = g->bmp[gy * g->w + gx];
                if (!a || px < 0 || px >= bw) continue;
                uint32_t d = row[px];
                uint32_t dr = (d >> rs) & 255, dg = (d >> gs) & 255, db = (d >> bs) & 255;
                dr = (sr * a + dr * (255 - a) + 127) / 255;
                dg = (sg * a + dg * (255 - a) + 127) / 255;
                db = (sb * a + db * (255 - a) + 127) / 255;
                row[px] = (d & ~((255u << rs) | (255u << gs) | (255u << bs))) | (dr << rs) | (dg << gs) | (db << bs);
            }
        }
        x += g->adv;
    }
    return x;
}

#endif
