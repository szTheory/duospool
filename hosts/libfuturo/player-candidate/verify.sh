#!/bin/sh
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# Build and qualify the pinned local arm64 Player from a task-owned prefix.
# Usage: sh verify.sh [--acceptance|--production|--disabled] [--build-only] LIBFUTURO_CHECKOUT SCRATCH_PARENT
#        sh verify.sh [--acceptance] --observe QUALIFIED_WORK_DIRECTORY
#        sh verify.sh --startup|--production-smoke STAGED_WORK_DIRECTORY
# Each build invocation retains its own receipts and logs under SCRATCH_PARENT.
set -eu
LC_ALL=C
export LC_ALL

run_installed_player() (
  proof_directory=$(mktemp -d "$work/$1.XXXXXX") || exit
  trap 'rm -rf "$proof_directory"' EXIT
  shift
  mkdir "$proof_directory/home" "$proof_directory/tmp" || exit
  launchctl asuser "$(id -u)" env -i HOME="$proof_directory/home" \
    CFFIXED_USER_HOME="$proof_directory/home" TMPDIR="$proof_directory/tmp" \
    PATH=/usr/bin:/bin:/opt/homebrew/bin \
    python3 - "$work" "$binary" "${smoke_library:-}" "${smoke_fixture:-}" \
    "${smoke_mode:-}" "$@" <<'PY'
import os
import subprocess
import sys

work, binary, library, fixture, mode, *arguments = sys.argv[1:]
environment = os.environ.copy()
if library:
    environment.update(DYLD_INSERT_LIBRARIES=library,
                       DUOSPOOL_SMOKE_FIXTURE=fixture,
                       DUOSPOOL_SMOKE_MODE=mode)
result = subprocess.run([binary, *arguments], cwd=work, env=environment, timeout=35)
if result.returncode != 0:
    print(f"Player process status {result.returncode}", file=sys.stderr)
sys.exit(result.returncode)
PY
)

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
  for path in upstream duospool sdk-build player-source player-build core-build sdk-relocated core-prefix; do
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

bundle_manifest() {
  python3 - "$1" <<'PYTHON'
import hashlib
import stat
import sys
from pathlib import Path

bundle = Path(sys.argv[1])
if not stat.S_ISDIR(bundle.lstat().st_mode):
    raise SystemExit("The staged bundle must be a real directory.")
for path in sorted(bundle.rglob("*")):
    mode = path.lstat().st_mode
    if stat.S_ISREG(mode):
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        print(f"{digest}  {path.relative_to(bundle)}")
    elif not stat.S_ISDIR(mode):
        raise SystemExit(f"Unexpected staged bundle entry: {path.relative_to(bundle)}")
PYTHON
}

check_staged_identity() {
  for receipt in "$binary" "$work/bundle-sha256.txt" "$work/check-startup"; do
    digest_line=$(shasum -a 256 "$receipt") || return
    grep -Fxq "$digest_line" "$work/identity.txt" || return
  done
  bundle_manifest "$installed" >"$work/bundle-observed.txt" &&
    cmp "$work/bundle-sha256.txt" "$work/bundle-observed.txt"
}

resolve_staged_player() {
  grep -Eq '^variant=(production|disabled)$' "$work/identity.txt"
  installed="$work/installed/libfuturo_player.app"
  executable=$(/usr/libexec/PlistBuddy -c 'Print CFBundleExecutable' "$installed/Contents/Info.plist")
  binary="$installed/Contents/MacOS/$executable"
  check_staged_identity
  for path in upstream player-source player-build sdk-build core-build core-prefix sdk-relocated duospool; do
    test ! -e "$work/$path"
  done
}

observe_startup() (
  resolve_staged_player
  proof_directory=$(mktemp -d "$work/startup.XXXXXX")
  trap 'rm -rf "$proof_directory"' EXIT
  mkdir "$proof_directory/home" "$proof_directory/tmp"
  if ! launchctl asuser "$(id -u)" env -i HOME="$proof_directory/home" \
    CFFIXED_USER_HOME="$proof_directory/home" TMPDIR="$proof_directory/tmp" \
    PATH=/usr/bin:/bin "$work/check-startup" "$binary" >"$work/startup.log" 2>&1; then
    cat "$work/startup.log" >&2
    exit 1
  fi
  cat "$work/startup.log"
  check_staged_identity
  grep -Fxq 'local_player_startup: picker=visible activation=background teardown=confirmed result=pass' "$work/startup.log"
)

check_production_receipt() {
  awk -v mode="$1" '
    $1 == "local_player_boot:" {
      count++
      for (i = 2; i <= NF; i++) {
        if (split($i, value, "=") != 2 || value[1] in field) bad = 1
        field[value[1]] = value[2]
      }
    }
    END {
      if (bad || count != 1 || field["mode"] != mode || field["result"] != "pass" ||
          field["picker"] != "completed" || field["activation"] != "background" ||
          field["width"] != "256" || field["height"] != "240" ||
          field["generation"] !~ /^[1-9][0-9]*$/ || field["sequence"] !~ /^[1-9][0-9]*$/ ||
          field["complete_frames"] !~ /^[1-9][0-9]*$/ ||
          field["nonblack"] !~ /^[0-9]+$/)
        exit 1
      if (mode == "pce")
        exit !(field["complete_frames"] + 0 >= 8 && field["nonblack"] == "0")
      exit !(field["nonblack"] + 0 > 0)
    }
  ' "$2"
}

observe_production_smoke() {
  grep -Fxq 'variant=production' "$work/identity.txt"
  resolve_staged_player
  smoke_fixture="$work/fixtures/fixtures/io-probe.pce"
  test "$(shasum -a 256 "$smoke_fixture" | cut -d ' ' -f 1)" = 6bd914fafd978d4077cef0eb0d179aa6d767f3774a7f8c1b5023a676b96d7f3b
  smoke_run=$(mktemp -d "$work/production-smoke.XXXXXX")
  smoke_library="$smoke_run/production-smoke.dylib"
  sdk_path=$(xcrun --sdk macosx --show-sdk-path)
  xcrun clang -isysroot "$sdk_path" -arch arm64 -dynamiclib -fobjc-arc -fblocks -framework AppKit \
    "$here/production-smoke.m" -o "$smoke_library"
  shasum -a 256 "$binary" "$work/bundle-sha256.txt" "$smoke_fixture" \
    "$here/production-smoke.m" "$smoke_library" >"$smoke_run/identity.txt"

  for smoke_mode in tg16 pce; do
    receipt="$smoke_run/$smoke_mode.log"
    if ! run_installed_player "production-smoke-$smoke_mode" >"$receipt" 2>&1; then
      cat "$receipt" >&2
      exit 1
    fi
    cat "$receipt"
    check_production_receipt "$smoke_mode" "$receipt" || {
      echo "Missing or invalid production smoke receipt for $smoke_mode." >&2
      exit 1
    }
    check_staged_identity
  done
  sed 's/ mode=pce / mode=tg16 /' "$smoke_run/pce.log" >"$smoke_run/opposite-cue-control.log"
  if check_production_receipt tg16 "$smoke_run/opposite-cue-control.log"; then
    echo "The TurboGrafx-16 receipt accepted the PC Engine cue." >&2
    exit 1
  fi
  printf 'PLAYER_PRODUCTION_SMOKE_RESULT pass\n'
}

if [ "$#" -eq 2 ]; then
  case "$1" in
    --startup|--production-smoke)
      here=$(cd "$(dirname "$0")" && pwd -P)
      work=$(cd "$2" && pwd -P)
      if [ "$1" = "--startup" ]; then
        observe_startup
      else
        observe_production_smoke
      fi
      exit
      ;;
  esac
fi

acceptance=0
variant=proof
enable_duospool=ON
build_revision=2ccbab4-duospool
case ${1:-} in
  --acceptance) acceptance=1; shift ;;
  --production) variant=production; shift ;;
  --disabled) variant=disabled; enable_duospool=OFF; build_revision=2ccbab4; shift ;;
esac
if [ "$variant" = proof ] && [ "$#" -eq 2 ] && [ "$1" = "--observe" ]; then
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
  echo "usage: sh verify.sh [--acceptance|--production|--disabled] [--build-only] LIBFUTURO_CHECKOUT SCRATCH_PARENT" >&2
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
if [ "$variant" = proof ]; then
  cp "$root/hosts/libfuturo/libfuturo_adapter.c" "$work/duospool/hosts/libfuturo/"
fi
git -C "$work/upstream" apply --check "$here/sdk.patch" "$here/player.patch"
git -C "$work/upstream" apply "$here/sdk.patch" "$here/player.patch"
if [ "$variant" != proof ]; then
  git -C "$work/upstream" apply --check "$here/production-boundary.patch"
  git -C "$work/upstream" apply "$here/production-boundary.patch"
fi
if [ "$acceptance" -eq 1 ]; then
  git -C "$work/upstream" apply --check "$here/acceptance.patch"
  git -C "$work/upstream" apply "$here/acceptance.patch"
  printf 'DuoSpool malformed HuCard v1\n' >"$work/malformed.pce"
fi

sdk_path=$(xcrun --sdk macosx --show-sdk-path)
clang_path=$(xcrun --find clang)
jobs=${LFP_BUILD_JOBS:-4}
if [ "$enable_duospool" = ON ]; then
  (
    cd "$work/duospool"
    cmake --preset release -B "$work/core-build" -DCMAKE_OSX_ARCHITECTURES=arm64
    cmake --build "$work/core-build" --parallel "$jobs"
    cmake --install "$work/core-build" --prefix "$work/core-prefix"
    sh scripts/fixture-build --out "$work/fixtures"
    sh scripts/fixture-check --partial --root "$work/duospool" \
      --used "$work/fixtures/fixtures-authored.used"
  ) >"$work/duospool-build.log" 2>&1
fi

cmake -S "$work/upstream" -B "$work/sdk-build" \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER="$clang_path" \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_SYSROOT="$sdk_path" \
  -DLIBFUTURO_ENABLE_MUHTARI=ON -DLIBFUTURO_MUHTARI_API_REVISION=7 \
  -DLIBFUTURO_ENABLE_GABBABOY=ON -DLIBFUTURO_ENABLE_DUOSPOOL="$enable_duospool" \
  -DDUOSPOOL_PREFIX="$work/core-prefix" \
  -DDUOSPOOL_ADAPTER_SOURCE="$work/duospool/hosts/libfuturo/libfuturo_adapter.c" \
  >"$work/sdk-build.log" 2>&1
cmake --build "$work/sdk-build" --target libfuturo --parallel "$jobs" >>"$work/sdk-build.log" 2>&1
cmake --install "$work/sdk-build" --prefix "$work/sdk-stage" >>"$work/sdk-build.log" 2>&1
mv "$work/sdk-stage" "$work/sdk-relocated"
mv "$work/sdk-build" "$work/sdk-build-withheld"
mv "$work/upstream/src/macos-host" "$work/player-source"
mv "$work/upstream" "$work/upstream-withheld"
if [ "$enable_duospool" = ON ]; then
  mv "$work/core-prefix" "$work/core-prefix-withheld"
  mv "$work/core-build" "$work/core-build-withheld"
fi
mv "$work/duospool" "$work/duospool-withheld"
if grep -R -n -F "$work/" "$work/sdk-relocated/lib/cmake" >"$work/sdk-path-leaks.txt"; then
  echo "Installed SDK metadata contains a task source or build path." >&2
  cat "$work/sdk-path-leaks.txt" >&2
  exit 1
fi

cmake -S "$work/player-source" -B "$work/player-build" \
  -DLF_MACOS_HOST_INSTALL_PREFIX="$work/sdk-relocated" \
  -Dlibfuturo_DIR:PATH="$work/sdk-relocated/lib/cmake/libfuturo" \
  -DCMAKE_PREFIX_PATH="$work/sdk-relocated" \
  -DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF \
  -DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER="$clang_path" \
  -DCMAKE_OBJC_COMPILER="$clang_path" \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_SYSROOT="$sdk_path" \
  -DCMAKE_EXE_LINKER_FLAGS="-Wl,-map,player-link.map" \
  -DLF_HOST_DUAL_PROFILE=ON -DLF_HOST_DUOSPOOL_CANDIDATE="$enable_duospool" \
  -DLF_HOST_BUILD_REVISION="$build_revision" -DBUILD_TESTING=OFF \
  >"$work/player-build.log" 2>&1
# The named binary target excludes upstream's explicit product signing target.
cmake --build "$work/player-build" --target libfuturo_player --parallel "$jobs" \
  >>"$work/player-build.log" 2>&1
cp "$work/player-build/player-link.map" "$work/player-link.map"
grep -Fqx "libfuturo_DIR:PATH=$work/sdk-relocated/lib/cmake/libfuturo" \
  "$work/player-build/CMakeCache.txt"

bundle="$work/player-build/libfuturo_player.app"
test -d "$bundle"
mkdir "$work/installed"
case "$variant" in
  proof) installed="$work/installed/DuoSpool.app" ;;
  *) installed="$work/installed/libfuturo_player.app" ;;
esac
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
if [ "$enable_duospool" = ON ]; then
  grep -Fq "$work/sdk-relocated/lib/libduospool.a(" "$work/player-link.map"
else
  test ! -e "$work/sdk-relocated/lib/libduospool.a"
  test ! -e "$work/sdk-relocated/share/licenses/duospool"
  if grep -Riq duospool "$work/sdk-relocated/lib/cmake" ||
     grep -Eq 'libduospool[.]a[(]|libfuturo_adapter[.]c[.]o' "$work/player-link.map"; then
    echo "DuoSpool inputs reached the disabled package." >&2
    exit 1
  fi
fi
grep -Fq "$work/sdk-relocated/lib/liblibfuturo.a(" "$work/player-link.map"
sed -n '/^# Object files:/,/^# Sections:/p' "$work/player-link.map" |
  awk -F/ '/\.a\(/ { sub(/\(.*/, "", $NF); print $NF }' |
  sort -u >"$work/linked-archives.txt"
notices="$installed/Contents/Resources/Notices"
sdk_notices="$work/sdk-relocated/share/licenses"
cmp "$sdk_notices/libfuturo/LICENSE" "$notices/LibFuturo/LICENSE"
if [ "$enable_duospool" = ON ]; then
  cmp "$sdk_notices/duospool/LICENSE-MIT" "$notices/DuoSpool/LICENSE-MIT"
  cmp "$sdk_notices/duospool/LICENSE-APACHE" "$notices/DuoSpool/LICENSE-APACHE"
fi
if grep -Fxq libmuhtari.a "$work/linked-archives.txt"; then
  cmp "$sdk_notices/muhtari/LICENSE" "$notices/Muhtari/LICENSE"
  cmp "$sdk_notices/muhtari/THIRD-PARTY-NOTICES.md" "$notices/Muhtari/THIRD-PARTY-NOTICES.md"
  cmp "$work/player-source/MUHTARI-PALETTE-NOTICES.md" "$notices/MUHTARI-PALETTE-NOTICES.md"
fi
if grep -Fxq libgabbaboy_core.a "$work/linked-archives.txt"; then
  cmp "$sdk_notices/gabbaboy/LICENSE" "$notices/GabbaBoy/LICENSE"
  cmp "$sdk_notices/gabbaboy/THIRD_PARTY_NOTICES.md" "$notices/GabbaBoy/THIRD_PARTY_NOTICES.md"
fi
if grep -Fxq libnesturbator.a "$work/linked-archives.txt"; then
  if [ "$variant" = disabled ]; then
    # Stock links this archive even with the route disabled. Carry its SDK notices.
    mkdir "$notices/Nesturbator"
    cp "$sdk_notices/nesturbator/LICENSE" "$sdk_notices/nesturbator/THIRD-PARTY-NOTICES.md" \
      "$notices/Nesturbator/"
  fi
  cmp "$sdk_notices/nesturbator/LICENSE" "$notices/Nesturbator/LICENSE"
  cmp "$sdk_notices/nesturbator/THIRD-PARTY-NOTICES.md" "$notices/Nesturbator/THIRD-PARTY-NOTICES.md"
fi
(cd "$installed/Contents/Resources" && find Notices -type f -print | sort) >"$work/bundle-notices.txt"
if [ "$variant" != proof ]; then
  python3 "$here/check-package.py" \
    "$work/upstream-withheld/tests/installed-macos-host/check-product-boundary.py" \
    "$installed" "$work/player-build/compile_commands.json" "$variant" \
    >"$work/package-check.log" 2>&1 || {
      cat "$work/package-check.log" >&2
      exit 1
    }
  "$clang_path" -isysroot "$sdk_path" -fobjc-arc -fblocks \
    -framework AppKit -framework CoreGraphics \
    "$here/check-startup.m" -o "$work/check-startup"
  bundle_manifest "$installed" >"$work/bundle-sha256.txt"
fi
{
  printf 'libfuturo_source=%s\nduospool_source=%s\nvariant=%s\n' \
    "$pin" "$(git -C "$root" rev-parse HEAD)" "$variant"
  printf 'bundle_identifier=%s\nbundle_executable=%s\n' \
    "$(/usr/libexec/PlistBuddy -c 'Print CFBundleIdentifier' "$installed/Contents/Info.plist")" \
    "$executable"
  sw_vers
  "$clang_path" --version
  shasum -a 256 "$here/sdk.patch" "$here/player.patch" \
    "$work/sdk-relocated"/lib/*.a "$binary"
  if [ "$enable_duospool" = ON ]; then
    shasum -a 256 "$work/duospool-withheld"/hosts/libfuturo/libfuturo_adapter.c \
      "$work/duospool-withheld"/hosts/libfuturo/libfuturo.h \
      "$work/duospool-withheld"/hosts/libfuturo/ds_libfuturo_limits.h
  fi
  if [ "$variant" != proof ]; then
    shasum -a 256 "$here/production-boundary.patch" "$here/check-package.py" \
      "$here/check-startup.m" "$work/check-startup" "$work/package-check.log" \
      "$work/bundle-sha256.txt" "$work/player-link.map" "$work/linked-archives.txt" \
      "$work/bundle-notices.txt" "$work/runtime-dependencies.txt" "$work/runtime-load-commands.txt"
  fi
  if [ "$acceptance" -eq 1 ]; then
    printf 'duospool_acceptance=1\n'
    shasum -a 256 "$here/acceptance.patch" "$work/malformed.pce"
  fi
} >"$work/identity.txt"

for path in player-source player-build sdk-relocated; do
  mv "$work/$path" "$work/$path-withheld"
done
for path in upstream player-source player-build sdk-build core-build core-prefix sdk-relocated; do
  test ! -e "$work/$path"
done
if [ "$enable_duospool" = ON ]; then
  test ! -e "$work/duospool"
fi

if [ "$build_only" -eq 0 ]; then
  if [ "$variant" = proof ]; then
    observe_player
  else
    observe_startup
  fi
fi
