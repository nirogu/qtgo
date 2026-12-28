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

# Read the repository's literal assignments without executing the PKGBUILD.
expect 'arch/PKGBUILD pkgver' "$version" "$(sed -n 's/^pkgver=//p' arch/PKGBUILD)"
expect 'arch/PKGBUILD pkgrel' 1 "$(sed -n 's/^pkgrel=//p' arch/PKGBUILD)"

# Skip the optional Unreleased section and compare against the preceding release.
mapfile -t headings < <(awk '/^## / && $0 != "## Unreleased" {print; if (++n == 2) exit}' CHANGELOG.md)
heading=${headings[0]:-}
date=${heading##* }
expect 'CHANGELOG.md latest heading' "## [$version] — $date" "$heading"
if [[ ! "$date" =~ ^[0-9]{4}-[0-9]{2}-[0-9]{2}$ ]] || ! date -d "$date" >/dev/null 2>&1; then
    echo "CHANGELOG.md: invalid release date '$date'" >&2
    failed=1
fi
previous=$(sed -nE 's/^## \[([0-9]+\.[0-9]+(\.[0-9]+)?)\] .*/\1/p' <<< "${headings[1]:-}")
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
expect "$xml version" "$version" "$(sed -n 's/.* version="\([^"]*\)".*/\1/p' <<< "$release")"
expect "$xml date" "$date" "$(sed -n 's/.* date="\([^"]*\)".*/\1/p' <<< "$release")"

notes=$(awk -v heading="[$version]" '
    /^## / { if (selected) exit; selected = ($2 == heading); next }
    /^\[[0-9.]+\]:/ { exit }
    selected { print }
' CHANGELOG.md)
if [[ ! "$notes" =~ [^[:space:]] ]]; then
    echo "CHANGELOG.md: missing or empty release notes for $tag" >&2
    failed=1
fi
if ((failed)); then
    exit 1
fi
printf '%s\n' "$notes"
