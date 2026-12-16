#!/bin/sh
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# Build the native host only against an installed DuoSpool package. The trace
# path is a disposable, relocated proof using the project's authored fixture.
set -eu
LC_ALL=C; export LC_ALL

case $0 in
  */*) script_dir=${0%/*} ;;
  *) script_dir=. ;;
esac
script_dir=$(cd "$script_dir" && pwd -P)
repo_root=$(cd "$script_dir/.." && pwd -P)

fail() {
  printf 'HARNESS_ERROR NATIVE_BUILD reason=%s\n' "$1" >&2
  exit 2
}

find_pkgconf() {
  if command -v pkgconf >/dev/null 2>&1; then
    command -v pkgconf
  elif command -v pkg-config >/dev/null 2>&1; then
    command -v pkg-config
  else
    return 1
  fi
}

build_app() {
  out=$1
  [ "$(uname -s)" = Darwin ] || fail platform_not_darwin
  command -v xcrun >/dev/null 2>&1 || fail xcode_toolchain_missing
  [ -n "${PKG_CONFIG_LIBDIR:-}" ] || fail installed_pkgconfig_directory_missing
  pc=$(find_pkgconf) || fail pkgconf_missing
  "$pc" --exists duospool || fail installed_duospool_package_missing
  sdk=$(xcrun --sdk macosx --show-sdk-path 2>/dev/null) || fail macos_sdk_missing
  clang=$(xcrun --find clang 2>/dev/null) || fail clang_missing
  developer=$(xcode-select -p 2>/dev/null) || fail developer_directory_missing
  [ -d "$sdk" ] && [ -x "$clang" ] || fail xcode_toolchain_missing

  case $out in '' | / | . | ..) fail invalid_output_directory ;; esac
  mkdir -p "$out"
  out=$(cd "$out" && pwd -P)
  app=$out/DuoSpool.app
  [ ! -e "$app" ] || fail output_bundle_already_exists
  mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources" "$out/objects"
  ui_element=false
  if [ "${DS_HOST_PROOF:-0}" = 1 ]; then ui_element=true; fi

  cflags=$("$pc" --cflags duospool) || fail pkgconf_cflags_failed
  libs=$("$pc" --libs --static duospool) || fail pkgconf_libs_failed
  pkg_libdir=${PKG_CONFIG_LIBDIR%/pkgconfig}
  case $pkg_libdir in
    */lib) prefix_root=${pkg_libdir%/lib} ;;
    */lib64) prefix_root=${pkg_libdir%/lib64} ;;
    *) fail installed_pkgconfig_directory_invalid ;;
  esac
  [ -f "$pkg_libdir/libduospool.a" ] || fail installed_archive_missing

  proof_flag=
  if [ "${DS_HOST_PROOF:-0}" = 1 ]; then
    proof_flag=-DDS_HOST_PROOF=1
  fi
  for source in HostMedia MachineSession PlayerApp; do
    # The pkg-config flag words intentionally undergo shell word splitting.
    # shellcheck disable=SC2086
    "$clang" -isysroot "$sdk" -mmacosx-version-min=26.0 -fobjc-arc -fblocks -std=gnu11 \
      -Wall -Wextra -Wconversion -Werror ${proof_flag:+"$proof_flag"} $cflags \
      -MD -MF "$out/objects/$source.d" -c "$script_dir/macos/$source.m" -o "$out/objects/$source.o" || fail objective_c_compile_failed
  done
  # shellcheck disable=SC2086
  "$clang" -isysroot "$sdk" -mmacosx-version-min=26.0 -std=gnu11 \
    -Wall -Wextra -Wconversion -Werror ${proof_flag:+"$proof_flag"} $cflags \
    -MD -MF "$out/objects/AudioRender.d" -c "$script_dir/macos/AudioRender.c" -o "$out/objects/AudioRender.o" || fail audio_render_compile_failed

  # shellcheck disable=SC2086
  "$clang" -isysroot "$sdk" -mmacosx-version-min=26.0 -fobjc-arc -fblocks \
    "$out/objects/HostMedia.o" "$out/objects/MachineSession.o" "$out/objects/PlayerApp.o" "$out/objects/AudioRender.o" \
    $libs -framework AppKit -framework CoreGraphics -framework AVFoundation -framework Foundation \
    -o "$app/Contents/MacOS/DuoSpool" || fail app_link_failed

  cat > "$app/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleExecutable</key><string>DuoSpool</string>
  <key>CFBundleIdentifier</key><string>org.duospool.localplay</string>
  <key>CFBundleInfoDictionaryVersion</key><string>6.0</string>
  <key>NSPrincipalClass</key><string>DSApplication</string>
  <key>CFBundleName</key><string>DuoSpool</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleVersion</key><string>1</string>
  <key>CFBundleShortVersionString</key><string>0.1</string>
  <key>CFBundleSupportedPlatforms</key><array><string>MacOSX</string></array>
  <key>LSMinimumSystemVersion</key><string>26.0</string>
  <key>LSUIElement</key><$ui_element/>
  <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST
  printf 'APPL????' > "$app/Contents/PkgInfo"

  source_root=$(cd "$script_dir" && pwd -P)
  sdk_root=$(cd "$sdk" && pwd -P)
  developer_root=$(cd "$developer" && pwd -P)
  for dependency_file in "$out"/objects/*.d; do
    [ -f "$dependency_file" ] || fail dependency_file_missing
    dependencies=$(awk '{ sub(/\\$/, ""); if (NR == 1) sub(/^[^:]*:[[:space:]]*/, ""); printf "%s ", $0 }' "$dependency_file")
    for dependency in $dependencies; do
      case $dependency in
        "$source_root"/* | "$prefix_root"/* | "$sdk_root"/* | "$developer_root"/* | /System/Library/* | /usr/include/* | /usr/lib/*) ;;
        *) fail dependency_outside_allowed_roots ;;
      esac
    done
  done
  printf 'NATIVE_BUILD ok product=org.duospool.localplay proof=%s\n' "${DS_HOST_PROOF:-0}"
}

# build_fixture_test OUT: compile the standalone installed fixture input oracle
# (plan 12-03-02). It links the production session and media objects, not the
# AppKit app, and requires the proof build so the guest observation seam exists.
build_fixture_test() {
  out=$1
  [ "$(uname -s)" = Darwin ] || fail platform_not_darwin
  command -v xcrun >/dev/null 2>&1 || fail xcode_toolchain_missing
  [ "${DS_HOST_PROOF:-0}" = 1 ] || fail fixture_test_requires_proof
  [ -n "${PKG_CONFIG_LIBDIR:-}" ] || fail installed_pkgconfig_directory_missing
  pc=$(find_pkgconf) || fail pkgconf_missing
  "$pc" --exists duospool || fail installed_duospool_package_missing
  sdk=$(xcrun --sdk macosx --show-sdk-path 2>/dev/null) || fail macos_sdk_missing
  clang=$(xcrun --find clang 2>/dev/null) || fail clang_missing
  [ -d "$sdk" ] && [ -x "$clang" ] || fail xcode_toolchain_missing
  case $out in '' | / | . | ..) fail invalid_output_directory ;; esac
  mkdir -p "$out"
  out=$(cd "$out" && pwd -P)
  [ ! -e "$out/FixtureTests" ] || fail output_binary_already_exists

  cflags=$("$pc" --cflags duospool) || fail pkgconf_cflags_failed
  libs=$("$pc" --libs --static duospool) || fail pkgconf_libs_failed
  for source in HostMedia MachineSession FixtureTests; do
    # The pkg-config flag words intentionally undergo shell word splitting.
    # shellcheck disable=SC2086
    "$clang" -isysroot "$sdk" -mmacosx-version-min=26.0 -fobjc-arc -fblocks -std=gnu11 \
      -Wall -Wextra -Wconversion -Werror -DDS_HOST_PROOF=1 $cflags \
      -c "$script_dir/macos/$source.m" -o "$out/$source.o" || fail fixture_test_compile_failed
  done
  # shellcheck disable=SC2086
  "$clang" -isysroot "$sdk" -mmacosx-version-min=26.0 -std=gnu11 \
    -Wall -Wextra -Wconversion -Werror -DDS_HOST_PROOF=1 $cflags \
    -c "$script_dir/macos/AudioRender.c" -o "$out/AudioRender.o" || fail fixture_test_compile_failed
  # shellcheck disable=SC2086
  "$clang" -isysroot "$sdk" -mmacosx-version-min=26.0 -fobjc-arc -fblocks \
    "$out/HostMedia.o" "$out/MachineSession.o" "$out/FixtureTests.o" "$out/AudioRender.o" \
    $libs -framework AppKit -framework CoreGraphics -framework AVFoundation -framework Foundation \
    -o "$out/FixtureTests" || fail fixture_test_link_failed
  printf 'NATIVE_FIXTURE_BUILD ok\n'
}

# callback_body FILE BEGIN END: print the exact production region between two
# marker comments.
callback_body() {
  cb_file=$1
  cb_begin=$2
  cb_end=$3
  awk -v begin="$cb_begin" -v end="$cb_end" '
    index($0, begin) { inside = 1; next }
    index($0, end) { inside = 0 }
    inside { print }
  ' "$cb_file"
}

# callback_body_ok FILE BEGIN END: the bounded compile/import/call whitelist of
# the real-time block and leaf (plan 12-04-02; T-12-10).
callback_body_ok() {
  cb_file=$1
  cb_begin=$2
  cb_end=$3
  cb_body=$(callback_body "$cb_file" "$cb_begin" "$cb_end") || return 1
  [ -n "$cb_body" ] || return 1
  if printf '%s\n' "$cb_body" | grep -Eq '(^|[^A-Za-z0-9_])(malloc|calloc|realloc|free|pthread_[A-Za-z0-9_]*|dispatch_[A-Za-z0-9_]*|objc_[A-Za-z0-9_]*|printf|fprintf|fopen|fclose|read|write|sleep|usleep|nanosleep|abort|exit|raise|duospool_[A-Za-z0-9_]*)[[:space:]]*\('; then
    return 1
  fi
  if printf '%s\n' "$cb_body" | grep -Eq '\[[[:space:]]*[A-Za-z_][A-Za-z0-9_]*[[:space:]]+[A-Za-z_]|@'; then
    return 1
  fi
  cb_calls=$(printf '%s\n' "$cb_body" | sed -e 's://.*$::' | grep -oE '[A-Za-z_][A-Za-z0-9_]*[[:space:]]*\(' | sed -e 's/[[:space:]]*($//' | sort -u) || true
  for cb_call in $cb_calls; do
    case $cb_call in
      atomic_load_explicit | atomic_store_explicit | atomic_fetch_add_explicit | atomic_fetch_sub_explicit | atomic_compare_exchange_weak_explicit | mach_absolute_time | memset | memcpy | sizeof | defined | if | for | while | switch | OSStatus | DSAudioRender | DSAudioRenderObserved | ds_audio_trace_reserve | ds_audio_silence) ;;
      *) return 1 ;;
    esac
  done
  return 0
}

check_callback_safety() {
  cs_audio=$1
  cs_host=$2
  cs_scratch=$3
  callback_body_ok "$cs_audio" '/* DS_AUDIO_RENDER_LEAF_BEGIN */' '/* DS_AUDIO_RENDER_LEAF_END */' || return 1
  callback_body_ok "$cs_host" '/* DS_AUDIO_RENDER_BLOCK_BEGIN */' '/* DS_AUDIO_RENDER_BLOCK_END */' || return 1
  callback_body_ok "$cs_host" '/* DS_AUDIO_PACING_BLOCK_BEGIN */' '/* DS_AUDIO_PACING_BLOCK_END */' || return 1
  mkdir -p "$cs_scratch" || return 1
  awk -v begin='/* DS_AUDIO_RENDER_LEAF_BEGIN */' '{ print } index($0, begin) { print "    malloc(1);" }' "$cs_audio" > "$cs_scratch/AudioRender.mutated.c" || return 1
  if callback_body_ok "$cs_scratch/AudioRender.mutated.c" '/* DS_AUDIO_RENDER_LEAF_BEGIN */' '/* DS_AUDIO_RENDER_LEAF_END */'; then return 1; fi
  awk -v begin='/* DS_AUDIO_RENDER_BLOCK_BEGIN */' '{ print } index($0, begin) { print "    dispatch_async((dispatch_queue_t)0, ^{});" }' "$cs_host" > "$cs_scratch/HostMedia.mutated.m" || return 1
  if callback_body_ok "$cs_scratch/HostMedia.mutated.m" '/* DS_AUDIO_RENDER_BLOCK_BEGIN */' '/* DS_AUDIO_RENDER_BLOCK_END */'; then return 1; fi
  awk -v begin='/* DS_AUDIO_PACING_BLOCK_BEGIN */' '{ print } index($0, begin) { print "    malloc(1);" }' "$cs_host" > "$cs_scratch/HostMedia.pacing-mutated.m" || return 1
  if callback_body_ok "$cs_scratch/HostMedia.pacing-mutated.m" '/* DS_AUDIO_PACING_BLOCK_BEGIN */' '/* DS_AUDIO_PACING_BLOCK_END */'; then return 1; fi
  printf 'NATIVE_MEDIA_CALLBACK_SAFETY ok\n'
  printf 'NATIVE_MEDIA_CALLBACK_SAFETY_CONTROL ok\n'
}

# check_callback_source FILE: prove one source region passes the real-time
# callback whitelist. The gate's native-host-negatives stage plants a forbidden
# call in a copy and requires this to fail.
check_callback_source() {
  ccs_file=$1
  [ -f "$ccs_file" ] || fail callback_source_missing
  if grep -q 'DS_AUDIO_RENDER_LEAF_BEGIN' "$ccs_file"; then
    callback_body_ok "$ccs_file" '/* DS_AUDIO_RENDER_LEAF_BEGIN */' '/* DS_AUDIO_RENDER_LEAF_END */' || fail callback_safety_failed
  elif grep -q 'DS_AUDIO_RENDER_BLOCK_BEGIN' "$ccs_file"; then
    callback_body_ok "$ccs_file" '/* DS_AUDIO_RENDER_BLOCK_BEGIN */' '/* DS_AUDIO_RENDER_BLOCK_END */' || fail callback_safety_failed
  else
    fail callback_marker_missing
  fi
  printf 'NATIVE_MEDIA_CALLBACK_SAFETY ok\n'
}

# build_media_test OUT: compile the isolated installed media oracle (plan
# 12-04) with AddressSanitizer and UndefinedBehaviorSanitizer. It links the
# production media and audio objects, not the AppKit app.
build_media_test() {
  out=$1
  [ "$(uname -s)" = Darwin ] || fail platform_not_darwin
  command -v xcrun >/dev/null 2>&1 || fail xcode_toolchain_missing
  [ "${DS_HOST_PROOF:-0}" = 1 ] || fail media_test_requires_proof
  [ -n "${PKG_CONFIG_LIBDIR:-}" ] || fail installed_pkgconfig_directory_missing
  pc=$(find_pkgconf) || fail pkgconf_missing
  "$pc" --exists duospool || fail installed_duospool_package_missing
  sdk=$(xcrun --sdk macosx --show-sdk-path 2>/dev/null) || fail macos_sdk_missing
  clang=$(xcrun --find clang 2>/dev/null) || fail clang_missing
  [ -d "$sdk" ] && [ -x "$clang" ] || fail xcode_toolchain_missing
  case $out in '' | / | . | ..) fail invalid_output_directory ;; esac
  mkdir -p "$out"
  out=$(cd "$out" && pwd -P)
  [ ! -e "$out/MediaTests" ] || fail output_binary_already_exists

  check_callback_safety "$script_dir/macos/AudioRender.c" "$script_dir/macos/HostMedia.m" "$out/callback-safety" || fail callback_safety_failed

  cflags=$("$pc" --cflags duospool) || fail pkgconf_cflags_failed
  libs=$("$pc" --libs --static duospool) || fail pkgconf_libs_failed
  for source in HostMedia MediaTests; do
    # The pkg-config flag words intentionally undergo shell word splitting.
    # shellcheck disable=SC2086
    "$clang" -isysroot "$sdk" -mmacosx-version-min=26.0 -fobjc-arc -fblocks -std=gnu11 \
      -Wall -Wextra -Wconversion -Werror -DDS_HOST_PROOF=1 -fsanitize=address,undefined -fno-omit-frame-pointer -g \
      $cflags -c "$script_dir/macos/$source.m" -o "$out/$source.o" || fail media_test_compile_failed
  done
  # shellcheck disable=SC2086
  "$clang" -isysroot "$sdk" -mmacosx-version-min=26.0 -std=gnu11 \
    -Wall -Wextra -Wconversion -Werror -DDS_HOST_PROOF=1 -fsanitize=address,undefined -fno-omit-frame-pointer -g \
    $cflags -c "$script_dir/macos/AudioRender.c" -o "$out/AudioRender.o" || fail media_test_compile_failed
  # shellcheck disable=SC2086
  "$clang" -isysroot "$sdk" -mmacosx-version-min=26.0 -fobjc-arc -fblocks \
    -fsanitize=address,undefined -fno-omit-frame-pointer -g \
    "$out/HostMedia.o" "$out/MediaTests.o" "$out/AudioRender.o" \
    $libs -framework AppKit -framework CoreGraphics -framework AVFoundation -framework Foundation \
    -o "$out/MediaTests" || fail media_test_link_failed
  printf 'NATIVE_MEDIA_BUILD ok\n'
}

proof_run() {
  mode=$1
  [ "$(uname -s)" = Darwin ] || fail platform_not_darwin
  command -v xcrun >/dev/null 2>&1 || fail xcode_toolchain_missing
  case $mode in tracer | fixture | pacing | pacing-app | media-video | media | ui-shell | ui | headless | all) ;; *) fail 'unknown proof mode' ;; esac
  tmpbase=/private/tmp
  [ -d "$tmpbase" ] && [ -w "$tmpbase" ] || fail task_tmpdir_unavailable
  scratch=$(mktemp -d "$tmpbase/duospool-macos-proof.XXXXXX") || fail scratch_create_failed
  : > "$scratch/.duospool-macos-proof-owned"
  proof_pid=""
  cleanup() {
    rc=$?
    trap - EXIT INT TERM HUP
    if [ -n "$proof_pid" ] && kill -0 "$proof_pid" 2>/dev/null; then
      kill -TERM "$proof_pid" 2>/dev/null || true
      proof_ticks=0
      while kill -0 "$proof_pid" 2>/dev/null && [ "$proof_ticks" -lt 20 ]; do
        sleep 0.1
        proof_ticks=$((proof_ticks + 1))
      done
      if kill -0 "$proof_pid" 2>/dev/null; then kill -KILL "$proof_pid" 2>/dev/null || true; fi
      wait "$proof_pid" 2>/dev/null || true
    fi
    case $scratch in "$tmpbase"/duospool-macos-proof.?*)
      if [ -f "$scratch/.duospool-macos-proof-owned" ] && [ ! -L "$scratch" ]; then rm -rf "$scratch"; fi
      ;;
    esac
    exit "$rc"
  }
  trap cleanup EXIT
  trap 'exit 130' INT
  trap 'exit 143' TERM HUP
  mkdir -p "$scratch/tmp"
  if ! sh "$repo_root/scripts/pkg-install" --out "$scratch/package" > "$scratch/package.log" 2>&1; then
    fail package_install_failed
  fi
  if ! sh "$repo_root/scripts/fixture-build" --out "$scratch/fixture" > "$scratch/fixture-build.log" 2>&1; then
    fail fixture_build_failed
  fi
  if ! sh "$repo_root/scripts/fixture-check" --partial --root "$repo_root" --used "$scratch/fixture/fixtures-authored.used" > "$scratch/fixture-check.log" 2>&1; then
    fail fixture_identity_failed
  fi
  TMPDIR="$scratch/tmp" sh "$repo_root/scripts/consumer-proof" native "$scratch/package/prefix" "$scratch/fixture/fixtures" "$mode" > "$scratch/proof.log" 2>&1 &
  proof_pid=$!
  proof_ticks=0
  proof_watchdog_ticks=600
  if [ "$mode" = pacing-app ] && [ "${DUOSPOOL_AUDIO_DIAG:-0}" = 1 ]; then
    proof_watchdog_ticks=2400
  fi
  if [ "$mode" = ui-shell ] || [ "$mode" = headless ]; then proof_watchdog_ticks=1800; fi
  if [ "$mode" = ui ] || [ "$mode" = all ]; then proof_watchdog_ticks=7200; fi
  while kill -0 "$proof_pid" 2>/dev/null && [ "$proof_ticks" -lt "$proof_watchdog_ticks" ]; do
    sleep 0.1
    proof_ticks=$((proof_ticks + 1))
  done
  if kill -0 "$proof_pid" 2>/dev/null; then fail native_proof_timeout; fi
  if wait "$proof_pid"; then proof_rc=0; else proof_rc=$?; fi
  proof_pid=""
  if [ "$proof_rc" -ne 0 ]; then
    sed -e "s|$scratch|<scratch>|g" -e "s|$repo_root|<project>|g" "$scratch/proof.log" | tail -n 40 >&2
    fail native_proof_failed
  fi
  cat "$scratch/proof.log"
}

trace_run() {
  proof_run tracer
}

case ${1:-} in
  --build)
    [ $# -eq 2 ] || fail 'usage: sh consumer/build-macos.sh --build OUTPUT'
    build_app "$2"
    ;;
  --build-fixture-test)
    [ $# -eq 2 ] || fail 'usage: sh consumer/build-macos.sh --build-fixture-test OUTPUT'
    build_fixture_test "$2"
    ;;
  --build-media-test)
    [ $# -eq 2 ] || fail 'usage: sh consumer/build-macos.sh --build-media-test OUTPUT'
    build_media_test "$2"
    ;;
  --check-callback-safety)
    [ $# -eq 2 ] || fail 'usage: sh consumer/build-macos.sh --check-callback-safety SOURCE'
    check_callback_source "$2"
    ;;
  --trace)
    [ $# -eq 1 ] || fail 'usage: sh consumer/build-macos.sh --trace'
    trace_run
    ;;
  --proof-local)
    [ $# -eq 2 ] || fail 'usage: sh consumer/build-macos.sh --proof-local MODE'
    proof_run "$2"
    ;;
  *)
    fail 'usage: sh consumer/build-macos.sh --build OUTPUT | --build-fixture-test OUTPUT | --build-media-test OUTPUT | --trace | --proof-local MODE'
    ;;
esac
