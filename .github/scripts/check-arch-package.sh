#!/usr/bin/env bash
set -euo pipefail

tag=${1:?Provide a release tag}
if pacman -Q qtgo >/dev/null 2>&1; then
    echo "Refusing to replace an existing QtGo installation" >&2
    exit 1
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
./scripts/create-source-archive.sh
cp arch/PKGBUILD arch/qtgo.tar "$work/"
chown builder "$work"
(
    cd "$work"
    runuser -u builder -- makepkg --cleanbuild --check --nosign
)

revision=$(sed -n 's/^pkgrel=//p' arch/PKGBUILD)
version="${tag#v}-$revision"
package="$work/qtgo-$version-x86_64.pkg.tar.zst"
test -s "$package"
[[ $(pacman -Qp "$package") == "qtgo $version" ]]
bsdtar -xOf "$package" .PKGINFO > "$work/metadata"
grep -Fxq 'arch = x86_64' "$work/metadata"
grep -Fxq 'license = ISC' "$work/metadata"
grep -Fxq 'depend = qt6-base' "$work/metadata"

files=(
    /usr/bin/qtgo
    /usr/share/applications/qtgo.desktop
    /usr/share/icons/hicolor/scalable/apps/qtgo.svg
    /usr/share/licenses/qtgo/LICENSE
    /usr/share/man/man6/qtgo.6.gz
    /usr/share/metainfo/io.github.nirogu.qtgo.metainfo.xml
)
pacman -Qqlp "$package" > "$work/files"
for file in "${files[@]}"; do
    grep -Fxq "$file" "$work/files"
done

pacman -U --noconfirm "$package"
pacman -Qk qtgo
test -x /usr/bin/qtgo
cmp LICENSE /usr/share/licenses/qtgo/LICENSE
cmp desktop/qtgo.desktop /usr/share/applications/qtgo.desktop
cmp desktop/qtgo.svg /usr/share/icons/hicolor/scalable/apps/qtgo.svg
cmp desktop/io.github.nirogu.qtgo.metainfo.xml /usr/share/metainfo/io.github.nirogu.qtgo.metainfo.xml
gzip -dc /usr/share/man/man6/qtgo.6.gz | cmp - docs/qtgo.6

pacman -R --noconfirm qtgo
for file in "${files[@]}"; do
    if [[ -e "$file" || -L "$file" ]]; then
        echo "Package removal left $file behind" >&2
        exit 1
    fi
done
