#!/usr/bin/env bash
set -euo pipefail
source /etc/os-release
[[ ! -e /usr/bin/qtgo ]]
archive=${1:?Provide a QtGo source archive}
src=$(basename "$archive" .tar.gz)
version=${src#qtgo-}

case "$ID" in
  arch)
    pacman -Syu --noconfirm --needed cmake ninja qt6-base qt6-multimedia ttf-dejavu
    printf '\n[options]\nNoExtract = !usr/share/man/man6/qtgo.6.gz\n' >> /etc/pacman.conf
    useradd --create-home builder
    work=$(mktemp -d)
    cp dist/PKGBUILD "$archive" "$work/"
    chown builder "$work"
    (cd "$work" && runuser -u builder -- makepkg --cleanbuild --nosign)
    pkg="packages/qtgo-$version-1-x86_64.pkg.tar.zst"
    cp "$work/${pkg##*/}" "$pkg"
    [[ $(pacman -Qp "$pkg") == "qtgo $version-1" ]]
    bsdtar -xOf "$pkg" .PKGINFO > metadata
    grep -Fxq 'arch = x86_64' metadata
    grep -Fxq 'license = ISC' metadata
    grep -Fxq 'depend = qt6-base' metadata
    pacman -U --noconfirm "$pkg"
    pacman -Qk qtgo
    remove=(pacman -R --noconfirm qtgo)
    ;;
  debian|ubuntu)
    apt-get update
    DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      build-essential cmake ninja-build file qt6-base-dev qt6-multimedia-dev fonts-dejavu-core
    generator=DEB
    ;;
  fedora)
    dnf install -y gcc-c++ cmake ninja-build rpm-build tar gzip qt6-qtbase-devel \
      qt6-qtmultimedia-devel dejavu-sans-fonts
    generator=RPM
    ;;
  *) exit 1 ;;
esac

tar -xzf "$archive"
if [[ "$ID" != arch ]]; then
  (
    cd "$src"
    cmake --preset release
    cmake --build --preset release -j2
    cpack --config build/release/CPackConfig.cmake -G "$generator" -B build/dist
  )
  if [[ "$generator" == DEB ]]; then
    pkg="packages/qtgo_${version}-1_${ID}${VERSION_ID}_amd64.deb"
    cp "$src/build/dist/qtgo_${version}-1_amd64.deb" "$pkg"
    [[ $(dpkg-deb -f "$pkg" Depends) == *libqt6widgets* ]]
    [[ $(dpkg-deb -f "$pkg" Recommends) == gnugo ]]
    apt-get -o 'Dpkg::Options::=--path-include=/usr/share/man/man6*' \
      install -y --no-install-recommends "./$pkg"
    remove=(apt-get remove -y qtgo)
  else
    pkg="packages/qtgo-$version-1.fc$VERSION_ID.x86_64.rpm"
    cp "$src"/build/dist/*.rpm "$pkg"
    rpm -qp --requires "$pkg" | grep 'libQt6Widgets'
    rpm -qp --recommends "$pkg" | grep -Fx gnugo
    dnf --setopt=tsflags= install -y "./$pkg"
    remove=(dnf remove -y qtgo)
  fi
fi

desktop=(/usr/share/applications/qtgo.desktop
  /usr/share/icons/hicolor/scalable/apps/qtgo.svg
  /usr/share/metainfo/io.github.nirogu.qtgo.metainfo.xml)
license=/usr/share/licenses/qtgo/LICENSE
manual=(/usr/share/man/man6/qtgo.6*)
cmp "$src/LICENSE" "$license"
for file in "${desktop[@]}"; do
  cmp "$src/desktop/${file##*/}" "$file"
done
gzip -cdf "${manual[@]}" | cmp - "$src/docs/qtgo.6"
ldd -r /usr/bin/qtgo > libraries
if grep -E 'not found|undefined symbol' libraries; then
  exit 1
fi
bash .github/scripts/smoke-test.sh "$version" /usr/bin/qtgo
"${remove[@]}"
for file in /usr/bin/qtgo "$license" "${desktop[@]}" "${manual[@]}"; do
  [[ ! -e "$file" && ! -L "$file" ]]
done
