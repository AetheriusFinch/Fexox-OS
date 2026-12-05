/* Fexox OS Project, EULA GPLv2
 * ZlibTest: checks the zlib port (static libz.a or dynamic libz.so.1) on top of musl.
 * Output goes to stdout (= kernel log, open the SysLogs app).  Exit code 0 = all checks passed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <zlib.h>

static int g_fail;
#define CHECK(cond, what) do { \
    if (cond) printf("[ ok ] %s\n", what); \
    else { printf("[FAIL] %s (errno=%d)\n", what, errno); g_fail++; } } while (0)

/* some compressible "text" */
static void fill_text(unsigned char *p, size_t n)
{
    static const char *w[] = { "fexox", "kernel", "musl", "zlib", "window", "driver", "scheduler", "framebuffer" };
    size_t i = 0; unsigned s = 12345;
    while (i < n) {
        s = s * 1103515245u + 12345u;
        const char *t = w[(s >> 16) & 7];
        while (*t && i < n) p[i++] = (unsigned char)*t++;
        if (i < n) p[i++] = ' ';
    }
}

int main(void)
{
    printf("ZlibTest: zlib %s (headers %s)\n", zlibVersion(), ZLIB_VERSION);
    CHECK(zlibVersion()[0] == ZLIB_VERSION[0], "library and header major version match");

    CHECK(crc32(0L, (const Bytef *)"123456789", 9) == 0xCBF43926UL, "crc32(\"123456789\")");
    CHECK(adler32(1L, (const Bytef *)"123456789", 9) == 0x091E01DEUL, "adler32(\"123456789\")");

    const size_t N = 256 * 1024;
    unsigned char *src = malloc(N), *back = malloc(N);
    uLongf clen = compressBound(N);
    unsigned char *comp = malloc(clen);
    CHECK(src && back && comp, "malloc 256 KiB x3");
    fill_text(src, N);

    CHECK(compress2(comp, &clen, src, N, Z_BEST_COMPRESSION) == Z_OK, "compress2 level 9");
    printf("  %u -> %lu bytes\n", (unsigned)N, (unsigned long)clen);
    CHECK(clen < N / 2, "text compresses to less than half");
    uLongf blen = N;
    CHECK(uncompress(back, &blen, comp, clen) == Z_OK && blen == N && memcmp(src, back, N) == 0, "uncompress round trip");

    uLongf c0 = compressBound(N);
    unsigned char *comp0 = malloc(c0);
    CHECK(compress2(comp0, &c0, src, N, Z_NO_COMPRESSION) == Z_OK && c0 >= N, "level 0 stores the data");
    free(comp0);

    /* streaming gzip deflate with small output chunks, then inflate with automatic header detection */
    z_stream zs; memset(&zs, 0, sizeof zs);
    CHECK(deflateInit2(&zs, 6, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY) == Z_OK, "deflateInit2 (gzip)");
    unsigned char *gz = malloc(N);
    size_t gzlen = 0; int rc = Z_OK;
    zs.next_in = src; zs.avail_in = (uInt)N;
    while (rc != Z_STREAM_END) {
        unsigned char chunk[1000];
        zs.next_out = chunk; zs.avail_out = sizeof chunk;
        rc = deflate(&zs, Z_FINISH);
        if (rc != Z_OK && rc != Z_STREAM_END) break;
        size_t got = sizeof chunk - zs.avail_out;
        if (gzlen + got > N) break;
        memcpy(gz + gzlen, chunk, got); gzlen += got;
    }
    deflateEnd(&zs);
    CHECK(rc == Z_STREAM_END && gzlen > 18 && gz[0] == 0x1F && gz[1] == 0x8B, "streaming deflate produces a gzip stream");

    memset(&zs, 0, sizeof zs);
    CHECK(inflateInit2(&zs, 15 + 32) == Z_OK, "inflateInit2 (auto-detect)");
    memset(back, 0, N);
    zs.next_in = gz; zs.avail_in = (uInt)gzlen;
    zs.next_out = back; zs.avail_out = (uInt)N;
    rc = inflate(&zs, Z_FINISH);
    CHECK(rc == Z_STREAM_END && zs.total_out == N && memcmp(src, back, N) == 0, "inflate gzip stream");
    inflateEnd(&zs);

    /* corrupted data must be rejected */
    gz[gzlen / 2] ^= 0x55;
    memset(&zs, 0, sizeof zs);
    inflateInit2(&zs, 15 + 32);
    zs.next_in = gz; zs.avail_in = (uInt)gzlen; zs.next_out = back; zs.avail_out = (uInt)N;
    rc = inflate(&zs, Z_FINISH);
    CHECK(rc == Z_DATA_ERROR || rc == Z_BUF_ERROR, "corrupted stream is detected");
    inflateEnd(&zs);

    /* gz* file API on the file system */
    gzFile f = gzopen("/ZTEST.GZ", "wb6");
    CHECK(f != NULL, "gzopen(wb)");
    if (f) {
        gzprintf(f, "hello from zlib %d\n", 42);
        gzwrite(f, src, 100000);
        CHECK(gzclose(f) == Z_OK, "gzclose(write)");
    }
    f = gzopen("/ZTEST.GZ", "rb");
    char line[64] = {0};
    CHECK(f && gzgets(f, line, sizeof line) && strncmp(line, "hello from zlib 42", 18) == 0, "gzopen(rb) + gzgets");
    if (f) {
        int n = gzread(f, back, 100000);
        CHECK(n == 100000 && memcmp(back, src, 100000) == 0, "gzread data");
        gzclose(f);
    }
    CHECK(unlink("/ZTEST.GZ") == 0, "unlink");

    free(src); free(back); free(comp); free(gz);
    printf("ZlibTest: %s (%d failed)\n", g_fail ? "FAILED" : "ALL OK", g_fail);
    return g_fail ? 1 : 0;
}
