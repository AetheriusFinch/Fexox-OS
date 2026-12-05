#!/bin/bash
# Fexox OS Project, EULA GPLv2
# libffi для Fexox OS: статическая libffi.a и динамическая libffi.so.N против musl из build_musl.sh.
# Исходники libffi 3.4.x (релизный tarball) положи в Resources/libffi.
# Результат: Resources/libffi/out/{include,lib}.
set -e
cd "$(dirname "$0")"
FFI_DIR="Resources/libffi"
MUSL_OUT="$PWD/Resources/musl/out"

[ -f "$FFI_DIR/src/prep_cif.c" ] || { echo "[!] $FFI_DIR/src/prep_cif.c не найден: распакуй libffi в $FFI_DIR"; exit 1; }
[ -f "$MUSL_OUT/lib/libc.a" ] && [ -f "$MUSL_OUT/include/stdio.h" ] || { echo "[!] musl не собран: сначала ./build_musl.sh"; exit 1; }
for t in clang llvm-ar llvm-ranlib ld.lld sed; do
    command -v "$t" >/dev/null || { echo "[!] нет '$t'"; exit 1; }
done

cd "$FFI_DIR"
OUT="$PWD/out"

# версию берём из исходников (configure.ac), чтобы работало и с 3.4.x, и с 3.5.x
FFI_VERSION="${FFI_VERSION:-$(grep -m1 '^AC_INIT' configure.ac 2>/dev/null | sed -E 's/.*\[([0-9]+\.[0-9]+(\.[0-9]+)?)[^]]*\].*/\1/')}"
case "$FFI_VERSION" in [0-9]*.[0-9]*) ;; *) echo "[!] не смог определить версию libffi из configure.ac: запусти FFI_VERSION=3.5.2 ./build_ffi.sh"; exit 1;; esac
IFS=. read -r V_MAJ V_MIN V_PAT <<< "$FFI_VERSION"; V_PAT="${V_PAT:-0}"
FFI_VERSION_NUMBER=$(( V_MAJ * 10000 + V_MIN * 100 + V_PAT ))
# soname: libtool-version = current:revision:age, номер .so = current - age
SO_NUM=8
if [ -f libtool-version ]; then
    LT="$(grep -v '^#' libtool-version | head -n1 | tr -d ' \r')"
    IFS=: read -r LT_CUR LT_REV LT_AGE <<< "$LT"
    [ -n "$LT_CUR" ] && [ -n "$LT_AGE" ] && SO_NUM=$(( LT_CUR - LT_AGE ))
fi
SONAME="libffi.so.$SO_NUM"
echo "[*] libffi $FFI_VERSION (number $FFI_VERSION_NUMBER), soname $SONAME"

rm -rf "$OUT" obj_static obj_shared gen
mkdir -p "$OUT/lib" "$OUT/include" obj_static obj_shared gen

# ---- сгенерированные файлы (вместо configure) ----
sed -e "s/@VERSION@/$FFI_VERSION/g" \
    -e "s/@FFI_VERSION_STRING@/$FFI_VERSION/g" \
    -e "s/@FFI_VERSION_NUMBER@/$FFI_VERSION_NUMBER/g" \
    -e 's/@TARGET@/X86_64/g' \
    -e 's/@HAVE_LONG_DOUBLE@/1/g' \
    -e 's/@HAVE_LONG_DOUBLE_VARIANT@/0/g' \
    -e 's/@FFI_EXEC_TRAMPOLINE_TABLE@/0/g' \
    include/ffi.h.in > gen/ffi.h
if grep -n '@[A-Za-z_]*@' gen/ffi.h; then
    echo "[!] в ffi.h остались неподставленные @...@ (строки выше): добавь их в sed"; exit 1
fi
cp -f src/x86/ffitarget.h gen/ffitarget.h

cat > gen/fficonfig.h <<'EOF'
#define HAVE_ALLOCA 1
#define HAVE_ALLOCA_H 1
#define HAVE_AS_CFI_PSEUDO_OP 1
#define HAVE_AS_X86_PCREL 1
#define HAVE_AS_ASCII_PSEUDO_OP 1
#define HAVE_AS_STRING_PSEUDO_OP 1
#define HAVE_RO_EH_FRAME 1
#define HAVE_HIDDEN_VISIBILITY_ATTRIBUTE 1
#define EH_FRAME_FLAGS "a"
#define HAVE_INTTYPES_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDIO_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_STRINGS_H 1
#define HAVE_SYS_MMAN_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_UNISTD_H 1
#define HAVE_MEMCPY 1
#define HAVE_MMAP 1
#define HAVE_MMAP_ANON 1
#define HAVE_MMAP_FILE 1
#define HAVE_MKOSTEMP 1
#define HAVE_LONG_DOUBLE 1
#define SIZEOF_DOUBLE 8
#define SIZEOF_LONG_DOUBLE 16
#define SIZEOF_SIZE_T 8
#define STDC_HEADERS 1
#define FFI_MMAP_EXEC_WRIT 1
/* FFI_EXEC_STATIC_TRAMP намеренно не определён: ему нужен /proc/self/maps */
EOF

CC="clang --target=x86_64-linux-musl"
COMMON="-nostdinc -isystem $MUSL_OUT/include -O2 -fno-stack-protector -std=gnu11 -Wall -DHAVE_CONFIG_H -Igen -Iinclude -Isrc/x86 -Isrc"
# запасной вариант: если исходники не определили FFI_HIDDEN сами.
# В C это атрибут, в .S - директива ассемблера (.hidden имя): разные макросы
HIDDEN_DEF='-DFFI_HIDDEN=__attribute__((visibility("hidden")))'
HIDDEN_ASM_DEF='-DFFI_HIDDEN(name)=.hidden name'
SRCS="src/prep_cif.c src/types.c src/raw_api.c src/closures.c src/tramp.c src/x86/ffi64.c src/x86/ffiw64.c src/x86/unix64.S src/x86/win64.S"

echo "[*] libffi: статическая libffi.a..."
for s in $SRCS; do X=""; case "$s" in *.c) X="$HIDDEN_DEF";; *.S) X="$HIDDEN_ASM_DEF";; esac; $CC $COMMON ${X:+"$X"} -fno-pic -c "$s" -o "obj_static/$(basename "$s").o"; done
llvm-ar rcs "$OUT/lib/libffi.a" obj_static/*.o
llvm-ranlib "$OUT/lib/libffi.a"

echo "[*] libffi: динамическая $SONAME..."
for s in $SRCS; do X=""; case "$s" in *.c) X="$HIDDEN_DEF";; *.S) X="$HIDDEN_ASM_DEF";; esac; $CC $COMMON ${X:+"$X"} -fPIC -c "$s" -o "obj_shared/$(basename "$s").o"; done
$CC -nostdlib -shared -fuse-ld=lld \
    -Wl,-soname,$SONAME -Wl,-z,max-page-size=4096 -Wl,-z,separate-code -Wl,-z,norelro \
    -o "$OUT/lib/$SONAME" obj_shared/*.o
cp -f "$OUT/lib/$SONAME" "$OUT/lib/libffi.so"

cp -f gen/ffi.h gen/ffitarget.h "$OUT/include/"
rm -rf obj_static obj_shared

for f in lib/libffi.a lib/$SONAME include/ffi.h include/ffitarget.h; do
    [ -f "$OUT/$f" ] || { echo "[!] после сборки нет $OUT/$f"; exit 1; }
done
echo "[OK] libffi готов: $OUT"; ls -lh "$OUT/lib"
