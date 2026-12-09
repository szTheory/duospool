#!/bin/sh
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# Bounded local XCTest UI proof for the relocated scratch app. The app, fixture
# copies, Xcode results, and control channel stay inside the caller-owned scratch.
set -eu
LC_ALL=C; export LC_ALL

case $0 in
  */*) here=${0%/*} ;;
  *) here=. ;;
esac
here=$(cd "$here" && pwd -P)
project=$here/NativeHostProof.xcodeproj
scheme=NativeHostProof
watchdog_ticks=1800
xcode_pid=""
app_pid_dir=""
app_executable=""
run_dir=""
ui_lock_dir=""
ui_lock_owned=0

fail() {
  printf 'NATIVE_UI_BUILD_FAIL reason=%s\n' "$1" >&2
  exit 1
}

harness() {
  printf 'HARNESS_ERROR NATIVE_UI reason=%s\n' "$1" >&2
  exit 2
}

usage() {
  echo "usage: sh ui-proof.sh --build-only SCRATCH_PARENT" >&2
  echo "       sh ui-proof.sh --run APP_BUNDLE FIXTURE SCRATCH_PARENT" >&2
  echo "       sh ui-proof.sh --run-app-seam APP_BUNDLE FIXTURE SCRATCH_PARENT" >&2
  echo "       sh ui-proof.sh --run-ui APP_BUNDLE FIXTURE SCRATCH_PARENT" >&2
  exit 2
}

write_runner_entitlements() {
  entitlements=$run_dir/NativeHostProof-Runner.entitlements
  printf '%s\n' '<?xml version="1.0" encoding="UTF-8"?>' \
    '<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">' \
    '<plist version="1.0"><dict>' \
    '<key>com.apple.security.temporary-exception.files.absolute-path.read-write</key><array>' \
    "<string>$run_dir/</string>" \
    '</array></dict></plist>' > "$entitlements" || return 1
}

verify_runner_entitlements() {
  runner_app=$derived_data/Build/Products/Debug/NativeHostProof-Runner.app
  signed_entitlements=$run_dir/runner-signed-entitlements.plist
  [ -d "$runner_app" ] || return 1
  codesign -d --entitlements :- "$runner_app" > "$signed_entitlements" 2>/dev/null || return 1
  runner_sandbox=$(/usr/libexec/PlistBuddy -c 'Print :com.apple.security.app-sandbox' "$signed_entitlements" 2>/dev/null || true)
  runner_write_path=$(/usr/libexec/PlistBuddy -c 'Print :com.apple.security.temporary-exception.files.absolute-path.read-write:0' "$signed_entitlements" 2>/dev/null || true)
  [ "$runner_sandbox" = true ] && [ "$runner_write_path" = "$run_dir/" ] || return 1
  if /usr/libexec/PlistBuddy -c 'Print :com.apple.security.temporary-exception.files.absolute-path.read-write:1' \
      "$signed_entitlements" >/dev/null 2>&1; then
    return 1
  fi
}

finish() {
  rc=$?
  trap - EXIT INT TERM HUP
  if [ -n "$xcode_pid" ] && kill -0 "$xcode_pid" 2>/dev/null; then
    kill -TERM "$xcode_pid" 2>/dev/null || true
    ticks=0
    while kill -0 "$xcode_pid" 2>/dev/null && [ "$ticks" -lt 20 ]; do
      sleep 0.1
      ticks=$((ticks + 1))
    done
    if kill -0 "$xcode_pid" 2>/dev/null; then kill -KILL "$xcode_pid" 2>/dev/null || true; fi
    wait "$xcode_pid" 2>/dev/null || true
  fi
  if [ -n "$app_pid_dir" ] && [ -n "$app_executable" ] && [ -d "$app_pid_dir" ]; then
    cleanup_pid_files=0
    cleanup_exact_apps=0
    for app_pid_file in "$app_pid_dir"/app-*.pid; do
      [ -f "$app_pid_file" ] || continue
      cleanup_pid_files=$((cleanup_pid_files + 1))
      app_pid_value=$(sed -n '1p' "$app_pid_file" 2>/dev/null || true)
      case $app_pid_value in '' | *[!0-9]*) continue ;; esac
      command_line=$(ps -ww -p "$app_pid_value" -o command= 2>/dev/null || true)
      case $command_line in
        "$app_executable"*)
          cleanup_exact_apps=$((cleanup_exact_apps + 1))
          kill -TERM "$app_pid_value" 2>/dev/null || true
          ticks=0
          while kill -0 "$app_pid_value" 2>/dev/null && [ "$ticks" -lt 20 ]; do
            sleep 0.1
            ticks=$((ticks + 1))
          done
          if kill -0 "$app_pid_value" 2>/dev/null; then kill -KILL "$app_pid_value" 2>/dev/null || true; fi
          ;;
      esac
    done
    if [ "$rc" -ne 0 ]; then
      printf 'NATIVE_UI_CLEANUP pid_files=%s exact_scratch_apps=%s\n' "$cleanup_pid_files" "$cleanup_exact_apps" >&2
    fi
  fi
  if [ -n "$run_dir" ]; then
    case $run_dir in */ui-proof.* | */ui-build.*) rm -rf "$run_dir" ;; esac
  fi
  if [ "$ui_lock_owned" -eq 1 ] && [ -n "$ui_lock_dir" ]; then
    rmdir "$ui_lock_dir" 2>/dev/null || true
    ui_lock_owned=0
  fi
  exit "$rc"
}
trap finish EXIT
trap 'exit 130' INT
trap 'exit 143' TERM HUP

mode=${1:-}
case $mode in --build-only)
  [ $# -eq 2 ] || usage
  [ "$(uname -s)" = Darwin ] || harness platform_not_darwin
  command -v xcrun >/dev/null 2>&1 || harness xcode_tools_missing
  work_parent=$2
  case $work_parent in '' | / | . | ..) usage ;; esac
  mkdir -p "$work_parent"
  run_dir=$(mktemp -d "$work_parent/ui-proof.XXXXXX") || harness scratch_create_failed
  log=$run_dir/build.log
  mkdir -p "$run_dir/home" "$run_dir/tmp"
  build_project=$run_dir/project/NativeHostProof.xcodeproj
  mkdir -p "$run_dir/project" || harness scratch_project_failed
  cp -R "$project" "$build_project" || harness scratch_project_copy_failed
  cp "$here/UITests.m" "$run_dir/project/UITests.m" || harness scratch_test_source_copy_failed
  developer=$(xcode-select -p 2>/dev/null) || harness xcode_developer_directory_unavailable
  sdk=$(xcrun --sdk macosx --show-sdk-path 2>/dev/null) || harness macos_sdk_unavailable
  derived_data=$run_dir/DerivedData
  write_runner_entitlements || harness entitlement_file_create_failed
  if env -i PATH="$PATH" HOME="$run_dir/home" TMPDIR="$run_dir/tmp" DEVELOPER_DIR="$developer" SDKROOT="$sdk" \
      xcrun xcodebuild build-for-testing -project "$build_project" -scheme "$scheme" -destination 'platform=macOS' \
      -derivedDataPath "$derived_data" -parallel-testing-enabled NO \
      CODE_SIGNING_ALLOWED=YES CODE_SIGNING_REQUIRED=NO CODE_SIGN_IDENTITY=- CODE_SIGN_STYLE=Manual \
      CODE_SIGN_ENTITLEMENTS="$entitlements" \
      > "$log" 2>&1; then
    if verify_runner_entitlements; then
      printf 'UI_PROOF_ENTITLEMENT ok sandbox=enabled scratch_scope=exact-ui-proof-directory\n'
      printf 'NATIVE_UI_BUILD ok target=NativeHostProof\n'
      exit 0
    else
      harness test_runner_write_scope_mismatch
    fi
  else
    sed -e "s|$run_dir|<scratch>|g" -e "s|$here|<project>|g" "$log" | tail -n 35 >&2
    fail test_bundle_build_failed
  fi
  ;;
--run | --run-app-seam | --run-ui)
  [ $# -eq 4 ] || usage
  [ "$(uname -s)" = Darwin ] || harness platform_not_darwin
  command -v xcrun >/dev/null 2>&1 || harness xcode_tools_missing
  app_bundle=$2
  fixture=$3
  work_parent=$4
  [ -d "$app_bundle" ] && [ -f "$app_bundle/Contents/MacOS/DuoSpool" ] || harness relocated_app_missing
  [ -f "$fixture" ] || harness fixture_missing
  case $work_parent in '' | / | . | ..) usage ;; esac
  mkdir -p "$work_parent"
  # One bounded desktop interval at a time: a second invocation waits for the
  # run-owned lock and otherwise reports a named contention classification.
  ui_lock_dir=/private/tmp/duospool-macos-ui-lock
  if [ -d "$ui_lock_dir" ]; then
    stale_lock=$(find "$ui_lock_dir" -maxdepth 0 -mmin +15 -print 2>/dev/null || true)
    [ -z "$stale_lock" ] || rmdir "$ui_lock_dir" 2>/dev/null || true
  fi
  lock_ticks=0
  while ! mkdir "$ui_lock_dir" 2>/dev/null; do
    lock_ticks=$((lock_ticks + 1))
    [ "$lock_ticks" -lt 1200 ] || harness desktop_lock_timeout
    sleep 0.1
  done
  ui_lock_owned=1
  if [ "$mode" = "--run-ui" ]; then watchdog_ticks=3600; fi
  run_dir=$(mktemp -d "$work_parent/ui-proof.XXXXXX") || harness scratch_create_failed
  fixture_dir=$run_dir/fixtures
  channel=$run_dir/channel
  derived_data=$run_dir/DerivedData
  result_bundle=$run_dir/NativeHostProof.xcresult
  build_log=$run_dir/xcodebuild-build.log
  xcode_log=$run_dir/xcodebuild-test.log
  mkdir -p "$fixture_dir" "$channel" "$run_dir/tmp" || harness scratch_layout_failed
  app_bundle=$(cd "$app_bundle" && pwd -P)
  fixture=$(cd "${fixture%/*}" && pwd -P)/${fixture##*/}
  app_executable=$app_bundle/Contents/MacOS/DuoSpool
  app_pid_dir="$channel"

  cp "$fixture" "$fixture_dir/fixture-unusual.payload" || harness fixture_copy_failed
  : > "$fixture_dir/malformed-empty.bin"
  printf '\001\002\003' > "$fixture_dir/malformed-short.bin"
  dd if=/dev/zero of="$fixture_dir/copier-prefix.tmp" bs=512 count=1 2>/dev/null || harness negative_generation_failed
  cat "$fixture" >> "$fixture_dir/copier-prefix.tmp" || harness negative_generation_failed
  mv "$fixture_dir/copier-prefix.tmp" "$fixture_dir/copier-prefixed.pce" || harness negative_generation_failed
  dd if=/dev/zero of="$fixture_dir/oversized.pce" bs=1048576 count=1 2>/dev/null || harness negative_generation_failed
  printf '\000' >> "$fixture_dir/oversized.pce"
  dd if=/dev/zero of="$fixture_dir/unsupported-196608.pce" bs=196608 count=1 2>/dev/null || harness negative_generation_failed

  unsupported_size=$(wc -c < "$fixture_dir/unsupported-196608.pce" | tr -d ' ')
  [ "$unsupported_size" -eq 196608 ] || harness unsupported_size_mismatch
  [ $((unsupported_size % 8192)) -eq 0 ] || harness unsupported_bank_alignment_mismatch
  [ "$unsupported_size" -lt 1048576 ] || harness unsupported_image_over_cap
  if command -v shasum >/dev/null 2>&1; then
    sha256_tool=shasum
  elif command -v sha256sum >/dev/null 2>&1; then
    sha256_tool=sha256sum
  else
    harness sha256_tool_missing
  fi
  file_sha256() {
    if [ "$sha256_tool" = shasum ]; then
      shasum -a 256 "$1" | awk '{ print $1 }' | sed -n '1p'
    else
      sha256sum "$1" | awk '{ print $1 }' | sed -n '1p'
    fi
  }
  unsupported_hash=$(file_sha256 "$fixture_dir/unsupported-196608.pce")
  fixture_hash=$(file_sha256 "$fixture")
  case $unsupported_hash in '' | *[!0-9a-f]*) harness unsupported_identity_invalid ;; esac
  [ "${#unsupported_hash}" -eq 64 ] || harness unsupported_identity_invalid

  developer=$(xcode-select -p 2>/dev/null) || harness xcode_developer_directory_unavailable
  sdk=$(xcrun --sdk macosx --show-sdk-path 2>/dev/null) || harness macos_sdk_unavailable
  [ -d "$developer" ] && [ -d "$sdk" ] || harness macos_sdk_unavailable
  mkdir -p "$run_dir/home"
  write_runner_entitlements || harness entitlement_file_create_failed
  if env -i PATH="$PATH" HOME="$run_dir/home" TMPDIR="$run_dir/tmp" \
      DEVELOPER_DIR="$developer" SDKROOT="$sdk" \
      xcrun xcodebuild build-for-testing -project "$project" -scheme "$scheme" -destination 'platform=macOS' \
      -derivedDataPath "$derived_data" -parallel-testing-enabled NO \
      CODE_SIGNING_ALLOWED=YES CODE_SIGNING_REQUIRED=NO CODE_SIGN_IDENTITY=- CODE_SIGN_STYLE=Manual \
      CODE_SIGN_ENTITLEMENTS="$entitlements" > "$build_log" 2>&1; then
    :
  else
    sed -e "s|$run_dir|<scratch>|g" -e "s|$here|<project>|g" "$build_log" | tail -n 35 >&2
    harness test_bundle_build_failed
  fi
  verify_runner_entitlements || harness test_runner_write_scope_mismatch
  printf 'UI_PROOF_ENTITLEMENT ok sandbox=enabled scratch_scope=exact-ui-proof-directory\n'
  selector=""
  if [ "$mode" = "--run-app-seam" ]; then
    selector="-only-testing:NativeHostProof/NativeHostUITests/testAppSidePickerProofSeam"
  elif [ "$mode" = "--run-ui" ]; then
    selector="-only-testing:NativeHostProof/NativeHostUITests/testNativeLocalPlayLifecycle"
  else
    # --run is the four base cases only. The scheme's TestAction includes the
    # whole target, so an empty selector would also run the lifecycle and
    # app-seam tests and their case-* markers, breaking the cases=4 inventory
    # below. The rendered NSOpenPanel these two methods drive is not
    # controllable on every host; the gate uses --run-ui and --run-app-seam.
    selector="-only-testing:NativeHostProof/NativeHostUITests/testPickerStatusRefusalAndUnsupportedRecovery -only-testing:NativeHostProof/NativeHostUITests/testQuitInvalidatesPanelAndPendingLoad"
  fi
  env -i PATH="$PATH" HOME="$run_dir/home" TMPDIR="$run_dir/tmp" \
    DEVELOPER_DIR="$developer" SDKROOT="$sdk" \
    TEST_RUNNER_DS_UI_APP_PATH="$app_bundle" \
    TEST_RUNNER_DS_UI_FIXTURE_DIR="$fixture_dir" \
    TEST_RUNNER_DUOSPOOL_UI_PROOF_CHANNEL="$channel" \
    xcrun xcodebuild test-without-building -project "$project" -scheme "$scheme" -destination 'platform=macOS' \
    -derivedDataPath "$derived_data" -resultBundlePath "$result_bundle" -parallel-testing-enabled NO \
    $selector \
    CODE_SIGNING_ALLOWED=YES CODE_SIGNING_REQUIRED=NO CODE_SIGN_IDENTITY=- CODE_SIGN_STYLE=Manual \
    CODE_SIGN_ENTITLEMENTS="$entitlements" > "$xcode_log" 2>&1 &
  xcode_pid=$!
  [ -n "$xcode_pid" ] || harness xcodebuild_launch_failed
  ticks=0
  while kill -0 "$xcode_pid" 2>/dev/null && [ "$ticks" -lt "$watchdog_ticks" ]; do
    sleep 0.1
    ticks=$((ticks + 1))
  done
  if kill -0 "$xcode_pid" 2>/dev/null; then
    harness watchdog_timeout
  fi
  if wait "$xcode_pid"; then xcode_rc=0; else xcode_rc=$?; fi
  xcode_pid=""

  if [ -f "$channel/harness-error" ]; then
    harness_reason=$(sed -n 's/^reason=//p' "$channel/harness-error" | sed -n '1p')
    case $harness_reason in '' | *[!A-Za-z0-9_-]*) harness_reason=unknown ;; esac
    sed -e "s|$run_dir|<scratch>|g" -e "s|$here|<project>|g" \
      -e "s|$app_bundle|<app>|g" -e "s|$fixture_dir|<fixtures>|g" "$xcode_log" \
      | grep -E 'error:|failed|Test Case|Testing started|Assertion Failure' | tail -n 16 >&2 || true
    if [ -f "$channel/panel-accessibility.txt" ]; then
      printf 'NATIVE_UI_PANEL_HIERARCHY_BEGIN\n' >&2
      sed -e "s|$run_dir|<scratch>|g" -e "s|$app_bundle|<app>|g" -e "s|$fixture_dir|<fixtures>|g" \
        "$channel/panel-accessibility.txt" | sed -n '1,18p' >&2
      printf 'NATIVE_UI_PANEL_HIERARCHY_END\n' >&2
    fi
    printf 'NATIVE_UI_HARNESS_DETAIL reason=%s\n' "$harness_reason" >&2
    harness gui_or_automation_unavailable
  fi
  if [ -f "$channel/assertion-failed" ]; then
    failed_case=$(sed -n 's/^case=//p' "$channel/assertion-failed" | sed -n '1p')
    case $failed_case in '' | *[!A-Za-z0-9_-]*) failed_case=unknown ;; esac
    sed -e "s|$run_dir|<scratch>|g" -e "s|$here|<project>|g" \
      -e "s|$app_bundle|<app>|g" -e "s|$fixture_dir|<fixtures>|g" "$xcode_log" \
      | grep -E 'error:|failed|Test Case|Testing started|Assertion Failure' | tail -n 12 >&2 || true
    if [ -f "$channel/app-picker-diagnostic" ]; then
      printf 'NATIVE_APP_PICKER_DIAGNOSTIC_BEGIN\n' >&2
      sed -e "s|$run_dir|<scratch>|g" -e "s|$app_bundle|<app>|g" -e "s|$fixture_dir|<fixtures>|g" \
        "$channel/app-picker-diagnostic" | sed -n '1,5p' >&2
      printf 'NATIVE_APP_PICKER_DIAGNOSTIC_END\n' >&2
    fi
    if [ -f "$channel/lifecycle-diagnostic" ]; then
      printf 'NATIVE_UI_LIFECYCLE_DIAGNOSTIC_BEGIN\n' >&2
      sed -e "s|$run_dir|<scratch>|g" -e "s|$app_bundle|<app>|g" -e "s|$fixture_dir|<fixtures>|g" \
        "$channel/lifecycle-diagnostic" | sed -n '1,3p' >&2
      printf 'NATIVE_UI_LIFECYCLE_DIAGNOSTIC_END\n' >&2
    fi
    if [ -f "$channel/panel-accessibility.txt" ]; then
      printf 'NATIVE_UI_PANEL_HIERARCHY_BEGIN\n' >&2
      sed -e "s|$run_dir|<scratch>|g" -e "s|$app_bundle|<app>|g" -e "s|$fixture_dir|<fixtures>|g" \
        "$channel/panel-accessibility.txt" | sed -n '1,18p' >&2
      printf 'NATIVE_UI_PANEL_HIERARCHY_END\n' >&2
    fi
    printf 'NATIVE_UI_ASSERTION_FAIL case=%s\n' "$failed_case" >&2
    exit 1
  fi
  if [ "$xcode_rc" -ne 0 ]; then
    sed -e "s|$run_dir|<scratch>|g" -e "s|$here|<project>|g" "$xcode_log" | tail -n 100 >&2
    harness runner_failed_or_skipped
  fi

  if [ "$mode" = "--run-app-seam" ]; then
    for case_marker in case-app-picker-config case-app-picker-cancel-idle case-app-picker-selection \
        case-app-picker-cancel-running case-app-picker-refusal-recovery; do
      [ -f "$channel/$case_marker" ] && [ "$(sed -n '1p' "$channel/$case_marker")" = pass ] || harness app_picker_test_silent_or_skipped
    done
    case_count=$(find "$channel" -maxdepth 1 -type f -name 'case-app-picker-*' | wc -l | tr -d ' ')
    [ "$case_count" -eq 5 ] || harness app_picker_marker_inventory_mismatch
    printf 'NATIVE_APP_PICKER_CONFIG ok\n'
    printf 'NATIVE_APP_PICKER_CANCEL_IDLE ok\n'
    printf 'NATIVE_APP_PICKER_SELECTION ok\n'
    printf 'NATIVE_APP_PICKER_CANCEL_RUNNING ok\n'
    printf 'NATIVE_APP_PICKER_REFUSAL_RECOVERY ok\n'
    printf 'NATIVE_APP_PICKER_RESULT ok cases=5 coverage=app-side-only rendered-panel=unsupported\n'
  elif [ "$mode" = "--run-ui" ]; then
    for case_marker in case-lifecycle-boot case-lifecycle-keyboard case-lifecycle-held-focus \
        case-lifecycle-reset case-lifecycle-reset-refusal case-lifecycle-quit-running \
        case-lifecycle-startup-failure case-lifecycle-quit-phases case-lifecycle-repeat-cycles; do
      [ -f "$channel/$case_marker" ] && [ "$(sed -n '1p' "$channel/$case_marker")" = pass ] || harness ui_lifecycle_test_silent_or_skipped
    done
    case_count=$(find "$channel" -maxdepth 1 -type f -name 'case-lifecycle-*' | wc -l | tr -d ' ')
    [ "$case_count" -eq 9 ] || harness ui_lifecycle_marker_inventory_mismatch
    printf 'NATIVE_UI_LIFECYCLE_BOOT ok\n'
    printf 'NATIVE_UI_LIFECYCLE_KEYBOARD ok\n'
    printf 'NATIVE_UI_LIFECYCLE_FOCUS ok\n'
    printf 'NATIVE_UI_LIFECYCLE_RESET ok\n'
    printf 'NATIVE_UI_LIFECYCLE_REFUSAL ok\n'
    printf 'NATIVE_UI_LIFECYCLE_QUIT ok\n'
    printf 'NATIVE_UI_LIFECYCLE_STARTUP_FAILURE ok\n'
    printf 'NATIVE_UI_LIFECYCLE_QUIT_PHASES ok\n'
    printf 'NATIVE_UI_LIFECYCLE_REPEAT ok\n'
    printf 'NATIVE_UI_RESULT ok cases=9 evidence=E0-repeatability-only rendered-panel=unsupported\n'
  else
    for case_marker in case-open-cancel case-refusal-recovery case-unsupported-recovery case-quit-invalidation; do
      [ -f "$channel/$case_marker" ] && [ "$(sed -n '1p' "$channel/$case_marker")" = pass ] || harness ui_test_silent_or_skipped
    done
    case_count=$(find "$channel" -maxdepth 1 -type f -name 'case-*' | wc -l | tr -d ' ')
    [ "$case_count" -eq 4 ] || harness ui_marker_inventory_mismatch
    printf 'NATIVE_UI_OPEN_CANCEL ok\n'
    printf 'NATIVE_UI_REFUSAL_RECOVERY ok\n'
    printf 'NATIVE_UI_UNSUPPORTED_SELECTION ok load.size_unsupported size=%s bank=8192 sha256=%s evidence=E0-repeatability-only\n' "$unsupported_size" "$unsupported_hash"
    printf 'NATIVE_UI_QUIT_INVALIDATION ok\n'
    printf 'NATIVE_UI_RESULT ok cases=4 evidence=E0-repeatability-only\n'
  fi
  unsupported_after=$(file_sha256 "$fixture_dir/unsupported-196608.pce")
  [ "$unsupported_after" = "$unsupported_hash" ] || fail unsupported_fixture_changed
  fixture_after=$(file_sha256 "$fixture")
  [ "$fixture_after" = "$fixture_hash" ] || fail source_fixture_changed

  ;;
*) usage ;;
esac
