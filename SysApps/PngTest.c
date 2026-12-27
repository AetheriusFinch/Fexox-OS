/* Fexox OS Project, EULA GPLv2: libpng - сжать картинку в память, прочитать обратно, сравнить */
#include <png.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    static unsigned char in[64 * 64 * 4], out[sizeof in];
    for (size_t i = 0; i < sizeof in; i++) in[i] = (unsigned char)(i * 7 + i / 256);

    png_image img;
    memset(&img, 0, sizeof img);
    img.version = PNG_IMAGE_VERSION;
    img.width = img.height = 64;
    img.format = PNG_FORMAT_RGBA;

    png_alloc_size_t size = 0;
    if (!png_image_write_to_memory(&img, NULL, &size, 0, in, 0, NULL)) goto fail;
    void *buf = malloc(size);
    if (!buf || !png_image_write_to_memory(&img, buf, &size, 0, in, 0, NULL)) goto fail;

    memset(&img, 0, sizeof img);
    img.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_memory(&img, buf, size)) goto fail;
    img.format = PNG_FORMAT_RGBA;
    if (PNG_IMAGE_SIZE(img) != sizeof out || !png_image_finish_read(&img, NULL, out, 0, NULL)) goto fail;
    if (memcmp(in, out, sizeof in)) goto fail;

    printf("PngTest OK: libpng %s, %lu байт PNG\n", png_get_libpng_ver(NULL), (unsigned long)size);
    free(buf);
    return 0;
fail:
    printf("PngTest FAIL: %s\n", img.message);
    return 1;
}
