#!/bin/bash
# Fexox OS Project, EULA GPLv2
# zlib для Fexox OS: статическая libz.a и динамическая libz.so.1, собранные против musl из build_musl.sh.
# Исходники zlib (https://zlib.net, любая 1.2.x/1.3.x) положи в Resources/zlib (deflate.c, zlib.h ... прямо в этой папке).
# Результат: Resources/zlib/out/{include,lib}.  Ядро трогать не нужно: zlib - обычный C, ему нужен только libc.
set -e
cd "$(dirname "$0")"
ZLIB_DIR="Resources/zlib"
MUSL_OUT="$PWD/Resources/musl/out"

[ -f "$ZLIB_DIR/deflate.c" ] || { echo "[!] $ZLIB_DIR/deflate.c не найден: распакуй исходники zlib в $ZLIB_DIR"; exit 1; }
[ -f "$MUSL_OUT/lib/libc.a" ] && [ -f "$MUSL_OUT/include/stdio.h" ] || { echo "[!] musl не собран: сначала ./build_musl.sh"; exit 1; }
for t in clang llvm-ar llvm-ranlib ld.lld; do
    command -v "$t" >/dev/null || { echo "[!] нет '$t'. Установи: pacman -S --needed mingw-w64-ucrt-x86_64-clang mingw-w64-ucrt-x86_64-llvm mingw-w64-ucrt-x86_64-lld"; exit 1; }
done

cd "$ZLIB_DIR"
OUT="$PWD/out"
rm -rf "$OUT" obj_static obj_shared
mkdir -p "$OUT/lib" "$OUT/include" obj_static obj_shared
[ -f zconf.h ] || cp zconf.h.in zconf.h          # в репозитории zlib zconf.h генерируется

CC="clang --target=x86_64-linux-musl"
# _LARGEFILE64_SOURCE: gz* используют off64_t/lseek64 (в musl это синонимы обычных)
COMMON="-nostdinc -isystem $MUSL_OUT/include -O2 -fno-stack-protector -std=gnu11 -Wall -D_LARGEFILE64_SOURCE=1 -DHAVE_UNISTD_H -DHAVE_STDARG_H -I."
SRCS="adler32 compress crc32 deflate gzclose gzlib gzread gzwrite infback inffast inflate inftrees trees uncompr zutil"

echo "[*] zlib: статическая libz.a..."
for s in $SRCS; do $CC $COMMON -fno-pic -c "$s.c" -o "obj_static/$s.o"; done
rm -f "$OUT/lib/libz.a"
llvm-ar rcs "$OUT/lib/libz.a" obj_static/*.o
llvm-ranlib "$OUT/lib/libz.a"

echo "[*] zlib: динамическая libz.so.1..."
for s in $SRCS; do $CC $COMMON -fPIC -c "$s.c" -o "obj_shared/$s.o"; done
# символы libc (malloc, memcpy...) остаются неопределёнными: их даёт libc.so (= ld-musl) при загрузке
$CC --target=x86_64-linux-musl -nostdlib -shared -fuse-ld=lld \
    -Wl,-soname,libz.so.1 -Wl,-z,max-page-size=4096 -Wl,-z,separate-code -Wl,-z,norelro \
    -o "$OUT/lib/libz.so.1" obj_shared/*.o
cp -f "$OUT/lib/libz.so.1" "$OUT/lib/libz.so"     # для -lz на этапе линковки (soname остаётся libz.so.1)

cp -f zlib.h zconf.h "$OUT/include/"
rm -rf obj_static obj_shared

for f in lib/libz.a lib/libz.so.1 include/zlib.h include/zconf.h; do
    [ -f "$OUT/$f" ] || { echo "[!] после сборки нет $OUT/$f"; exit 1; }
done
echo "[OK] zlib готов: $OUT"
ls -lh "$OUT/lib"
