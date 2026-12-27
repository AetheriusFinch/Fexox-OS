#!/bin/bash
# Fexox OS Project, EULA GPLv2
# FreeType 2.13.x для Fexox OS: статическая libfreetype.a поверх вашего musl (Resources/musl/out).
#
#   ./build_freetype.sh
#
# Исходники: Resources/freetype/src (если их нет - скачивается тарболл с GitHub; нужен curl).
# Результат: Resources/freetype/out/lib/libfreetype.a  и  Resources/freetype/out/include/{ft2build.h,freetype/}
#
# Без ./configure: он выбрал бы builds/unix/ftsystem.c (mmap файлов). Здесь берётся src/base/ftsystem.c (stdio) и
# небольшой набор модулей: TrueType, OpenType/CFF, Type 1, CID, автохинтер, растеризаторы, gzip (встроенный zlib), кэш.
set -e

FT_VER="${FT_VER:-2.13.3}"
FT_TAG="VER-${FT_VER//./-}"
FT_ROOT="${FT_ROOT:-Resources/freetype}"
FT_SRC="${FT_SRC:-$FT_ROOT/src}"
FT_OUT="${FT_OUT:-$FT_ROOT/out}"
MUSL_OUT="${MUSL_OUT:-Resources/musl/out}"

CC="${CC:-clang}"
AR="${AR:-llvm-ar}"
command -v "$AR" >/dev/null || AR=ar
LD_KERN="${LD_KERN:-ld.lld}"
# Те же флаги, что у остальных musl-приложений в Compile.sh (CFLAGS_TARGET= можно переопределить для проверки другим компилятором)
CFLAGS_TARGET="${CFLAGS_TARGET--target x86_64-linux-musl -nostdinc -isystem $MUSL_OUT/include}"
CFLAGS="$CFLAGS_TARGET -fno-stack-protector -fno-pic -fno-pie -O2 -std=gnu11 -w -ffunction-sections -fdata-sections"

command -v "$CC" >/dev/null || { echo "[!] $CC не найден"; exit 1; }
[ -z "$CFLAGS_TARGET" ] || [ -f "$MUSL_OUT/include/stdio.h" ] || { echo "[!] нет $MUSL_OUT/include - сначала ./build_musl.sh"; exit 1; }

if [ ! -f "$FT_SRC/include/ft2build.h" ]; then
    command -v curl >/dev/null || { echo "[!] нет исходников FreeType в $FT_SRC и нет curl (скачайте $FT_TAG с github.com/freetype/freetype)"; exit 1; }
    echo "[*] Скачиваю FreeType $FT_VER ..."
    mkdir -p "$FT_ROOT"
    curl -fL -o "$FT_ROOT/freetype.tar.gz" "https://codeload.github.com/freetype/freetype/tar.gz/refs/tags/$FT_TAG"
    mkdir -p "$FT_SRC"
    tar xzf "$FT_ROOT/freetype.tar.gz" -C "$FT_SRC" --strip-components=1
    rm -f "$FT_ROOT/freetype.tar.gz"
fi

echo "[*] FreeType $FT_VER ($CC)..."
OBJ="$FT_OUT/obj"
rm -rf "$FT_OUT/lib" "$OBJ"
mkdir -p "$OBJ" "$FT_OUT/lib" "$FT_OUT/include" "$FT_ROOT/gen"

# Список модулей (то же, что генерирует modules.cfg, но короче)
cat > "$FT_ROOT/gen/fx-ftmodule.h" <<'EOM'
FT_USE_MODULE( FT_Module_Class, autofit_module_class )
FT_USE_MODULE( FT_Driver_ClassRec, tt_driver_class )
FT_USE_MODULE( FT_Driver_ClassRec, t1_driver_class )
FT_USE_MODULE( FT_Driver_ClassRec, cff_driver_class )
FT_USE_MODULE( FT_Driver_ClassRec, t1cid_driver_class )
FT_USE_MODULE( FT_Module_Class, psaux_module_class )
FT_USE_MODULE( FT_Module_Class, psnames_module_class )
FT_USE_MODULE( FT_Module_Class, pshinter_module_class )
FT_USE_MODULE( FT_Module_Class, sfnt_module_class )
FT_USE_MODULE( FT_Renderer_Class, ft_smooth_renderer_class )
FT_USE_MODULE( FT_Renderer_Class, ft_raster1_renderer_class )
EOM

SRCS="
src/base/ftsystem.c src/base/ftinit.c src/base/ftdebug.c src/base/ftbase.c src/base/ftbbox.c
src/base/ftbitmap.c src/base/ftfstype.c src/base/ftgasp.c src/base/ftglyph.c src/base/ftmm.c
src/base/ftstroke.c src/base/ftsynth.c src/base/fttype1.c src/base/ftcid.c
src/truetype/truetype.c src/sfnt/sfnt.c src/psnames/psnames.c src/smooth/smooth.c src/raster/raster.c
src/cff/cff.c src/cid/type1cid.c src/type1/type1.c src/psaux/psaux.c src/pshinter/pshinter.c
src/autofit/autofit.c src/gzip/ftgzip.c src/cache/ftcache.c"

for f in $SRCS; do
    o="$OBJ/$(echo "$f" | tr '/' '_' | sed 's/\.c$/.o/')"
    $CC $CFLAGS -DFT2_BUILD_LIBRARY -DFT_CONFIG_MODULES_H='<fx-ftmodule.h>' \
        -I"$FT_ROOT/gen" -I"$FT_SRC/include" -c "$FT_SRC/$f" -o "$o"
done
"$AR" rcs "$FT_OUT/lib/libfreetype.a" "$OBJ"/*.o

# Динамическая версия: libfreetype.so.6 (SONAME) для /lib. Те же флаги линковки, что у приложений в Compile.sh.
rm -f "$FT_OUT/lib/libfreetype.so" "$FT_OUT/lib/libfreetype.so.6"
if [ -f "$MUSL_OUT/lib/libc.so" ] && command -v "$LD_KERN" >/dev/null; then
    echo "[*] libfreetype.so.6 (-fPIC)..."
    OBJP="$FT_OUT/obj-pic"; rm -rf "$OBJP"; mkdir -p "$OBJP"
    CFLAGS_PIC="$(echo "$CFLAGS" | sed 's/-fno-pic//; s/-fno-pie//') -fPIC -fvisibility=hidden"
    for f in $SRCS; do
        o="$OBJP/$(echo "$f" | tr '/' '_' | sed 's/\.c$/.o/')"
        $CC $CFLAGS_PIC -DFT2_BUILD_LIBRARY -DFT_CONFIG_MODULES_H='<fx-ftmodule.h>' \
            -I"$FT_ROOT/gen" -I"$FT_SRC/include" -c "$FT_SRC/$f" -o "$o"
    done
    $LD_KERN -m elf_x86_64 -shared -soname libfreetype.so.6 \
        -z max-page-size=4096 -z separate-code -z norelro --gc-sections \
        -o "$FT_OUT/lib/libfreetype.so.6" "$OBJP"/*.o -L"$MUSL_OUT/lib" -lc
    cp "$FT_OUT/lib/libfreetype.so.6" "$FT_OUT/lib/libfreetype.so"      # для -lfreetype при линковке (копия, а не symlink: так надёжнее на Windows)
    rm -rf "$OBJP"
    echo "[OK] $FT_OUT/lib/libfreetype.so.6 ($(wc -c < "$FT_OUT/lib/libfreetype.so.6") байт)"
else
    echo "[!] нет $MUSL_OUT/lib/libc.so или $LD_KERN - динамическая libfreetype.so.6 пропущена"
fi

# Заголовки для приложений: #include <ft2build.h> + #include FT_FREETYPE_H
rm -rf "$FT_OUT/include"; mkdir -p "$FT_OUT/include"
cp "$FT_SRC/include/ft2build.h" "$FT_OUT/include/"
cp -r "$FT_SRC/include/freetype" "$FT_OUT/include/"
echo "[OK] $FT_OUT/lib/libfreetype.a ($(wc -c < "$FT_OUT/lib/libfreetype.a") байт), заголовки: $FT_OUT/include"

# Шрифты: DejaVu 2.37 (свободная лицензия). Если в $FT_ROOT/fonts нет .ttf - скачиваются с GitHub (нужны curl и tar с bzip2).
# Compile.sh копирует все *.ttf из этой папки на образ в ::UI/
mkdir -p "$FT_ROOT/fonts"
if ! ls "$FT_ROOT"/fonts/*.ttf >/dev/null 2>&1; then
    if command -v curl >/dev/null; then
        echo "[*] Скачиваю шрифты DejaVu 2.37 ..."
        DV_URL="https://github.com/dejavu-fonts/dejavu-fonts/releases/download/version_2_37/dejavu-fonts-ttf-2.37.tar.bz2"
        if curl -fL -o "$FT_ROOT/dejavu.tar.bz2" "$DV_URL" && tar xjf "$FT_ROOT/dejavu.tar.bz2" -C "$FT_ROOT" 2>/dev/null; then
            for n in DejaVuSans DejaVuSans-Bold DejaVuSansMono; do cp "$FT_ROOT/dejavu-fonts-ttf-2.37/ttf/$n.ttf" "$FT_ROOT/fonts/"; done
            cp "$FT_ROOT/dejavu-fonts-ttf-2.37/LICENSE" "$FT_ROOT/fonts/LICENSE-DejaVu.txt"
            rm -rf "$FT_ROOT/dejavu.tar.bz2" "$FT_ROOT/dejavu-fonts-ttf-2.37"
            echo "[OK] шрифты: $FT_ROOT/fonts/"
        else
            rm -f "$FT_ROOT/dejavu.tar.bz2"
            echo "[!] не удалось скачать шрифты: положите DejaVuSans.ttf в $FT_ROOT/fonts/ вручную (https://dejavu-fonts.github.io)"
        fi
    else
        echo "[!] положите DejaVuSans.ttf в $FT_ROOT/fonts/ (нет curl для автоматической загрузки)"
    fi
fi
