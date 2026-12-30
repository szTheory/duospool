#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# proof.sh - headless proof of a built provider through LibFuturo's `fp run`, on the owned consumer_io and lf_resume fixtures: both
# console configurations at 48000 Hz, the refusal of another rate, the build identifier, audio parity with a native build of the
# same adapter revision against the same LibFuturo header, and the save-state check. `fp run` treats a module without save states as
# no failure, so the check is judged here, and each judge is also run on an input it must reject. What `fp run` cannot show (stereo,
# guest units, machine time, a second process) proof-states.mjs checks on the module itself, with the refusal of damaged states and
# of states of another content, console, build and target, and it records what a capture and a restore cost. The proof builds the
# other build itself and writes the other-target states with a native build. No gate job runs it.
#
# usage: proof.sh PROVIDER_DIR LIBFUTURO_CHECKOUT
# exit  : 0 pass | 1 a check failed | 2 usage
#
# Needs node, ca65, ld65, cc (little-endian host), a LibFuturo checkout holding the revision named in provider.json (only read) and,
# for the second provider, what build-provider.sh needs: Docker with the pinned image and a clean source tree. Every result is E0
# repeatability and integration evidence only. The scratch directory is left in TMPDIR and its path is printed.
set -eu
LC_ALL=C; export LC_ALL

fail() {
  echo "PROVIDER_PROOF FAIL $1" >&2
  exit 1
}

sha_of() {
  if command -v sha256sum > /dev/null 2>&1; then
    sha256sum "$1" | awk '{ print $1 }'
  else
    shasum -a 256 "$1" | awk '{ print $1 }'
  fi
}

[ $# -eq 2 ] || { echo "usage: proof.sh PROVIDER_DIR LIBFUTURO_CHECKOUT" >&2; exit 2; }
provider=$(CDPATH='' cd -- "$1" && pwd -P)
lf_checkout=$2
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd -P)
root=$(git -C "$here" rev-parse --show-toplevel)

# field NAME: one top-level string of provider.json
field() {
  node -e 'const v = require(process.argv[1])[process.argv[2]]; if (typeof v !== "string" || !v) process.exit(1); process.stdout.write(v)' \
    "$provider/provider.json" "$1" || fail "provider.json lacks $1"
}
rev=$(field sourceRevision)
lf_rev=$(field libfuturoRevision)
build_id=$(field buildId)
profile=$(field profile)
for r in "$rev" "$lf_rev"; do
  printf '%s\n' "$r" | grep -Eq '^[0-9a-f]{40}$' || fail "provider.json holds a malformed revision"
done
# the sums list exactly the four provider files (an empty or short list would check nothing), and provider.json states the same files
listed=$(awk '{ print $2 }' "$provider/PROVIDER-SHA256SUMS" | sort | tr '\n' ' ')
[ "$listed" = "candidate.mjs candidate.wasm facade.mjs pce-module.mjs " ] ||
  fail "PROVIDER-SHA256SUMS does not list exactly the four provider files"
while read -r want name; do
  [ "$(sha_of "$provider/$name")" = "$want" ] || fail "$name does not match PROVIDER-SHA256SUMS"
done < "$provider/PROVIDER-SHA256SUMS"
node -e '
  const { readFileSync } = require("node:fs");
  const { createHash } = require("node:crypto");
  const dir = process.argv[1];
  const files = require(dir + "/provider.json").files;
  if (!Array.isArray(files) || files.map(f => f.name).sort().join(" ") !== "candidate.mjs candidate.wasm facade.mjs pce-module.mjs") process.exit(1);
  for (const f of files) {
    const bytes = readFileSync(dir + "/" + f.name);
    if (f.bytes !== bytes.length || f.sha256 !== createHash("sha256").update(bytes).digest("hex")) process.exit(1);
  }
' "$provider" || fail "the files in provider.json differ from the provider directory"
# the harness and the second-build recipe run from this working tree: they must be the ones the provider's revision holds
git -C "$root" diff --quiet "$rev" -- hosts/libfuturo/web ||
  fail "hosts/libfuturo/web differs from the provider's sourceRevision"

# capability_ok FILE: the provider.json FILE states save-state support as the boolean true
capability_ok() {
  node -e 'if (require(process.argv[1]).saveStates !== true) process.exit(1)' "$1"
}

# judge_state REPORT FRAME: the save-state check of the `fp run` report passed, at FRAME, on a state that is not empty
judge_state() {
  node -e '
    const [file, frame] = process.argv.slice(1);
    const s = require(file).state;
    if (!s || s.status !== "pass" || !(s.bytes > 0) || s.frame !== Number(frame)) {
      console.error("state check: " + JSON.stringify(s));
      process.exit(1);
    }
    console.log("STATE ok report=" + require("node:path").basename(file) + " frame=" + s.frame + " bytes=" + s.bytes);
  ' "$1" "$2"
}

# identity_ok BUILD_ID REV: the build identifier ends with + and the first 12 characters of REV
identity_ok() {
  case $1 in
    *"+$(printf '%s' "$2" | cut -c1-12)") return 0 ;;
  esac
  return 1
}
identity_ok "$build_id" "$rev" || fail "buildId does not name sourceRevision"

work=$(mktemp -d "${TMPDIR:-/tmp}/duospool-proof.XXXXXXXX")
work=$(CDPATH='' cd -- "$work" && pwd -P)
echo "proof: scratch $work" >&2
capability_ok "$provider/provider.json" || fail "provider.json does not state save-state support"
node "$here/probe-states.mjs" "$provider" "$work/probe.txt" || fail "the capability probe of the built module"
[ "$(cat "$work/probe.txt")" = true ] || fail "the built module has no save states"
mkdir "$work/duo" "$work/lf"
git -C "$root" archive --output="$work/duo.tar" "$rev" fixtures/src/consumer_io.s fixtures/src/lf_resume.s fixtures/lib
git -C "$lf_checkout" archive --output="$work/lf.tar" "$lf_rev" scripts examples/browser-player package.json
tar -xf "$work/duo.tar" -C "$work/duo"
tar -xf "$work/lf.tar" -C "$work/lf"

ca65 --cpu huc6280 -D ROMBANKS=32 -I "$work/duo/fixtures/lib" "$work/duo/fixtures/src/consumer_io.s" -o "$work/consumer-io.o"
ld65 -C "$work/duo/fixtures/lib/hucard.cfg" -D ROMBANKS=32 "$work/consumer-io.o" -o "$work/consumer-io.pce"
[ "$(sha_of "$work/consumer-io.pce")" = 76abddfa1fef24c07df054c846b931eeccd2d71c65bb76f2e56e951c83fe69bb ] ||
  fail "the assembled consumer-io fixture hash differs"
ca65 --cpu huc6280 -D ROMBANKS=32 -I "$work/duo/fixtures/lib" "$work/duo/fixtures/src/lf_resume.s" -o "$work/lf-resume.o"
ld65 -C "$work/duo/fixtures/lib/hucard.cfg" -D ROMBANKS=32 "$work/lf-resume.o" -o "$work/lf-resume.pce"
[ "$(sha_of "$work/lf-resume.pce")" = ceda55990f823cb45ac2a7a9c8e87a8accdc7c2f6295aeed636af78a80b46eef ] ||
  fail "the assembled lf-resume fixture hash differs"
printf '30-89 0x01\n150-209 0x02\n' > "$work/input.txt"

# fp_run NAME CONFIG RATE [ARGS...]: one `fp run` of fp_module on fp_content; the report goes to NAME.json and the exit status to
# fp_code. A control points fp_module at a module that wraps the provider's.
fp_module=$provider/pce-module.mjs
fp_content=$work/consumer-io.pce
fp_run() {
  fp_name=$1
  fp_config=$2
  fp_rate=$3
  shift 3
  if node "$work/lf/scripts/fp" run --module "$fp_module" --content "$fp_content" \
    --profile "$profile" --config "$fp_config" --audio-rate "$fp_rate" --max-content 1048576 "$@" \
    > "$work/$fp_name.json" 2> "$work/$fp_name.err"; then fp_code=0; else fp_code=$?; fi
}

for config in duospool-hucard-default duospool-hucard-pc-engine; do
  fp_run "$config" "$config" 48000 --frames 600 --repeat 3 --input "$work/input.txt" --wav "$work/$config.wav"
  if [ "$fp_code" -ne 0 ]; then
    cat "$work/$config.json" "$work/$config.err" >&2
    fail "fp run exit $fp_code for $config"
  fi
  node -e '
    const [file, config, buildId, wavFile] = process.argv.slice(1);
    const r = require(file);
    const bad = [];
    if (r.result !== "pass") bad.push("result " + r.result);
    if (r.determinism.status !== "pass" || r.determinism.runs !== 3) bad.push("determinism " + r.determinism.status);
    if (r.audio.silent !== false) bad.push("silent audio");
    if (r.audioRate !== 48000) bad.push("audio rate " + r.audioRate);
    if (r.core.buildId !== buildId) bad.push("build id " + r.core.buildId);
    if (r.core.configurationId !== config) bad.push("configuration " + r.core.configurationId);
    // 600 frames at 59826/1000 fps hold floor(600 * 48000 * 1000 / 59826) output samples, within 2
    const want = Math.floor((600 * 48000 * 1000) / 59826);
    const wav = require("node:fs").readFileSync(wavFile).readUInt32LE(40) / 2;
    if (Math.abs(wav - want) > 2) bad.push("WAV samples " + wav + ", expected " + want);
    if (bad.length) { console.error(bad.join(", ")); process.exit(1); }
    console.log("FP_RUN ok config=" + config + " frames=" + r.frames + " samples=" + r.audio.samples + " video=" + r.video.hash +
      " audio=" + r.audio.hash);
  ' "$work/$config.json" "$config" "$build_id" "$work/$config.wav" || fail "the fp run report for $config"
  judge_state "$work/$config.json" 300 || fail "the save-state check for $config"
done

fp_run refused duospool-hucard-default 111862 --frames 1
[ "$fp_code" -eq 3 ] || fail "--audio-rate 111862 gave exit $fp_code, expected 3 (refused)"
echo "FP_REFUSAL ok audio-rate=111862 exit=3"

node --input-type=module -e '
  import { pathToFileURL } from "node:url";
  const [module, buildId] = process.argv.slice(1);
  const create = (await import(pathToFileURL(module).href)).default;
  const core = await create({});
  const got = core.UTF8ToString(core._lfweb_build_id());
  if (got !== buildId) { console.error("lfweb_build_id is " + got); process.exit(1); }
' "$provider/pce-module.mjs" "$build_id" || fail "lfweb_build_id differs from provider.json"

# Parity: build the fit check natively from the revision the provider was built from, against its vendored header, which must equal
# the header the provider was built against. Its own 60-frame contract must pass, and the module's mono audio must equal the native
# stereo averaged the way bridge.c does it (truncated toward zero).
mkdir "$work/sdk"
git -C "$root" archive --output="$work/native.tar" "$rev" src/core src/api include/duospool hosts/libfuturo
git -C "$lf_checkout" archive --output="$work/sdk.tar" "$lf_rev" include/libfuturo
tar -xf "$work/native.tar" -C "$work/duo"
tar -xf "$work/sdk.tar" -C "$work/sdk"
[ "$(sha_of "$work/sdk/include/libfuturo/libfuturo.h")" = "$(field sdkSha256)" ] || fail "the LibFuturo header differs from provider.json"
tail -n +4 "$work/duo/hosts/libfuturo/libfuturo.h" > "$work/vendored.h"
cmp -s "$work/vendored.h" "$work/sdk/include/libfuturo/libfuturo.h" || fail "the vendored libfuturo.h differs from the pinned header"
cc -std=c11 -O2 -fwrapv -I"$work/duo/include" -I"$work/duo/src/core" -I"$work/duo/hosts/libfuturo" \
  "$work"/duo/src/core/*.c "$work"/duo/src/api/*.c "$work/duo/hosts/libfuturo/libfuturo_adapter.c" \
  "$work/duo/hosts/libfuturo/fitcheck.c" -o "$work/fitcheck" || fail "the native build against the pinned header"
"$work/fitcheck" --rom "$work/consumer-io.pce" --frames 60 > "$work/native.out" 2>&1 || true
grep -q '^LF_RESULT ok ' "$work/native.out" || {
  cat "$work/native.out" >&2
  fail "the native 60-frame contract against the pinned header"
}
"$work/fitcheck" --rom "$work/consumer-io.pce" --dump-pcm "$work/native.pcm" > "$work/dump.out" || fail "the native PCM dump"
fp_run parity duospool-hucard-default 48000 --frames 60 --wav "$work/parity.wav"
[ "$fp_code" -eq 0 ] || fail "fp run exit $fp_code for the parity run"
node -e '
  const { readFileSync } = require("node:fs");
  const [pcmFile, wavFile] = process.argv.slice(1);
  const pcm = readFileSync(pcmFile);
  const wav = readFileSync(wavFile);
  const mono = Buffer.alloc(pcm.length / 2);
  for (let at = 0; at < pcm.length; at += 4) {
    mono.writeInt16LE(Math.trunc((pcm.readInt16LE(at) + pcm.readInt16LE(at + 2)) / 2), at / 2);
  }
  if (!pcm.length || wav.readUInt32LE(24) !== 48000 || wav.readUInt32LE(40) !== mono.length || !mono.equals(wav.subarray(44))) {
    console.error("native " + mono.length + " bytes, module " + wav.readUInt32LE(40) + " bytes, not equal");
    process.exit(1);
  }
  console.log("PARITY ok frames=60 samples=" + mono.length / 2 + " native=module");
' "$work/native.pcm" "$work/parity.wav" || fail "the module audio differs from the native build"

# Save states on lf_resume, whose picture and sound move (consumer_io shows a still screen, which a restore that does nothing also
# continues). I, then II held across the capture at frame 45, then I again, so video and audio change after the capture point.
fp_content=$work/lf-resume.pce
printf '20-39 0x01\n40-59 0x02\n70-79 0x01\n' > "$work/resume-input.txt"
# state_run NAME CONFIG: the save-state check of `fp run` on lf_resume, captured at frame 45 and replayed to frame 105
state_run() {
  fp_run "$1" "$2" 48000 --frames 105 --state-at 45 --repeat 1 --input "$work/resume-input.txt"
}
for config in duospool-hucard-default duospool-hucard-pc-engine; do
  state_run "resume-$config" "$config"
  if [ "$fp_code" -ne 0 ]; then
    cat "$work/resume-$config.json" "$work/resume-$config.err" >&2
    fail "fp run exit $fp_code on lf_resume for $config"
  fi
  judge_state "$work/resume-$config.json" 45 || fail "the save-state check on lf_resume for $config"
done

# Controls. A shim is a module that builds the provider's and replaces one export on the built instance.
provider_url=$(node -e 'process.stdout.write(require("node:url").pathToFileURL(process.argv[1]).href)' "$provider/pce-module.mjs")
# shim NAME EXPORT VALUE: write $work/shim-NAME/pce-module.mjs, in which EXPORT returns VALUE
shim() {
  mkdir "$work/shim-$1"
  cat > "$work/shim-$1/pce-module.mjs" <<SHIM
import built from "$provider_url";
export default async options => {
  const core = await built(options);
  core.$2 = () => $3;
  return core;
};
SHIM
}

# a module without save states: the probe must say false, `fp run` passes it, and the judge must reject that report
shim nosize _lfweb_snapshot_size -2
node "$here/probe-states.mjs" "$work/shim-nosize" "$work/shim-nosize/probe.txt" || fail "the probe of the shim without a snapshot size"
[ "$(cat "$work/shim-nosize/probe.txt")" = false ] || fail "control: the probe accepted a module without a snapshot size"
echo "CONTROL red name=probe-nosize"
fp_module=$work/shim-nosize/pce-module.mjs
state_run shim-nosize-run duospool-hucard-default
fp_module=$provider/pce-module.mjs
[ "$fp_code" -eq 0 ] || fail "fp run exit $fp_code on the shim without a snapshot size, expected 0"
node -e 'if (require(process.argv[1]).state.status !== "unsupported") process.exit(1)' "$work/shim-nosize-run.json" ||
  fail "the shim without a snapshot size did not report the state check as unsupported"
if judge_state "$work/shim-nosize-run.json" 45 2> "$work/shim-nosize-run.judge"; then
  fail "control: the state judge accepted an unsupported state check"
fi
echo "CONTROL red name=judge-unsupported"

# a restore that does nothing and says it worked: the state check of `fp run` itself must see the replay differ
shim norestore _lfweb_snapshot_restore 0
fp_module=$work/shim-norestore/pce-module.mjs
state_run shim-norestore-run duospool-hucard-default
fp_module=$provider/pce-module.mjs
[ "$fp_code" -eq 1 ] || fail "fp run exit $fp_code on the shim whose restore does nothing, expected 1"
node -e '
  const s = require(process.argv[1]).state;
  if (s.status !== "fail" || !String(s.detail).startsWith("video differs")) {
    console.error("state check: " + JSON.stringify(s));
    process.exit(1);
  }
' "$work/shim-norestore-run.json" || fail "control: a restore that does nothing was not seen as a video difference"
echo "CONTROL red name=restore-noop"

# a provider.json that states no save states
node -e '
  const { readFileSync, writeFileSync } = require("node:fs");
  const [from, to] = process.argv.slice(1);
  writeFileSync(to, JSON.stringify({ ...JSON.parse(readFileSync(from, "utf8")), saveStates: false }));
' "$provider/provider.json" "$work/provider-false.json"
if capability_ok "$work/provider-false.json"; then fail "control: a provider.json without save states was accepted"; fi
echo "CONTROL red name=capability-false"

# the build identifier of another revision
if identity_ok "$build_id" 0000000000000000000000000000000000000000; then
  fail "control: the build identifier was accepted for another revision"
fi
echo "CONTROL red name=identity-other-revision"

# Save states on the built module itself, where `fp run` cannot look: both stereo channels against the native dump of lf_resume,
# guest units and machine time, and a second process.
"$work/fitcheck" --rom "$work/lf-resume.pce" --dump-pcm "$work/resume.pcm" > "$work/dump-resume.out" ||
  fail "the native PCM dump of lf_resume"
node "$here/proof-states.mjs" continue "$provider" "$work/lf-resume.pce" "$work/resume.pcm" "$work/states" ||
  fail "the continuation of the built module"
node "$here/proof-states.mjs" resume "$provider" "$work/lf-resume.pce" "$work/states" ||
  fail "the continuation of the built module in a second process"

# Refusals on the built module. The other build is this provider's revision under another version; the other target is a native
# build of the same adapter that carries this provider's build identifier, so that only the target differs.
sh "$here/build-provider.sh" v0.0-other "$lf_checkout" "$work/other" "$rev" || fail "the second provider build"
echo "proof: other provider at $work/other" >&2
cc -std=c11 -O2 -fwrapv -DLF_BUILD_ID="\"$build_id\"" -I"$work/duo/include" -I"$work/duo/src/core" -I"$work/duo/hosts/libfuturo" \
  "$work"/duo/src/core/*.c "$work"/duo/src/api/*.c "$work/duo/hosts/libfuturo/libfuturo_adapter.c" \
  "$work/duo/hosts/libfuturo/fitcheck.c" -o "$work/fitcheck-stamped" || fail "the native build with the provider's build identifier"
mkdir "$work/native-states"
"$work/fitcheck-stamped" --rom "$work/lf-resume.pce" --continuation-write "$work/native-states" > "$work/native-states.out" 2>&1 || {
  cat "$work/native-states.out" >&2
  fail "writing the native states"
}
node "$here/proof-states.mjs" refuse "$provider" "$work/other" "$work/lf-resume.pce" "$work/consumer-io.pce" "$work/native-states" ||
  fail "the refusals of the built module"
node "$here/proof-states.mjs" cost "$provider" "$work/lf-resume.pce" || fail "the capture cost"

echo "PROVIDER_PROOF ok buildId=$build_id configs=2 audio=48000 parity=1 states=pass refusals=pass wasm=$(sha_of "$provider/candidate.wasm") evidence=E0-repeatability-only"
