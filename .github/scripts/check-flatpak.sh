#!/usr/bin/env bash
set -euo pipefail

id=io.github.nirogu.qtgo
flathub=https://dl.flathub.org/repo/flathub.flatpakrepo
archive=${1:?Provide a QtGo source archive}
src=$(basename "$archive" .tar.gz)
version=${src#qtgo-}
tar -xzf "$archive"
flatpak remote-add --user --if-not-exists flathub "$flathub"
flatpak-builder --user --install-deps-from=flathub --repo=repo \
  app "$src/packaging/flatpak/$id.yml"
test -s "app/files/share/icons/hicolor/scalable/apps/$id.svg"
grep -F "$id.desktop" "app/files/share/metainfo/$id.metainfo.xml"
grep -Fx "Icon=$id" "app/files/share/applications/$id.desktop"

cp .flatpak-builder/downloads/*/gnugo-*.tar.gz packages/
bundle="packages/$src-x86_64.flatpak"
flatpak build-bundle --runtime-repo="$flathub" repo "$bundle" "$id"
flatpak install --user -y "$bundle"
flatpak run --command=gnugo "$id" --version
data="$HOME/.var/app/$id/data"
(
  cd "$data"
  bash "$OLDPWD/.github/scripts/smoke-test.sh" "$version" flatpak run --cwd=/var/data "$id"
)
flatpak uninstall --user -y "$id"
