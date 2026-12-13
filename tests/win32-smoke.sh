#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
mkdir "$dir/DISKS" "$dir/PRODISKS"
cp -r roms doc bat.ram mem.rom "$dir/"
cp images/*.rd "$dir/DISKS/"
cp xhomer-win32.cfg "$dir/xhomer.cfg"
sources=""
for source in src/pro*.c; do
    [ "$source" = src/pro_serial.c ] || sources="$sources $source"
done
gcc -O2 -std=gnu89 -fcommon -DPRO -DGLOBAL=extern -DLOCAL=static -DINLINE=inline -DMM_CACHE=8 -DBUILTIN_ROMS -DRTC -DHAS_WIN32 $sources src/simh/pdp11*.c src/simh/scp.c src/term/term_generic.c src/term/term_win32.c -lm -o "$dir/smoke"
(cd "$dir"; timeout 25 ./smoke)
for file in pros menu game; do test -s "$dir/$file.ppm"; done
if [ -n "${1:-}" ]; then cp "$dir"/*.ppm "$1/"; fi
