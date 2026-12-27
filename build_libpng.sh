#!/bin/bash
# Fexox OS Project, EULA GPLv2
# libpng 1.6 для Fexox OS: libpng16.a и libpng16.so.16 против musl (build_musl.sh) и zlib (build_zlib.sh).
# Исходники: Resources/libpng (если их нет - скачиваются с GitHub, нужен curl). Результат: Resources/libpng/out/{include,lib}
set -e
cd "$(dirname "$0")"
PNG_VER="${PNG_VER:-1.6.59}"
SRC="$PWD/Resources/libpng"
OUT="$SRC/out"
MUSL_OUT="${MUSL_OUT:-$PWD/Resources/musl/out}"
ZLIB_OUT="${ZLIB_OUT:-$PWD/Resources/zlib/out}"
CC="${CC:-clang}"; AR="${AR:-llvm-ar}"; LD="${LD:-ld.lld}"
CFLAGS_TARGET="${CFLAGS_TARGET---target=x86_64-linux-musl -nostdinc -isystem $MUSL_OUT/include -I$ZLIB_OUT/include}"

for t in "$CC" "$AR" "$LD"; do command -v "$t" >/dev/null || { echo "[!] нет '$t'"; exit 1; }; done
[ -z "$CFLAGS_TARGET" ] || [ -f "$MUSL_OUT/include/stdio.h" ] || { echo "[!] сначала ./build_musl.sh"; exit 1; }
[ -f "$ZLIB_OUT/lib/libz.so.1" ] || { echo "[!] сначала ./build_zlib.sh"; exit 1; }

if [ ! -f "$SRC/png.c" ]; then
    echo "[*] Скачиваю libpng $PNG_VER ..."
    mkdir -p "$SRC"
    curl -fL -o "$SRC/libpng.tar.gz" "https://codeload.github.com/pnggroup/libpng/tar.gz/refs/tags/v$PNG_VER"
    tar xzf "$SRC/libpng.tar.gz" -C "$SRC" --strip-components=1
    rm -f "$SRC/libpng.tar.gz"
fi

rm -rf "$OUT"; mkdir -p "$OUT/lib" "$OUT/include" "$OUT/obj" "$OUT/obj-pic"
# вместо configure: готовый конфиг из исходников
cp "$SRC/scripts/pnglibconf.h.prebuilt" "$OUT/include/pnglibconf.h"
cp "$SRC/png.h" "$SRC/pngconf.h" "$OUT/include/"

COMMON="$CFLAGS_TARGET -O2 -fno-stack-protector -std=gnu11 -Wall -I$OUT/include -I$SRC"
SRCS="png pngerror pngget pngmem pngpread pngread pngrio pngrtran pngrutil pngset pngtrans pngwio pngwrite pngwtran pngwutil"
for s in $SRCS; do
    "$CC" $COMMON -fno-pic -c "$SRC/$s.c" -o "$OUT/obj/$s.o"
    "$CC" $COMMON -fPIC    -c "$SRC/$s.c" -o "$OUT/obj-pic/$s.o"
done
"$AR" rcs "$OUT/lib/libpng16.a" "$OUT"/obj/*.o
LIBC_ARGS=""; [ -f "$MUSL_OUT/lib/libc.so" ] && LIBC_ARGS="-L$MUSL_OUT/lib -lc"
"$LD" -m elf_x86_64 -shared -soname libpng16.so.16 \
    -z max-page-size=4096 -z separate-code -z norelro \
    -o "$OUT/lib/libpng16.so.16" "$OUT"/obj-pic/*.o -L"$ZLIB_OUT/lib" -lz $LIBC_ARGS
cp "$OUT/lib/libpng16.so.16" "$OUT/lib/libpng16.so"   # копия, не symlink: FAT32 / Windows
rm -rf "$OUT/obj" "$OUT/obj-pic"
echo "[OK] libpng готов: $OUT"; ls -lh "$OUT/lib"
