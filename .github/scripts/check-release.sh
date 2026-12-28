#!/usr/bin/env bash
set -euo pipefail

tag=${1:?Provide a release tag such as v1.2}
[[ "$tag" =~ ^v[0-9]+\.[0-9]+(\.[0-9]+)?$ ]]
name="qtgo-$tag-linux-x86_64"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cmake --preset release
cmake --build --preset release -j2
mkdir "$work/$name" "$work/extracted"
cp build/release/qtgo LICENSE README.md "$work/$name/"
mkdir -p build/release/dist
(
    cd build/release/dist
    tar -czf "$name.tar.gz" -C "$work" "$name"
    sha256sum "$name.tar.gz" > "$name.tar.gz.sha256"
    sha256sum --check --strict "$name.tar.gz.sha256"
    tar -xzf "$name.tar.gz" -C "$work/extracted"
)

app="$work/extracted/$name/qtgo"
test -x "$app"
cmp build/release/qtgo "$app"
cmp LICENSE "$work/extracted/$name/LICENSE"
cmp README.md "$work/extracted/$name/README.md"
ldd -r "$app" > "$work/libraries"
if grep -E 'not found|undefined symbol' "$work/libraries"; then
    exit 1
fi

cd "$work/extracted"
export QT_QPA_PLATFORM=minimal QT_DEBUG_BACKINGSTORE=1
status=0
timeout --kill-after=2s 5s "$app" || status=$?
if [[ "$status" != 124 || ! -s output0000.png ]]; then
    echo "QtGo failed to render and stay running (timeout status $status)" >&2
    exit 1
fi
