#!/usr/bin/env bash
set -euo pipefail

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
stage="$work/stage"
mkdir "$work/src"

./scripts/create-source-archive.sh
(
    cd arch
    source ./PKGBUILD
    printf '%s  %s\n' "${sha256sums[0]}" "${source[0]}" | sha256sum --check --strict
)
tar -xf arch/qtgo.tar -C "$work/src"
cd "$work/src"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr -DQTGO_REQUIRE_GNUGO=ON
cmake --build build -j2
ctest --test-dir build --output-on-failure
DESTDIR="$stage" cmake --install build

# Check the installed files, including the desktop entry referenced by AppStream.
share="$stage/usr/share"
test -x "$stage/usr/bin/qtgo"
cmp build/qtgo "$stage/usr/bin/qtgo"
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

# Staging must invalidate a previous local manifest without touching either tree.
prefix="$work/local"
cmake --install build --prefix "$prefix"
DESTDIR="$stage" cmake --install build --prefix "$prefix"
if cmake --build build --target uninstall > "$work/uninstall.log" 2>&1; then
    echo "Uninstall accepted a staged installation" >&2
    exit 1
fi
grep -q 'requires a local installation' "$work/uninstall.log"
test -x "$prefix/bin/qtgo"
test -x "$stage$prefix/bin/qtgo"

# Preserve filename bytes and reject ambiguous list separators.
prefix="$work/niño"$'\xff'
cmake --install build --prefix "$prefix"
test -x "$prefix/bin/qtgo"
if cmake --install build --prefix "$work/bad;dir" > "$work/install.log" 2>&1; then
    echo "Install accepted a semicolon in the prefix" >&2
    exit 1
fi
grep -q 'Unsupported character' "$work/install.log"
if DESTDIR="$stage\\nested" cmake --install build > "$work/install.log" 2>&1; then
    echo "Install accepted a backslash in DESTDIR" >&2
    exit 1
fi
test ! -e "$stage/nested"
cmake --build build --target uninstall
test -z "$(find "$prefix" ! -type d -print -quit)"
