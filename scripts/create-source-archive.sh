#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C

tar --format=gnu --mtime=@0 --owner=0 --group=0 --mode=644 -cf arch/qtgo.tar \
  CMakeLists.txt cmake/CheckInstallPaths.cmake cmake/Uninstall.cmake LICENSE docs/qtgo.6 \
  docs/MANUAL.md docs/screenshots/{new-game,score,gomoku,history}.jpg \
  assets/stone.wav src/*.cpp src/*.hpp tests/*.cpp tests/*.hpp tests/widgets/*.cpp tests/widgets/*.hpp \
  desktop/qtgo.desktop desktop/qtgo.svg desktop/qtgo.png desktop/io.github.nirogu.qtgo.metainfo.xml
