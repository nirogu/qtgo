#!/usr/bin/env bash
set -euo pipefail

tag=${1:?Provide a release tag such as v1.0}
if [[ ! "$tag" =~ ^v[0-9]+\.[0-9]+(\.[0-9]+)?$ ]]; then
  echo "Invalid release tag: $tag" >&2
  exit 1
fi
version=${tag#v}
failed=0

expect() {
  if [[ "$2" != "$3" ]]; then
    printf '%s: expected %s, found %s\n' "$1" "$2" "${3:-<missing>}" >&2
    failed=1
  fi
}

expect 'CMake project version' "$version" "$(sed -n 's/^project(QtGo VERSION \([^ ]*\) .*/\1/p' CMakeLists.txt)"

# Skip the optional Unreleased section and compare against the preceding release.
mapfile -t headings < <(awk '/^## / && $0 != "## Unreleased" {print; if (++n == 2) exit}' CHANGELOG.md)
heading=${headings[0]:-}
date=${heading##* }
expect 'CHANGELOG.md latest heading' "## [$version] - $date" "$heading"
if [[ ! "$date" =~ ^[0-9]{4}-[0-9]{2}-[0-9]{2}$ ]] || ! date -d "$date" >/dev/null 2>&1; then
  echo "CHANGELOG.md: invalid release date '$date'" >&2
  failed=1
fi
previous=$(sed -nE 's/^## \[([0-9]+\.[0-9]+(\.[0-9]+)?)\] .*/\1/p' <<<"${headings[1]:-}")
if [[ -z "$previous" || "$previous" == "$version" ]]; then
  echo "CHANGELOG.md: missing or invalid previous release" >&2
  failed=1
else
  expect 'CHANGELOG.md comparison link' \
    "[$version]: https://github.com/nirogu/qtgo/compare/v$previous...$tag" \
    "$(awk -v key="[$version]:" '$1 == key' CHANGELOG.md)"
fi

expect 'CITATION.cff version' "\"$version\"" "$(sed -n 's/^version: //p' CITATION.cff)"
expect 'CITATION.cff date-released' "$date" "$(sed -n 's/^date-released: //p' CITATION.cff)"

# AppStream validation runs in Packaging. Read the first one-line release here.
xml=desktop/io.github.nirogu.qtgo.metainfo.xml
release=$(awk '/^[[:space:]]*<release[[:space:]>]/ {print; exit}' "$xml")
expect "$xml version" "$version" "$(sed -n 's/.* version="\([^"]*\)".*/\1/p' <<<"$release")"
expect "$xml date" "$date" "$(sed -n 's/.* date="\([^"]*\)".*/\1/p' <<<"$release")"

notes=$(awk -v heading="[$version]" '
    /^## / { if (selected) exit; selected = ($2 == heading); next }
    /^\[[0-9.]+\]:/ { exit }
    selected { print }
' CHANGELOG.md)
if [[ ! "$notes" =~ [^[:space:]] ]]; then
  echo "CHANGELOG.md: missing or empty release notes for $tag" >&2
  failed=1
fi
manifest=packaging/flatpak/io.github.nirogu.qtgo.yml
source_url=$(awk '$1 == "url:" && /\/gnugo-.*\.tar\.gz$/ {print $2}' "$manifest")
if [[ ! "$source_url" =~ ^https://ftp\.gnu\.org/gnu/gnugo/gnugo-([0-9]+(\.[0-9]+)+)\.tar\.gz$ ]]; then
  echo "$manifest: expected one GNU Go source archive URL" >&2
  exit 1
fi
gnugo_version=${BASH_REMATCH[1]}
qt_archives=packaging/QtArchives.cmake
qt_version=$(sed -nE 's/^set\(qt_version ([0-9]+\.[0-9]+\.[0-9]+)\)$/\1/p' "$qt_archives")
if [[ -z "$qt_version" ]]; then
  echo "$qt_archives: missing Qt version" >&2
  exit 1
fi

if ((failed)); then
  exit 1
fi
cat <<EOF
$notes

### Bundled software

Windows, macOS and Flatpak include GNU Go $gnugo_version, licensed under GPLv3 or later.
[Download the GNU Go source code]($source_url) and see the build recipes for
[Flatpak](https://github.com/nirogu/qtgo/blob/$tag/$manifest) and
[Windows and macOS](https://github.com/nirogu/qtgo/blob/$tag/packaging/GnuGo.cmake).

Windows and macOS include dynamically linked Qt $qt_version libraries under LGPLv3.
[Qt source archives](https://download.qt.io/archive/qt/${qt_version%.*}/$qt_version/submodules/) and
[module list and checksums](https://github.com/nirogu/qtgo/blob/$tag/$qt_archives).
These builds lack publisher signing and Apple notarization.
EOF
