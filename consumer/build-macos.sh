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
  "$clang" -isysroot "$sdk" -mmacosx-version-min=26.0 -fobjc-arc -fblocks \
    "$out/objects/HostMedia.o" "$out/objects/MachineSession.o" "$out/objects/PlayerApp.o" \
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

trace_run() {
  [ "$(uname -s)" = Darwin ] || fail platform_not_darwin
  command -v xcrun >/dev/null 2>&1 || fail xcode_toolchain_missing
  tmpbase=/private/tmp
  [ -d "$tmpbase" ] && [ -w "$tmpbase" ] || fail task_tmpdir_unavailable
  scratch=$(mktemp -d "$tmpbase/duospool-macos-trace.XXXXXX") || fail scratch_create_failed
  : > "$scratch/.duospool-macos-trace-owned"
  trace_pid=
  cleanup() {
    rc=$?
    trap - EXIT INT TERM HUP
    if [ -f "$scratch/native.pid" ]; then
      trace_app_pid=$(cat "$scratch/native.pid" 2>/dev/null || true)
      case $trace_app_pid in
        '' | *[!0-9]*) ;;
        *)
          trace_app_command=$(ps -ww -p "$trace_app_pid" -o command= 2>/dev/null || true)
          case $trace_app_command in
            "$scratch/output/DuoSpool.app/Contents/MacOS/DuoSpool --trace $scratch/fixture/fixtures/consumer-io.pce --trace-pidfile $scratch/native.pid --trace-output $scratch/native-trace.log"*)
              kill -TERM "$trace_app_pid" 2>/dev/null || true
              app_ticks=0
              while kill -0 "$trace_app_pid" 2>/dev/null && [ "$app_ticks" -lt 20 ]; do
                sleep 0.1
                app_ticks=$((app_ticks + 1))
              done
              if kill -0 "$trace_app_pid" 2>/dev/null; then kill -KILL "$trace_app_pid" 2>/dev/null || true; fi
              ;;
          esac
          ;;
      esac
    fi
    if [ -n "$trace_pid" ] && kill -0 "$trace_pid" 2>/dev/null; then
      kill -TERM "$trace_pid" 2>/dev/null || true
      wait "$trace_pid" 2>/dev/null || true
      if kill -0 "$trace_pid" 2>/dev/null; then
        kill -KILL "$trace_pid" 2>/dev/null || true
        wait "$trace_pid" 2>/dev/null || true
      fi
    fi
    case $scratch in "$tmpbase"/duospool-macos-trace.?*)
      if [ -f "$scratch/.duospool-macos-trace-owned" ] && [ ! -L "$scratch" ]; then rm -rf "$scratch"; fi
      ;;
    esac
    exit "$rc"
  }
  trap cleanup EXIT
  trap 'exit 130' INT
  trap 'exit 143' TERM HUP
  mkdir -p "$scratch/home" "$scratch/tmp" "$scratch/relocated" "$scratch/project/consumer/macos"

  if ! sh "$repo_root/scripts/pkg-install" --out "$scratch/package" >"$scratch/package.log" 2>&1; then
    fail package_install_failed
  fi
  pkg_libdir=$(sed -n 's/^PKG_INSTALL ok libdir=//p' "$scratch/package.log" | tail -n 1)
  case $pkg_libdir in lib | lib64) ;; *) fail package_libdir_invalid ;; esac
  prefix=$scratch/package/prefix
  [ -f "$prefix/$pkg_libdir/libduospool.a" ] || fail installed_archive_missing
  sh "$repo_root/scripts/pkg-install" check-files "$prefix" >"$scratch/package-files.log" 2>&1 || fail package_allowlist_failed
  mv "$prefix" "$scratch/relocated/prefix"
  prefix=$scratch/relocated/prefix
  sh "$repo_root/scripts/pkg-install" check-reloc "$prefix" >"$scratch/package-reloc.log" 2>&1 || fail package_relocation_failed

  if ! sh "$repo_root/scripts/fixture-build" --out "$scratch/fixture" >"$scratch/fixture-build.log" 2>&1; then
    fail fixture_build_failed
  fi
  sh "$repo_root/scripts/fixture-check" --partial --root "$repo_root" --used "$scratch/fixture/fixtures-authored.used" >"$scratch/fixture-check.log" 2>&1 || fail fixture_identity_failed
  fixture=$scratch/fixture/fixtures/consumer-io.pce
  [ -f "$fixture" ] || fail owned_fixture_missing
  fixture_identity=$(awk '$1 == "consumer-io" { print $2 " " $3 }' "$scratch/fixture/fixtures-authored.used")
  set -- $fixture_identity
  [ $# -eq 2 ] || fail fixture_manifest_entry_missing
  fixture_size=$1
  fixture_hash=$2

  cp "$repo_root/consumer/build-macos.sh" "$scratch/project/consumer/build-macos.sh"
  cp "$repo_root/consumer/macos/PlayerApp.m" "$repo_root/consumer/macos/MachineSession.m" \
     "$repo_root/consumer/macos/HostMedia.m" "$repo_root/consumer/macos/PlayerHost.h" "$scratch/project/consumer/macos/"
  [ ! -e "$scratch/project/src" ] && [ ! -e "$scratch/project/include" ] && [ ! -e "$scratch/project/build" ] || fail copied_project_contains_source_tree
  copied_count=$(find "$scratch/project" -type f | wc -l | tr -d ' ')
  [ "$copied_count" -eq 5 ] || fail copied_project_file_inventory
  pkgconf_bin=$(find_pkgconf) || fail pkgconf_missing
  pkgconf_path=${pkgconf_bin%/*}
  path="$pkgconf_path:/usr/bin:/bin:/usr/sbin:/sbin"
  export path
  if ! env -i PATH="$path" HOME="$scratch/home" TMPDIR="$scratch/tmp" \
      PKG_CONFIG_LIBDIR="$prefix/$pkg_libdir/pkgconfig" DS_HOST_PROOF=1 \
      sh "$scratch/project/consumer/build-macos.sh" --build "$scratch/output" >"$scratch/build.log" 2>&1; then
    sed -e "s|$scratch|<scratch>|g" -e "s|$repo_root|<project>|g" "$scratch/build.log" | tail -n 40 >&2
    fail relocated_native_build_failed
  fi
  app=$scratch/output/DuoSpool.app/Contents/MacOS/DuoSpool
  [ -x "$app" ] || fail app_executable_missing
  if ! sh "$repo_root/scripts/pkg-install" check-leak "$prefix" --src "$(cat "$scratch/package/src.path")" --file "$app" >"$scratch/package-leak.log" 2>&1; then
    fail package_or_binary_path_leak
  fi

  /usr/bin/open -W -g -n -a "$scratch/output/DuoSpool.app" --args --trace "$fixture" \
    --trace-pidfile "$scratch/native.pid" --trace-output "$scratch/native-trace.log" >"$scratch/native-launch.log" 2>&1 &
  trace_pid=$!
  ticks=0
  while kill -0 "$trace_pid" 2>/dev/null && [ "$ticks" -lt 350 ]; do
    sleep 0.1
    ticks=$((ticks + 1))
  done
  if kill -0 "$trace_pid" 2>/dev/null; then
    fail native_trace_timeout
  fi
  trace_rc=0
  if wait "$trace_pid"; then trace_rc=0; else trace_rc=$?; fi
  trace_pid=
  if [ "$trace_rc" -ne 0 ]; then
    if [ -f "$scratch/native-trace.log" ]; then
      sed -e "s|$scratch|<scratch>|g" -e "s|$repo_root|<project>|g" "$scratch/native-trace.log" | tail -n 40 >&2
    fi
    if [ -f "$scratch/native-launch.log" ]; then sed -e "s|$scratch|<scratch>|g" "$scratch/native-launch.log" | tail -n 10 >&2; fi
    fail native_trace_failed
  fi
  [ -f "$scratch/native-trace.log" ] || fail trace_output_missing
  if grep -F -e "$repo_root" -e "$scratch" "$scratch/native-trace.log" >/dev/null 2>&1; then
    fail trace_output_contains_path
  fi
  if grep -q '^HARNESS_ERROR ' "$scratch/native-trace.log"; then fail native_trace_reported_error; fi
  for marker in NATIVE_GUEST_READY NATIVE_RAW_VIDEO NATIVE_FRAME_PRESENTED NATIVE_RAW_PCM NATIVE_AUDIO_CALLBACK NATIVE_TEARDOWN NATIVE_TRACER; do
    matches=$(grep -c "^$marker " "$scratch/native-trace.log" || true)
    [ "$matches" -eq 1 ] || fail trace_marker_missing_or_duplicate
  done
  grep -Eq '^NATIVE_GUEST_READY mclk=[0-9]+ check=pass evidence=E0-repeatability-only$' "$scratch/native-trace.log" || fail guest_ready_marker_invalid
  ready_mclk=$(sed -n 's/^NATIVE_GUEST_READY mclk=\([0-9][0-9]*\) .*/\1/p' "$scratch/native-trace.log")
  [ "$ready_mclk" -le 1000000 ] || fail guest_ready_late
  grep -Eq '^NATIVE_RAW_VIDEO records=[1-9][0-9]* evidence=E0-repeatability-only$' "$scratch/native-trace.log" || fail raw_video_marker_invalid
  grep -Eq '^NATIVE_FRAME_PRESENTED frame=[0-9]+ width=[1-9][0-9]* height=[1-9][0-9]* evidence=E0-repeatability-only$' "$scratch/native-trace.log" || fail frame_marker_invalid
  grep -Eq '^NATIVE_RAW_PCM frames=[1-9][0-9]* evidence=E0-repeatability-only$' "$scratch/native-trace.log" || fail raw_pcm_marker_invalid
  grep -Eq '^NATIVE_AUDIO_CALLBACK count=[1-9][0-9]* underflow=[0-9]+ overflow=[0-9]+ evidence=E0-repeatability-only$' "$scratch/native-trace.log" || fail audio_callback_marker_invalid
  grep -qx 'NATIVE_TEARDOWN worker=joined audio=stopped guest=cleared' "$scratch/native-trace.log" || fail teardown_marker_invalid
  grep -qx 'NATIVE_TRACER outcome=pass' "$scratch/native-trace.log" || fail tracer_marker_invalid
  printf 'NATIVE_FIXTURE size=%s sha256=%s evidence=E0-repeatability-only\n' "$fixture_size" "$fixture_hash"
  cat "$scratch/native-trace.log"
  printf 'NATIVE_TRACE ok relocated=yes sources_absent=yes dependencies=contained\n'
}

case ${1:-} in
  --build)
    [ $# -eq 2 ] || fail 'usage: sh consumer/build-macos.sh --build OUTPUT'
    build_app "$2"
    ;;
  --trace)
    [ $# -eq 1 ] || fail 'usage: sh consumer/build-macos.sh --trace'
    trace_run
    ;;
  *)
    fail 'usage: sh consumer/build-macos.sh --build OUTPUT | --trace'
    ;;
esac
