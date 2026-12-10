---
phase: 15-libfuturo-adapter-fit
reviewed: 2026-12-10T06:35:34Z
depth: standard
files_reviewed: 13
files_reviewed_list:
  - CMakeLists.txt
  - CMakePresets.json
  - PROVENANCE.md
  - docs/integration/libfuturo/README.md
  - hosts/libfuturo/CMakeLists.txt
  - hosts/libfuturo/README.md
  - hosts/libfuturo/ds_libfuturo_limits.h
  - hosts/libfuturo/fitcheck.c
  - hosts/libfuturo/libfuturo.h
  - hosts/libfuturo/libfuturo_adapter.c
  - scripts/check
  - scripts/libfuturo-check
  - tests/gate/libfuturo/source-mutation.rule
findings:
  critical: 1
  warning: 2
  info: 9
  total: 12
  necessity: 1
status: issues_found
---

# Phase 15: Code Review Report

**Reviewed:** 2026-12-10T06:35:34Z
**Depth:** standard
**Files Reviewed:** 13
**Status:** issues_found

## Summary

The adapter is a well-structured 12-function host layer over the public C API. Mutable state is entirely per-instance (`struct ds_lf_instance`); `nm` on the built archive confirms exactly twelve `lf_*` text symbols and no writable data symbol. The content copy is bounded by the 1 MiB cap before allocation, the boot runs into a candidate machine block and is committed only on success (so a refused load keeps the previous session), input is quantized to one event per advance at the returned machine time with the core's contradictory-pair rules, and the DSVR parser validates version, record size, `active_w`, record bounds and the reserved word before reading payload. The RGB24 and S16 conversions are integer-only and match the libretro host and the core's documented rules.

The fitcheck genuinely runs two separate implementations: the adapter path and an independent `duospool_*` path with its own validators, conversion copies, skip-boot logic and buffers. I ran the real 60-frame fitcheck against the owned `consumer_io` fixture and the checker: both pass (`LIBFUTURO_RESULTS ok`), the audio total is 112186 with min 1869 / max 1870, and the colour check reports `0166/0038/01C0`. Both gate stages pass in this tree (`CHECK libfuturo PASS`, `CHECK libfuturo-negatives PASS`, `controls=9`). The vendored header body hashes to `f02dfe…` (16505-byte local file, `941f21…`), matching PROV-0002, and `scripts/provenance-check` and `scripts/docs-check` both pass. No new dependency is added.

One Critical defect remains: the `lf_advance` video-span preflight multiplies a host-supplied `size_t` stride by the frame height without an overflow check, so a crafted stride wraps the product, bypasses the capacity check, and drives out-of-bounds writes. Two Warnings follow: a declared session bound that is never enforced, and a caller allocator that is only partially used. The Info items cover API-contract consistency, sanitizer coverage, rate consistency, CLI validation, a defensive-path carry bug, a resource leak, a weak audio-silence check, and an absolute local path in the provenance register.

**Necessity:** one necessity finding is recorded (`necessity: 1`): the 1 MiB content buffer allocated in `lf_create` is never used as content, because `lf_load` allocates its own copy and frees the create-time buffer on the first successful load.

## Critical Issues

### CR-01: Unchecked stride multiplication in `lf_advance` bypasses the capacity preflight and causes out-of-bounds writes

**File:** `hosts/libfuturo/libfuturo_adapter.c:633` (check), `:713` (memset), `:714-717` (per-row copy), `:754` (extent)
**Issue:** `request->video_stride_bytes` is a host-supplied `size_t`, and the preflight at line 633 computes `request->video_stride_bytes * (size_t)DS_LF_HEIGHT` without checking for overflow. On the supported 64-bit hosts, a stride of `(size_t)1 << 60` makes the product exactly `15 * 2^64`, which is `0` modulo `2^64`. The check becomes `video_capacity_bytes < 0`, which is false for any capacity, so the preflight passes. `memset(request->video_data, 0, 0)` then writes nothing, and the loop at lines 714-717 executes `memcpy(request->video_data + row * (1 << 60), ...)` for rows 1 through 239 — wild out-of-bounds writes. The same wrapped product is reported as `video_extent_bytes` at line 754, so the result also claims an extent of 0. Guest work is advanced before the writes because the preflight was the only guard. This is exactly the failure class the pinned LibFuturo contract forbids: LC-LIMIT-01 requires a preflight rejection to leave guest work and caller output untouched (`docs/contract.md:112-121` in the local LibFuturo pin), and the pinned synthetic profile's boundary test requires a `SIZE_MAX` stride to be rejected when the extent arithmetic overflows, before any output access (`docs/synthetic-profile.md:116` in the local pin). The gate does not catch it because the fitcheck always passes stride 768.
**Fix:** Reject a stride whose product cannot be represented before multiplying, and compute the extent once for the memset, the copy bound and the result:

```c
size_t video_extent;

if (request->video_stride_bytes > SIZE_MAX / (size_t)DS_LF_HEIGHT) {
    return LF_INVALID_ARGUMENT; /* or LF_LIMIT_EXCEEDED; the profile chooses */
}
video_extent = request->video_stride_bytes * (size_t)DS_LF_HEIGHT;
if (request->video_capacity_bytes < video_extent) {
    return LF_BUFFER_TOO_SMALL;
}
...
memset(request->video_data, 0, video_extent);
...
out->video_extent_bytes = video_extent;
```

Add a negative case (a stride that wraps the product, with a guard-page or canary buffer) to the fitcheck or the stage so the preflight is shown to reject it.

## Warnings

### WR-01: The declared `max_guest_units` session bound is never enforced

**File:** `hosts/libfuturo/libfuturo_adapter.c:321` (declaration), `:732` (increment)
**Issue:** `ds_lf_fill_profile` declares `p->max_guest_units = 1000000u` and the research records it as a "documented session bound" (`15-RESEARCH.md:776`, `:848`). `lf_advance` increments `st->cumulative_units` and reports it but never compares it to the declared bound, so after 1,000,000 advances (about 4.6 hours of emulated time at 59.826 fps) the adapter keeps advancing instead of returning `LF_LIMIT_EXCEEDED`. A host that relies on the profile's declared session bound for allocation or lifetime decisions gets behavior the profile does not describe. The value is also a bare literal rather than a shared constant, so the profile and any enforcement could drift.
**Fix:** Define one constant (for example `DS_LF_MAX_GUEST_UNITS 1000000u`), use it in both `ds_lf_fill_profile` and `lf_advance`, and reject before guest work when the bound is reached:

```c
if (st->cumulative_units >= (uint64_t)DS_LF_MAX_GUEST_UNITS) {
    return LF_LIMIT_EXCEEDED;
}
```

Alternatively declare `max_guest_units = UINT32_MAX` (as the upstream real profiles do) and state that the session has no bound, and record the choice in the README.

### WR-02: The caller allocator is bypassed for the machine block and the two sinks

**File:** `hosts/libfuturo/libfuturo_adapter.c:205-223` (`ds_lf_alloc_machine`), `:418`, `:428-429` (create), `:287-291` (release)
**Issue:** `lf_create` routes the instance, the content copy, the RGB24 surface and the PCM scratch through the caller allocator (`ds_lf_alloc`), but the machine block (about 1 MiB, the largest single allocation), the 1 MiB video sink and the 16 KiB PCM sink are allocated with `aligned_alloc` and freed with `free`. A host that supplies `lf_create_options.allocate` to bound, pool or account its memory sees less than half of the adapter's footprint and cannot enforce its policy on the rest. The plan says `lf_create` "allocates the instance and buffers with the caller allocator when supplied" (`15-01-PLAN.md:181`), and the pinned LibFuturo convention is that adapter state and staging buffers use the configured allocator (`docs/gabbaboy-profile.md:253` in the local LibFuturo pin). The code comment justifies the machine block only (the caller allocator does not promise the core's alignment), not the two sinks.
**Fix:** Route the machine block and both sinks through the caller allocator, over-allocating by `align - 1` and aligning the pointer while retaining the base pointer for the matching deallocation (or check that the returned pointer meets `duospool_machine_align()` / `DUOSPOOL_SINK_ALIGN` and return `LF_RESOURCE_EXHAUSTED` otherwise). If the alignment requirement is intentionally exempt, state the exception in the adapter README and in the profile contract so a host knows which allocations it will not see.

## Info

### IN-01: Necessity — the create-time 1 MiB content buffer is never used as content

**File:** `hosts/libfuturo/libfuturo_adapter.c:424` (allocate), `:528` (load allocates its own), `:569` (load frees the create-time buffer)
**Category:** necessity
**Issue:** `lf_create` allocates `st->content` at the full `DS_LIBFUTURO_MAX_CONTENT` cap. `lf_load` never writes into that buffer: it allocates a fresh `new_content` of exactly the request length and, on success, frees the create-time buffer and replaces it. Between creation and the first successful load the 1 MiB is unused, and `lf_create` fails with `LF_RESOURCE_EXHAUSTED` on a host that cannot spare 1 MiB even when the eventual ROM is a few KiB. The allocation's only effect is an undocumented early memory preflight.
**Fix:** Allocate the content copy only in `lf_load` (where the length is known), or keep the preallocation but document it as an intentional early resource check and make the failure reason explicit.

### IN-02: `lf_get_profile` ignores the caller-declared output `struct_size`

**File:** `hosts/libfuturo/libfuturo_adapter.c:346-356`, `:310-312` (`memset` + fill); `hosts/libfuturo/fitcheck.c:498` (`lf_profile profile;`)
**Issue:** Every input struct is validated (`lf_create_options`, `lf_load_request`, `lf_run_request`, `lf_input`), but `lf_get_profile` never reads `out->struct_size`; it unconditionally `memset`s and writes a full `lf_profile`. The fitcheck passes an uninitialized `lf_profile`, so it models a non-conforming caller; the pinned API's own examples all initialize `struct_size` before the call. A host built against a different header revision with a smaller `lf_profile` would get a silent overwrite instead of `LF_INVALID_ARGUMENT`.
**Fix:** Read and validate `out->struct_size` before writing (return `LF_INVALID_ARGUMENT` on a mismatch, matching the request-struct checks), and initialize `profile.struct_size = sizeof profile` in the fitcheck.

### IN-03: The sanitize preset configures the adapter but no stage builds or runs it under ASan/UBSan

**File:** `scripts/check:820-824` (`stage_sanitizers`), `CMakePresets.json:31-43`
**Issue:** `DUOSPOOL_BUILD_LIBFUTURO` and `DUOSPOOL_LIBFUTURO_TEST` are ON in the `sanitize` preset, but `stage_sanitizers` builds only the conformance runner and the libretro targets (`libretro_sanitize_smoke`). No stage builds `libfuturo_fitcheck` in the sanitize configuration, so the new DSVR parser, the content copy and the span arithmetic are never exercised under a sanitizer. The phase-14 analog added a sanitizer smoke for exactly this reason (WR-03 there).
**Fix:** Add a `libfuturo_sanitize_smoke` to `stage_sanitizers` that builds `libfuturo_fitcheck` with `pa_sanitize_build` and runs a short `--frames 10` pass under `env -i`, mirroring the libretro smoke.

### IN-04: The declared audio rate and frame rate are not mutually consistent

**File:** `hosts/libfuturo/README.md:17-18`; `hosts/libfuturo/libfuturo_adapter.c:332-333`, `:340-341`
**Issue:** The contract states 358995 master clocks per frame, one PCM sample per 192 master clocks, 59826/1000 fps and 111862/1 Hz audio. The frame rate implies `358995 * 59826 / 1000 = 21,477,234.87` Hz, whose audio rate is `21,477,234.87 / 192 = 111,860.60` Hz; the declared audio rate implies `111862 * 192 = 21,477,504` Hz. The two declarations differ by about 269 Hz (12.5 ppm), so a host that derives one from the other sees a small pitch/cadence drift. This is a contract-precision issue, not an observed behavior defect (the fitcheck only checks the declared rationals).
**Fix:** Either make the two rationals consistent with the 358995/192 relation, or state in the README that the two rates are independent declared community figures and that the adapter does not claim they are derivable from each other.

### IN-05: `--frames` accepts negative or oversized values and produces logs the gate checker rejects

**File:** `hosts/libfuturo/fitcheck.c:539-540`, `:764`; `scripts/libfuturo-check:131-133`
**Issue:** `frames = (unsigned)strtoul(next, NULL, 10)` has no `endptr` or range check. `--frames -1` becomes `UINT_MAX` iterations (each printing two lines and hashing 184 KB), and `--frames 12abc` is silently accepted as 12. Any value other than 60 (or below 50) makes the fitcheck exit 0 while producing a log the gate's checker rejects: below 50 the `LF_INPUT` line is missing, and any other count gives the wrong `LF_FRAME`/`LF_RESULT` totals. The README says "Exit 0 is a pass", which is then false for a log the gate judges.
**Fix:** Parse with an `endptr`, reject a leading `-`, reject values above a small cap, and require the schedule minimum (at least 50, or exactly 60) before running; alternatively parameterize `libfuturo-check` by the requested frame count.

### IN-06: A failed video presentation leaves a stale carry record

**File:** `hosts/libfuturo/libfuturo_adapter.c:681-685` and `:708-710`; `hosts/libfuturo/fitcheck.c:377-407`
**Issue:** When `video_ok` is false (a lost record or a malformed record), the carry is neither presented nor cleared: the whole `if (video_ok)` block is skipped, so `st->carry_len` keeps the previous frame's next-frame line-0 record. The next advance presents that stale record on top of the new frame. The direct path duplicates the same logic, so the per-frame digest comparison cannot detect it. The path is unreachable with the current core and the 1 MiB sink (one 263-line frame is at most 737,088 bytes), so this is a latent defect in the defensive fallback rather than an observed failure.
**Fix:** Clear `st->carry_len` (and the direct path's `d->carry_len`) whenever the presentation is skipped, or present and clear the carry unconditionally before deciding `video_ok`.

### IN-07: The fitcheck's out-of-memory path leaks the sink buffers

**File:** `hosts/libfuturo/fitcheck.c:561-567`
**Issue:** `direct.video_sink` and `direct.pcm_sink` are allocated separately; if either `aligned_alloc` fails, the function prints "out of memory", frees `rom` and returns 2 without calling `lf_direct_release`, leaking the sink that did allocate. The process exits immediately, so the practical impact is nil, but the phase's own resource-cleanup claim is not met on that path.
**Fix:** Call `lf_direct_release(&direct)` before the return (it frees NULL safely).

### IN-08: The audio-digest check does not prove the audio is non-silent

**File:** `scripts/libfuturo-check:135`
**Issue:** `[ "$audio_digest" != "0000…0000" ]` rejects only the literal 64-zero digest. The SHA-256 of an all-zero (silent) audio buffer is not zero, so a harness that produced silence while keeping the sample counts and the adapter/direct equality would pass every audio check. The `min`/`max` and `frames` checks prove the audio length, not its content.
**Fix:** Have the fitcheck also hash a reference all-zero buffer of the same length and require the two digests to differ, or require at least one nonzero sample (the fixture's PSG cue makes this true), and judge that marker in the checker.

### IN-09: `PROVENANCE.md` records an absolute local path

**File:** `PROVENANCE.md:34`
**Issue:** PROV-0002's `source-url` is `local clone /Users/jon/projects/libfuturo (no remotes, unpushed; read 2026-12-09)`. The absolute path is not reproducible for another contributor and embeds the author's home directory in a committed file. The integration record already states that the clone has no remotes, so the path adds no provenance value.
**Fix:** Record `local clone (no remotes, unpushed)` without the absolute path, or add a separate non-installed `local-path` field and keep `source-url` to a durable reference when one exists.

---

_Reviewed: 2026-12-10T06:35:34Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
