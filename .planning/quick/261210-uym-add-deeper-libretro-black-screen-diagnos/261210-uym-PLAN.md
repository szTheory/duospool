---
quick_id: 261210-uym
phase: 261210-uym
plan: 01
type: execute
wave: 1
depends_on: []
files_modified:
  - hosts/libretro/libretro.c
  - hosts/libretro/libretro_harness.c
  - scripts/libretro-check
autonomous: true
requirements: []
must_haves:
  truths:
    - "The first completed retro_run after load/reset logs exactly one `duospool: first record` line naming the first valid DSVR record's frame, line, active_w, active_k and record_bytes, or `duospool: first record none` when the run stored no valid record; it is RETRO_LOG_ERROR when the presented frame is black (nonblack==0) and RETRO_LOG_INFO otherwise."
    - "The first-frame status line and the frame-60 status line each carry a `digest=%s` suffix holding a 16-lowercase-hex-character machine-state digest from duospool_digest (the first 8 bytes of the SHA-256), or the literal `unavailable` when duospool_digest does not return DUOSPOOL_OK."
    - "Every pre-existing diagnostic and marker is preserved byte-for-byte except the two `digest=%s` appends; the ERROR-level black-screen and run-failed lines, the skipped/malformed record lines, the boot refusal, the boot-frame refusal and the early load refusals are unchanged."
    - "The headless harness sets a first-record flag from the frontend log callback, requires it after the first three neutral frames, prints exactly `LIBRETRO_DIAGNOSTIC_RECORD ok first_record=1`, and fails with `LIBRETRO_RESULT FAIL reason=first_record_log` when the line is absent."
    - "scripts/libretro-check requires `LIBRETRO_DIAGNOSTIC_RECORD ok first_record=1` exactly once and echoes the same line in --sample, so the gate and its log-mutation controls stay consistent."
    - "No log line carries a file path, the repository root, HOME or TMPDIR; the digest is a hash, never raw RAM or ROM bytes."
  artifacts:
    - hosts/libretro/libretro.c
    - hosts/libretro/libretro_harness.c
    - scripts/libretro-check
  key_links:
    - "libretro.c logs through ds_log set from RETRO_ENVIRONMENT_GET_LOG_INTERFACE; libretro_harness.c env_cb must keep filling cb->log with harness_log, or neither the first-frame nor the first-record flag can set."
    - "The first-record capture must happen in the video-sink loop after ds_record_valid succeeds, in the same retro_run as the frames_run==1 block, or the first-record line cannot report the record."
    - "libretro_harness.c prints `LIBRETRO_DIAGNOSTIC_RECORD ok first_record=1` and scripts/libretro-check required_lines must contain that exact line once and sample() must echo it, or stage_libretro or stage_libretro_negatives fails."
---

<objective>
Add the minimum extra evidence needed to tell apart four black-screen causes for Bonk's Adventure after the v1.5-preview.3 probe: the guest emits no video records, only non-display records (active_k == 0xFFFF), black display records, or the CPU is stuck. The preview.3 probe fired `duospool: black screen frame=61 time=21898752 nonblack=0 status=0 reason=1 video=present`, which proves the adapter is healthy and the core frame is black but says nothing about why. Log the first valid DSVR record header once per load/reset, and append a 16-hex machine-state digest to the first-frame and frame-60 status lines so the log shows whether the guest programmed display lines and whether the CPU advances.

Purpose: a black frame must be diagnosable from the log alone. This is a host-boundary diagnostics change only; it changes no core behaviour, DSVR format, fixture, palette, profile, ledger or evidence tier.

Output: deeper adapter diagnostics in hosts/libretro/libretro.c, a first-record harness assertion in hosts/libretro/libretro_harness.c, and a new required marker in scripts/libretro-check. The v1.5-preview.4 release cut is NOT part of this plan; the orchestrator cuts it after the docs commit.
</objective>

<execution_context>
@~/.claude/gsd-core/workflows/execute-plan.md
@~/.claude/gsd-core/templates/summary.md
</execution_context>

<context>
@.claude/CLAUDE.md
@.planning/STATE.md

Grounding facts (read from the current tree):
- hosts/libretro/libretro.c: ds_logf formats into a 256-byte buffer. struct ds_libretro_state has frames_run, max_nonblack, first_frame_logged, frame60_logged, skip_active_k_logged, skip_bounds_logged, malformed_record_logged. retro_run declares its locals at the top, then walks sinks[0] (DUOSPOOL_SINK_VIDEO) inside `if (video_ok)`; after ds_record_valid succeeds it computes record_bytes (u16 at 16), frame_field (u32 at 8) and line (u16 at 12) and then branches on frame_field == g.frame_index. DSVR fields: frame u32 at 8, line u16 at 12, record_bytes u16 at 16, active_w u16 at 24, active_k u16 at 28, version at 35, reserved at 56.
- The first-frame block is `if (!g.first_frame_logged && g.frames_run == 1u)` and the frame-60 block is `if (!g.frame60_logged && g.frames_run == 60u)`, both after `g.frames_run++`.
- include/duospool/duospool.h declares `uint32_t duospool_digest(const duospool_machine *machine, uint8_t out[32])` and `#define DUOSPOOL_DIGEST_BYTES 32u`; it returns DUOSPOOL_OK on success.
- hosts/libretro/libretro_harness.c: struct harness has `int first_frame_logged;`. harness_log copies the formatted line to h_last_log, prints it to stderr, and sets h.first_frame_logged when strstr(buffer, "duospool: first frame") matches. check_input sets h.first_frame_logged = 0 before api->load_game, runs three neutral frames, then asserts the first-frame flag and prints `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1` or fails with `reason=first_frame_log`.
- scripts/libretro-check: required_lines is a heredoc list checked for exact-once presence; sample() echoes a canonical log used by the log-mutation controls when a focused stage run has no real log. The geometry line is checked before the marker counts.
- The one source mutation in tests/gate/libretro/source-mutation.rule changes `#define DS_LIBRETRO_WIDTH 256u` to 255u and must still fail with reason=geometry; the added marker does not affect it because the checker checks geometry first.

Do not touch: src/core, fixtures/src, fixtures/manifest, fixture hashes, profiles, ledger, evidence tiers, the DSVR format, the palette, CMake presets, dependencies, or the release script's build/publish mechanics. Do not add 128 KiB / 512 KiB size classes.
</context>

<tasks>

<task type="auto">
  <name>Task 1: Capture the first DSVR record and add a state digest to the status lines</name>
  <files>hosts/libretro/libretro.c</files>
  <action>
Edit hosts/libretro/libretro.c only. Log only status names, numeric status, record fields, sizes, frame index, machine time and the 16-hex digest; never log a file path, the repository root, HOME or TMPDIR (stage_libretro greps build/gate/libretro.out for them).

1. Add a static helper `ds_hex16` next to the existing ds_u16/ds_u32/ds_u64 helpers. Signature `static void ds_hex16(const uint8_t digest[DUOSPOOL_DIGEST_BYTES], char out[17])`. It writes the first 8 bytes of digest as 16 lowercase hex characters using a local `static const char digits[] = "0123456789abcdef";` and `size_t i`, with `out[2u*i] = digits[digest[i] >> 4u]; out[2u*i + 1u] = digits[digest[i] & 0x0Fu];` for i in 0..7, then `out[16] = '\0';`. It does not write more than 17 bytes.

2. In retro_run, extend the local declarations at the top of the function with: `uint8_t digest[DUOSPOOL_DIGEST_BYTES];`, `char digest_hex[17];`, `const char *digest_text;`, `int have_first_record;`, and the five captured fields `uint32_t first_record_frame, first_record_line, first_record_bytes, first_record_active_w, first_record_active_k;`. After the `if (!g.loaded) return;` guard, initialize `have_first_record = 0;` (the five fields need no initializer; they are read only when have_first_record is 1).

3. In the video-sink loop inside `if (video_ok)`, after `ds_record_valid` succeeds and after record_bytes, frame_field and line are computed, and before the `if (frame_field == (uint32_t)g.frame_index)` branch, add: `if (!have_first_record) { first_record_frame = frame_field; first_record_line = line; first_record_bytes = record_bytes; first_record_active_w = (uint32_t)ds_u16(record + 24u); first_record_active_k = (uint32_t)ds_u16(record + 28u); have_first_record = 1; }`. Capture even when active_k == 0xFFFF and even when the record belongs to the next frame; this is the first valid record the adapter saw in this run.

4. In the `if (!g.first_frame_logged && g.frames_run == 1u)` block, before the existing ds_logf call compute the digest text: `if (duospool_digest(g.machine, digest) == DUOSPOOL_OK) { ds_hex16(digest, digest_hex); digest_text = digest_hex; } else { digest_text = "unavailable"; }`. Append ` digest=%s` to the end of the existing first-frame format string (after `video=%s`) and pass `digest_text` as the final argument; change no other text or argument of that line. Then, still inside the same block and after the first-frame ds_logf call, log a second one-shot line at the same level (`nonblack == 0u ? RETRO_LOG_ERROR : RETRO_LOG_INFO`): when have_first_record is 1 use format `duospool: first record frame=%u line=%u active_w=%u active_k=%u record_bytes=%u` with (unsigned)first_record_frame, (unsigned)first_record_line, (unsigned)first_record_active_w, (unsigned)first_record_active_k, (unsigned)first_record_bytes; when have_first_record is 0 use the literal format `duospool: first record none` with no arguments. The prefix must be exactly `duospool: first record`. No new persistent state field is needed; this block runs once.

5. In the `if (!g.frame60_logged && g.frames_run == 60u)` block, recompute the digest text with the same duospool_digest/ds_hex16/`unavailable` logic, append ` digest=%s` to the end of the existing frame-60 format string (after `video=%s`), and pass `digest_text` as the final argument. Do not add a second first-record line here.

6. Keep every existing diagnostic, level and marker byte-for-byte except the two `digest=%s` appends. Do not change the 256-byte ds_logf buffer.
  </action>
  <verify>
    <automated>sh scripts/check --stage libretro</automated>
  </verify>
  <done>The adapter builds and the libretro stage exits 0; the first completed run logs one `duospool: first record` line (fields or `none`) at the first-frame level; the first-frame and frame-60 lines each end with `digest=` and 16 lowercase hex characters (or `unavailable`); every pre-existing marker and ERROR-level line is unchanged; no path leak appears in build/gate/libretro.out.</done>
</task>

<task type="auto">
  <name>Task 2: Assert the first-record diagnostic in the harness and gate checker</name>
  <files>hosts/libretro/libretro_harness.c, scripts/libretro-check</files>
  <action>
Edit hosts/libretro/libretro_harness.c and scripts/libretro-check.

1. In struct harness (hosts/libretro/libretro_harness.c), add `int first_record_logged;` next to the existing `int first_frame_logged;`.

2. In harness_log, after the existing `if (strstr(buffer, "duospool: first frame") != NULL) { h.first_frame_logged = 1; }` block, add `if (strstr(buffer, "duospool: first record") != NULL) { h.first_record_logged = 1; }`. Keep the h_last_log copy and stderr print unchanged.

3. In check_input, set `h.first_record_logged = 0;` immediately after the existing `h.first_frame_logged = 0;` and before `api->load_game(game)`. Immediately after the existing first-frame assertion block (the `if (h.first_frame_logged) { printf("LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1\n"); } else { ... return 1; }`), add: when h.first_record_logged is set print exactly `LIBRETRO_DIAGNOSTIC_RECORD ok first_record=1`; otherwise print `LIBRETRO_RESULT FAIL reason=first_record_log\n`, call api->unload_game(), set h.quiet = 0 and return 1, mirroring the existing failure paths. Leave the rest of check_input (colour checks, per-button masks, LIBRETRO_INPUT and LIBRETRO_COLOUR markers) unchanged.

4. In scripts/libretro-check, add the exact line `LIBRETRO_DIAGNOSTIC_RECORD ok first_record=1` to required_lines directly after `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1`, and add `echo "LIBRETRO_DIAGNOSTIC_RECORD ok first_record=1"` to sample() directly after the `LIBRETRO_DIAGNOSTIC_FRAME` echo. Do not change the unique_markers list or any other check.
  </action>
  <verify>
    <automated>sh scripts/check --stage libretro</automated>
  </verify>
  <done>The harness sets the first-record flag from the adapter log, prints `LIBRETRO_DIAGNOSTIC_RECORD ok first_record=1` exactly once, and fails with reason=first_record_log when the line is absent; scripts/libretro-check requires that exact line once and emits it in --sample; stage_libretro and stage_libretro_negatives stay green.</done>
</task>

<task type="auto">
  <name>Task 3: Run the libretro stage and the full fail-closed gate, then report</name>
  <files>scripts/check, scripts/libretro-check</files>
  <action>
Verification only; do not modify any file. From the checkout root run `sh scripts/check --stage libretro`, then run the full gate with no stage filter as `sh scripts/check`. Report the exit status of each and, on any failure, the failing stage and its output. Do not cut the v1.5-preview.4 release in this task; the orchestrator cuts it after the docs commit.
  </action>
  <verify>
    <automated>sh scripts/check --stage libretro && sh scripts/check</automated>
  </verify>
  <done>`sh scripts/check --stage libretro` exits 0 and `sh scripts/check` exits 0 with every stage green, including libretro and libretro-negatives, with LIBRETRO_DIAGNOSTIC_RECORD required exactly once and no path leak in build/gate/libretro.out.</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| adapter -> frontend log | Diagnostic text leaves the core through the frontend log callback; it must not carry private paths or content. |
| guest DSVR records -> adapter | Untrusted guest video records are validated before use; the first-record line describes a record only after ds_record_valid succeeds and never reads past the sink. |
| harness log callback -> adapter | The harness supplies the log callback; the adapter guards ds_log for NULL at every call site. |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-UYM-01 | Information Disclosure | first-record and digest log lines | medium | mitigate | Log only record fields, sizes, frame index, machine time and a 16-hex state digest (a hash, never raw RAM or ROM bytes); stage_libretro greps build/gate/libretro.out for the repo root, scratch HOME and TMPDIR and fails on a hit. |
| T-UYM-02 | Tampering | harness log callback wiring | medium | mitigate | env_cb keeps filling cb->log with harness_log and the adapter keeps a NULL guard around ds_log, so a frontend without the interface cannot crash. |
| T-UYM-03 | Denial of Service | first-record capture in the sink loop | low | accept | The existing ds_record_valid and the 64-byte-remaining loop guard already bound every read; the capture only reads the same validated 64-byte header. |
| T-UYM-SC | Tampering | package-manager installs | low | accept | No dependency, package or preset change in this plan. |
</threat_model>

<verification>
- Task 1: sh scripts/check --stage libretro exits 0; the combined log carries one `duospool: first record` line per load/reset, the first-frame and frame-60 lines end with `digest=` plus 16 lowercase hex characters (or `unavailable`), and no path leak appears.
- Task 2: sh scripts/check --stage libretro exits 0; the log carries `LIBRETRO_DIAGNOSTIC_RECORD ok first_record=1` exactly once and the existing `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1` once.
- Task 3: sh scripts/check exits 0 across every stage, including libretro and libretro-negatives.
</verification>

<success_criteria>
- A black frame can be classified from the log: no records (`first record none`), only non-display records (active_k=65535), black display records (active_k in range, active_w>0), or a stuck CPU (unchanged digest across first frame and frame 60).
- The first-frame and frame-60 status lines carry a 16-hex machine-state digest or `unavailable`.
- The harness and gate assert the first-record line, and the full gate passes.
- Every pre-existing diagnostic and marker is preserved except the two `digest=` appends.
- No core, fixture, DSVR format, palette, profile, ledger, evidence-tier, dependency or release-mechanics change is made.
</success_criteria>

<output>
Create `.planning/quick/261210-uym-add-deeper-libretro-black-screen-diagnos/261210-uym-SUMMARY.md` when done.
</output>
