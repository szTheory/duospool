# RetroArch authored HuCard proof

This Linux arm64 run used the actual RetroArch frontend with SDL dummy video
and audio, the software renderer, the test joypad, and FFmpeg's lossless FFV1
and signed 16-bit stereo PCM recorder. The measured output was the frontend's
recording of the loaded DuoSpool core. The result is E0 integration evidence
for the authored fixtures and these software endpoints. The run used no
workstation display, physical controller or Deck.

The `consumer-io` guest uses distinct colors for neutral, Button I alone, a
different held input and release after a press. Button II and Right are
scripted in separate windows and each produces the shared held-input cue.
[Authored fixture](../../../fixtures/src/consumer_io.s)

## Observations

| `duospool_console` | `io-probe` complete frames | `consumer-io` reopened recording | Lifecycle and refusal |
| --- | --- | --- | --- |
| TurboGrafx-16 | Bit 0 selected the visible path from frame 1, 105 decoded frames | 105 RGB24 frames at 256×240, 196326 stereo sample frames at 111862 Hz | Reset restored neutral after release. Close unloaded the game and core, quit exited normally, and a fresh process reopened. The 29-byte image was refused with `load.too_short`. |
| PC Engine | Bit 1 left all 105 decoded frames black | 105 RGB24 frames at 256×240, 196326 stereo sample frames at 111862 Hz | Reset restored neutral after release. Close unloaded the game and core, quit exited normally, and a fresh process reopened. The 29-byte image was refused with `load.too_short`. |

The neutral, held and released cues began at frames 1, 22, 37, 50, 66, 72
and 86 in both reopened recordings. Each PCM channel was independently nonzero
and time-varying. Capture checks require complete decoded video frames and
aligned stereo samples across the recording duration. The core reports the named option at boot, and the
authored probe confirms the resulting guest I/O choice through the picture.
[Authored I/O probe](../../../fixtures/src/io_probe.s)

## Artifacts

| Input or artifact | Identity |
| --- | --- |
| DuoSpool core source | `bfc7cd1758a19376739cd198d4b8ef7eb7f27620` |
| Optimized libretro module | `duospool-build id=preview opt=1 test=0`, SHA-256 `6e94db993ec377deeed9ff0d445c2d0000a6921a522cece22ef2389ebfd803a1` |
| RetroArch source | v1.22.2, `69a4f0ea1e8aaf442ae4858f2e7f2b31a1776576` |
| RetroArch executable | SHA-256 `9f09b1344254e90da0c043617fc2bd9fbc1318c12e42b2417d9db41087947b23` |
| [consumer-io manifest](../../../fixtures/manifest/consumer_io.toml) | 262144 bytes, SHA-256 `76abddfa1fef24c07df054c846b931eeccd2d71c65bb76f2e56e951c83fe69bb` |
| [io-probe manifest](../../../fixtures/manifest/io_probe.toml) | 262144 bytes, SHA-256 `6bd914fafd978d4077cef0eb0d179aa6d767f3774a7f8c1b5023a676b96d7f3b` |

The build and run used Ubuntu 24.04 arm64. The observed tool versions were
CMake 3.28.3, cc65 2.19, SDL 2.30.0, FFmpeg 6.1.1 and Python 3.12.3.
The recipe pins both projects' sources. The Ubuntu package repository can
update between runs. The runner prints the actual frontend and module digests
for each run. The fixture expectations supply the integration predicates.

## Reproduce

Use a fresh scratch tree and an Ubuntu 24.04 arm64 container. From the DuoSpool
checkout containing the proof runner, run this in a shell with a temporary
directory accessible to Docker. The subshell propagates failures and stops its
container at exit. It prints the scratch path for inspecting the case data.

```sh
(
set -eu
proof=$(mktemp -d)
proof=$(cd "$proof" && pwd -P)
container=
cleanup() {
  if [ -n "$container" ]; then
    docker stop "$container" >/dev/null 2>&1 || true
  fi
  printf 'RetroArch proof scratch: %s\n' "$proof" >&2
}
trap cleanup EXIT
mkdir "$proof/duospool"
git archive --output="$proof/duospool.tar" bfc7cd1758a19376739cd198d4b8ef7eb7f27620
tar -xf "$proof/duospool.tar" -C "$proof/duospool"
rm "$proof/duospool.tar"
cp scripts/retroarch-fixture.py "$proof/duospool/scripts/"
git clone --single-branch --depth 1 --branch v1.22.2 \
  https://github.com/libretro/RetroArch.git "$proof/retroarch"
test "$(git -C "$proof/retroarch" rev-parse HEAD)" = 69a4f0ea1e8aaf442ae4858f2e7f2b31a1776576
container=$(docker run -d --rm --platform linux/arm64 \
  --mount "type=bind,source=$proof,target=/proof" ubuntu:24.04 sleep infinity)

docker exec "$container" sh -ec '
  export DEBIAN_FRONTEND=noninteractive
  apt-get update -qq
  apt-get install -qy build-essential cmake ninja-build pkg-config cc65 git python3 \
    libsdl2-dev ffmpeg libavcodec-dev libavformat-dev libavdevice-dev libswscale-dev \
    libswresample-dev libavutil-dev zlib1g-dev
  git config --global --add safe.directory /proof/retroarch
  cd /proof/duospool
  cmake --preset preview
  cmake --build --preset preview --target duospool_libretro --parallel 4
  sh scripts/fixture-build --out /proof/fixtures
  sh scripts/fixture-check --partial --root /proof/duospool --used /proof/fixtures/fixtures-authored.used
  cd /proof/retroarch
  ./configure --enable-ffmpeg --enable-command --enable-test_drivers \
    --enable-sdl2 --enable-rgui --disable-x11 --disable-wayland --disable-vulkan \
    --disable-opengl --disable-alsa --disable-pulse --disable-qt --disable-udev
  make -j 6
'
docker network disconnect bridge "$container"
docker exec --user "$(id -u):$(id -g)" -w /proof "$container" \
  python3 /proof/duospool/scripts/retroarch-fixture.py \
    --retroarch /proof/retroarch/retroarch \
    --core /proof/duospool/build/preview/hosts/libretro/duospool_libretro.so \
    --fixtures /proof/fixtures/fixtures --out /proof/observations
)
```

The [proof runner](../../../scripts/retroarch-fixture.py) writes separate
configurations, logs and recordings under the fresh output directory. The
generated configurations record the `duospool_console` setting, isolated saves
and test pad mapping. The frontend logs show the effective selection and
command results. Preserve the observation lines you need, then remove the scratch tree. [RetroArch CLI reference](https://docs.libretro.com/guides/cli-intro/)
· [Pinned test joypad](https://github.com/libretro/RetroArch/blob/69a4f0ea1e8aaf442ae4858f2e7f2b31a1776576/input/drivers_joypad/test_joypad.c)
