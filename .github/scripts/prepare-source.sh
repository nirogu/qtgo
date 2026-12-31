#!/usr/bin/env bash
set -euo pipefail

version=$(sed -n 's/^project(QtGo VERSION \([^ ]*\) .*/\1/p' CMakeLists.txt)
[[ "$version" =~ ^[0-9]+\.[0-9]+(\.[0-9]+)?$ ]]
mkdir -p dist
archive="dist/qtgo-$version.tar.gz"
git archive --prefix="qtgo-$version/" -o "$archive" HEAD
digest=$(sha256sum "$archive")
sed -e "s/@VERSION@/$version/g" -e "s/@SHA256@/${digest%% *}/g" \
  packaging/arch/PKGBUILD.in > dist/PKGBUILD
