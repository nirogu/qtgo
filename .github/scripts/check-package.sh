#!/usr/bin/env bash
set -euo pipefail

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
stage="$work/stage"
build="$work/build"

# Exercise the standalone downloader without contacting either server.
cat > "$work/download.cmake" <<'EOF'
cmake_minimum_required(VERSION 3.20)
include(packaging/Download.cmake)
file(SHA256 "${work}/expected" digest)
download_verified("${work}/archive" "${digest}" "file://${work}/primary" "file://${work}/mirror")
EOF
printf 'verified archive' > "$work/expected"
printf 'corrupt archive' > "$work/primary"
if cmake -Dwork="$work" -P "$work/download.cmake" > "$work/download.log" 2>&1; then
    echo "Accepted an archive with the wrong checksum" >&2
    exit 1
fi
grep -q 'SHA-256 mismatch' "$work/download.log"
grep -q 'mirror (attempt 2/2)' "$work/download.log"
test ! -e "$work/archive"
test ! -e "$work/archive.part"
mv "$work/primary" "$work/archive"
cp "$work/expected" "$work/mirror"
cmake -Dwork="$work" -P "$work/download.cmake"
cmp "$work/expected" "$work/archive"

cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=OFF
cmake --build "$build" -j2
DESTDIR="$stage" cmake --install "$build"

# Check the installed files, including the desktop entry referenced by AppStream.
share="$stage/usr/share"
test -x "$stage/usr/bin/qtgo"
cmp "$build/qtgo" "$stage/usr/bin/qtgo"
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
cmake --install "$build" --prefix "$prefix"
DESTDIR="$stage" cmake --install "$build" --prefix "$prefix"
if cmake --build "$build" --target uninstall > "$work/uninstall.log" 2>&1; then
    echo "Uninstall accepted a staged installation" >&2
    exit 1
fi
grep -q 'requires a local installation' "$work/uninstall.log"
test -x "$prefix/bin/qtgo"
test -x "$stage$prefix/bin/qtgo"

# Preserve filename bytes and reject ambiguous list separators.
prefix="$work/niño"$'\xff'
cmake --install "$build" --prefix "$prefix"
test -x "$prefix/bin/qtgo"
if cmake --install "$build" --prefix "$work/bad;dir" > "$work/install.log" 2>&1; then
    echo "Install accepted a semicolon in the prefix" >&2
    exit 1
fi
grep -q 'Unsupported character' "$work/install.log"
if DESTDIR="$stage\\nested" cmake --install "$build" > "$work/install.log" 2>&1; then
    echo "Install accepted a backslash in DESTDIR" >&2
    exit 1
fi
test ! -e "$stage/nested"
cmake --build "$build" --target uninstall
test -z "$(find "$prefix" ! -type d -print -quit)"
