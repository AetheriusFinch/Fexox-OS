#!/bin/bash
# Fexox OS Project, EULA GPLv2
set -e
echo "=== Fexox OS Build Script (MSYS2 UCRT64) ==="

CC="clang"
LD_KERN="ld.lld"

command -v $CC >/dev/null || { echo "[!] clang не найден"; exit 1; }

mkdir -p build

CFLAGS_KERN="-I. -IResources -IGUI -IKernelOther/cpu -target x86_64-unknown-none-elf -ffreestanding -fno-builtin -mno-red-zone -mcmodel=kernel -fno-pie -fno-stack-protector -mgeneral-regs-only -O0 -g -Wall -Wextra -std=c11"
LDFLAGS_KERN="-m elf_x86_64 -nostdlib -T kernel.ld"








CFLAGS_USER="-target x86_64-unknown-none-elf -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -O0 -g -Wall -Wextra -std=c11"
LDFLAGS_USER="-m elf_x86_64 -static -nostdlib -e _start"

MGW="x86_64-w64-mingw32-gcc"
command -v $MGW >/dev/null || { echo "[!] $MGW не найден"; exit 1; }

CFLAGS_BOOT="-I. -ffreestanding -fno-builtin -mno-red-zone -fno-stack-check -fno-stack-protector -mno-stack-arg-probe -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -O0 -g -std=c11"
LDFLAGS_BOOT="-nostdlib -nodefaultlibs -Wl,--subsystem,10 -Wl,--image-base=0x10000000 -Wl,--gc-sections -Wl,--emit-relocs -e efi_main"

echo "[*] Ядро..."
$CC $CFLAGS_KERN -c boot_stub.c        -o build/boot_stub.o
$CC $CFLAGS_KERN -c main.c             -o build/main.o
$CC $CFLAGS_KERN -c MemoryControl.c    -o build/MemoryControl.o
$CC $CFLAGS_KERN -c InterruptControl.c -o build/InterruptControl.o
$CC $CFLAGS_KERN -c Scheduler.c        -o build/Scheduler.o
$CC $CFLAGS_KERN -c KernelOther/cpu/SMP.c -o build/SMP.o
$CC $CFLAGS_KERN -c Syscall.c          -o build/Syscall.o
$CC $CFLAGS_KERN -c VFS.c              -o build/VFS.o
$CC $CFLAGS_KERN -c FAT32.c            -o build/FAT32.o
# FHFS считает CRC и сжимает на каждом блоке - при -O0 это в разы медленнее; оптимизируем только его
$CC ${CFLAGS_KERN/-O0/-O2} -c FexoxHybridFS.c   -o build/FexoxHybridFS.o
$CC $CFLAGS_KERN -c Storage.c          -o build/Storage.o
$CC $CFLAGS_KERN -c IDE.c              -o build/IDE.o
$CC $CFLAGS_KERN -c AHCI.c             -o build/AHCI.o
$CC $CFLAGS_KERN -c NVMe.c             -o build/NVMe.o
$CC $CFLAGS_KERN -c klibc.c            -o build/klibc.o
$CC $CFLAGS_KERN -c ELF64.c            -o build/ELF64.o
$CC $CFLAGS_KERN -c GUI/Framebuffer.c  -o build/Framebuffer.o
# FexoxDriverDisplay: software scaler/rotator, hot pixel loops -> -O2
$CC ${CFLAGS_KERN/-O0/-O2} -c GUI/FexoxDriverDisplay.c -o build/FexoxDriverDisplay.o
$CC $CFLAGS_KERN -c png.c              -o build/png.o
$CC ${CFLAGS_KERN/-O0/-O2} -c jpeg.c  -o build/jpeg.o      # JPEG decoder: hot loops -> -O2
$CC $CFLAGS_KERN -c GUI/ui_extra.c     -o build/ui_extra.o
$CC ${CFLAGS_KERN/-O0/-O2} -c GUI/BootSplash.c   -o build/BootSplash.o
$CC $CFLAGS_KERN -c PS2Mouse.c         -o build/PS2Mouse.o
$CC $CFLAGS_KERN -c AcpiControl.c      -o build/AcpiControl.o
$CC $CFLAGS_KERN -c Resources/fxapp.c  -o build/fxapp.o
$CC $CFLAGS_KERN -c Resources/USB.c    -o build/USB.o
$CC $CFLAGS_KERN -c Resources/UsbDiag.c -o build/UsbDiag.o
$CC $CFLAGS_KERN -c Resources/xHCI.c  -o build/xHCI.o
$CC $CFLAGS_KERN -c Resources/UHCI.c   -o build/UHCI.o
$CC $CFLAGS_KERN -c Resources/EHCI.c   -o build/EHCI.o
$CC $CFLAGS_KERN -c Resources/USBHID.c         -o build/USBHID.o
$CC $CFLAGS_KERN -c Resources/USBMassStorage.c -o build/USBMassStorage.o
$CC $CFLAGS_KERN -c Resources/Network/net_core.c  -o build/net_core.o
$CC $CFLAGS_KERN -c Resources/Network/net_port.c  -o build/net_port.o
$CC $CFLAGS_KERN -c Resources/Network/eth_arp.c   -o build/eth_arp.o
$CC $CFLAGS_KERN -c Resources/Network/ip.c        -o build/ip.o
$CC $CFLAGS_KERN -c Resources/Network/udp.c       -o build/udp.o
$CC $CFLAGS_KERN -c Resources/Network/dhcp.c      -o build/dhcp.o
$CC $CFLAGS_KERN -c Resources/Network/dns.c       -o build/dns.o
$CC $CFLAGS_KERN -c Resources/Network/tcp.c       -o build/tcp.o
$CC $CFLAGS_KERN -c Resources/Network/socket.c    -o build/socket.o
$CC $CFLAGS_KERN -c Resources/Network/netdiag.c   -o build/netdiag.o
$CC $CFLAGS_KERN -c Resources/Network/usbnet.c    -o build/usbnet.o
$CC $CFLAGS_KERN -c Resources/Network/rndis.c     -o build/rndis.o
$CC $CFLAGS_KERN -c Resources/Network/cdc_ecm.c   -o build/cdc_ecm.o
$CC $CFLAGS_KERN -c Resources/Network/cdc_ncm.c   -o build/cdc_ncm.o

$LD_KERN $LDFLAGS_KERN -o build/kernel.bin \
    build/boot_stub.o      \
    build/main.o           \
    build/MemoryControl.o  \
    build/InterruptControl.o \
    build/Scheduler.o      \
    build/SMP.o            \
    build/Syscall.o        \
    build/VFS.o            \
    build/FAT32.o          \
    build/FexoxHybridFS.o  \
    build/Storage.o        \
    build/IDE.o            \
    build/AHCI.o           \
    build/NVMe.o           \
    build/klibc.o          \
    build/ELF64.o          \
    build/Framebuffer.o    \
    build/FexoxDriverDisplay.o \
    build/png.o            \
    build/jpeg.o           \
    build/ui_extra.o        \
    build/BootSplash.o      \
    build/PS2Mouse.o        \
	build/AcpiControl.o     \
	build/fxapp.o           \
    build/USB.o             \
    build/UsbDiag.o         \
    build/xHCI.o            \
    build/UHCI.o            \
    build/EHCI.o             \
    build/USBHID.o          \
    build/USBMassStorage.o  \
    build/net_core.o        \
    build/net_port.o        \
    build/eth_arp.o         \
    build/ip.o              \
    build/udp.o             \
    build/dhcp.o            \
    build/dns.o             \
    build/tcp.o             \
    build/socket.o          \
    build/netdiag.o         \
    build/usbnet.o          \
    build/rndis.o           \
    build/cdc_ecm.o         \
    build/cdc_ncm.o

                                                                         
MUSL_OUT="Resources/musl/out"
CFLAGS_MUSL="-target x86_64-linux-musl -nostdinc -isystem $MUSL_OUT/include -fno-stack-protector -fno-pic -fno-pie -O2 -g -Wall -std=gnu11"
LDFLAGS_MUSL="-m elf_x86_64 -static -nostdlib -z max-page-size=4096 -z separate-code -z norelro"

# FreeType для GUI-приложений: если собран libfreetype.so.6 (./build_freetype.sh), calc/MyPC/Settings/TextDemo линкуются
# динамически (-lfreetype, /lib/libfreetype.so.6) и рисуют TrueType-текст (KernelOther/fxui.h); иначе - статически, со
# встроенным растровым шрифтом (тот же исходник). FX_GUI_STATIC=1 принудительно выключает динамическую сборку.
FT_OUT="Resources/freetype/out"
FT_DYN=0
if [ "${FX_GUI_STATIC:-0}" != "1" ] && [ -f "$FT_OUT/lib/libfreetype.so.6" ] && [ -f "$MUSL_OUT/lib/libc.so" ] && [ -f "$MUSL_OUT/lib/ld-musl-x86_64.so.1" ]; then
    FT_DYN=1
fi
# build_gui_app <исходник.c> <объект.o> <результат.elf>
build_gui_app() {
    if [ "$FT_DYN" = "1" ]; then
        $CC $CFLAGS_MUSL -DFX_USE_FREETYPE -I$FT_OUT/include -IKernelOther -c "$1" -o "$2"
        $LD_KERN -m elf_x86_64 --dynamic-linker=/lib/ld-musl-x86_64.so.1 \
            -z max-page-size=4096 -z separate-code -z norelro -o "$3" \
            $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o "$2" \
            -L$FT_OUT/lib -L$MUSL_OUT/lib -lfreetype -lc $MUSL_OUT/lib/crtn.o
    else
        $CC $CFLAGS_MUSL -IKernelOther -c "$1" -o "$2"
        $LD_KERN $LDFLAGS_MUSL -o "$3" \
            $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o "$2" \
            $MUSL_OUT/lib/libc.a $MUSL_OUT/lib/crtn.o
    fi
}

rm -f build/calc.elf
if [ -f "$MUSL_OUT/lib/libc.a" ]; then
    echo "[*] Калькулятор (userspace, musl libc)..."
    build_gui_app SysApps/calc.c build/calc.o build/calc.elf
    ls -lh build/calc.elf
elif [ -f SysApps/calc_bare.c ]; then
    echo "[!] musl не собран - собираю старый калькулятор без libc (SysApps/calc_bare.c)"
    $CC $CFLAGS_USER -c SysApps/calc_bare.c -o build/calc.o
    $LD_KERN $LDFLAGS_USER -o build/calc.elf build/calc.o
    ls -lh build/calc.elf
else
    echo "[!] musl не собран ($MUSL_OUT/lib/libc.a) - запусти ./build_musl.sh, калькулятор пропущен"
fi

rm -f build/mypc.elf
if [ -f "$MUSL_OUT/lib/libc.a" ] && [ -f SysApps/MyPC.c ]; then
    echo "[*] My Computer (userspace, musl libc)..."
    build_gui_app SysApps/MyPC.c build/mypc.o build/mypc.elf
    ls -lh build/mypc.elf
else
    echo "[!] MyPC не собран (нужны musl и SysApps/MyPC.c) - иконка My Computer на панели ничего не запустит"
fi

rm -f build/fsbench.elf
if [ -f "$MUSL_OUT/lib/libc.a" ] && [ -f SysApps/FsBench.c ]; then
    echo "[*] FsBench (userspace, musl libc)..."
    $CC $CFLAGS_MUSL -c SysApps/FsBench.c -o build/fsbench.o
    $LD_KERN $LDFLAGS_MUSL -o build/fsbench.elf \
        $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o build/fsbench.o \
        $MUSL_OUT/lib/libc.a $MUSL_OUT/lib/crtn.o
    ls -lh build/fsbench.elf
else
    echo "[!] FsBench не собран (нужны musl и SysApps/FsBench.c)"
fi

echo "[*] SysLogs (userspace, отдельно от ядра)..."
$CC $CFLAGS_USER -c SysApps/SysLogsApp.c -o build/syslogs.o
$LD_KERN $LDFLAGS_USER -o build/syslogs.elf build/syslogs.o
ls -lh build/syslogs.elf

echo "[*] Browser (userspace, отдельно от ядра)..."
$CC $CFLAGS_USER -c SysApps/BrowserApp.c -o build/browser.o
$LD_KERN $LDFLAGS_USER -o build/browser.elf build/browser.o
ls -lh build/browser.elf

                                                                             
                                                           
                                                                         
                                                                             
MUSL_OUT="Resources/musl/out"
CFLAGS_MUSL="-target x86_64-linux-musl -nostdinc -isystem $MUSL_OUT/include -fno-stack-protector -fno-pic -fno-pie -O2 -g -Wall -std=gnu11"
LDFLAGS_MUSL="-m elf_x86_64 -static -nostdlib -z max-page-size=4096 -z separate-code -z norelro"
MUSL_OK=0
if [ -f "$MUSL_OUT/lib/libc.a" ]; then
    echo "[*] MuslTest (userspace, musl libc)..."
    $CC $CFLAGS_MUSL -c SysApps/MuslTest.c -o build/musltest.o
    $LD_KERN $LDFLAGS_MUSL -o build/musltest.elf \
        $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o build/musltest.o \
        $MUSL_OUT/lib/libc.a $MUSL_OUT/lib/crtn.o
    ls -lh build/musltest.elf
    MUSL_OK=1
else
    echo "[!] musl не собран ($MUSL_OUT/lib/libc.a) - запусти ./build_musl.sh, MuslTest пропущен"
fi

# Динамически слинкованный MuslTest: PT_INTERP=/lib/ld-musl-x86_64.so.1, libc.so подгружает линкер.
LD_SO="$MUSL_OUT/lib/ld-musl-x86_64.so.1"
DYN_OK=0
if [ -f "$MUSL_OUT/lib/libc.so" ] && [ -f "$LD_SO" ]; then
    echo "[*] MuslTest (динамический, ld-musl)..."
    $CC $CFLAGS_MUSL -c SysApps/MuslTest.c -o build/musltest_dyn.o
    $LD_KERN -m elf_x86_64 --dynamic-linker=/lib/ld-musl-x86_64.so.1 \
        -z max-page-size=4096 -z separate-code -z norelro \
        -o build/musltest_dyn.elf \
        $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o build/musltest_dyn.o \
        -L$MUSL_OUT/lib -lc $MUSL_OUT/lib/crtn.o
    ls -lh build/musltest_dyn.elf
    DYN_OK=1
else
    echo "[!] нет libc.so / ld-musl-x86_64.so.1 - запусти ./build_musl.sh заново, динамический MuslTest пропущен"
fi

# zlib (./build_zlib.sh): ZlibTest статически (libz.a) и динамически (libz.so.1 из /lib)
ZLIB_OUT="Resources/zlib/out"
ZLIB_OK=0; ZLIB_DYN_OK=0
if [ -f "$ZLIB_OUT/lib/libz.a" ] && [ -f SysApps/ZlibTest.c ] && [ -f "$MUSL_OUT/lib/libc.a" ]; then
    echo "[*] ZlibTest (userspace, musl + libz.a)..."
    $CC $CFLAGS_MUSL -I$ZLIB_OUT/include -c SysApps/ZlibTest.c -o build/zlibtest.o
    $LD_KERN $LDFLAGS_MUSL -o build/zlibtest.elf \
        $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o build/zlibtest.o \
        $ZLIB_OUT/lib/libz.a $MUSL_OUT/lib/libc.a $MUSL_OUT/lib/crtn.o
    ls -lh build/zlibtest.elf
    ZLIB_OK=1
    if [ "$DYN_OK" = "1" ] && [ -f "$ZLIB_OUT/lib/libz.so.1" ]; then
        echo "[*] ZlibTest (динамический: ld-musl + libz.so.1)..."
        $LD_KERN -m elf_x86_64 --dynamic-linker=/lib/ld-musl-x86_64.so.1 \
            -z max-page-size=4096 -z separate-code -z norelro \
            -o build/zlibtest_dyn.elf \
            $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o build/zlibtest.o \
            -L$ZLIB_OUT/lib -L$MUSL_OUT/lib -lz -lc $MUSL_OUT/lib/crtn.o
        ls -lh build/zlibtest_dyn.elf
        ZLIB_DYN_OK=1
    fi
else
    echo "[!] zlib не собран ($ZLIB_OUT/lib/libz.a) или нет SysApps/ZlibTest.c - запусти ./build_zlib.sh, ZlibTest пропущен"
fi

# libpng (./build_libpng.sh): PngTest статически и динамически (libpng16.so.16 + libz.so.1 из /lib)
PNG_OUT="Resources/libpng/out"
rm -f build/pngtest.elf build/pngtest_dyn.elf
if [ -f "$PNG_OUT/lib/libpng16.a" ] && [ -f "$ZLIB_OUT/lib/libz.a" ] && [ -f "$MUSL_OUT/lib/libc.a" ] && [ -f SysApps/PngTest.c ]; then
    echo "[*] PngTest..."
    $CC $CFLAGS_MUSL -I$PNG_OUT/include -I$ZLIB_OUT/include -c SysApps/PngTest.c -o build/pngtest.o
    $LD_KERN $LDFLAGS_MUSL -o build/pngtest.elf \
        $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o build/pngtest.o \
        $PNG_OUT/lib/libpng16.a $ZLIB_OUT/lib/libz.a $MUSL_OUT/lib/libc.a $MUSL_OUT/lib/crtn.o
    if [ "$DYN_OK" = "1" ] && [ -f "$PNG_OUT/lib/libpng16.so.16" ]; then
        $LD_KERN -m elf_x86_64 --dynamic-linker=/lib/ld-musl-x86_64.so.1 \
            -z max-page-size=4096 -z separate-code -z norelro -o build/pngtest_dyn.elf \
            $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o build/pngtest.o \
            -L$PNG_OUT/lib -L$ZLIB_OUT/lib -L$MUSL_OUT/lib -lpng16 -lz -lc $MUSL_OUT/lib/crtn.o
    fi
else
    echo "[!] libpng не собран - запусти ./build_libpng.sh, PngTest пропущен"
fi

# Desktop Settings (userspace, SysApps/Settings.c): темы + разрешение/поворот/масштаб через FexoxDriverDisplay
rm -f build/settings.elf
if [ -f "$MUSL_OUT/lib/libc.a" ] && [ -f SysApps/Settings.c ]; then
    echo "[*] Desktop Settings (userspace, musl libc)..."
    build_gui_app SysApps/Settings.c build/settings.o build/settings.elf
    ls -lh build/settings.elf
else
    echo "[!] нет musl или SysApps/Settings.c - Desktop Settings пропущен"
fi

# libffi (./build_ffi.sh): FfiTest статически (libffi.a) и динамически (libffi.so.8 из /lib)
FFI_OUT="Resources/libffi/out"
FFI_OK=0; FFI_DYN_OK=0
if [ -f "$FFI_OUT/lib/libffi.a" ] && [ -f SysApps/FfiTest.c ] && [ -f "$MUSL_OUT/lib/libc.a" ]; then
    echo "[*] FfiTest (userspace, musl + libffi.a)..."
    $CC $CFLAGS_MUSL -I$FFI_OUT/include -c SysApps/FfiTest.c -o build/ffitest.o
    $LD_KERN $LDFLAGS_MUSL -o build/ffitest.elf \
        $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o build/ffitest.o \
        $FFI_OUT/lib/libffi.a $MUSL_OUT/lib/libc.a $MUSL_OUT/lib/crtn.o
    ls -lh build/ffitest.elf
    FFI_OK=1
    FFI_SO="$(ls "$FFI_OUT"/lib/libffi.so.[0-9]* 2>/dev/null | head -n1)"
    if [ "$DYN_OK" = "1" ] && [ -n "$FFI_SO" ]; then
        echo "[*] FfiTest (динамический: ld-musl + $(basename "$FFI_SO"))..."
        $LD_KERN -m elf_x86_64 --dynamic-linker=/lib/ld-musl-x86_64.so.1 \
            -z max-page-size=4096 -z separate-code -z norelro \
            -o build/ffitest_dyn.elf \
            $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o build/ffitest.o \
            -L$FFI_OUT/lib -L$MUSL_OUT/lib -lffi -lc $MUSL_OUT/lib/crtn.o
        ls -lh build/ffitest_dyn.elf
        FFI_DYN_OK=1
    fi
else
    echo "[!] libffi не собран ($FFI_OUT/lib/libffi.a) или нет SysApps/FfiTest.c - запусти ./build_ffi.sh, FfiTest пропущен"
fi

# FreeType (./build_freetype.sh): FreeTypeTest (проверка библиотеки) и TextDemo (окно с TrueType-текстом).
# KernelOther/fxtext.h - обёртка для вывода текста в буфер окна (кэш глифов, UTF-8, альфа-смешивание).
FT_OK=0; FT_DEMO_OK=0; FT_DYN_OK=0
if [ -f "$FT_OUT/lib/libfreetype.a" ] && [ -f "$MUSL_OUT/lib/libc.a" ]; then
    if [ -f SysApps/FreeTypeTest.c ]; then
        echo "[*] FreeTypeTest (userspace, musl + libfreetype.a)..."
        $CC $CFLAGS_MUSL -I$FT_OUT/include -c SysApps/FreeTypeTest.c -o build/freetypetest.o
        $LD_KERN $LDFLAGS_MUSL -o build/freetypetest.elf \
            $MUSL_OUT/lib/crt1.o $MUSL_OUT/lib/crti.o build/freetypetest.o \
            $FT_OUT/lib/libfreetype.a $MUSL_OUT/lib/libc.a $MUSL_OUT/lib/crtn.o
        ls -lh build/freetypetest.elf
        FT_OK=1
    fi
    if [ "$FT_DYN" = "1" ] && [ -f SysApps/FreeTypeTest.c ]; then
        echo "[*] FreeTypeTest (динамический: ld-musl + libfreetype.so.6)..."
        build_gui_app SysApps/FreeTypeTest.c build/freetypetest_dyn.o build/freetypetest_dyn.elf
        ls -lh build/freetypetest_dyn.elf
        FT_DYN_OK=1
    fi
    if [ -f SysApps/TextDemo.c ]; then
        echo "[*] TextDemo (окно с TrueType-текстом)..."
        build_gui_app SysApps/TextDemo.c build/textdemo.o build/textdemo.elf
        ls -lh build/textdemo.elf
        FT_DEMO_OK=1
    fi
else
    echo "[!] FreeType не собран ($FT_OUT/lib/libfreetype.a) - запусти ./build_freetype.sh, FreeTypeTest/TextDemo пропущены"
fi

echo "[*] Загрузчик UEFI..."
$MGW $CFLAGS_BOOT -c bootloader.c -o build/bootloader.o
$MGW $LDFLAGS_BOOT build/bootloader.o -o build/bootloader.efi

ls -lh build/kernel.bin build/bootloader.efi

TARGET_DIR="/c/fos"
mkdir -p "$TARGET_DIR/EFI/BOOT"
cp -f build/kernel.bin "$TARGET_DIR/kernel.bin"
cp -f build/bootloader.efi "$TARGET_DIR/EFI/BOOT/BOOTX64.EFI"
rm -f "$TARGET_DIR/startup.nsh" "$TARGET_DIR/OVMF.fd" "$TARGET_DIR/OVMF_VARS.fd" 2>/dev/null || true


if command -v mformat >/dev/null; then
    echo "[*] Диск build/esp.img..."
    dd if=/dev/zero of=build/esp.img bs=1M count=64 status=none
    mformat -i build/esp.img -F -v "Fexox OS" ::
    mmd -i build/esp.img ::EFI ::EFI/BOOT

    mcopy -i build/esp.img build/bootloader.efi ::EFI/BOOT/BOOTX64.EFI
    mcopy -i build/esp.img build/kernel.bin ::kernel.bin


    echo "fs0:" > build/startup.nsh
    echo "\\EFI\\BOOT\\BOOTX64.EFI" >> build/startup.nsh
    mcopy -i build/esp.img build/startup.nsh ::startup.nsh
    echo "[OK] startup.nsh успешно добавлен в образ esp.img"



    echo "[*] Диск build/data.img (virtio-blk): MBR, p1 = FAT32 (boot/seed), p2 = FHFS (тип 0xDA)..."
    # Раскладка: p1 FAT32 64 МиБ с 1 МиБ; p2 (тип 0xDA, "Fexox") 256 МиБ - ядро само форматирует её в FHFS
    # при первой загрузке. p2 при пересборке НЕ трогается (данные FHFS сохраняются).
    # Чтобы сбросить FHFS: rm build/data.img
    DATA_IMG="build/data.img"
    P1_START=2048;   P1_SECT=131072
    P2_START=133120; P2_SECT=524288
    DATA_MB=321
    DATA_FAT="$DATA_IMG@@$((P1_START * 512))"

    le32() {
        printf "$(printf '\\x%02x\\x%02x\\x%02x\\x%02x' $(($1 & 255)) $((($1 >> 8) & 255)) $((($1 >> 16) & 255)) $((($1 >> 24) & 255)))"
    }

    NEED_NEW=1
    if [ -f "$DATA_IMG" ] && [ "$(stat -c%s "$DATA_IMG")" = "$((DATA_MB * 1024 * 1024))" ]; then
        NEED_NEW=0
    fi
    if [ "$NEED_NEW" = "1" ]; then
        rm -f "$DATA_IMG"
        dd if=/dev/zero of="$DATA_IMG" bs=1M count=0 seek=$DATA_MB status=none
        {
            head -c 446 /dev/zero
            printf '\x00\xfe\xff\xff\x0c\xfe\xff\xff'; le32 $P1_START; le32 $P1_SECT
            printf '\x00\xfe\xff\xff\xda\xfe\xff\xff'; le32 $P2_START; le32 $P2_SECT
            head -c 32 /dev/zero
            printf '\x55\xaa'
        } | dd of="$DATA_IMG" conv=notrunc status=none
        echo "[OK] новый $DATA_IMG (FHFS-раздел будет создан при первой загрузке)"
    fi
    mformat -i "$DATA_FAT" -F -T $P1_SECT -h 255 -s 63 -v FEXDATA ::
    echo "Fexox OS seed volume" > build/FEXOX.SEED
    mcopy -o -i "$DATA_FAT" build/FEXOX.SEED ::FEXOX.SEED


    if [ -f "init" ]; then
        echo "[*] Добавляем /init на data.img..."
        mcopy -i "$DATA_FAT" init ::init
        echo "[OK] /init добавлен"
    fi

    echo "[OK] $DATA_IMG готов"


    if [ -d "UI" ]; then
        echo "[*] Добавляем папку UI/ на data.img..."
        mmd -i "$DATA_FAT" ::UI 2>/dev/null || true
        for f in UI/*; do
            [ -f "$f" ] || continue
            mcopy -i "$DATA_FAT" "$f" "::UI/$(basename "$f")"
            echo "[OK] $f -> ::UI/$(basename "$f")"
        done
    else
        echo "[!] Папка UI/ не найдена рядом со скриптом — обои/курсор не будут скопированы"
    fi




    if [ -d "APPS" ]; then
        echo "[*] Добавляем папку APPS/ на data.img..."
        mmd -i "$DATA_FAT" ::APPS 2>/dev/null || true
        for f in APPS/*; do
            [ -f "$f" ] || continue
            mcopy -i "$DATA_FAT" "$f" "::APPS/$(basename "$f")"
            echo "[OK] $f -> ::APPS/$(basename "$f")"
        done
    else
        echo "[!] Папка APPS/ не найдена — .fxapp манифесты не будут скопированы (не критично)"
    fi




    mmd -i "$DATA_FAT" ::APPS 2>/dev/null || true
    if [ -f build/calc.elf ]; then
        mcopy -o -i "$DATA_FAT" build/calc.elf ::APPS/calc.elf
        echo "[OK] build/calc.elf -> ::APPS/calc.elf"
    fi
    if [ -f build/settings.elf ]; then
        mcopy -o -i "$DATA_FAT" build/settings.elf ::APPS/settings.elf
        echo "[OK] build/settings.elf -> ::APPS/settings.elf"
    fi

    if [ -f build/mypc.elf ]; then
        mcopy -o -i "$DATA_FAT" build/mypc.elf ::APPS/mypc.elf
        echo "[OK] build/mypc.elf -> ::APPS/mypc.elf"
    fi
	
	if [ -f build/fsbench.elf ]; then
		mcopy -o -i "$DATA_FAT" build/fsbench.elf ::APPS/fsbench.elf
		echo "[OK] build/fsbench.elf -> ::APPS/fsbench.elf"
	fi

    mcopy -i "$DATA_FAT" build/syslogs.elf ::APPS/syslogs.elf
    echo "[OK] build/syslogs.elf -> ::APPS/syslogs.elf"

    mcopy -i "$DATA_FAT" build/browser.elf ::APPS/browser.elf
    echo "[OK] build/browser.elf -> ::APPS/browser.elf"

    # mcopy без вопросов: -D o = при конфликте имён перезаписывать, </dev/null = не ждать ввода (ошибка видна, скрипт идёт дальше)
    # timeout 60: если mtools повиснет, увидим на каком файле, а не вечное ожидание
    mc()  { echo "    ... mcopy $*"; timeout 60 mcopy -D o -o -i "$DATA_FAT" "$@" </dev/null || echo "[!] mcopy не смог скопировать (код $?): $*"; }
    mdd() { timeout 30 mmd -i "$DATA_FAT" "$@" </dev/null >/dev/null 2>&1 || true; }

    if [ "$MUSL_OK" = "1" ]; then
        mcopy -i "$DATA_FAT" build/musltest.elf ::APPS/musltest.elf
        echo "[OK] build/musltest.elf -> ::APPS/musltest.elf"
    fi

    if [ "$DYN_OK" = "1" ]; then
        mc build/musltest_dyn.elf ::APPS/musltest_dyn.elf
        echo "[OK] build/musltest_dyn.elf -> ::APPS/musltest_dyn.elf"
        mdd ::LIB
        mc "$LD_SO" ::LIB/ld-musl-x86_64.so.1
        echo "[OK] ld-musl-x86_64.so.1 -> ::LIB/  (ядро при загрузке копирует в /lib)"
    fi

    if [ "$ZLIB_OK" = "1" ]; then
        mc build/zlibtest.elf ::APPS/zlibtest.elf
        echo "[OK] build/zlibtest.elf -> ::APPS/zlibtest.elf"
    fi
    if [ "$ZLIB_DYN_OK" = "1" ]; then
        mc build/zlibtest_dyn.elf ::APPS/zlibtest_dyn.elf
        mdd ::LIB
        mc "$ZLIB_OUT/lib/libz.so.1" ::LIB/libz.so.1
        echo "[OK] zlibtest_dyn.elf -> ::APPS/, libz.so.1 -> ::LIB/"
    fi
    for e in pngtest pngtest_dyn; do
        if [ -f "build/$e.elf" ]; then mc "build/$e.elf" "::APPS/$e.elf"; fi
    done
    if [ -f build/pngtest_dyn.elf ]; then
        mdd ::LIB
        mc "$PNG_OUT/lib/libpng16.so.16" ::LIB/libpng16.so.16
        mc "$ZLIB_OUT/lib/libz.so.1" ::LIB/libz.so.1
    fi
    if [ "$FFI_OK" = "1" ]; then
        mc build/ffitest.elf ::APPS/ffitest.elf
        echo "[OK] build/ffitest.elf -> ::APPS/ffitest.elf"
    fi
    if [ "$FFI_DYN_OK" = "1" ]; then
        mc build/ffitest_dyn.elf ::APPS/ffitest_dyn.elf
        mdd ::LIB
        mc "$FFI_SO" "::LIB/$(basename "$FFI_SO")"
        echo "[OK] ffitest_dyn.elf -> ::APPS/, $(basename "$FFI_SO") -> ::LIB/"
    fi
    if [ "$FT_OK" = "1" ]; then
        mc build/freetypetest.elf ::APPS/freetypetest.elf
        echo "[OK] build/freetypetest.elf -> ::APPS/freetypetest.elf"
    fi
    if [ "$FT_DYN" = "1" ]; then
        mdd ::LIB
        mc "$FT_OUT/lib/libfreetype.so.6" ::LIB/libfreetype.so.6
        echo "[OK] libfreetype.so.6 -> ::LIB/  (calc, My Computer, Settings, TextDemo используют её)"
    fi
    if [ "$FT_DYN_OK" = "1" ]; then
        mc build/freetypetest_dyn.elf ::APPS/freetypetest_dyn.elf
        echo "[OK] build/freetypetest_dyn.elf -> ::APPS/freetypetest_dyn.elf"
    fi
    if [ "$FT_DEMO_OK" = "1" ]; then
        mc build/textdemo.elf ::APPS/textdemo.elf
        echo "[OK] build/textdemo.elf -> ::APPS/textdemo.elf"
    fi
    # шрифты: ::UI/ копируется ядром в /UI (только если файла там ещё нет). ./build_freetype.sh кладёт DejaVu в Resources/freetype/fonts/
    if ls Resources/freetype/fonts/*.ttf >/dev/null 2>&1; then
        mdd ::UI
        for ttf in Resources/freetype/fonts/*.ttf; do
            mc "$ttf" "::UI/$(basename "$ttf")"
            echo "[OK] $(basename "$ttf") -> ::UI/  (ядро при загрузке копирует в /UI)"
        done
    elif [ "$FT_OK$FT_DEMO_OK" != "00" ]; then
        echo "[!] нет шрифтов в Resources/freetype/fonts/ - FreeTypeTest/TextDemo не найдут шрифт (запусти ./build_freetype.sh)"
    fi
    # SDK для FPC: заголовки и crt*.o (сами .so уже лежат в ::LIB)
    mdd ::SDK; mdd ::SDK/include; mdd ::SDK/lib
    for d in musl zlib libpng freetype libffi; do
        if [ -d "Resources/$d/out/include" ]; then mc -s Resources/$d/out/include/* ::SDK/include/; fi
    done
    if ls KernelOther/*.h >/dev/null 2>&1; then mc KernelOther/*.h ::SDK/include/; fi
    for o in crt1.o crti.o crtn.o; do mc "$MUSL_OUT/lib/$o" ::SDK/lib/$o; done
    echo "[OK] SDK для FPC -> ::SDK/"
else
    echo "[!] mtools нет — pacman -S mingw-w64-ucrt-x86_64-mtools"
fi

echo "[+] build/kernel.bin  build/bootloader.efi  build/esp.img  build/data.img  build/calc.elf  build/syslogs.elf  build/browser.elf"
# Образ для реальной флешки (MBR: FAT32 + раздел FHFS). Отключить: BUILD_USB_IMG=0 ./Compile.sh
if [ "${BUILD_USB_IMG:-1}" = "1" ] && [ -f make_usb_image.sh ] && command -v mformat >/dev/null; then
    echo "[*] build/usb.img (для флешки)..."
    QUIET=1 bash ./make_usb_image.sh | tail -n 3
fi

# Образ BIOS+UEFI (MBR-загрузчик stage1/stage2 + FAT32 + FHFS). Отключить: BUILD_BIOS_IMG=0 ./Compile.sh
if [ "${BUILD_BIOS_IMG:-1}" = "1" ] && [ -f build_bios.sh ] && [ -f make_bios_image.sh ] && [ -f BIOS/stage1.S ] && command -v mformat >/dev/null; then
    echo "[*] build/usb_bios.img (BIOS + UEFI)..."
    if bash ./build_bios.sh >/dev/null && QUIET=1 bash ./make_bios_image.sh | tail -n 3; then :; else
        echo "[!] usb_bios.img не собран (см. build_bios.sh) - не критично"
    fi
fi

echo "=== Готово ==="
