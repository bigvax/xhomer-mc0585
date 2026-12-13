#!/bin/sh
# Run from a clean tree, with GCC, binutils and the X11 development files.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flags="-std=gnu89 -fcommon -DINLINE=inline -DMM_CACHE=8 -DPERF_MONITOR -DLOCAL=static -DGLOBAL=extern -DPRO -DRTC -DBUILTIN_ROMS -DHAS_X11"
for file in src/pro*.c src/simh/pdp11*.c src/simh/scp*.c src/term/term_generic.c tests/mc7004.c; do
    opt=
    if [ "$file" = src/pro_init.c ]; then file=tests/mc7004-rom.c; fi
    if [ "$file" = src/simh/scp.c ]; then opt=-Dmain=xhomer_main; fi
    gcc $flags $opt ${TEST_FLAGS:-} -c "$file" -o "$tmp/$(basename "$file").o"
done
gcc ${TEST_FLAGS:-} "$tmp"/*.o -lm -lX11 -o "$tmp/check"
"$tmp/check" "$tmp/test.rom"
