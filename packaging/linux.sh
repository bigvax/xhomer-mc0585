#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
v=$(cat VERSION)
name=xhomer-mc0585
base=$name-$v-linux-x86_64
mkdir -p dist
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
root=$tmp/$base
pkg=$tmp/pkg
app=$root/lib
mkdir -p "$app/roms" "$app/DISKS" "$app/doc" "$pkg/usr/bin" "$pkg/usr/lib" "$pkg/usr/share/applications" "$pkg/usr/share/doc" "$pkg/DEBIAN"
make -j4 USE_CURSES=N USE_SDL=N
cp packaging/$name "$root/"
cp xhomer xhomer.cfg bat.ram mem.rom "$app/"
cp roms/mc0585.rom "$app/roms/"
cp images/pros-2.03-games.rd "$app/DISKS/"
cp doc/mc7004-keymap.ppm "$app/doc/"
cp -R README* doc LICENSE COPYING SIMH VERSION "$root/"
tar -C "$tmp" -czf "dist/$base.tar.gz" "$base"
mv "$app" "$pkg/usr/lib/$name"
mv "$root/$name" "$pkg/usr/bin/"
mv "$root" "$pkg/usr/share/doc/$name"
cp packaging/*.desktop "$pkg/usr/share/applications/"
cat > "$pkg/DEBIAN/control" <<META
Package: $name
Version: $v-1
Section: otherosfs
Priority: optional
Architecture: amd64
Maintainer: bigvax <284112+bigvax@users.noreply.github.com>
Installed-Size: $(du -sk "$pkg/usr" | cut -f1)
Depends: libc6 (>= 2.34), libx11-6, util-linux, coreutils
Homepage: https://github.com/bigvax/xhomer-mc0585
Description: Xhomer emulator for Elektronika MC 0585
 X11 build with MC 7004 keyboard support, Russian menus and PROS 2.03.
META
(cd "$pkg"; find usr -type f -print0 | sort -z | xargs -0 md5sum > DEBIAN/md5sums)
dpkg-deb --root-owner-group --build "$pkg" dist/
