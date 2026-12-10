# Phase 15: LibFuturo Adapter Fit - Pattern Map

**Mapped:** 2026-12-09
**Files analyzed:** 11 (8 new, 3 modified)
**Analogs found:** 11 / 11 (every file has a close in-tree analog; no new dependency)

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `hosts/libfuturo/CMakeLists.txt` (new) | config (build) | batch | `hosts/libretro/CMakeLists.txt` | exact |
| `hosts/libfuturo/libfuturo_adapter.c` (new) | service (host adapter) | request-response + event-driven | `hosts/libretro/libretro.c` | exact (mechanics) |
| `hosts/libfuturo/libfuturo.h` (new) | config (vendored artifact) | n/a (data) | `hosts/libretro/libretro.h` head + `PROVENANCE.md` PROV-0001 | exact |
| `hosts/libfuturo/fitcheck.c` (new) | test (harness) | batch + transform | `hosts/libretro/libretro_harness.c` + `consumer/main.c` | role-match + exact |
| `hosts/libfuturo/ds_libfuturo_limits.h` (new) | utility (header) | n/a (constant) | `hosts/libretro/ds_libretro_limits.h` | exact |
| `hosts/libfuturo/README.md` (new) | config (docs) | n/a | `hosts/libretro/README.md` | exact |
| `scripts/libfuturo-check` (new) | utility (checker) | request-response | `scripts/libretro-check` | exact |
| `scripts/check` (modified) | config (gate registry) | batch | `stage_libretro` / `stage_libretro_negatives` (lines 2742-2941) + `run_stage` registry (5850-5921) | exact |
| `tests/gate/libfuturo/source-mutation.rule` (new) | test control (data) | n/a | `tests/gate/libretro/source-mutation.rule` | exact |
| `PROVENANCE.md` (modified) | config (register) | n/a | `PROV-0001` entry (lines 17-31) | exact |
| `CMakePresets.json` (modified) | config (build) | n/a | `DUOSPOOL_BUILD_LIBRETRO` cache lines (gate 24-25, sanitize 36-37) | exact |

All cited analogs are git-tracked (`git ls-files` verified this session); none are gitignored mirrors.

---

## Pattern Assignments

### `hosts/libfuturo/CMakeLists.txt` (config, batch)

**Analog:** `hosts/libretro/CMakeLists.txt` (26 lines, whole file) + root `CMakeLists.txt:270-279`.

**Header / SPDX pattern** (lines 1-2):
```cmake
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
```

**Option-gated subdirectory + target pattern** (root `CMakeLists.txt:270-279`; copy the shape, change names):
```cmake
set(DUOSPOOL_BUILD_LIBFUTURO OFF CACHE BOOL "Build the LibFuturo adapter and its fit-check (hosts/libfuturo)")
set(DUOSPOOL_LIBFUTURO_TEST OFF CACHE BOOL "Build the LibFuturo fit-check (test builds only)")
if(DUOSPOOL_BUILD_LIBFUTURO)
  add_subdirectory(hosts/libfuturo)
endif()
```

**Target pattern** (libretro CMakeLists lines 11-26 — replace `MODULE`/dlopen with `STATIC`):
```cmake
add_library(duospool_libfuturo STATIC libfuturo_adapter.c)
target_link_libraries(duospool_libfuturo PRIVATE duospool)
target_include_directories(duospool_libfuturo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(DUOSPOOL_LIBFUTURO_TEST)
  add_executable(libfuturo_fitcheck fitcheck.c ${PROJECT_SOURCE_DIR}/src/core/sha256.c)
  target_include_directories(libfuturo_fitcheck PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/core)
  target_link_libraries(libfuturo_fitcheck PRIVATE duospool_libfuturo duospool)
endif()
```
Notes: do NOT restate warning flags (inherited via `DS_WARNING_FLAGS`, root lines 24-27 — the libretro CMakeLists comment at lines 8-9 says exactly this). The harness links `src/core/sha256.c` directly like `hosts/libretro/CMakeLists.txt:23-25`. A `STATIC` adapter is the honest shape (LibFuturo has no dlopen convention).

---

### `hosts/libfuturo/libfuturo_adapter.c` (service, request-response + event-driven)

**Analog:** `hosts/libretro/libretro.c` (664 lines). Reuse the mechanics verbatim; re-express in the `lf_*` calling convention.

**Imports / include boundary** (lines 13-20):
```c
#include "libfuturo.h"
#include "ds_libfuturo_limits.h"

#include <duospool/duospool.h>

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
```
The adapter includes ONLY the public header (`include/duospool/duospool.h`), never a private `src/core` header (project boundary rule; libretro.c comment lines 5-7).

**Per-instance state** (adapt lines 66-85 — the libretro singleton `static struct ds_libretro_state g;` becomes a struct allocated in `lf_create`):
```c
struct ds_lf_instance {
    int loaded;
    void *machine_mem; size_t machine_mem_size;
    duospool_machine *machine;
    uint8_t *content; size_t content_len;
    uint8_t *video_sink; uint8_t *pcm_sink;
    uint32_t frame[DS_LF_WIDTH * DS_LF_HEIGHT];      /* RGB24 = 3 bytes/pixel; use uint8_t[768*240] */
    int16_t pcm_buf[2u * DS_LF_PCM_FRAMES];
    uint8_t carry[DS_LF_CARRY_MAX]; size_t carry_len;
    uint64_t frame_index; uint64_t machine_time;
    uint32_t pending_mask, last_mask; int have_last_mask, have_pending;
    lf_allocate_fn allocate; lf_deallocate_fn deallocate; void *allocator_context;
};
```
No writable global (research Pattern 1; public header `duospool.h:15-16`). The static profile table and `lf_get_profile`/`lf_get_capability` are `const` and take no instance.

**Constants** (copy/adapt lines 31-45):
```c
#define DS_LF_WIDTH 256u
#define DS_LF_HEIGHT 240u
#define DS_LF_FRAME_MCLK UINT64_C(358995)   /* 263 lines * 1365 */
#define DS_LF_VIDEO_CAP (1024u * 1024u)
#define DS_LF_CARRY_MAX 2792u
#define DS_LF_VIDEO_HEADER 64u
#define DS_LF_PCM_FRAMES 2048u
#define DS_LF_PCM_BYTES ((size_t)DS_LF_PCM_FRAMES * (size_t)DUOSPOOL_PCM_FRAME_BYTES)
#define DS_LF_PCM_MAX_AMPLITUDE UINT64_C(6094848)
```

**Fixed profile bindings** (lines 47-51 — copy exactly):
```c
static const duospool_binding ds_lf_bindings[7] = {
    {"io_1000_d6_value", "1"}, {"io_1000_d7_value", "1"}, {"lines_per_frame", "263"}, {"psg_tick_divisor", "6"},
    {"content_byte_order", "pce"}, {"content_copier_header", "refuse"}, {"powerup_policy", "zero"},
};
```

**Little-endian readers + colour expansion** (lines 93-125):
```c
static uint16_t ds_lf_u16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u)); }
static uint32_t ds_lf_u32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) | ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u); }
static uint64_t ds_lf_u64(const uint8_t *p) { return (uint64_t)ds_lf_u32(p) | ((uint64_t)ds_lf_u32(p + 4u) << 32u); }

/* RGB24, not XRGB8888: write 3 bytes (r,g,b) using the integer rule (v*255+3)/7 */
static void ds_lf_rgb24(uint16_t colour, uint8_t out[3]) {
    uint32_t r = (((uint32_t)colour >> 6u) & 7u), g = (((uint32_t)colour >> 3u) & 7u), b = ((uint32_t)colour & 7u);
    out[0] = (uint8_t)((r * 255u + 3u) / 7u); out[1] = (uint8_t)((g * 255u + 3u) / 7u); out[2] = (uint8_t)((b * 255u + 3u) / 7u);
}
static int16_t ds_lf_pcm_s16(uint32_t sample) { return (int16_t)(((uint64_t)sample * 32767u) / DS_LF_PCM_MAX_AMPLITUDE); }
```

**Machine allocation** (lines 164-182 — copy verbatim into `lf_create`, using the caller allocator if provided):
```c
size = duospool_machine_size(); align = duospool_machine_align();
if (size == 0u || align == 0u || (align & (align - 1u)) != 0u || size > SIZE_MAX - (align - 1u)) return 0;
rounded = ((size + align - 1u) / align) * align;
mem = aligned_alloc(align, rounded);           /* or options->allocate(allocator_context, rounded) */
if (mem == NULL) return 0; memset(mem, 0, rounded);
```

**DSVR record validator** (lines 184-209 — copy verbatim; T-14-04 guard):
```c
static int ds_lf_record_valid(const uint8_t *record, uint64_t remaining) {
    /* version byte at 35 == 1; active_w at 24 <= 682; u16 size at 16 == 64 + round8(4*active_w);
       record fits in remaining; reserved u64 at 56 == 0 */
}
```

**Record presentation, left edge + black fill** (lines 211-231 — adapt to RGB24 stride):
```c
static void ds_lf_present_record(uint8_t *surface, size_t stride, const uint8_t *record, size_t length) {
    uint32_t raw_w = ds_lf_u16(record + 24u), active_k = ds_lf_u16(record + 28u);
    uint32_t draw_w = raw_w > DS_LF_WIDTH ? DS_LF_WIDTH : raw_w;
    /* skip if active_k == 0xFFFF or >= 240; guard 64 + raw_w*4 <= length;
       colours = record + 64 + raw_w*2; for j in 0..draw_w-1 write surface[active_k*stride + 3*j ..] */
}
```

**Boot-frame skip with carry** (lines 233-281 — copy behavior verbatim into `lf_load`):
```c
/* run to DS_LF_FRAME_MCLK + 1 with a VIDEO sink only; scan records; keep frame==1 && line==0 as carry;
   set frame_index = 1, machine_time = result.machine_time */
```

**Input push at frame boundary** (lines 283-340 — adapt: mask comes from `lf_set_input`, not a poll callback):
```c
/* reject mask & ~0xFF, and (mask & 0x50)==0x50 / (mask & 0xA0)==0xA0 -> LF_INVALID_ARGUMENT in lf_set_input.
   In lf_advance: if the pending mask differs from last_mask, push one event at the current machine_time:
   duospool_input_event e = { st->machine_time, 1u, st->pending_mask };
   if (duospool_input_push(st->machine, &e, 1u) != DUOSPOOL_OK) return LF_INVALID_ARGUMENT;
   advance last_mask only on success. */
```

**Advance / frame slicing** (lines 462-554 — the core of `lf_advance`):
```c
boundary = (st->frame_index + 1u) * DS_LF_FRAME_MCLK;
sinks[0] = VIDEO (cap 1 MiB, data video_sink); sinks[1] = PCM (cap 2048, data pcm_sink);
request.until_mclk = boundary + 1u; request.sink_count = 2u;
status = duospool_run(st->machine, &request, &result);
/* black-fill RGB24; present carry; walk records: frame == frame_index -> present; frame == frame_index+1 && line==0 -> carry.
   map PCM: for i in 0..count-1: pcm_buf[2i]=ds_lf_pcm_s16(u32(pcm+i*8)); pcm_buf[2i+1]=ds_lf_pcm_s16(u32(pcm+i*8+4)).
   frame_index++ on DUOSPOOL_RUN_UNTIL. */
```

**Sink validity checks** (lines 499-505 — copy; a malformed/lost record presents black, never reads past the sink):
```c
video_ok = status == DUOSPOOL_OK && result.reason == DUOSPOOL_RUN_UNTIL && sinks[0].lost == 0u && sinks[0].bytes <= (uint64_t)DS_LF_VIDEO_CAP;
pcm_ok  = ... && sinks[1].bytes == count * DUOSPOOL_PCM_FRAME_BYTES && count <= DS_LF_PCM_FRAMES && sinks[1].seq == count + lost;
```

**Refusal stubs** (no analog body — model on libretro.c serialize stubs at 556-573, but return `LF_UNSUPPORTED`):
```c
lf_status lf_copy_media(lf_instance *i, uint8_t *d, size_t c, lf_media_info *o) { (void)i;(void)d;(void)c;(void)o; return LF_UNSUPPORTED; }
/* lf_import_media, lf_capture_snapshot, lf_restore_snapshot likewise;
   lf_get_snapshot_size: loaded -> LF_UNSUPPORTED, unloaded -> LF_INVALID_ARGUMENT (LC-SNAPSHOT-04) */
```

**Capability/profile lookup** (research Code Examples; static, `const` table). `LF_UNSUPPORTED` AND `*supported = 0` for media/snapshot (pinned synthetic example `main.c:95-110`).

**Error/refusal mapping** for `duospool_boot` statuses: see research §`lf_load`; map `load.too_large`/`load.size_*` → `LF_LIMIT_EXCEEDED`, others → `LF_INVALID_ARGUMENT`. Track the refusal reason string; do not invent a second parser.

---

### `hosts/libfuturo/libfuturo.h` (config, vendored artifact)

**Analogs:** `hosts/libretro/libretro.h` (first 3 lines) + `PROVENANCE.md` PROV-0001.

**Provenance marker pattern** (`hosts/libretro/libretro.h:1`, must match `scripts/provenance-check:58-59` ERE `^[[:space:]]*(//|#|;|\*|/\*)[[:space:]]*Provenance: `):
```c
/* Provenance: PROV-0002 */
/* SPDX-License-Identifier: Apache-2.0 */
/* libfuturo.h - pinned LibFuturo source API, local/unpushed pin f13f3a8. Apache-2.0: see PROVENANCE.md. */
```
Then the upstream body byte-identical starting at `#ifndef LIBFUTURO_LIBFUTURO_H` (verified: upstream file starts at line 1 with `#ifndef`). Fixed 3-line prepend → `tail -n +4 hosts/libfuturo/libfuturo.h | shasum -a 256` must equal `f02dfea3…`. Do NOT add a project MIT/Apache dual header; do NOT reflow the notice.

**PROVENANCE.md entry pattern** (lines 17-31, copy field-for-field with these values):
```
id: PROV-0002
source-url: (record the local path/pin; no remote exists)
upstream-ref: f13f3a8
upstream-path: include/libfuturo/libfuturo.h
license-spdx: Apache-2.0
license-url: ...
upstream-notice: ...
local-paths: hosts/libfuturo/libfuturo.h
modifications: three-line notice prepended; remainder byte-identical to upstream, upstream SHA-256 f02dfea3… (record bytes), measured local SHA-256 <measured>
copied-on: 2026-12-09
copied-by: The DuoSpool Authors
maintenance-owner: owner
why-copy-not-dependency: ...
sync-policy: frozen
licence-decision: Apache-2.0 is on the project licence allowlist
```
Field set is fixed by `scripts/lib/provenance-register.awk:11-14`; the gate parses only text after `## Entries`.

---

### `hosts/libfuturo/fitcheck.c` (test harness, batch + transform)

**Analogs:** `hosts/libretro/libretro_harness.c` (typed markers, SHA-256, CLI, exit codes) + `consumer/main.c` (direct public-API boot/run, `io_run_until` 519-538, boot at 1048-1063).

**Header + static assert** (harness lines 1-32):
```c
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "libfuturo.h"
#include "ds_libfuturo_limits.h"
#include "ds_core.h"      /* only for DS_ROM_CAP in the static assert */
#include "ds_sha256.h"
#include <stdint.h> <stdio.h> <stdlib.h> <string.h>

_Static_assert(DS_LIBFUTURO_MAX_CONTENT == DS_ROM_CAP, "the libfuturo content cap must equal the core DS_ROM_CAP");
```

**CLI / exit codes** (harness lines 15-17, 657-761):
```
usage: libfuturo_fitcheck --rom PATH [--frames N]
exit : 0 pass | 1 a check failed | 2 usage or missing artifact
```
Parse args with the same `strcmp` loop; return 2 on usage/missing artifact.

**Direct path boot** (copy `consumer/main.c:1038-1063` + `libretro.c:47-51,138-162`):
```c
size = duospool_machine_size(); align = duospool_machine_align(); rounded = ((size + align - 1u)/align)*align;
mem = aligned_alloc(align, rounded);
boot_request = { .profile_id="pce-hucard-2btn", .profile_rev=1u, .bindings=ds_lf_bindings (7), .mapper="plain",
                 .byte_order=DUOSPOOL_BYTE_ORDER_PCE, .header=DUOSPOOL_HEADER_NONE, .content=rom, .length=len };
duospool_boot(mem, rounded, &boot_request, &boot_result);
```

**Direct run helper** (copy `consumer/main.c:519-538`):
```c
static const char *io_run_until(duospool_machine *m, uint64_t until, duospool_sink *sink, duospool_run_result *r) {
    /* request.struct_size/until_mclk/sink_count/sinks; duospool_run; check DUOSPOOL_OK and DUOSPOOL_RUN_UNTIL */
}
```

**Two independent conversion copies (deliberate):** each path gets its OWN DSVR→RGB24 and PCM→S16 code, so an adapter conversion bug cannot hide behind a shared helper (research §Fit-check Design). The direct path's copy may mirror `libretro.c:108-125,213-231`; the adapter path hashes the adapter's output buffers.

**SHA-256 + hex** (harness lines 336-346, 78-99):
```c
static void hex32(const uint8_t digest[32], char out[65]) { /* lowercase hex */ }
ds_sha256_init/update/final over each frame buffer and the whole S16 stream.
```

**Typed markers** (harness style lines 197, 570-603; research §Suggested CLI):
```
LF_PROFILE ok profile=... core=... build=... api=1 behavior=1 config=... geometry=256x240 format=rgb24 bytes-per-pixel=3 audio=s16-native-interleaved rate=111862/1 channels=2 fps=59826/1000 input-mask=255 input-sampling=advance-start work/call=1 guest/session=1000000 quantum=1 overshoot=0 min-stride=768 max-audio-samples=3742 media-extent=0 max-content=1048576
LF_CAPABILITY ok media=unsupported snapshot=unsupported
LF_LOAD ok loaded=1 bytes=262144 config=...
LF_RUN ok requested=1 actual=1 cumulative=1 overshoot=0 sampled=0 stop=budget-reached time-unit=frame core-ticks-valid=0 video=rgb24 256x240 stride=768 extent=184320 audio=s16-native-interleaved rate=111862/1 channels=2 samples=<n>
LF_REFUSAL ok copy_media=unsupported import_media=unsupported snapshot_size=unsupported capture=unsupported restore=unsupported
LF_FRAME frame=1 digest=<64 hex>
LF_AUDIO frames=<n> digest=<64 hex>
LF_COMPARE ok frames=<n> frame_digest_match=1 audio_digest_match=1
LF_RESULT ok evidence=E0-repeatability-only
```
Print a `LF_RESULT FAIL reason=...` line on any failure (mirror harness `LIBRETRO_RESULT FAIL reason=`).

**Refusal exercise** (research §Refusal exercise): on a loaded instance call `lf_copy_media` (valid buffer), `lf_import_media`, `lf_get_snapshot_size`, `lf_capture_snapshot`, `lf_restore_snapshot`; assert `LF_UNSUPPORTED`; on an unloaded instance assert `LF_INVALID_ARGUMENT` for snapshot ops; `lf_get_capability` for media/snapshot → `LF_UNSUPPORTED` + `supported=0`.

**Input schedule** (research §Input schedule): 30 neutral, 10 holding I (`0x01`), 10 released on BOTH paths; optionally spot-check the fixture colours `0x0038` held / `0x01C0` released (`fixtures/manifest/consumer_io.toml:17`).

---

### `hosts/libfuturo/ds_libfuturo_limits.h` (utility header)

**Analog:** `hosts/libretro/ds_libretro_limits.h` (15 lines, whole file). Copy structure and comment intent:
```c
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
#ifndef DS_LIBFUTURO_LIMITS_H
#define DS_LIBFUTURO_LIMITS_H
/* the loader content cap: the core's structural DS_ROM_CAP (src/core/ds_core.h), restated for the public-API host layer */
#define DS_LIBFUTURO_MAX_CONTENT 1048576u
#endif
```

---

### `hosts/libfuturo/README.md` (config, docs)

**Analog:** `hosts/libretro/README.md` (67 lines). Copy the section skeleton and the E0 disclaimer (lines 62-67), swap content:
- SPDX HTML comment header (lines 1-2).
- "Fixed frontend contract" → profile geometry/timing/audio/input.
- "Build and gate" → `sh scripts/check --stage libfuturo`.
- "Headless harness" → CLI block.
- "Evidence limit" → verbatim E0 wording (lines 62-67): "Every result here is E0 repeatability and integration evidence only... It does not state accuracy, compatibility, or a support claim."
- Add the LF-04 limits: frame-boundary input limit, HuCard-only content limit, no-stable-ABI local/unpushed pin warning (research §Adapter README Content).
- Avoid withheld claim words (`accurate`, `compatible`, `boots`, `renders correctly`, `supports tg-16`, etc. — `scripts/docs-check:131`). Note: the word "compatible" appears in the research prose but must NOT appear in the README.

---

### `scripts/libfuturo-check` (utility checker)

**Analog:** `scripts/libretro-check` (167 lines, whole file). Copy the mechanism, rename markers:
- Header comment + `set -eu` + `LC_ALL=C` (lines 1-19).
- `required_lines` here-doc of exact positive lines (lines 21-32).
- `unique_markers` list (34-35).
- `usage()` / `sample()` / `fail()` / `file_error()` (46-100); sample emits canonical `LF_*` lines for the negatives stage.
- Geometry-first check, unique-marker counts, exact-line uniqueness, frame-line loop, shape regexes, cross-path digest equality (105-164) — here cross-check adapter vs direct digests are equal (`frame_digest_match=1`, `audio_digest_match=1`), plus audio frame count in the `1862..1872` window.
- Final `echo "LIBRETRO_RESULTS ok"` → `echo "LIBFUTURO_RESULTS ok"`.
- Exit 0 pass / 1 marker violation / 2 file error. The gate's `checker()` helper treats a 0 exit with no marker as dead — emit the marker on success.

---

### `scripts/check` (modified, gate registry)

**Analog:** `stage_libretro` (2742-2817) and `stage_libretro_negatives` (2819-2941), plus the registry (5850-5921) and `run_stage` (5776-5810).

**Stage pattern** (copy 2742-2817, rename):
```sh
stage_libfuturo() {
  fixture_build_run || return $?
  stage_build || return $?
  # require build/gate/hosts/libfuturo/libfuturo_fitcheck and build/gate/fixtures/consumer-io.pce (return 2 if missing)
  lf_home="$tmp/libfuturo-home"; lf_tmp="$tmp/libfuturo-tmp"; mkdir -p ...
  env -i PATH="$PATH" HOME="$lf_home" TMPDIR="$lf_tmp" build/gate/hosts/libfuturo/libfuturo_fitcheck \
      --rom build/gate/fixtures/consumer-io.pce --frames 60 > build/gate/libfuturo.out 2>&1
  # nonzero -> 2 for usage/missing artifact, 1 otherwise
  sh "$here/libfuturo-check" build/gate/libfuturo.out > "$tmp/libfuturo-check.out" 2>&1   # 1 -> return 1, else 2
  # path-leak check: grep -Fq -e "$root" -e "$tmp" -e "$lf_home" -e "$lf_tmp" build/gate/libfuturo.out -> return 2
  echo "LIBFUTURO_STAGE ok frames=60 evidence=E0-repeatability-only"
}
```
Path-leak and `env -i` are the exact pattern at lines 2771-2806.

**Negatives stage pattern** (copy 2819-2941): seven log mutations that must make `scripts/libfuturo-check` exit nonzero with a typed `LIBFUTURO_RESULTS FAIL reason=` line (remove refusal line, mutate frame digest, flip `audio_digest_match`, change geometry, remove capability line, audio frame count out of window, duplicate frame line); then one source mutation via `sh "$here/control-mutate" tests/gate/libfuturo/source-mutation.rule "$lf_neg/adapter.mutated.c"`, recompile with the gate flags against `build/gate/libduospool.a`, run the harness, and require a typed failure. A compile failure or harness crash is `CONTROL BROKEN`, never a pass. End with `LIBFUTURO_NEG_RESULT ok controls=8 evidence=E0-repeatability-only`.

**Registry** (after line 5920):
```sh
run_stage libfuturo stage_libfuturo
run_stage libfuturo-negatives stage_libfuturo_negatives
```
A missing `run_stage` line makes the full gate print `CHECK_STAGE_NOT_RUN stage_libfuturo` and fail (script header lines 14-15; `run_stage` 5776-5810).

---

### `tests/gate/libfuturo/source-mutation.rule` (test control data)

**Analog:** `tests/gate/libretro/source-mutation.rule` (11 lines, whole file):
```
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# The one source mutation of the libfuturo negatives stage: <one sentence>.
# The anchor occurs exactly once in hosts/libfuturo/libfuturo_adapter.c.
tag=rule-libfuturo-<name>
file=hosts/libfuturo/libfuturo_adapter.c
anchor=<exact single-occurrence line>
replace=<mutated line>
```
Choose an anchor that occurs exactly once (e.g. the RGB24 expansion constant or the `+ 1u` in the frame boundary). A non-unique anchor is a control-broken result.

---

### `CMakePresets.json` (modified)

**Analog:** existing `DUOSPOOL_BUILD_LIBRETRO` cache lines. Add to the `gate` preset (after line 25) and the `sanitize` preset (after line 37):
```json
"DUOSPOOL_BUILD_LIBFUTURO": "ON",
"DUOSPOOL_LIBFUTURO_TEST": "ON"
```
Leave `gate-gcc`/`gate-clang`/`release`/`fuzz` unchanged (matching libretro's gate/sanitize-only enablement).

---

## Shared Patterns

### SPDX header (every new source file)
**Source:** any `hosts/libretro/*` file, e.g. `libretro.c:1-2`.
**Apply to:** all new `.c`/`.h`/`CMakeLists.txt`/`.rule` files.
```c
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
```
The vendored `libfuturo.h` is the exception: `SPDX-License-Identifier: Apache-2.0` with the provenance marker.

### Provenance marker + register row
**Source:** `hosts/libretro/libretro.h:1`, `PROVENANCE.md:17-31`, `scripts/provenance-check:58-59`.
**Apply to:** `hosts/libfuturo/libfuturo.h`, `PROVENANCE.md`. Line-start comment, `PROV-0002`, body byte-identical after a fixed prepend, both hashes recorded.

### Fail-closed gate stage
**Source:** `scripts/check:2742-2941`.
**Apply to:** `stage_libfuturo`, `stage_libfuturo_negatives`.
`env -i` with scratch `HOME`/`TMPDIR`; reject logs containing repo/scratch paths; typed `FAIL reason=` lines; exit 2 for harness/artifact errors, 1 for violations; a passing control is `CONTROL BROKEN`.

### Typed marker log + one checker
**Source:** `libretro_harness.c` markers + `scripts/libretro-check`.
**Apply to:** `fitcheck.c`, `scripts/libfuturo-check`. One marker per check, exact-once for positives, shape regexes for variable lines, a `--sample` mode for the negatives stage, and a final `ok evidence=E0-repeatability-only` line.

### E0 evidence label
**Source:** `hosts/libretro/README.md:62-67`, `scripts/libretro-check:32`.
**Apply to:** every summary marker, the README, and the stage summary. Never an accuracy/compatibility/adoption claim.

### Public-boundary-only includes
**Source:** `libretro.c:5-7,13-20`; root `CMakeLists.txt:50-54`.
**Apply to:** `libfuturo_adapter.c` (public header only) and `fitcheck.c` (public header + `src/core/ds_core.h` for the static assert + `ds_sha256.h`, never the core API internals).

---

## No Analog Found

No file lacks an analog. The `lf_*` symbol names and struct shapes are new, but every behavior maps onto `hosts/libretro/libretro.c` (frame slicing, DSVR→RGB24, PCM→S16, input push) or `consumer/main.c` (direct boot/run). The only genuinely new artifact is the fixed-prepend-body hash check (`tail -n +N | shasum`), which has a partial analog in the PROV-0001 "byte-identical remainder" record and should be implemented as a gate assertion per research §Vendoring and Provenance.

## Metadata

**Analog search scope:** `hosts/libretro/`, `consumer/`, `scripts/` (`check`, `libretro-check`, `provenance-check`, `docs-check`), `tests/gate/libretro/`, root `CMakeLists.txt`/`CMakePresets.json`/`PROVENANCE.md`.
**Files scanned:** 12 tracked source files (all verified tracked; no gitignored mirrors cited).
**Pattern extraction date:** 2026-12-09.
