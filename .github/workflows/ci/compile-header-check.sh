#!/usr/bin/env bash
set -uo pipefail
ROOT=$(cd $(dirname $0)/.. && pwd)/../..
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/inc"
ln -s "$ROOT" "$WORK/inc/libxmz"

# platform exclusive has been excluded
HEADERS=(*.hpp)
filtered=()
for f in "${HEADERS[@]}"; do
  case "$f" in
    apple-ios-objc.hpp|_apple-ios-objc.hpp|apple-ios-ui.hpp|objcxx-ext.hpp|apple-ios-objc-tab.hpp|apple-ios-objc-page.hpp) ;;
    *) filtered+=("$f") ;;
  esac
done
HEADERS=("${filtered[@]}")

fail=0
for h in "${HEADERS[@]}"
do
  tu="$WORK/tu-$h.cpp"
  printf '#include <libxmz/%s>\nint main(){return 0;}\n' "$h" > "$tu"
  echo "=== self-contain: $h ==="
  if ! ${CXX:-c++} -std=c++20 -Wall -Wextra -fsyntax-only -I"$WORK/inc" "$tu"; then
    echo "SELF-CONTAIN FAIL: $h"
    fail=1
  fi
done
exit $fail
