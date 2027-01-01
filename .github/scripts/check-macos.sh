#!/usr/bin/env bash
set -euo pipefail

image=${1:?Provide the QtGo disk image}
version=${image##*/}
version=${version#qtgo-}
version=${version%-macos-arm64.dmg}
scripts=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
work=$(cd "$work" && pwd -P)
disk="$work/disk"
mounted=false
app="$work/QtGo.app"
bin="$app/Contents/MacOS"
cleanup() {
  if [[ -n ${pid:-} ]]; then
    kill "$pid" 2>/dev/null || true
    wait "$pid" 2>/dev/null || true
  fi
  if [[ $mounted == true ]]; then
    hdiutil detach "$disk" || return
  fi
  rm -rf "$work"
}
trap cleanup EXIT
hdiutil attach "$image" -mountpoint "$disk" -nobrowse
mounted=true
ditto "$disk/QtGo.app" "$app"
hdiutil detach "$disk"
mounted=false
codesign --verify --deep --strict "$app"
for program in "$bin/QtGo" "$bin/gnugo"; do
  [[ $(lipo -archs "$program") == arm64 ]]
done

cd "$work"
unset QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH QT_QPA_PLATFORM DYLD_LIBRARY_PATH DYLD_FRAMEWORK_PATH
cmake -DPROGRAM="$bin/QtGo" -DVERSION="$version" \
  -DLICENSES="$app/Contents/Resources/licenses" -P "$scripts/check-standalone.cmake"
export PATH=/usr/bin:/bin
"$bin/QtGo" -- "$work/棋譜 test.sgf" &
pid=$!
for ((i=0; i<100; i++)); do
  kill -0 "$pid"
  for child in $(pgrep -P "$pid" -x gnugo || true); do
    args=$(ps -ww -p "$child" -o command= || true)
    if [[ $args == "$bin/gnugo "*' --boardsize 9 '* ]]; then
      sleep 1
      kill -0 "$pid" "$child"
      exit 0
    fi
  done
  sleep 0.1
done
echo "QtGo failed to load the SGF with the bundled engine" >&2
exit 1
