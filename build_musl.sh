#!/bin/bash
# Fexox OS Project, EULA GPLv2
                                                        
                                                                    
                                                                                       
set -e
cd "$(dirname "$0")"
MUSL_DIR="Resources/musl"

[ -f "$MUSL_DIR/configure" ] || { echo "[!] $MUSL_DIR/configure не найден: положи исходники musl в $MUSL_DIR"; exit 1; }
for t in clang llvm-ar llvm-ranlib make sed; do
    command -v "$t" >/dev/null || { echo "[!] нет '$t'. Установи: pacman -S --needed mingw-w64-ucrt-x86_64-clang mingw-w64-ucrt-x86_64-llvm make sed"; exit 1; }
done

cd "$MUSL_DIR"
OUT="$PWD/out"

# RELINK_SO=1 ./build_musl.sh  -> не пересобирать musl целиком, только заново слинковать lib/libc.so
SKIP_BUILD=0
if [ "${RELINK_SO:-0}" = "1" ] && [ -f Makefile ] && [ -d obj ]; then SKIP_BUILD=1; echo "[*] RELINK_SO: пересобираю только libc.so"; rm -f lib/libc.so; fi

if [ "$SKIP_BUILD" != "1" ]; then
if [ -f Makefile ]; then make distclean >/dev/null 2>&1 || true; fi
rm -rf "$OUT"
fi

export CC="clang --target=x86_64-linux-musl"
export AR=llvm-ar
export RANLIB=llvm-ranlib
CFLAGS="-O2 -fno-stack-protector -fno-pic"

if [ "$SKIP_BUILD" != "1" ]; then
echo "[*] configure musl (x86_64, static + shared: libc.a и libc.so = ld-musl-x86_64.so.1)..."
./configure --target=x86_64 --prefix="$OUT" --syslibdir="$OUT/lib" --enable-shared --enable-static CFLAGS="$CFLAGS"

echo "[*] make musl..."
JOBS="$(nproc 2>/dev/null || echo 4)"
                                                                              
                                                                                   
                                                                              
make -j"$JOBS" || true
if [ ! -s lib/libc.a ]; then
    echo "[*] собираю lib/libc.a порциями (обход лимита длины командной строки)..."
    make -n lib/libc.a 2>/dev/null \
        | grep -E '^[[:space:]]*llvm-ar[[:space:]]+rc[[:space:]]+lib/libc\.a' | tail -n1 \
        | sed -E 's/^[[:space:]]*llvm-ar[[:space:]]+rc[[:space:]]+lib\/libc\.a[[:space:]]+//' \
        | tr ' ' '\n' | grep -v '^$' > /tmp/libc_objs.txt
    [ -s /tmp/libc_objs.txt ] || { echo "[!] не удалось получить список объектов (make -n)"; exit 1; }
    rm -f lib/libc.a
    xargs -n 100 llvm-ar qc lib/libc.a < /tmp/libc_objs.txt
    llvm-ranlib lib/libc.a
    echo "[OK] libc.a: $(wc -l < /tmp/libc_objs.txt) объектов"
fi
fi
# lib/libc.so (он же динамический линкер): та же проблема с длиной командной строки, что и у libc.a.
# Берём строку линковки из make -n, а объекты (*.lo) отдаём через response file.
if [ ! -s lib/libc.so ]; then
    echo "[*] линкую lib/libc.so (динамический линкер) через response file..."
    # рецепт в Makefile записан в несколько строк через "\": склеиваем продолжения в одну строку
    LINK_CMD="$(make -n lib/libc.so 2>/dev/null | tr -d '\r' | sed -e ':a' -e '/\\$/{N;s/\\\n/ /;ba' -e '}' | grep -E -- ' -shared ' | tail -n1)"
    [ -n "$LINK_CMD" ] || { echo "[!] не удалось получить команду линковки libc.so (make -n)"; exit 1; }
    : > libc_so_args.txt; : > libc_so_objs.rsp
    for tok in $LINK_CMD; do
        case "$tok" in
            *.lo)         echo "$tok" >> libc_so_objs.rsp ;;
            "\\")           ;;                         # хвост строки make -n: обратный слэш-продолжение
            -lgcc|-lgcc_eh) ;;                       # нет libgcc под clang/musl-target, компилятор-rt не нужен
            *)            echo "$tok" >> libc_so_args.txt ;;
        esac
    done
    mapfile -t SO_ARGS < libc_so_args.txt

    # __muldc3/__mulsc3/__mulxc3 (умножение комплексных, обычно из compiler-rt/libgcc): musl-овские cexp/cpow и др.
    # на них ссылаются, а под clang+musl-target runtime-библиотеки нет -> кладём свои реализации прямо в libc.so
    cat > libc_cmul.c <<'CEOF'
/* complex multiply with C99 Annex G infinity/NaN recovery (same algorithm as compiler-rt) */
#define DEFINE_CMUL(NAME, T, COPYSIGN, INF)                                                      \
T _Complex NAME(T a, T b, T c, T d) {                                                            \
    T ac = a * c, bd = b * d, ad = a * d, bc = b * c;                                            \
    T x = ac - bd, y = ad + bc;                                                                  \
    if (__builtin_isnan(x) && __builtin_isnan(y)) {                                              \
        int recalc = 0;                                                                          \
        if (__builtin_isinf(a) || __builtin_isinf(b)) {                                          \
            a = COPYSIGN(__builtin_isinf(a) ? (T)1 : (T)0, a);                                   \
            b = COPYSIGN(__builtin_isinf(b) ? (T)1 : (T)0, b);                                   \
            if (__builtin_isnan(c)) c = COPYSIGN((T)0, c);                                       \
            if (__builtin_isnan(d)) d = COPYSIGN((T)0, d);                                       \
            recalc = 1;                                                                          \
        }                                                                                        \
        if (__builtin_isinf(c) || __builtin_isinf(d)) {                                          \
            c = COPYSIGN(__builtin_isinf(c) ? (T)1 : (T)0, c);                                   \
            d = COPYSIGN(__builtin_isinf(d) ? (T)1 : (T)0, d);                                   \
            if (__builtin_isnan(a)) a = COPYSIGN((T)0, a);                                       \
            if (__builtin_isnan(b)) b = COPYSIGN((T)0, b);                                       \
            recalc = 1;                                                                          \
        }                                                                                        \
        if (!recalc && (__builtin_isinf(ac) || __builtin_isinf(bd) ||                            \
                        __builtin_isinf(ad) || __builtin_isinf(bc))) {                           \
            if (__builtin_isnan(a)) a = COPYSIGN((T)0, a);                                       \
            if (__builtin_isnan(b)) b = COPYSIGN((T)0, b);                                       \
            if (__builtin_isnan(c)) c = COPYSIGN((T)0, c);                                       \
            if (__builtin_isnan(d)) d = COPYSIGN((T)0, d);                                       \
            recalc = 1;                                                                          \
        }                                                                                        \
        if (recalc) { x = INF * (a * c - b * d); y = INF * (a * d + b * c); }                    \
    }                                                                                            \
    return __builtin_complex(x, y);                                                              \
}
DEFINE_CMUL(__muldc3, double,      __builtin_copysign,  __builtin_inf())
DEFINE_CMUL(__mulsc3, float,       __builtin_copysignf, __builtin_inff())
DEFINE_CMUL(__mulxc3, long double, __builtin_copysignl, __builtin_infl())
CEOF
    $CC -O2 -fPIC -fno-stack-protector -c libc_cmul.c -o libc_cmul.o
    echo "libc_cmul.o" >> libc_so_objs.rsp
    command -v ld.lld >/dev/null || { echo "[!] нет ld.lld (pacman -S mingw-w64-ucrt-x86_64-lld)"; exit 1; }
    # clang по умолчанию зовёт GNU ld из MSYS2 (понимает только PE) -> явно lld
    "${SO_ARGS[@]}" -fuse-ld=lld -Wl,-z,max-page-size=4096 -Wl,-z,separate-code -Wl,-z,norelro @libc_so_objs.rsp
    rm -f libc_so_args.txt libc_so_objs.rsp libc_cmul.c libc_cmul.o
    [ -s lib/libc.so ] || { echo "[!] lib/libc.so не собралась"; exit 1; }
    echo "[OK] libc.so: $(wc -c < lib/libc.so) байт"
fi
make -j"$JOBS"

echo "[*] install -> $OUT"
make install || echo "[!] make install ругнулся (симлинк ld-musl на Windows) - копирую вручную"
mkdir -p "$OUT/lib"
[ -f "$OUT/lib/libc.so" ] || cp -f lib/libc.so "$OUT/lib/libc.so"
rm -f "$OUT/lib/ld-musl-x86_64.so.1"
cp -f "$OUT/lib/libc.so" "$OUT/lib/ld-musl-x86_64.so.1"      # линкер = копия libc.so (симлинки в FAT32 не нужны)

for f in lib/libc.a lib/libc.so lib/ld-musl-x86_64.so.1 lib/crt1.o lib/crti.o lib/crtn.o include/stdio.h; do
    [ -f "$OUT/$f" ] || { echo "[!] после сборки нет $OUT/$f"; exit 1; }
done
echo "[OK] musl готов: $OUT"
