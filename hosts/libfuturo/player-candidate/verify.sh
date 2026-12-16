#!/bin/sh
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# Build and qualify the pinned local arm64 Player from a task-owned prefix.
# Usage: sh verify.sh [--build-only] LIBFUTURO_CHECKOUT SCRATCH_PARENT
#        sh verify.sh --observe QUALIFIED_WORK_DIRECTORY
# Each build invocation retains its own receipts and logs under SCRATCH_PARENT.
set -eu
LC_ALL=C
export LC_ALL

observe_player() {
  installed="$work/installed/DuoSpool.app"
  executable=$(/usr/libexec/PlistBuddy -c 'Print CFBundleExecutable' "$installed/Contents/Info.plist")
  binary="$installed/Contents/MacOS/$executable"
  grep -Fxq "$(shasum -a 256 "$binary")" "$work/identity.txt"
  fixture="$work/fixtures/fixtures/io-probe.pce"
  test "$(shasum -a 256 "$fixture" | cut -d ' ' -f 1)" = 6bd914fafd978d4077cef0eb0d179aa6d767f3774a7f8c1b5023a676b96d7f3b
  for path in upstream duospool sdk-build player-build core-build sdk-relocated core-prefix; do
    test ! -e "$work/$path"
  done
  for mode in tg16 pce; do
    run_dir=$(mktemp -d "$work/probe-$mode.XXXXXX")
    mkdir "$run_dir/home" "$run_dir/tmp"
    if ! launchctl asuser "$(id -u)" env -i HOME="$run_dir/home" \
      CFFIXED_USER_HOME="$run_dir/home" TMPDIR="$run_dir/tmp" \
      PATH=/usr/bin:/bin:/opt/homebrew/bin \
      python3 - "$binary" "$mode" "$fixture" "$work" >"$work/player-$mode.log" 2>&1 <<'PY'
import subprocess
import sys

binary, mode, fixture, work = sys.argv[1:]
result = subprocess.run(
    [binary, "--verify-duospool-console", mode, fixture],
    cwd=work,
    timeout=35,
)
if result.returncode != 0:
    print(f"Player process status {result.returncode}", file=sys.stderr)
sys.exit(result.returncode)
PY
    then
      cat "$work/player-$mode.log" >&2
      exit 1
    fi
    cat "$work/player-$mode.log"
    if ! awk -v mode="$mode" '
      $1 == "duospool_player_probe:" {
        count++
        for (i = 2; i <= NF; i++) {
          split($i, value, "=")
          field[value[1]] = value[2]
        }
      }
      END {
        if (count != 1 || field["mode"] != mode || field["result"] != "pass" ||
            field["rgb24_bytes"] != "184320" || field["generation"] !~ /^[1-9][0-9]*$/ ||
            field["sequence"] !~ /^[1-9][0-9]*$/ || field["complete_frames"] !~ /^[1-9][0-9]*$/)
          exit 1
        if (mode == "pce")
          exit !(field["bit"] == "1" && field["cue"] == "black" && field["nonblack_pixels"] == "0" &&
                 field["complete_frames"] + 0 >= 8)
        exit !(field["bit"] == "0" && field["cue"] == "nonblack" &&
               field["nonblack_pixels"] ~ /^[1-9][0-9]*$/)
      }
    ' "$work/player-$mode.log"; then
      echo "Missing or invalid complete-frame receipt for $mode." >&2
      exit 1
    fi
  done
  printf 'PLAYER_PROOF_RESULT pass\n'
}

if [ "$#" -eq 2 ] && [ "$1" = "--observe" ]; then
  work=$(cd "$2" && pwd -P)
  observe_player
  exit
fi
build_only=0
if [ "$#" -eq 3 ] && [ "$1" = "--build-only" ]; then
  build_only=1
  shift
fi
if [ "$#" -ne 2 ]; then
  echo "usage: sh verify.sh [--build-only] LIBFUTURO_CHECKOUT SCRATCH_PARENT" >&2
  exit 2
fi
if [ "$(uname -s)" != Darwin ] || [ "$(uname -m)" != arm64 ]; then
  echo "The Player candidate requires macOS arm64." >&2
  exit 2
fi

upstream_checkout=$(cd "$1" && pwd -P)
scratch_parent=$(cd "$2" && pwd -P)
here=$(cd "$(dirname "$0")" && pwd -P)
root=$(cd "$here/../../.." && pwd -P)
pin=2ccbab43f35119ed3d374e9c799a386bf0401d56
git -C "$upstream_checkout" cat-file -e "$pin^{commit}"
work=$(mktemp -d "$scratch_parent/libfuturo-player.XXXXXX")
printf 'PLAYER_PROOF scratch=%s\n' "$work"
mkdir "$work/tmp" "$work/upstream" "$work/duospool"
export TMPDIR="$work/tmp"

git -C "$upstream_checkout" archive --output="$work/upstream.tar" "$pin"
tar -xf "$work/upstream.tar" -C "$work/upstream"
git -C "$root" archive --output="$work/duospool.tar" HEAD
tar -xf "$work/duospool.tar" -C "$work/duospool"
rm "$work/upstream.tar" "$work/duospool.tar"
cp "$root/hosts/libfuturo/libfuturo_adapter.c" "$work/duospool/hosts/libfuturo/"
git -C "$work/upstream" apply --check "$here/sdk.patch" "$here/player.patch"
git -C "$work/upstream" apply "$here/sdk.patch" "$here/player.patch"

sdk_path=$(xcrun --sdk macosx --show-sdk-path)
clang_path=$(xcrun --find clang)
jobs=${LFP_BUILD_JOBS:-4}
(
  cd "$work/duospool"
  cmake --preset release -B "$work/core-build" -DCMAKE_OSX_ARCHITECTURES=arm64
  cmake --build "$work/core-build" --parallel "$jobs"
  cmake --install "$work/core-build" --prefix "$work/core-prefix"
  sh scripts/fixture-build --out "$work/fixtures"
  sh scripts/fixture-check --partial --root "$work/duospool" \
    --used "$work/fixtures/fixtures-authored.used"
) >"$work/duospool-build.log" 2>&1

cmake -S "$work/upstream" -B "$work/sdk-build" \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER="$clang_path" \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_SYSROOT="$sdk_path" \
  -DLIBFUTURO_ENABLE_MUHTARI=ON -DLIBFUTURO_MUHTARI_API_REVISION=7 \
  -DLIBFUTURO_ENABLE_GABBABOY=ON -DLIBFUTURO_ENABLE_DUOSPOOL=ON \
  -DDUOSPOOL_PREFIX="$work/core-prefix" \
  -DDUOSPOOL_ADAPTER_SOURCE="$work/duospool/hosts/libfuturo/libfuturo_adapter.c" \
  >"$work/sdk-build.log" 2>&1
cmake --build "$work/sdk-build" --target libfuturo --parallel "$jobs" >>"$work/sdk-build.log" 2>&1
cmake --install "$work/sdk-build" --prefix "$work/sdk-stage" >>"$work/sdk-build.log" 2>&1
mv "$work/sdk-stage" "$work/sdk-relocated"
mv "$work/core-prefix" "$work/core-prefix-withheld"
if grep -R -n -F "$work/" "$work/sdk-relocated/lib/cmake" >"$work/sdk-path-leaks.txt"; then
  echo "Installed SDK metadata contains a task source or build path." >&2
  cat "$work/sdk-path-leaks.txt" >&2
  exit 1
fi

cmake -S "$work/upstream/src/macos-host" -B "$work/player-build" \
  -DLF_MACOS_HOST_INSTALL_PREFIX="$work/sdk-relocated" \
  -DCMAKE_PREFIX_PATH="$work/sdk-relocated" \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER="$clang_path" \
  -DCMAKE_OBJC_COMPILER="$clang_path" \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_SYSROOT="$sdk_path" \
  -DCMAKE_EXE_LINKER_FLAGS="-Wl,-map,player-link.map" \
  -DLF_HOST_DUAL_PROFILE=ON -DLF_HOST_DUOSPOOL_CANDIDATE=ON \
  -DLF_HOST_BUILD_REVISION=2ccbab4-duospool -DBUILD_TESTING=OFF \
  >"$work/player-build.log" 2>&1
# The named binary target excludes upstream's explicit product signing target.
cmake --build "$work/player-build" --target libfuturo_player --parallel "$jobs" \
  >>"$work/player-build.log" 2>&1
cp "$work/player-build/player-link.map" "$work/player-link.map"

bundle="$work/player-build/libfuturo_player.app"
test -d "$bundle"
mkdir "$work/installed"
installed="$work/installed/DuoSpool.app"
ditto "$bundle" "$installed"
executable=$(/usr/libexec/PlistBuddy -c 'Print CFBundleExecutable' "$installed/Contents/Info.plist")
binary="$installed/Contents/MacOS/$executable"
test "$(lipo -archs "$binary")" = arm64
cmp "$bundle/Contents/MacOS/$executable" "$binary"
otool -L "$binary" >"$work/runtime-dependencies.txt"
awk 'NR > 1 && $1 !~ /^\/System\/Library\// && $1 !~ /^\/usr\/lib\// { bad = 1 } END { exit bad }' \
  "$work/runtime-dependencies.txt"
otool -l "$binary" >"$work/runtime-load-commands.txt"
if grep -q 'cmd LC_RPATH' "$work/runtime-load-commands.txt"; then
  echo "The relocated Player has an unexpected runtime search path." >&2
  exit 1
fi
grep -q 'libduospool.a(' "$work/player-link.map"
grep -q 'liblibfuturo.a(' "$work/player-link.map"
sed -n '/^# Object files:/,/^# Sections:/p' "$work/player-link.map" |
  awk -F/ '/\.a\(/ { sub(/\(.*/, "", $NF); print $NF }' |
  sort -u >"$work/linked-archives.txt"
notices="$installed/Contents/Resources/Notices"
sdk_notices="$work/sdk-relocated/share/licenses"
cmp "$sdk_notices/libfuturo/LICENSE" "$notices/LibFuturo/LICENSE"
cmp "$sdk_notices/duospool/LICENSE-MIT" "$notices/DuoSpool/LICENSE-MIT"
cmp "$sdk_notices/duospool/LICENSE-APACHE" "$notices/DuoSpool/LICENSE-APACHE"
if grep -Fxq libmuhtari.a "$work/linked-archives.txt"; then
  cmp "$sdk_notices/muhtari/LICENSE" "$notices/Muhtari/LICENSE"
  cmp "$sdk_notices/muhtari/THIRD-PARTY-NOTICES.md" "$notices/Muhtari/THIRD-PARTY-NOTICES.md"
  cmp "$work/upstream/src/macos-host/MUHTARI-PALETTE-NOTICES.md" "$notices/MUHTARI-PALETTE-NOTICES.md"
fi
if grep -Fxq libgabbaboy_core.a "$work/linked-archives.txt"; then
  cmp "$sdk_notices/gabbaboy/LICENSE" "$notices/GabbaBoy/LICENSE"
  cmp "$sdk_notices/gabbaboy/THIRD_PARTY_NOTICES.md" "$notices/GabbaBoy/THIRD_PARTY_NOTICES.md"
fi
if grep -Fxq libnesturbator.a "$work/linked-archives.txt"; then
  cmp "$sdk_notices/nesturbator/LICENSE" "$notices/Nesturbator/LICENSE"
  cmp "$sdk_notices/nesturbator/THIRD-PARTY-NOTICES.md" "$notices/Nesturbator/THIRD-PARTY-NOTICES.md"
fi
(cd "$installed/Contents/Resources" && find Notices -type f -print | sort) >"$work/bundle-notices.txt"
{
  printf 'libfuturo_source=%s\nduospool_source=%s\n' "$pin" "$(git -C "$root" rev-parse HEAD)"
  printf 'bundle_identifier=%s\nbundle_executable=%s\n' \
    "$(/usr/libexec/PlistBuddy -c 'Print CFBundleIdentifier' "$installed/Contents/Info.plist")" \
    "$executable"
  sw_vers
  "$clang_path" --version
  shasum -a 256 "$here/sdk.patch" "$here/player.patch" \
    "$work/duospool/hosts/libfuturo/libfuturo_adapter.c" \
    "$work/sdk-relocated"/lib/*.a "$binary"
} >"$work/identity.txt"

for path in upstream duospool sdk-build player-build core-build sdk-relocated; do
  mv "$work/$path" "$work/$path-withheld"
  test ! -e "$work/$path"
done

if [ "$build_only" -eq 0 ]; then
  observe_player
fi
