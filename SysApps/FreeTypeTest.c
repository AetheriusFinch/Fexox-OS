/* Fexox OS Project, EULA GPLv2
 * FreeTypeTest: checks the FreeType port (static libfreetype.a on top of musl).
 * Usage: FreeTypeTest [font.ttf]     (default: looks for a font in a few well-known places)
 * Output goes to stdout (= kernel log, open the SysLogs app).  Exit code 0 = all checks passed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include FT_GLYPH_H
#include FT_BBOX_H

static int g_fail;
#define CHECK(cond, what) do { \
    if (cond) printf("[ ok ] %s\n", what); \
    else { printf("[FAIL] %s (errno=%d)\n", what, errno); g_fail++; } } while (0)

static const char *find_font(int argc, char **argv)
{
    static const char *tries[] = { "/UI/DejaVuSans.ttf", "/boot/UI/DejaVuSans.ttf", "/DejaVuSans.ttf", "/FONTS/DejaVuSans.ttf",
                                   "/fonts/DejaVuSans.ttf", NULL };
    if (argc > 1) return argv[1];
    for (int i = 0; tries[i]; i++) { FILE *f = fopen(tries[i], "rb"); if (f) { fclose(f); return tries[i]; } }
    return NULL;
}

static unsigned ink(const FT_Bitmap *b) {                       /* number of non-zero pixels */
    unsigned n = 0;
    for (unsigned y = 0; y < b->rows; y++)
        for (unsigned x = 0; x < b->width; x++)
            if (b->buffer[(int)y * b->pitch + (int)x]) n++;
    return n;
}

static int g_pts;
static int mv(const FT_Vector *to, void *u)  { (void)to; (void)u; g_pts++; return 0; }
static int ln(const FT_Vector *to, void *u)  { (void)to; (void)u; g_pts++; return 0; }
static int cn(const FT_Vector *c, const FT_Vector *to, void *u) { (void)c; (void)to; (void)u; g_pts++; return 0; }
static int cu(const FT_Vector *c1, const FT_Vector *c2, const FT_Vector *to, void *u) { (void)c1; (void)c2; (void)to; (void)u; g_pts++; return 0; }

int main(int argc, char **argv)
{
    printf("FreeTypeTest\n");
    FT_Library lib;
    CHECK(FT_Init_FreeType(&lib) == 0, "FT_Init_FreeType");
    FT_Int ma, mi, pa; FT_Library_Version(lib, &ma, &mi, &pa);
    printf("  FreeType %d.%d.%d\n", ma, mi, pa);
    CHECK(ma == FREETYPE_MAJOR && mi == FREETYPE_MINOR, "library and header version match");

    const char *path = find_font(argc, argv);
    if (!path) { printf("[FAIL] no font found: put DejaVuSans.ttf into UI/ next to the wallpaper (it is seeded to /UI), or pass a path\n"); return 1; }
    printf("  font: %s\n", path);

    FT_Face face;
    CHECK(FT_New_Face(lib, path, 0, &face) == 0, "FT_New_Face (file via stdio)");
    CHECK(face->num_glyphs > 100 && FT_IS_SCALABLE(face), "scalable face with many glyphs");
    printf("  family=%s style=%s glyphs=%ld\n", face->family_name, face->style_name, (long)face->num_glyphs);

    /* the same font from memory */
    FILE *f = fopen(path, "rb"); long sz = 0; unsigned char *mem = NULL;
    if (f) { fseek(f, 0, SEEK_END); sz = ftell(f); fseek(f, 0, SEEK_SET); mem = malloc((size_t)sz); if (mem && fread(mem, 1, (size_t)sz, f) != (size_t)sz) { free(mem); mem = NULL; } fclose(f); }
    FT_Face mface = NULL;
    CHECK(mem && FT_New_Memory_Face(lib, mem, sz, 0, &mface) == 0, "FT_New_Memory_Face");

    CHECK(FT_Set_Pixel_Sizes(face, 0, 24) == 0, "FT_Set_Pixel_Sizes(24)");
    FT_UInt gi = FT_Get_Char_Index(face, 'A');
    CHECK(gi != 0, "FT_Get_Char_Index('A')");
    CHECK(FT_Load_Glyph(face, gi, FT_LOAD_RENDER) == 0, "FT_Load_Glyph + render (hinted, 8-bit gray)");
    FT_GlyphSlot g = face->glyph;
    CHECK(g->bitmap.pixel_mode == FT_PIXEL_MODE_GRAY && g->bitmap.width > 5 && g->bitmap.rows > 10, "'A' bitmap has a sensible size");
    unsigned a_ink = ink(&g->bitmap);
    CHECK(a_ink > 40 && a_ink < g->bitmap.width * g->bitmap.rows, "'A' bitmap has ink, not a full box");

    /* metrics */
    FT_Load_Char(face, 'i', FT_LOAD_DEFAULT); long adv_i = g->advance.x;
    FT_Load_Char(face, 'W', FT_LOAD_DEFAULT); long adv_W = g->advance.x;
    CHECK(adv_i > 0 && adv_W > adv_i * 2, "advance('W') > 2 * advance('i')");
    CHECK(face->size->metrics.ascender > 0 && face->size->metrics.descender < 0 && face->size->metrics.height > 0, "size metrics (ascender/descender/height)");

    /* a line of text */
    const char *txt = "Fexox OS: Hello, FreeType!";
    long pen = 0; int ok = 1; unsigned total_ink = 0;
    FT_UInt prev = 0;
    for (const char *p = txt; *p; p++) {
        FT_UInt idx = FT_Get_Char_Index(face, (unsigned char)*p);
        if (prev && idx && FT_HAS_KERNING(face)) { FT_Vector k; FT_Get_Kerning(face, prev, idx, FT_KERNING_DEFAULT, &k); pen += k.x; }
        if (FT_Load_Glyph(face, idx, FT_LOAD_RENDER)) { ok = 0; break; }
        total_ink += ink(&g->bitmap);
        pen += g->advance.x; prev = idx;
    }
    CHECK(ok && (pen >> 6) > 150 && (pen >> 6) < 400 && total_ink > 1000, "render a text line (kerning, advances)");
    printf("  line width %ld px, ink %u px\n", pen >> 6, total_ink);

    /* sub-pixel size, fractional metrics, 26.6 */
    CHECK(FT_Set_Char_Size(face, 0, 14 * 64 + 32, 96, 96) == 0, "FT_Set_Char_Size(14.5 pt @ 96 dpi)");
    CHECK(FT_Load_Char(face, 'g', FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT) == 0 && ink(&g->bitmap) > 20, "light hinting");
    CHECK(FT_Load_Char(face, 'g', FT_LOAD_RENDER | FT_LOAD_FORCE_AUTOHINT) == 0 && ink(&g->bitmap) > 20, "autohinter");
    CHECK(FT_Load_Char(face, 'g', FT_LOAD_RENDER | FT_LOAD_TARGET_MONO) == 0 && g->bitmap.pixel_mode == FT_PIXEL_MODE_MONO, "monochrome rendering");
    CHECK(FT_Load_Char(face, 'g', FT_LOAD_RENDER | FT_LOAD_TARGET_LCD) == 0 && g->bitmap.pixel_mode == FT_PIXEL_MODE_LCD && g->bitmap.width % 3 == 0, "LCD (sub-pixel) rendering");

    /* outlines, transforms, floating point */
    FT_Set_Pixel_Sizes(face, 0, 48);
    CHECK(FT_Load_Char(face, 'S', FT_LOAD_NO_BITMAP) == 0 && g->format == FT_GLYPH_FORMAT_OUTLINE, "outline of 'S'");
    FT_Outline_Funcs fn = { mv, ln, cn, cu, 0, 0 };
    g_pts = 0;
    CHECK(FT_Outline_Decompose(&g->outline, &fn, NULL) == 0 && g_pts > 10, "FT_Outline_Decompose");
    FT_BBox bb; FT_Outline_Get_CBox(&g->outline, &bb);
    CHECK(bb.xMax > bb.xMin && bb.yMax > bb.yMin, "control box");
    FT_Matrix rot; double a = 15.0 * 3.14159265358979 / 180.0;
    rot.xx = (FT_Fixed)(cos(a) * 0x10000L); rot.xy = (FT_Fixed)(-sin(a) * 0x10000L);
    rot.yx = (FT_Fixed)(sin(a) * 0x10000L); rot.yy = (FT_Fixed)(cos(a) * 0x10000L);
    FT_Set_Transform(face, &rot, NULL);
    CHECK(FT_Load_Char(face, 'F', FT_LOAD_RENDER) == 0 && ink(&g->bitmap) > 100, "rotated glyph (FT_Set_Transform, double math)");
    FT_Set_Transform(face, NULL, NULL);

    /* glyph objects */
    FT_Glyph gl;
    CHECK(FT_Load_Char(face, 'O', FT_LOAD_NO_BITMAP) == 0 && FT_Get_Glyph(g, &gl) == 0, "FT_Get_Glyph");
    CHECK(FT_Glyph_To_Bitmap(&gl, FT_RENDER_MODE_NORMAL, NULL, 1) == 0 && ((FT_BitmapGlyph)gl)->bitmap.rows > 10, "FT_Glyph_To_Bitmap");
    FT_Done_Glyph(gl);

    /* cross-check: the in-memory face renders exactly like the file face */
    if (mface) {
        FT_Set_Pixel_Sizes(face, 0, 20); FT_Set_Pixel_Sizes(mface, 0, 20);
        FT_Load_Char(face, 'k', FT_LOAD_RENDER); unsigned i1 = ink(&face->glyph->bitmap); int w1 = (int)face->glyph->bitmap.width;
        FT_Load_Char(mface, 'k', FT_LOAD_RENDER); unsigned i2 = ink(&mface->glyph->bitmap); int w2 = (int)mface->glyph->bitmap.width;
        CHECK(i1 == i2 && w1 == w2 && i1 > 20, "file face and memory face render the same");
    }

    /* ASCII art of one glyph, to eyeball the result in the kernel log */
    FT_Set_Pixel_Sizes(face, 0, 20);
    FT_Load_Char(face, '@', FT_LOAD_RENDER);
    printf("  '@' at 20 px:\n");
    for (unsigned y = 0; y < g->bitmap.rows; y++) {
        printf("  ");
        for (unsigned x = 0; x < g->bitmap.width; x++) { unsigned v = g->bitmap.buffer[(int)y * g->bitmap.pitch + (int)x]; putchar(v > 200 ? '#' : v > 120 ? '+' : v > 40 ? '.' : ' '); }
        putchar('\n');
    }

    FT_Done_Face(face);
    if (mface) FT_Done_Face(mface);
    free(mem);
    CHECK(FT_Done_FreeType(lib) == 0, "FT_Done_FreeType");
    printf("FreeTypeTest: %s (%d failed)\n", g_fail ? "FAILED" : "ALL OK", g_fail);
    return g_fail ? 1 : 0;
}
