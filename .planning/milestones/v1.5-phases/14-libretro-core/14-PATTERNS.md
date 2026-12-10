# Phase 14: Libretro Core - Pattern Map

**Mapped:** 2026-12-09
**Files analyzed:** 10 required (8 new, 2 modified) + 2 optional
**Analogs found:** 10 / 12 (2 files have no in-tree analog)

**Tracked-source gate:** every analog path named below was verified with
`git ls-files --error-unmatch` in this session. All are tracked source at HEAD.
No gitignored mirror (`.gsd/capabilities/...`) or `build/` output is cited.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `hosts/libretro/CMakeLists.txt` (new) | build config | build-config | root `CMakeLists.txt` target blocks | role-match |
| `CMakeLists.txt` (root, modified) | build config | build-config | its own option/subdirectory blocks | exact |
| `CMakePresets.json` (modified) | build config | build-config | `gate` preset `cacheVariables` | exact |
| `hosts/libretro/libretro.c` (new) | adapter/service | request-response + event-driven | `consumer/main.c`; `consumer/macos/MachineSession.m`; `consumer/macos/HostMedia.m` | exact (API sequence) / role-match |
| `hosts/libretro/libretro.h` (new, vendored) | config/header | n/a | none (provenance mechanism only) | no analog |
| `hosts/libretro/duospool_libretro.info` (new) | config/metadata | n/a | none | no analog |
| `hosts/libretro/libretro_harness.c` (new) | test harness / CLI | file-I/O + dlopen | `consumer/main.c` | exact (CLI, digests, markers) |
| `scripts/libretro-check` (new) | gate checker | transform/validate | `scripts/native-host-check` | exact |
| `scripts/check` (modified) | gate registry | batch/control | `native-host` + `native-host-negatives` stages | exact |
| `PROVENANCE.md` (modified) | register/config | n/a | `tests/provenance/ok-one-entry/PROVENANCE.md` | exact (format) |
| `hosts/libretro/README.md` (optional) | docs | n/a | `consumer/README`-style host docs | weak |
| `tests/gate/libretro/` mini-root (optional) | test fixture | file-I/O | `tests/gate/run-check/*` | role-match |

## Pattern Assignments

### `hosts/libretro/CMakeLists.txt` (build config)

**Analog:** root `CMakeLists.txt` (all excerpts below) and `CMakePresets.json`.

**Standard/flags block** (root `CMakeLists.txt:16-27`):
```cmake
cmake_minimum_required(VERSION 3.25)
project(duospool C)
include(GNUInstallDirs)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(DS_WARNING_FLAGS "" CACHE STRING "Warning flags shared by every preset")
set(DS_EXTRA_FLAGS "" CACHE STRING "Per-preset flags (wrap semantics, sanitizers)")
separate_arguments(DS_FLAG_LIST NATIVE_COMMAND "${DS_WARNING_FLAGS} ${DS_EXTRA_FLAGS}")
add_compile_options(${DS_FLAG_LIST})
```
A subdirectory inherits `add_compile_options` and the `-Werror` warning set. Do
not restate flags in `hosts/libretro/CMakeLists.txt`.

**Library target + visibility** (root `CMakeLists.txt:50-54`):
```cmake
file(GLOB DS_API_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/api/*.c)
add_library(duospool STATIC ${DS_CORE_SOURCES} ${DS_API_SOURCES})
target_include_directories(duospool PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(duospool PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/core)
set_target_properties(duospool PROPERTIES C_VISIBILITY_PRESET hidden POSITION_INDEPENDENT_CODE ON)
```
`duospool` is a static archive with hidden visibility and PIC — the research
confirms it links into a `MODULE`. The module must set
`C_VISIBILITY_PRESET hidden` too (Pitfall 7), while `libretro.h`'s `RETRO_API`
overrides it for the 25 entry points.

**Executable target** (root `CMakeLists.txt:58-60`):
```cmake
add_executable(ds_api_test tests/api/api_test.c)
target_link_libraries(ds_api_test PRIVATE duospool)
target_include_directories(ds_api_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/core)
```

**Option-guarded target** (root `CMakeLists.txt:143-161`):
```cmake
set(DS_FUZZ OFF CACHE BOOL "Also build the libFuzzer executables ...")
if(DS_FUZZ)
  foreach(fuzz_target IN ITEMS loader script)
    ...
    add_executable(ds_fuzz_${fuzz_target} ${fuzz_sources})
    target_link_libraries(ds_fuzz_${fuzz_target} PRIVATE duospool)
    ...
  endforeach()
endif()
```
Use the same shape for `DUOSPOOL_BUILD_LIBRETRO`; the option itself belongs in
the root file next to the other `CACHE BOOL` options (root lines 72, 143).

**What to write (shape, not copied):**
```cmake
# hosts/libretro/CMakeLists.txt
add_library(duospool_libretro MODULE libretro.c)
target_link_libraries(duospool_libretro PRIVATE duospool)
set_target_properties(duospool_libretro PROPERTIES
  PREFIX "" SUFFIX ".dylib"          # Apple; research §Standard Stack
  C_VISIBILITY_PRESET hidden)
add_executable(libretro_harness libretro_harness.c ${PROJECT_SOURCE_DIR}/src/core/sha256.c)
target_include_directories(libretro_harness PRIVATE ${PROJECT_SOURCE_DIR}/src/core)
target_link_libraries(libretro_harness PRIVATE ${CMAKE_DL_LIBS})
```
`MODULE`, not `SHARED` (research §Alternatives). The harness links only
`${CMAKE_DL_LIBS}` + project-owned `src/core/sha256.c`; it must not link the
core or the module (that is the loadability proof).

### `CMakeLists.txt` (root, modified)

**Analog:** its own existing option + target blocks (lines 72-78, 143-161) and
the end of file.

Add, next to the other options:
```cmake
set(DUOSPOOL_BUILD_LIBRETRO OFF CACHE BOOL "Build the libretro core and its harness (hosts/libretro)")
if(DUOSPOOL_BUILD_LIBRETRO)
  add_subdirectory(hosts/libretro)
endif()
```
This is the only root-file change the research requires; the gate turns it on
through the preset (next item).

### `CMakePresets.json` (modified)

**Analog:** the `gate` preset (`CMakePresets.json:18-25`):
```json
{
  "name": "gate",
  "inherits": "gate-base",
  "binaryDir": "${sourceDir}/build/gate",
  "cacheVariables": {
    "DS_EXTRA_FLAGS": "-fwrapv"
  }
}
```
Add `"DUOSPOOL_BUILD_LIBRETRO": "ON"` to this `cacheVariables` object. Consider
the `sanitize` preset too (lines 26-35) if the sanitizer stage should build the
module; the research only requires the gate. Do not touch `gate-base` (hidden),
`gate-gcc`, `gate-clang`, `fuzz` or `release`.

### `hosts/libretro/libretro.c` (adapter/service, request-response + event-driven)

**Primary analog:** `consumer/main.c` — the one host that uses the public API
from the installed header alone. **Secondary:** `consumer/macos/MachineSession.m`
(boot + run chunk loop + sink validation) and `consumer/macos/HostMedia.m`
(DSVR colour/row presentation).

**Imports / public boundary** (`consumer/main.c:35-40`):
```c
#include <duospool/duospool.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
```
`libretro.c` adds `#include "libretro.h"` first. It must include only the public
header plus the vendored ABI header — no `src/core` private header (the
installed-consumer pattern; `consumer/build-cc.sh` deliberately has no
`src/core` include path).

**Profile bindings** (`consumer/main.c:69-71`; `MachineSession.m:38-45`):
```c
static const duospool_binding profile_binding[7] = {
    {"io_1000_d6_value", "1"}, {"io_1000_d7_value", "1"},          {"lines_per_frame", "262"}, {"psg_tick_divisor", "6"},
    {"content_byte_order", "pce"}, {"content_copier_header", "refuse"}, {"powerup_policy", "zero"},
};
```
The libretro core changes **only** `lines_per_frame` to `"263"` (the locked
59.826 fps decision). The native host's `"262"` is the native contract, not the
libretro one (Pitfall 6).

**Machine allocation and boot** (`consumer/main.c:1038-1063`):
```c
size = duospool_machine_size();
align = duospool_machine_align();
if (size == 0u || align == 0u || (align & (align - 1u)) != 0u || size > SIZE_MAX - (align - 1u)) {
    return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "machine_size_or_align");
}
rounded = ((size + align - 1u) / align) * align;
h->machine_memory = aligned_alloc(align, rounded);
...
memset(&boot_request, 0, sizeof boot_request);
boot_request.struct_size = (uint32_t)sizeof boot_request;
boot_request.profile_id = "pce-hucard-2btn";
boot_request.profile_rev = 1u;
boot_request.binding_count = (uint32_t)(sizeof profile_binding / sizeof profile_binding[0]);
boot_request.bindings = profile_binding;
boot_request.mapper = "plain";
boot_request.byte_order = DUOSPOOL_BYTE_ORDER_PCE;
boot_request.header = DUOSPOOL_HEADER_NONE;
boot_request.content = h->rom;
boot_request.length = h->rom_len;
memset(&boot_result, 0, sizeof boot_result);
status = duospool_boot(h->machine_memory, rounded, &boot_request, &boot_result);
if (status != DUOSPOOL_OK || boot_result.machine == NULL) { ... }
```
Every request struct is `memset` then `struct_size = sizeof` (the API refuses a
non-declared request; header lines 101-121). In the core, `content` is the
**copied** `game->data`, never the frontend pointer (Pitfall 2).

**Run request and sink setup** (`consumer/main.c:519-538`):
```c
static const char *io_run_until(duospool_machine *machine, uint64_t until, duospool_sink *sink, duospool_run_result *result)
{
    duospool_run_request request;
    uint32_t status;

    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.until_mclk = until;
    request.sink_count = sink == NULL ? 0u : 1u;
    request.sinks = sink;
    memset(result, 0, sizeof *result);
    status = duospool_run(machine, &request, result);
    if (status != DUOSPOOL_OK) {
        return status_text(status);
    }
    if (result->reason != DUOSPOOL_RUN_UNTIL || result->machine_time < until || result->overshoot != result->machine_time - until) {
        return "run_result";
    }
    return NULL;
}
```
And the two-sink variant (`MachineSession.m:1134-1178`):
```objc
duospool_sink sinks[2];
...
memset(sinks, 0, sizeof(sinks));
sinks[0].struct_size = (uint32_t)sizeof(sinks[0]);
sinks[0].kind = DUOSPOOL_SINK_VIDEO;
sinks[0].capacity = (uint32_t)DSHostVideoBytes;
sinks[0].data = videoBytes;
sinks[1].struct_size = (uint32_t)sizeof(sinks[1]);
sinks[1].kind = DUOSPOOL_SINK_PCM;
sinks[1].capacity = (uint32_t)DSHostPCMFrames;
sinks[1].data = pcmBytes;
...
request.until_mclk = nextBound;
request.sink_count = 2u;
request.sinks = sinks;
status = duospool_run(machine, &request, &result);
if (status != DUOSPOOL_OK || result.reason != DUOSPOOL_RUN_UNTIL || result.machine_time <= self->_machineTime || result.steps == 0u ||
    result.machine_time < nextBound) { failure = "machine_run_failed"; }
```
`retro_run` uses the same two-sink setup but with
`until_mclk = (frame_index + 1) * 358995 + 1` (research §Frame Slicing). The
`+1` and carry are **not** in any existing analog — take the algorithm from
RESEARCH.md, not from this excerpt.

**Sink validation** (`MachineSession.m:730-742`):
```objc
static BOOL ds_validate_sink(const duospool_sink *video, const duospool_sink *pcm)
{
    if (video->bytes > (uint64_t)DSHostVideoBytes ||
        video->seq != (uint64_t)video->count + (uint64_t)video->lost ||
        (video->count == 0u && video->bytes != 0u) || (video->count != 0u && video->bytes == 0u)) {
        return NO;
    }
    if (pcm->count > DSHostPCMFrames || pcm->bytes != (uint64_t)pcm->count * (uint64_t)DUOSPOOL_PCM_FRAME_BYTES ||
        pcm->seq != (uint64_t)pcm->count + (uint64_t)pcm->lost) {
        return NO;
    }
    return YES;
}
```
Use `seq == count + lost` and assert `lost == 0` for the libretro frame
(Pitfall 3).

**DSVR record walk** (`consumer/main.c:410-463`):
```c
static uint16_t video_u16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u)); }
static uint32_t video_u32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) | ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u); }
...
record_bytes = (uint32_t)video_u16(record + 16u);
line = (uint32_t)video_u16(record + 12u);
frame_lines = (uint32_t)video_u16(record + 14u);
line_mclk = (uint32_t)video_u16(record + 18u);
active_w = (uint32_t)video_u16(record + 24u);
if (active_w > VIDEO_MAX_DOTS || frame_lines == 0u || line >= frame_lines || line_mclk == 0u || video_u64(record + 56u) != 0u) {
    return 0;
}
payload_bytes = (4u * active_w + 7u) & ~7u;
if (record[35] != 1u || record_bytes != VIDEO_HEADER_BYTES + payload_bytes || (record_bytes & 7u) != 0u || (uint64_t)record_bytes > length - offset) {
    return 0;
}
offset += (uint64_t)record_bytes;
```
The offsets are the core's own header (`src/core/vid.c:4-6`) and the public
header's documented subset (`include/duospool/duospool.h:73-76`). The core also
needs `+08 frame` and `+28 active_k`; both are in the same header comment.
A non-display line is header-only with `active_k = 0xFFFF`
(`src/core/vid.c:329`).

**9-bit colour → XRGB8888** (`HostMedia.m:30-39`):
```c
uint32_t red   = ((uint32_t)color >> 6u) & 7u;
uint32_t green = ((uint32_t)color >> 3u) & 7u;
uint32_t blue  = (uint32_t)color & 7u;
out[0] = (uint8_t)((red   * 255u + 3u) / 7u);
out[1] = (uint8_t)((green * 255u + 3u) / 7u);
out[2] = (uint8_t)((blue  * 255u + 3u) / 7u);
```
The libretro core keeps the integer rule but writes one `uint32_t`
`0x00RRGGBB` per pixel (XRGB8888, little-endian bytes `[B,G,R,0]`).

**Row staging, then black fill** (`HostMedia.m:193-210`):
```c
uint8_t *row = assembler->rgba + ((size_t)rec->line * (size_t)DSHostFrameMaxWidth * 4u);
const uint8_t *indices = rec->bytes + DSVideoHeaderBytes;
const uint8_t *colors = indices + (size_t)rec->activeW * 2u;
...
ds_color_rgba(rec->border, borderRGBA);
for (x = 0u; x < (size_t)rec->rowWidth; x++) {
    memcpy(row + x * 4u, borderRGBA, sizeof(borderRGBA));
}
for (x = 0u; x < (size_t)rec->activeW; x++) {
    ds_color_rgba(ds_u16(colors + x * 2u), row + ((size_t)rec->activeX + x) * 4u);
}
```
The native host is **variable width** and honours `activeX`/`rowWidth`. The
libretro core is the opposite: fixed 256-wide row keyed by `active_k`, colours
at `x = 0..min(active_w,256)-1`, the rest black, `active_x` and `rowWidth`
ignored (the locked decision; research §Pattern 3). This is the single most
important adaptation in the phase.

**Input push** (`consumer/main.c:1191-1199`, release at 1221-1228):
```c
memset(&event, 0, sizeof event);
event.at = event_at;
event.port = 1u;
event.mask = ...;
status = duospool_input_push(boot_result.machine, &event, 1u);
if (status != DUOSPOOL_OK) { ... }
...
event.at = release_at;
event.mask = 0u;
status = duospool_input_push(boot_result.machine, &event, 1u);
```
`port` is 1-based and `mask` is absolute (header line 130, 179-180). The
libretro core pushes **only on mask change**, at the last returned
`machine_time` (Pitfall 5).

**Status text and teardown** (`consumer/main.c:354-362`, `403-408`):
```c
static void host_free(struct host *h)
{
    free(h->rom);
    free(h->machine_memory);
    free(h->psg);
    free(h->pcm);
    free(h->video);
    memset(h, 0, sizeof *h);
}

static const char *status_text(uint32_t status)
{
    const char *name = duospool_refusal_name(status);

    return name != NULL ? name : "unknown_status";
}
```
`retro_unload_game`/`retro_deinit` mirror this: free every buffer and zero the
singleton.

**Audio conversion** (`AudioRender.c:26-44`):
```c
#define DS_AUDIO_PCM_MCLK_PER_FRAME 192u
#define DS_AUDIO_PCM_FRAME_BYTES 8u
#define DS_AUDIO_PCM_MAX_AMPLITUDE 6094848.0f

static uint32_t ds_audio_u32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8u) | ((uint32_t)bytes[2] << 16u) | ((uint32_t)bytes[3] << 24u);
}

static float ds_audio_normalize(uint32_t sample)
{
    return (float)sample / DS_AUDIO_PCM_MAX_AMPLITUDE;
}
```
The native host uses **float and a high-pass**; the libretro core must not
(core-boundary rule; no float in machine behaviour). Use the research's integer
`sample * 32767 / 6094848` and the batch callback once per run. The 6094848
maximum and the 192-clock cadence are verified here.

### `hosts/libretro/libretro_harness.c` (test harness / CLI)

**Analog:** `consumer/main.c` — the existing standalone C host with a CLI,
bounded read, SHA-256 output and typed result lines.

**CLI parse** (`consumer/main.c:291-352`): a `struct options`, a `while`/`case`
loop over `argv`, `parse_u64` (lines 243-265) and strict name validation
(267-289). Copy the shape, not the fixture-specific options.

**Bounded read** (`consumer/main.c:364-389`):
```c
h->rom = (uint8_t *)malloc((size_t)ROM_READ_CAP + 1u);
got = fread(h->rom, 1u, (size_t)ROM_READ_CAP + 1u, f);
...
if (got > (size_t)ROM_READ_CAP) { return "rom_too_large"; }
h->rom_len = got;
```
The harness reads the fixture image itself (the core has no file I/O); it must
bound the read the same way.

**SHA-256 digest** — use the project-owned `src/core/sha256.c` (no new
dependency). Its interface (`src/core/ds_sha256.h:18-32`):
```c
#define DS_SHA256_BYTES 32u
struct ds_sha256 { ... };
void ds_sha256_init(struct ds_sha256 *s);
void ds_sha256_update(struct ds_sha256 *s, const uint8_t *data, size_t len);
void ds_sha256_final(struct ds_sha256 *s, uint8_t out[DS_SHA256_BYTES]);
void ds_sha256(const uint8_t *data, size_t len, uint8_t out[DS_SHA256_BYTES]);
```
Compile `sha256.c` into the harness target (CMake excerpt above). Hex printing
follows `consumer/main.c:391-401` (`hex32`).

**Typed marker output** (`consumer/main.c:107-124`, `LABEL` at line 66):
```c
static void say(const struct options *o, const struct verdict *v, const char *stop)
...
static void set_verdict(struct verdict *v, int outcome, const char *reason)
```
Every harness line ends with `evidence=E0-repeatability-only`, matching
`LABEL` and the native-host markers. Emit exactly one line per check with a
stable key order (`LIBRETRO_API ok version=1`, ...), as the research's
§Harness Design lists.

**dlopen/dlsym:** no in-tree analog. Follow the research's §Code Examples:
```c
void *h = dlopen(core_path, RTLD_NOW | RTLD_LOCAL);
#define SYM(name) (*(void **)(&p.name) = dlsym(h, #name), p.name != NULL)
```
dlsym all 25 `retro_*` symbols by exact name; fail if any is NULL. Link only
`${CMAKE_DL_LIBS}`.

**Isolation for a gate run** (`scripts/consumer-proof:185-189`):
```sh
env -i "PATH=$PATH" "HOME=$home" "PKG_CONFIG_LIBDIR=$cr_pc" ${dev_dir:+"DEVELOPER_DIR=$dev_dir"} ${sdk_root:+"SDKROOT=$sdk_root"} "$@"
```
If the stage runs the harness (rather than just building it), run it under
`env -i` with `PATH`, a scratch `HOME` and nothing else, so the proof does not
depend on the developer's environment.

### `scripts/libretro-check` (gate checker)

**Primary analog:** `scripts/native-host-check` — the exact shape: a required
step list, a unique-marker list, exact-line list, a `--sample` generator for
negatives, and `fail reason=...`.

**Header + usage + exit codes** (`scripts/native-host-check:1-12`, 48-53):
```sh
#!/bin/sh
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
...
# usage: native-host-check FILE
#        native-host-check --sample
# exit  : 0 every required marker is present and unique | 1 a marker is missing,
#         duplicated or wrong | 2 a usage or file error
set -eu
LC_ALL=C; export LC_ALL
```

**Marker inventory** (`scripts/native-host-check:17-32`, 66-80):
```sh
required_steps='native-relocated-package native-sources-absent ...'
unique_markers='NATIVE_GUEST_READY NATIVE_RAW_VIDEO ...'
required_lines='NATIVE_FIXTURE_CONTROL wrong-expected ok
...'
...
for step in $required_steps; do
  grep -qx "CONSUMER_PROOF $step ok" "$file" || fail "missing_step_$step"
done
```
**Exact-once counting and shape checks** (`scripts/native-host-check:88-113`):
```sh
for marker in $unique_markers; do
  count=$(grep -c "^$marker " "$file" || true)
  [ "$count" -eq 1 ] || fail "marker_${marker}_count_$count"
done
...
grep -Eq '^NATIVE_GUEST_READY mclk=[0-9]+ check=pass evidence=E0-repeatability-only$' "$file" || fail guest_ready_shape
...
echo "NATIVE_HOST_RESULTS ok"
exit 0
```
Adapt the marker names to the research's `LIBRETRO_*` set and add the shapes it
requires (`width=256 height=240 fps=59.826 sample_rate=111862`,
`pitch=1024`, `nonblack=[1-9][0-9]*`, `size=0`, digest `[0-9a-f]{64}`).

**Typed failure convention** (`scripts/native-host-check:62-65`):
```sh
fail() {
  echo "NATIVE_HOST_RESULTS FAIL reason=$1"
  exit 1
}
```
Keep one stable `FAIL reason=` line, so the negative stage can grep for the
reason it planted.

**`--expect` support (if the controls are mini-roots):** follow
`scripts/docs-check:1-60` — `--expect CODE[,CODE...]`, `HARNESS_EMPTY_EXPECT`
exit 2, sorted `FILE<TAB>CODE<TAB>LINE<TAB>DETAIL` violations, `EXPECT_OK` on
a met expect. If the checker is invoked through `checker()` in `scripts/check`,
its clean-exit marker **must** be one of `EXPECT_OK`, `STATUS ...` or
`RECORDS ...` (`scripts/check:31-43`); `native-host-check` is invoked directly
and so prints `NATIVE_HOST_RESULTS ok` instead. Choose `STATUS libretro-check ok`
if you want the `checker` wrapper's dead-checker guard.

### `scripts/check` (modified — two new stages)

**Analog:** the `native-host` and `native-host-negatives` pair, plus the
`run_stage` registry.

**Stage function shape** (`scripts/check:2568-2606`):
```sh
stage_native_host() {
  ...
  pkg_build_once || return $?
  ...
  if TMPDIR="$nh_ui_scratch" sh "$here/consumer-proof" native "$pkg_dir/prefix" "$nh_fixture_dir/fixtures" all > build/gate/native-host.out 2>&1; then nh_r=0; else nh_r=$?; fi
  cat build/gate/native-host.out
  if [ "$nh_r" -ne 0 ]; then return "$nh_r"; fi
  if ! sh "$here/native-host-check" build/gate/native-host.out > "$tmp/native-host-check.out" 2>&1; then
    cat "$tmp/native-host-check.out"
    echo "HARNESS_ERROR the native-host marker inventory is incomplete or duplicated"
    return 2
  fi
  ...
  return 0
}
```
The libretro stage should: build the gate preset (or assume `build` ran),
require the module and harness exist (a missing artifact is a harness error 2),
run the harness into `build/gate/libretro.out`, run `scripts/libretro-check`,
and reject a log that leaks a repository or scratch path (the `grep -F` at
2599-2602).

**Negatives shape** (`scripts/check:2608-2672`):
```sh
stage_native_host_negatives() {
  nh_neg=$tmp/native-host-neg
  ...
  if [ -f build/gate/native-host.out ] && sh "$here/native-host-check" build/gate/native-host.out > /dev/null 2>&1; then
    nh_log=build/gate/native-host.out
  else
    nh_log=$nh_neg/sample.out
    sh "$here/native-host-check" --sample > "$nh_log"
  fi
  if ! sh "$here/native-host-check" "$nh_log" > "$nh_neg/valid.out" 2>&1; then ... fi
  nh_bad=0
  grep -v '^NATIVE_UI_LIFECYCLE_BOOT ok$' "$nh_log" > "$nh_neg/absent.out"
  if sh "$here/native-host-check" "$nh_neg/absent.out" > "$nh_neg/absent.check" 2>&1; then nh_bad=1; echo "CONTROL BROKEN native-host-absent"; fi
  ...
  [ "$nh_bad" -eq 0 ] || return 1
  echo "NATIVE_HOST_NEG_RESULT ok controls=8 evidence=E0-repeatability-only"
  return 0
}
```
The libretro negatives copy this loop: remove a required marker, change the
geometry, set `nonblack=0`, duplicate a `LIBRETRO_FRAME` line, change a digest,
remove the reset match — each must make `libretro-check` fail. Add the one
source mutation using `scripts/control-mutate` (below).

**Register both stages** (`scripts/check:5575-5645`):
```sh
run_stage native-host stage_native_host
run_stage native-host-negatives stage_native_host_negatives
```
A stage function defined but not registered is a `CHECK_STAGE_NOT_RUN` failure
(`scripts/check:5490-5503`, end of file). Register `libretro` and
`libretro-negatives` next to the native-host pair.

**Fixture dependency** (`scripts/check:728-730`):
```sh
fixture_build_run() {
  checker sh "$here/fixture-build"
}
```
The libretro stage needs `build/gate/fixtures/consumer-io.pce`; call
`fixture_build_run || return $?` like `stage_conformance` (803-806) or build
the fixture into a scratch dir like `stage_native_host` (2575-2584).

**Build freshness** (`scripts/check:787-798`): `stage_build` runs
`cmake --preset gate` + `cmake --build --preset gate` and treats a missing
expected binary as harness error 2. The libretro stage should assert both
`build/gate/.../duospool_libretro.dylib` and `build/gate/.../libretro_harness`
exist after the build.

**Source mutation** (`scripts/control-mutate:1-21`):
```
# usage: control-mutate RULE OUT [--root DIR]
#   RULE  a file of  key=value  lines after # comment lines; four keys, each exactly once:
#           tag file anchor replace
#   OUT   where the whole mutated file is written
```
Write a scratch rule naming `hosts/libretro/libretro.c`, an anchor that occurs
exactly once (e.g. the `256` width constant), and a wrong replacement; build a
scratch module with the same flags and require the harness to fail.

### `PROVENANCE.md` (modified)

**Analog:** the register parser's field list and the passing fixture.

**Register format** (`scripts/lib/provenance-register.awk:17-22`): the 15
required keys, in any order, one `key: value` block per copy, blank-line
separated, after a `## Entries` line:
```
id source-url upstream-ref upstream-path license-spdx license-url upstream-notice
local-paths modifications copied-on copied-by maintenance-owner
why-copy-not-dependency sync-policy licence-decision
```
`sync-policy` ∈ `frozen | diverged | tracked`; `license-spdx` tokens must be on
the allowlist (MIT, Apache-2.0, BSD-2-Clause, BSD-3-Clause, Zlib, ISC, 0BSD,
CC0-1.0); `upstream-ref` is a 40-hex SHA or a tag; `local-paths` is
comma-separated and each path must exist and carry the marker.

**Passing entry sample** (`tests/provenance/ok-one-entry/PROVENANCE.md:3-18`):
```
## Entries
id: PROV-0001
source-url: https://example.invalid/upstream/repo
upstream-ref: 0123456789abcdef0123456789abcdef01234567
upstream-path: src/helper.c lines 1-20
license-spdx: MIT
license-url: https://example.invalid/upstream/repo/blob/0123456789abcdef0123456789abcdef01234567/LICENSE
upstream-notice: Copyright (c) Example Author
local-paths: src/copied.c
modifications: none
copied-on: 2026-11-09
copied-by: The DuoSpool Authors
maintenance-owner: owner
why-copy-not-dependency: control fixture only, no real code
sync-policy: frozen
licence-decision: control fixture only, no real code
```

**Marker form the checker accepts** (`scripts/provenance-check:57-59`):
```sh
marker_head='^[[:space:]]*(//|#|;|\*|/\*)[[:space:]]*Provenance: '
any_marker="${marker_head}PROV-[0-9][0-9][0-9][0-9]([^0-9]|\$)"
```
The vendored `libretro.h` gets one prepended C comment line
`/* Provenance: PROV-NNNN */` (a `/*` leader is accepted) **before** the MIT
notice, and `local-paths: hosts/libretro/libretro.h`. The register already has
an empty `## Entries` section (`PROVENANCE.md:15`). Record both the upstream
and local SHA-256 in `modifications` (research §Vendoring Provenance) and keep
`license-spdx: MIT`.

### `hosts/libretro/libretro.h` (vendored header)

**No in-tree analog for a vendored file.** `PROVENANCE.md` is currently empty
(no copied file exists yet). Use the provenance mechanism above and the
research's verified facts:
- upstream `libretro/libretro-common` commit
  `ae22debd425c33fe355ac2e51d9a140d7e8b3fa6`, path
  `include/libretro.h`, 384,327 bytes, SHA-256
  `469b0fbe2919ca9f5372b48a94ff8af51f70ee00c364798ec70670ecf6b7f9da`.
- Prepend exactly one marker comment; leave the rest byte-identical.
- Do **not** add the project SPDX header (the file keeps its MIT notice).
- `RETRO_API_VERSION` is 1; `RETRO_API` is `visibility("default")`
  (research §Pitfall 7).

### `hosts/libretro/duospool_libretro.info` (metadata)

**No analog.** Use the canonical field names in research §`.info fields`
(`display_name`, `corename`, `supported_extensions`, `license`,
`permissions`, `authors`, `categories`, `manufacturer`, `systemname`,
`systemid`, `supports_no_game`, `savestate`, `libretro_saves`,
`memory_descriptors`, `core_options`, `disk_control`, **`needs_fullpath`**,
`input_descriptors`, `is_experimental`, `single_purpose`, `description`).
The field is `needs_fullpath` in the `.info` file even though the C struct
field is `need_fullpath`.

## Shared Patterns

### Typed evidence markers
**Source:** `consumer/main.c:66` (`LABEL`), `scripts/native-host-check:17-46`.
**Apply to:** harness output, libretro-check, the stage's result line.
Every positive line ends `evidence=E0-repeatability-only`; a stage's own
result line does too (`NATIVE_HOST_NEG_RESULT ok controls=8
evidence=E0-repeatability-only`, `scripts/check:2670`).

### Fail-closed checker protocol
**Source:** `scripts/check:31-43` (`checker`), `scripts/docs-check:1-60`,
`scripts/provenance-check:22-47`.
**Apply to:** `scripts/libretro-check` and its stage.
- exit 0 pass, 1 violation/broken control, 2 usage/harness error.
- On exit 0 print a recognised marker (`EXPECT_OK`, `STATUS ...`,
  `RECORDS ...`) or be invoked directly like `native-host-check`.
- Refuse an empty `--expect` (`HARNESS_EMPTY_EXPECT`, exit 2).
- A checker that exits 0 silently is a harness error (the `checker` wrapper
  catches it).

### SPDX headers
**Source:** `scripts/licence-check:8-12`; every project file's first two lines.
**Apply to:** `libretro.c`, `libretro_harness.c`, `scripts/libretro-check`,
`hosts/libretro/CMakeLists.txt`, the optional README.
`licence-check` does **not** scan `hosts/` today, so the gate will not enforce
it there, but the project convention is
`SPDX-License-Identifier: MIT OR Apache-2.0` +
`SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors` in the first
five lines. Never add this header to the vendored `libretro.h`.

### Determinism
**Source:** `include/duospool/duospool.h:151-168` (absolute deadline),
`src/core/vid.c:4-6` (byte-encoded records),
`consumer/macos/HostMedia.m:30-39` (integer colour).
**Apply to:** `libretro.c`.
- No wall clock, sleep, thread, file or network I/O in the core.
- No float: colour expansion and PCM scaling are integer.
- `until_mclk` is absolute; track the returned `machine_time`, never re-run a
  past bound.
- Fixed buffers (`256*240*4`, 1 MiB video sink, 2048 PCM frames).

### Request struct initialization
**Source:** `consumer/main.c:1048-1060`, `MachineSession.m:1148-1166`.
**Apply to:** every `duospool_boot_request`, `duospool_run_request`,
`duospool_sink`, `duospool_input_event`.
`memset(..., 0, sizeof ...)` then `struct_size = (uint32_t)sizeof ...`; leave
`reserved`/`reserved2` zero. The API refuses an undeclared request.

### Provenance marker + register
**Source:** `scripts/provenance-check:57-59`, `scripts/lib/provenance-register.awk:19`.
**Apply to:** `hosts/libretro/libretro.h` and `PROVENANCE.md`.
One line-start `Provenance: PROV-NNNN` marker; one matching register block;
`local-paths` names the file; the path must exist and carry the marker.

### Gate-run isolation
**Source:** `scripts/consumer-proof:185-189`, `scripts/check:2591`.
**Apply to:** any harness invocation in the stage.
Run under `env -i` with only `PATH`, a scratch `HOME`/`TMPDIR`, and reject a log
that prints a repository or scratch path (`scripts/check:2599-2602`).

## No Analog Found

Files with no close match in the codebase (use RESEARCH.md patterns instead):

| File | Role | Data Flow | Reason |
|------|------|-----------|--------|
| `hosts/libretro/libretro.h` | config/header | n/a | No vendored third-party file exists yet; `PROVENANCE.md` has no entries. Use the pinned upstream file + marker. |
| `hosts/libretro/duospool_libretro.info` | config/metadata | n/a | No `.info` or equivalent packaging metadata in the tree. Use the canonical field list in RESEARCH.md. |
| the `dlopen`/`dlsym` and `retro_*` ABI code | harness + adapter | event-driven | No shared-library module or libretro ABI exists in the repo. Use RESEARCH.md §Code Examples. |
| `MODULE` CMake target | build config | build-config | The repo has only `STATIC` libraries and executables. Use the research's `MODULE` + `PREFIX ""` + `SUFFIX ".dylib"` shape, with the root target blocks as the structural analog. |

## Metadata

**Analog search scope:** repository root, `consumer/`, `consumer/macos/`,
`scripts/`, `scripts/lib/`, `tests/`, `tests/provenance/`, `tests/gate/`,
`include/duospool/`, `src/core/`.
**Files scanned:** 20+ read or grepped; 12 analog files read in full or in
targeted ranges.
**Pattern extraction date:** 2026-12-09.
**Tracked check:** all cited analog paths verified with
`git ls-files --error-unmatch` (see the gate note at the top).
