#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
VERSION="${VERSION:-1.0.0}"
ROOT="$(pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
STAGE="$WORK/stage"

gmake clean
gmake
gmake install DESTDIR="$STAGE" PREFIX=/usr/local
strip "$STAGE/usr/local/bin/QSWM"

dep() {
    printf '  %s: {origin: "%s", version: "%s"}\n' "$1" "x11/$1" "$(pkg query %v "$1")"
}

{
    cat <<MAN
name: qswm
version: "$VERSION"
origin: x11-wm/qswm
comment: "Minimalist window manager for Xorg"
desc: "Minimalist window manager for Xorg"
maintainer: "quardinimus@gmail.com"
www: "https://github.com/QSBSD/QSWM"
prefix: /usr/local
licenselogic: single
licenses: [BSD2CLAUSE]
deps: {
MAN
    dep libxcb
    dep xcb-util-keysyms
    dep xcb-util-cursor
    echo '}'
} > "$WORK/+MANIFEST"

cat > "$WORK/plist" <<PL
bin/QSWM
share/xsessions/qswm.desktop
share/doc/qswm/LICENSE
PL

mkdir -p "$ROOT/dist"
pkg create -M "$WORK/+MANIFEST" -p "$WORK/plist" -r "$STAGE" -o "$ROOT/dist"
cp "$STAGE/usr/local/bin/QSWM" "$ROOT/dist/QSWM-freebsd-$(uname -p)"
