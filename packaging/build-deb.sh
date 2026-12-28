#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
VERSION="${VERSION:-1.0.0}"
ARCH="$(dpkg --print-architecture)"
ROOT="$(pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
STAGE="$WORK/stage"

make clean
make
make install DESTDIR="$STAGE" PREFIX=/usr
strip "$STAGE/usr/bin/QSWM"
mv "$STAGE/usr/share/doc/qswm/LICENSE" "$STAGE/usr/share/doc/qswm/copyright"

mkdir -p "$WORK/debian" "$STAGE/DEBIAN" "$ROOT/dist"
printf 'Source: qswm\n\nPackage: qswm\nArchitecture: any\n' > "$WORK/debian/control"
DEPS="$(cd "$WORK" && dpkg-shlibdeps -O stage/usr/bin/QSWM | sed -n 's/^shlibs:Depends=//p')"

cat > "$STAGE/DEBIAN/control" <<CTL
Package: qswm
Version: $VERSION
Architecture: $ARCH
Maintainer: QSBSD <quardinimus@gmail.com>
Homepage: https://github.com/QSBSD/QSWM
Depends: $DEPS
Recommends: suckless-tools
Section: x11
Priority: optional
Description: Minimalist window manager for Xorg
CTL

chmod -R u=rwX,go=rX "$STAGE"
dpkg-deb --root-owner-group --build "$STAGE" "$ROOT/dist/qswm_${VERSION}_${ARCH}.deb"
cp "$STAGE/usr/bin/QSWM" "$ROOT/dist/QSWM-linux-$ARCH"
