#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# proof.sh - headless proof of a built provider through LibFuturo's `fp run`, on the owned consumer_io fixture: both console
# configurations at 48000 Hz, the refusal of another rate, the build identifier, and audio parity with a native build of the same
# adapter revision against the same LibFuturo header.
#
# usage: proof.sh PROVIDER_DIR LIBFUTURO_CHECKOUT
# exit  : 0 pass | 1 a check failed | 2 usage
#
# Needs node, ca65, ld65, cc (little-endian host) and a LibFuturo checkout holding the revision named in provider.json; the checkout is only read. Every
# result is E0 repeatability and integration evidence only. The scratch directory is left in TMPDIR and its path is printed.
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
while read -r want name; do
  [ "$(sha_of "$provider/$name")" = "$want" ] || fail "$name does not match PROVIDER-SHA256SUMS"
done < "$provider/PROVIDER-SHA256SUMS"

work=$(mktemp -d "${TMPDIR:-/tmp}/duospool-proof.XXXXXXXX")
work=$(CDPATH='' cd -- "$work" && pwd -P)
echo "proof: scratch $work" >&2
mkdir "$work/duo" "$work/lf"
git -C "$root" archive --output="$work/duo.tar" "$rev" fixtures/src/consumer_io.s fixtures/lib
git -C "$lf_checkout" archive --output="$work/lf.tar" "$lf_rev" scripts examples/browser-player package.json
tar -xf "$work/duo.tar" -C "$work/duo"
tar -xf "$work/lf.tar" -C "$work/lf"

ca65 --cpu huc6280 -D ROMBANKS=32 -I "$work/duo/fixtures/lib" "$work/duo/fixtures/src/consumer_io.s" -o "$work/consumer-io.o"
ld65 -C "$work/duo/fixtures/lib/hucard.cfg" -D ROMBANKS=32 "$work/consumer-io.o" -o "$work/consumer-io.pce"
[ "$(sha_of "$work/consumer-io.pce")" = 76abddfa1fef24c07df054c846b931eeccd2d71c65bb76f2e56e951c83fe69bb ] ||
  fail "the assembled consumer-io fixture hash differs"
printf '30-89 0x01\n150-209 0x02\n' > "$work/input.txt"

# fp_run NAME CONFIG RATE [ARGS...]: one `fp run` of the provider; the report goes to NAME.json and the exit status to fp_code
fp_run() {
  fp_name=$1
  fp_config=$2
  fp_rate=$3
  shift 3
  if node "$work/lf/scripts/fp" run --module "$provider/pce-module.mjs" --content "$work/consumer-io.pce" \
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

echo "PROVIDER_PROOF ok buildId=$build_id configs=2 audio=48000 parity=1 evidence=E0-repeatability-only"
