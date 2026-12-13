#!/bin/sh
set -eu
cc=${CC:-x86_64-w64-mingw32-clang}
sources=""
for source in src/pro*.c; do
    [ "$source" = src/pro_serial.c ] || sources="$sources $source"
done
"$cc" -std=gnu89 -O2 -fcommon -DPRO -DGLOBAL=extern -DLOCAL=static -DINLINE=inline -DMM_CACHE=8 -DBUILTIN_ROMS -DRTC -DHAS_WIN32 -Wno-deprecated-non-prototype -Wno-implicit-int $sources src/simh/pdp11*.c src/simh/scp.c src/term/term_generic.c src/term/term_win32.c -Wl,--no-insert-timestamp -mwindows -lgdi32 -lwinmm -o xhomer.exe

if [ "${1:-}" = --package ]; then
    dir=$(mktemp -d)
    trap 'rm -rf "$dir"' EXIT
    name=xhomer-mc0585-$(cat VERSION)-windows-x64
    root=$dir/$name
    mkdir -p "$root/DISKS" "$root/PRODISKS" "$root/roms"
    cp images/pros-2.03-games.rd "$root/DISKS/"
    cp roms/mc0585.rom "$root/roms/"
    cp xhomer-win32.cfg "$root/xhomer.cfg"
    cp xhomer.exe README-Windows.md LICENSE COPYING SIMH bat.ram mem.rom VERSION build-win.sh "$root/"
    for f in README.upstream* README.md; do cp "$f" "$root/"; done
    cp -R src doc "$root/"
    find "$root/src" -name "*.o" -delete
    (cd "$dir" && zip -qr "$name.zip" "$name")
    mv "$dir/$name.zip" .
fi
