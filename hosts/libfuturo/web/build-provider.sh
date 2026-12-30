#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# build-provider.sh - build the FuturoPlayer browser provider from a committed DuoSpool revision and the pinned LibFuturo revision.
#
# usage: build-provider.sh VERSION LIBFUTURO_CHECKOUT NEW_OUTPUT [DUOSPOOL_REV]
#   VERSION             vX.Y or vX.Y-suffix; it becomes the core version and part of the build identifier
#   LIBFUTURO_CHECKOUT  a LibFuturo Git checkout that holds the pinned revision; it is only read
#   NEW_OUTPUT          a directory that does not exist yet
#   DUOSPOOL_REV        the revision of this repository to build (default HEAD); uncommitted changes are never built
# exit  : 0 built | 1 a dirty source, or a pin, image or build check failed | 2 usage
#
# The script refuses a working tree with uncommitted or untracked files under src/core, src/api, include/duospool or
# hosts/libfuturo (ignored files do not count): the build takes its sources from the named commit, so such a change would be left
# out without a word, and the script itself runs from the tree. The artifact that is handed off is built with DUOSPOOL_REV left at
# HEAD, so that one revision names both the sources and this recipe.
#
# The build runs offline in the pinned Emscripten image, which must already be present. The scratch directory is left in TMPDIR and
# its path is printed. Output: the four provider files, provider.json and PROVIDER-SHA256SUMS. The same inputs give the same bytes.
# saveStates in provider.json is what web/probe-states.mjs of the built revision finds in the built module, run inside the image.
set -eu
LC_ALL=C; export LC_ALL

usage() {
  echo "usage: build-provider.sh VERSION LIBFUTURO_CHECKOUT NEW_OUTPUT [DUOSPOOL_REV]" >&2
  exit 2
}

fail() {
  echo "build-provider: $1" >&2
  exit 1
}

sha_of() {
  if command -v sha256sum > /dev/null 2>&1; then
    sha256sum "$1" | awk '{ print $1 }'
  else
    shasum -a 256 "$1" | awk '{ print $1 }'
  fi
}

[ $# -eq 3 ] || [ $# -eq 4 ] || usage
version=$1
lf_checkout=$2
out=$3
rev_arg=${4:-HEAD}

lf_pin=c4bf4345b3b0099f2d3da23cff1f46b856c0ac28
sdk_sha256=a022b5e3b1ae6a17548f900f408688a32c1279e7825a484180e5b6e5e127c76c
bridge_sha256=9060b44555e27e4688abf64d9223d1d8b566bf2681bbf81287fa16b320e8ddff
image=emscripten/emsdk:7.0.0@sha256:6bd7aef93408b10bf7b36642cb7c91119b302f720b9ec2d20439f73cf07fe894
image_id=sha256:ab97958b06e20b256a0e79258313175002359cd9249f41ffbc62ac73fcde1037
profile=duospool-pce-hucard-2btn-v1
config_tg16=duospool-hucard-default
config_pce=duospool-hucard-pc-engine
files="pce-module.mjs candidate.wasm candidate.mjs facade.mjs"

# the version reaches a compiler definition and a JSON string, so only this shape is accepted (a newline is outside the set)
case $version in
  '' | *[!A-Za-z0-9.-]*) echo "build-provider: refused VERSION (expected vX.Y or vX.Y-suffix)" >&2; exit 2 ;;
esac
printf '%s\n' "$version" | grep -Eq '^v[0-9]+\.[0-9]+(-[A-Za-z0-9.]+)?$' || {
  echo "build-provider: refused VERSION (expected vX.Y or vX.Y-suffix)" >&2
  exit 2
}
if [ -e "$out" ] || [ -L "$out" ]; then
  echo "build-provider: the output already exists" >&2
  exit 2
fi

here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd -P)
root=$(git -C "$here" rev-parse --show-toplevel)
rev=$(git -C "$root" rev-parse --verify --quiet --end-of-options "$rev_arg^{commit}") || fail "unknown DuoSpool revision"
build_id="duospool-libfuturo-$version+$(printf '%s' "$rev" | cut -c1-12)"

dirty=$(git -C "$root" status --porcelain --untracked-files=all -- src/core src/api include/duospool hosts/libfuturo) ||
  fail "cannot read the working tree state"
[ -z "$dirty" ] || fail "dirty source: commit or remove the changes under src/core, src/api, include/duospool and hosts/libfuturo"

[ "$(docker image inspect "$image" --format '{{.Id}}')" = "$image_id" ] || fail "the pinned Emscripten image is not present"

scratch=$(mktemp -d "${TMPDIR:-/tmp}/duospool-provider.XXXXXXXX")
scratch=$(CDPATH='' cd -- "$scratch" && pwd -P)
echo "build-provider: scratch $scratch" >&2
mkdir "$scratch/core" "$scratch/player" "$scratch/out" "$scratch/cache"
git -C "$root" archive --output="$scratch/duo.tar" "$rev" src/core src/api include/duospool hosts/libfuturo
git -C "$lf_checkout" archive --output="$scratch/lf.tar" "$lf_pin" include/libfuturo examples/browser-player ||
  fail "the LibFuturo checkout does not hold the pinned revision $lf_pin"
tar -xf "$scratch/duo.tar" -C "$scratch/core"
tar -xf "$scratch/lf.tar" -C "$scratch/player"

header="$scratch/player/include/libfuturo/libfuturo.h"
[ "$(sha_of "$header")" = "$sdk_sha256" ] || fail "the LibFuturo header hash does not match the pin"
[ "$(sha_of "$scratch/player/examples/browser-player/bridge.c")" = "$bridge_sha256" ] ||
  fail "the LibFuturo bridge hash does not match the pin"
# the adapter is built against the header vendored in the built revision, which must equal the pinned header after its three notice lines
tail -n +4 "$scratch/core/hosts/libfuturo/libfuturo.h" > "$scratch/vendored.h"
cmp -s "$scratch/vendored.h" "$header" || fail "the vendored libfuturo.h differs from the pinned header"

docker run --rm -i --platform linux/amd64 --network none \
  -e BUILD_ID="$build_id" -e VERSION="$version" -e PROFILE="$profile" -e CONFIGURATION="$config_tg16" \
  -v "$scratch/core:/src/core:ro" -v "$scratch/player:/src/player:ro" -v "$scratch/out:/out" \
  -v "$scratch/cache:/emsdk/upstream/emscripten/cache/sysroot/lib/wasm64-emscripten" \
  "$image" bash -se <<'BUILD'
set -euo pipefail
flags="-m64 -O2 -fwrapv -I/src/core/include -I/src/core/src/core -I/src/player/include -I/src/player/examples/browser-player"
adapter=/src/core/hosts/libfuturo/libfuturo_adapter.c
# the adapter alone compiles with the build identifier and must refuse to compile without it
emcc $flags -DLF_BUILD_ID="\"$BUILD_ID\"" -c "$adapter" -o /tmp/stamped.o
if emcc $flags -c "$adapter" -o /tmp/unstamped.o 2> /tmp/unstamped.err; then
  echo "build-provider: an unstamped provider compile succeeded" >&2
  exit 1
fi
grep -q 'LF_BUILD_ID must be defined' /tmp/unstamped.err || { cat /tmp/unstamped.err >&2; exit 1; }
# one -DLF_BUILD_ID stamps both the adapter profile and lfweb_build_id in bridge.c
emcc $flags \
  -DLFWEB_PROFILE_ID="\"$PROFILE\"" -DLFWEB_CONFIGURATION_ID="\"$CONFIGURATION\"" \
  -DLFWEB_CORE_VERSION="\"$VERSION\"" -DLF_BUILD_ID="\"$BUILD_ID\"" \
  /src/core/src/core/*.c /src/core/src/api/*.c "$adapter" /src/player/examples/browser-player/bridge.c \
  -sENVIRONMENT=web,node -sMODULARIZE=1 -sEXPORT_ES6=1 -sALLOW_MEMORY_GROWTH=1 -sEXIT_RUNTIME=0 \
  -sSTACK_SIZE=262144 -sERROR_ON_UNDEFINED_SYMBOLS=1 -sEXPORTED_FUNCTIONS=_main,_malloc,_free \
  -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAP16,UTF8ToString,stringToUTF8,lengthBytesUTF8 \
  -o /out/candidate.mjs
emcc --version | head -n 1 > /out/toolchain.txt
# probe the save-state support of the built module, with its four files lying together as they ship
probe=$(mktemp -d)
cp /out/candidate.mjs /out/candidate.wasm /src/core/hosts/libfuturo/web/facade.mjs /src/core/hosts/libfuturo/web/pce-module.mjs "$probe/"
"${EMSDK_NODE:-node}" /src/core/hosts/libfuturo/web/probe-states.mjs "$probe" /out/save-states.txt
BUILD

cp "$scratch/core/hosts/libfuturo/web/facade.mjs" "$scratch/core/hosts/libfuturo/web/pce-module.mjs" "$scratch/out/"
for f in $files; do
  [ -s "$scratch/out/$f" ] || fail "the build did not produce $f"
done
toolchain=$(tr -d '"\\' < "$scratch/out/toolchain.txt")
save_states=$(cat "$scratch/out/save-states.txt") || fail "the build did not probe the module"
case $save_states in
  true | false) ;;
  *) fail "the capability probe wrote neither true nor false" ;;
esac

mkdir "$out"
for f in $files; do
  cp "$scratch/out/$f" "$out/$f"
done

file_entry() {
  printf '    {"role": "%s", "name": "%s", "bytes": %s, "sha256": "%s"}%s\n' \
    "$1" "$2" "$(wc -c < "$out/$2" | tr -d ' ')" "$(sha_of "$out/$2")" "$3"
}
{
  printf '{\n'
  printf '  "format": "duospool-futuroplayer-provider-v1",\n'
  printf '  "version": "%s",\n' "$version"
  printf '  "sourceRevision": "%s",\n' "$rev"
  printf '  "libfuturoRevision": "%s",\n' "$lf_pin"
  printf '  "sdkSha256": "%s",\n' "$sdk_sha256"
  printf '  "bridgeSha256": "%s",\n' "$bridge_sha256"
  printf '  "toolchain": "%s",\n' "$toolchain"
  printf '  "image": "%s",\n' "$image"
  printf '  "platform": "linux/amd64",\n'
  printf '  "buildId": "%s",\n' "$build_id"
  printf '  "profile": "%s",\n' "$profile"
  printf '  "configurations": {"turbografx-16": "%s", "pc-engine": "%s"},\n' "$config_tg16" "$config_pce"
  printf '  "audioRate": 48000,\n'
  printf '  "audioChannels": 2,\n'
  printf '  "saveMedia": false,\n'
  printf '  "saveStates": %s,\n' "$save_states"
  printf '  "files": [\n'
  file_entry pce-module pce-module.mjs ,
  file_entry pce-wasm candidate.wasm ,
  file_entry pce-candidate candidate.mjs ,
  file_entry pce-facade facade.mjs ""
  printf '  ]\n'
  printf '}\n'
} > "$out/provider.json"
for f in $files; do
  printf '%s  %s\n' "$(sha_of "$out/$f")" "$f"
done > "$out/PROVIDER-SHA256SUMS"

echo "build-provider: ok buildId=$build_id"
