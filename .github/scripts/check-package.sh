#!/usr/bin/env bash
set -euo pipefail

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
stage="$work/stage"
mkdir "$work/src"

make dist
(
    cd arch
    source ./PKGBUILD
    printf '%s  %s\n' "${sha256sums[0]}" "${source[0]}" | sha256sum --check --strict
)
tar -xf arch/qtgo.tar -C "$work/src"
cd "$work/src"
make -j2 WERROR=0 check
make WERROR=0 DESTDIR="$stage" PREFIX=/usr install

# Check the installed files, including the desktop entry referenced by AppStream.
share="$stage/usr/share"
test -x "$stage/usr/bin/qtgo"
cmp qtgo "$stage/usr/bin/qtgo"
cmp LICENSE "$share/licenses/qtgo/LICENSE"
desktop-file-validate "$share/applications/qtgo.desktop"
rsvg-convert "$share/icons/hicolor/scalable/apps/qtgo.svg" > "$work/icon.png"
test -s "$share/metainfo/io.github.nirogu.qtgo.metainfo.xml"
appstreamcli validate-tree --no-net "$stage"
groff -man -ww -Tutf8 -P-cbu "$share/man/man6/qtgo.6" > "$work/manual" 2> "$work/warnings" || {
    cat "$work/warnings" >&2
    exit 1
}
if [[ -s "$work/warnings" ]]; then
    cat "$work/warnings" >&2
    exit 1
fi
grep -q 'QTGO(6)' "$work/manual"

make DESTDIR="$stage" PREFIX=/usr uninstall
find "$stage" ! -type d -print > "$work/leftovers"
if [[ -s "$work/leftovers" ]]; then
    echo "Files left after uninstall:" >&2
    cat "$work/leftovers" >&2
    exit 1
fi
