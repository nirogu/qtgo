#!/usr/bin/env bash
set -euo pipefail

version=$1
shift
[[ $("$@" --version) == "QtGo $version" ]]
export QT_QPA_PLATFORM=minimal QT_DEBUG_BACKINGSTORE=1
status=0
timeout --kill-after=2s 5s "$@" || status=$?
if [[ "$status" != 124 || ! -s output0000.png ]]; then
  echo "QtGo failed to render and stay running (timeout status $status)" >&2
  exit 1
fi
