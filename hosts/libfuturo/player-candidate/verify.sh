#!/bin/sh
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# Build and qualify the pinned local arm64 Player from a task-owned prefix.
# Usage: sh verify.sh [--acceptance] [--build-only] LIBFUTURO_CHECKOUT SCRATCH_PARENT
#        sh verify.sh [--acceptance] --observe QUALIFIED_WORK_DIRECTORY
# Each build invocation retains its own receipts and logs under SCRATCH_PARENT.
set -eu
LC_ALL=C
export LC_ALL

run_installed_player() {
  proof_directory=$(mktemp -d "$work/$1.XXXXXX") || return
  shift
  mkdir "$proof_directory/home" "$proof_directory/tmp" || return
  launchctl asuser "$(id -u)" env -i HOME="$proof_directory/home" \
    CFFIXED_USER_HOME="$proof_directory/home" TMPDIR="$proof_directory/tmp" \
    PATH=/usr/bin:/bin:/opt/homebrew/bin \
    python3 - "$work" "$binary" "$@" <<'PY'
import subprocess
import sys

work, binary, *arguments = sys.argv[1:]
result = subprocess.run([binary, *arguments], cwd=work, timeout=35)
if result.returncode != 0:
    print(f"Player process status {result.returncode}", file=sys.stderr)
sys.exit(result.returncode)
PY
}

observe_acceptance() {
  fixture="$work/fixtures/fixtures/consumer-io.pce"
  test "$(shasum -a 256 "$fixture" | cut -d ' ' -f 1)" = 76abddfa1fef24c07df054c846b931eeccd2d71c65bb76f2e56e951c83fe69bb
  malformed="$work/malformed.pce"
  test "$(wc -c < "$malformed" | tr -d ' ')" = 29
  test "$(shasum -a 256 "$malformed" | cut -d ' ' -f 1)" = d5e1afc439d3fe64f1e7a62a378b19fca86bc2c83c9a653b723149eaabcfa839
  for mode in tg16 pce; do
    for run in initial reopen; do
      receipt="$work/acceptance-$mode-$run.log"
      if ! run_installed_player "acceptance-$mode-$run" \
        --verify-duospool-acceptance "$mode" "$fixture" "$malformed" >"$receipt" 2>&1; then
        cat "$receipt" >&2
        exit 1
      fi
      cat "$receipt"
      if ! awk -v mode="$mode" '
        $1 == "duospool_player_acceptance:" {
          count++
          for (i = 2; i <= NF; i++) {
            if (split($i, value, "=") != 2 || value[1] in field) bad = 1
            field[value[1]] = value[2]
          }
        }
        $1 == "duospool_audio_acceptance_v1" {
          audioCount++
          for (i = 2; i <= NF; i++) {
            if (split($i, value, "=") != 2 || value[1] in audio) bad = 1
            audio[value[1]] = value[2]
          }
        }
        function uint(value) { return value ~ /^[0-9]+$/ }
        function q15(value) { return value ~ /^-?[0-9]+$/ && value + 0 >= -32768 && value + 0 <= 32767 }
        END {
          cueCount = split(field["sequences"], sequence, ",")
          ordered = cueCount == 7 && uint(sequence[1]) && sequence[1] + 0 > 0
          for (i = 2; i <= cueCount; i++)
            ordered = ordered && uint(sequence[i]) && sequence[i] + 0 > sequence[i - 1] + 0
          exit !(bad != 1 && count == 1 && field["mode"] == mode && field["result"] == "pass" &&
                 field["input"] == "press-release" && field["reset"] == "fresh" &&
                 field["cancel"] == "advancing" && field["refusal"] == "advancing" &&
                 field["late_error"] == "shown" && field["retry"] == "fresh" &&
                 field["close"] == "drained" && field["pcm"] == "stereo-played" &&
                 field["width"] == "256" && field["height"] == "240" && field["rgb24_bytes"] == "184320" &&
                 field["cues"] == "neutral,I,released,II,released,right,released" && ordered &&
                 uint(field["complete_frames"]) && field["complete_frames"] + 0 >= cueCount &&
                 uint(field["initial_generation"]) && field["initial_generation"] + 0 > 0 &&
                 uint(field["reset_generation"]) &&
                 field["reset_generation"] + 0 > field["initial_generation"] + 0 &&
                 uint(field["retry_generation"]) &&
                 field["retry_generation"] + 0 > field["reset_generation"] + 0 &&
                 uint(field["cancel_before"]) && uint(field["cancel_after"]) &&
                 field["cancel_after"] + 0 > field["cancel_before"] + 0 &&
                 uint(field["refusal_before"]) && uint(field["refusal_after"]) &&
                 field["refusal_before"] + 0 >= field["cancel_after"] + 0 &&
                 field["refusal_after"] + 0 > field["refusal_before"] + 0 &&
                 audioCount == 1 && audio["rate_hz"] == "48000" && audio["channels"] == "2" &&
                 audio["played_back"] == "1" && uint(audio["frames"]) && audio["frames"] + 0 > 1 &&
                 uint(audio["samples"]) && audio["samples"] + 0 == 2 * audio["frames"] &&
                 uint(audio["left_positive"]) && uint(audio["right_positive"]) &&
                 audio["left_positive"] + 0 > 0 && audio["right_positive"] + 0 > 0 &&
                 audio["left_positive"] + 0 <= audio["frames"] + 0 &&
                 audio["right_positive"] + 0 <= audio["frames"] + 0 &&
                 audio["left_variation"] == "1" && audio["right_variation"] == "1" &&
                 q15(audio["left_min_q15"]) && q15(audio["left_max_q15"]) &&
                 q15(audio["right_min_q15"]) && q15(audio["right_max_q15"]) &&
                 audio["left_max_q15"] + 0 > 0 && audio["right_max_q15"] + 0 > 0 &&
                 audio["left_min_q15"] + 0 < audio["left_max_q15"] + 0 &&
                 audio["right_min_q15"] + 0 < audio["right_max_q15"] + 0)
        }
      ' "$receipt"; then
        echo "Missing or invalid $mode $run lifecycle receipt." >&2
        exit 1
      fi
    done
  done
  printf 'PLAYER_ACCEPTANCE_RESULT pass\n'
}

observe_player() {
  installed="$work/installed/DuoSpool.app"
  executable=$(/usr/libexec/PlistBuddy -c 'Print CFBundleExecutable' "$installed/Contents/Info.plist")
  binary="$installed/Contents/MacOS/$executable"
  grep -Fxq "$(shasum -a 256 "$binary")" "$work/identity.txt"
  if [ "$acceptance" -eq 1 ]; then
    grep -Fxq 'duospool_acceptance=1' "$work/identity.txt"
  fi
  fixture="$work/fixtures/fixtures/io-probe.pce"
  test "$(shasum -a 256 "$fixture" | cut -d ' ' -f 1)" = 6bd914fafd978d4077cef0eb0d179aa6d767f3774a7f8c1b5023a676b96d7f3b
  for path in upstream duospool sdk-build player-build core-build sdk-relocated core-prefix; do
    test ! -e "$work/$path"
  done
  for mode in tg16 pce; do
    if ! run_installed_player "probe-$mode" --verify-duospool-console "$mode" "$fixture" \
      >"$work/player-$mode.log" 2>&1; then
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
  if grep -Fxq 'duospool_acceptance=1' "$work/identity.txt"; then
    observe_acceptance
  fi
}

acceptance=0
if [ "$#" -gt 0 ] && [ "$1" = "--acceptance" ]; then
  acceptance=1
  shift
fi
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
  echo "usage: sh verify.sh [--acceptance] [--build-only] LIBFUTURO_CHECKOUT SCRATCH_PARENT" >&2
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
if [ "$acceptance" -eq 1 ]; then
  git -C "$work/upstream" apply --check "$here/acceptance.patch"
  git -C "$work/upstream" apply "$here/acceptance.patch"
  printf 'DuoSpool malformed HuCard v1\n' >"$work/malformed.pce"
fi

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
  if [ "$acceptance" -eq 1 ]; then
    printf 'duospool_acceptance=1\n'
    shasum -a 256 "$here/acceptance.patch" "$work/malformed.pce"
  fi
} >"$work/identity.txt"

for path in upstream duospool sdk-build player-build core-build sdk-relocated; do
  mv "$work/$path" "$work/$path-withheld"
  test ! -e "$work/$path"
done

if [ "$build_only" -eq 0 ]; then
  observe_player
fi
