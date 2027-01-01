#!/usr/bin/env bash
set -uox pipefail

ROOT=$(cd $(dirname $0)/.. && pwd)/../..
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/inc"
ln -s "$ROOT" "$WORK/inc/libxmz"

IOS_SDK="$(xcrun --sdk iphoneos --show-sdk-path)"
SDK="$(xcrun --sdk macosx --show-sdk-path)"
xcode_cxx="$(xcrun --sdk iphoneos --find clang++)"
# xcode_cxx="$(xcrun --sdk macosx --find clang++)"
CXX="${CXX:-$xcode_cxx}"
BASE_FLAGS=(-std=c++20 -ObjC++ -target aarch64-apple-ios -framework Foundation -framework CoreFoundation)

TESTS=(
  "test-ptr.mm|-fobjc-arc"
  "test-objcxx-ext/test-objcxx-ext.mm|-fobjc-arc"
  "test-objcxx-ext/send_msg_super.mm|-fno-objc-arc"
)

TESTS_SYNTAX=(
  "test-a.mm|-fobjc-arc"
  "webapp/main.mm|-fobjc-arc"
  "fmapp/fm.hpp|-fobjc-arc"
  "fmapp/main.mm|-fobjc-arc"
)

fail=0

for entry in "${TESTS[@]}"
do
  t="${entry%%|*}"
  arc="${entry##*|}"
  name="${t%.mm}"
  name="${name//\//_}"
  out="$WORK/$name"
  echo "=== build $t ($arc) ==="
  if ! $CXX "${BASE_FLAGS[@]}" -isysroot "$SDK" "$arc" -I"$WORK/inc" \
        "$ROOT/Tests/$t" -o "$out"; then
    echo "BUILD FAIL: $t"
    fail=1
    continue
  fi

  # ldid -M -S${ROOT}/.github/workflows/ci/ens.xml $out
  codesign -s - --entitlements ${ROOT}/.github/workflows/ci/ens.xml $out
  echo "=== run $t ==="
  rundir="$WORK/run-$name"
  mkdir -p "$rundir"
  ( cd "$rundir" && "$out" ) || { echo "RUN FAIL: $t"; fail=1; }
done

for entry in "${TESTS_SYNTAX[@]}"
do
  t="${entry%%|*}"
  arc="${entry##*|}"
  echo "=== syntax $t ($arc) ==="
  if ! $CXX "${BASE_FLAGS[@]}" -isysroot "$IOS_SDK" "$arc" -fsyntax-only \
        -I"$WORK/inc" "$ROOT/Tests/$t"; then
    echo "SYNTAX FAIL: $t"
    fail=1
  fi
done

exit $fail
