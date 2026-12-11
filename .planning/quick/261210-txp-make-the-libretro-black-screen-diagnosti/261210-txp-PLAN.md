---
quick_id: 261210-txp
phase: 261210-txp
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
    - "A frontend set to the Error log level still receives the failed-run and black-screen one-shot lines, because both are now logged at RETRO_LOG_ERROR instead of RETRO_LOG_WARN."
    - "The first completed run after load/reset logs exactly one line whose text begins `duospool: first frame`, carrying nonblack, the run's video record count and byte count and machine time; it is logged at RETRO_LOG_ERROR when nonblack is 0 and RETRO_LOG_INFO otherwise."
    - "At the 60th completed run the adapter logs exactly one `duospool: frame 60` status line carrying frame, nonblack, max_nonblack, the run's video record count and byte count, machine time, run status, reason and video=present|absent; it is RETRO_LOG_ERROR when the current nonblack is 0 or max_nonblack is 0, and RETRO_LOG_INFO otherwise."
    - "The adapter logs a skipped or malformed video record once each at RETRO_LOG_ERROR, naming the record fields, so a black frame caused by the adapter rejecting guest records is diagnosable."
    - "The headless harness requires the first-frame line after its first three neutral frames and prints `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1` exactly once, and scripts/libretro-check requires that exact line."
    - "Every existing diagnostic and marker is preserved (boot refusal, boot-frame run refusal, early load refusals, LIBRETRO_DIAGNOSTIC, LIBRETRO_COLOUR, LIBRETRO_FRAME_MIN, cycle digests), and no log line carries a file path, the repository root, HOME or TMPDIR."
  artifacts:
    - hosts/libretro/libretro.c
    - hosts/libretro/libretro_harness.c
    - scripts/libretro-check
  key_links:
    - "libretro.c logs through ds_log, which is set from RETRO_ENVIRONMENT_GET_LOG_INTERFACE; libretro_harness.c env_cb must keep filling cb->log with harness_log, or the first-frame flag never sets and the harness assertion fails."
    - "libretro_harness.c prints `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1` and scripts/libretro-check required_lines must contain that exact line, or stage_libretro fails."
    - "The first-frame log must fire at g.frames_run == 1 after the increment in retro_run and be seen within check_input's first three neutral frames, or the harness assertion fails."
---

<objective>
Make the libretro black-screen and failed-run diagnostics impossible for a frontend log-level filter to suppress, and make them name the actual video state. The v1.5-preview.2 Deck retest showed Bonk's Adventure presenting an all-black frame with neither `duospool: black screen` nor `duospool: run failed` in the RetroArch log, because both were RETRO_LOG_WARN while the visible Dead Moon refusal was RETRO_LOG_ERROR. Raise those to ERROR, add a first-frame and a frame-60 status line, log adapter-rejected video records once each, and assert the first-frame line in the headless harness and gate.

Purpose: a silent black screen must always leave a log line that survives an Error log level and states the real video state (nonblack/max_nonblack, record count and bytes, machine time, status, reason, video presence). This is a host-boundary diagnostics change only.

Output: adapter diagnostics in hosts/libretro/libretro.c, a harness first-frame assertion in hosts/libretro/libretro_harness.c, and a new required marker in scripts/libretro-check. No core, fixture, DSVR format, palette, profile, ledger or evidence-tier change.

Context note (not in scope here): the separate 512 KiB (Final Soldier, Dragon Saber, Download, Coryoon, Cadash, Bonk's Revenge, Dead Moon) and 128 KiB (Blodia, Boxyboy) size-class refusals are the next compatibility milestone candidate; this quick task does not add size classes.
</objective>

<execution_context>
@~/.claude/gsd-core/workflows/execute-plan.md
@~/.claude/gsd-core/templates/summary.md
</execution_context>

<context>
@.claude/CLAUDE.md
@.planning/STATE.md

Grounding facts (read from the current tree):
- hosts/libretro/libretro.c already has struct ds_libretro_state fields frames_run, max_nonblack, black_warned, run_fail_warned; retro_run increments frames_run at the end and currently logs the black-screen line at RETRO_LOG_WARN after frames_run >= 60 && max_nonblack == 0, and the failed-run line at RETRO_LOG_WARN on a run that is not DUOSPOOL_OK / DUOSPOOL_RUN_UNTIL.
- The video sink is sinks[0] (kind DUOSPOOL_SINK_VIDEO). After a run, sinks[0].count is the run's stored video record count and sinks[0].bytes is its stored byte count (src/api/duospool.c writes count from the header count and bytes from the header bytes).
- ds_present_record already returns early for active_k == 0xFFFF or active_k >= DS_LIBRETRO_HEIGHT, and for a payload bounds failure (64 + raw_w*4 > length); retro_run already sets video_ok = 0 and breaks when ds_record_valid fails.
- The harness env_cb already fills struct retro_log_callback with harness_log, and harness_log keeps the last formatted line in h_last_log and prints it to stderr. check_input loads, runs three neutral frames, holds B, releases, then checks colours and per-button masks.
- Existing markers to preserve unchanged: LIBRETRO_DIAGNOSTIC, LIBRETRO_COLOUR, LIBRETRO_FRAME_MIN, LIBRETRO_INPUT, LIBRETRO_INPUT_CONTRADICTORY, LIBRETRO_REFUSAL, the cycle digests and the boot/boot-frame/early-load refusal lines.

Do not touch: src/core, fixtures/src, fixtures/manifest, the fixture hashes, profiles, ledger, evidence tiers, CMake presets, dependencies, or the release script's build/publish mechanics.
</context>

<tasks>

<task type="auto">
  <name>Task 1: Make the libretro diagnostics unsuppressable and name the video state</name>
  <files>hosts/libretro/libretro.c</files>
  <action>
Edit hosts/libretro/libretro.c only. Log only status names, numeric status, record fields, sizes, frame index and machine time; never log a file path, the repository root, HOME or TMPDIR (the gate greps build/gate/libretro.out for them).

1. Extend struct ds_libretro_state with five one-shot flags, alongside the existing black_warned and run_fail_warned: first_frame_logged, frame60_logged, skip_active_k_logged, skip_bounds_logged, malformed_record_logged (all int). In both retro_reset and retro_load_game, in the same block that sets frames_run = 0, max_nonblack = 0, black_warned = 0, run_fail_warned = 0, also set the five new flags to 0.

2. Raise the two existing one-shot levels. Change the failed-run ds_logf call in retro_run from RETRO_LOG_WARN to RETRO_LOG_ERROR, keeping its text `duospool: run failed status=%u (%s) reason=%u frame=%llu time=%llu`. Change the black-screen ds_logf call from RETRO_LOG_WARN to RETRO_LOG_ERROR, keeping its text `duospool: black screen frame=%llu time=%llu nonblack=0 status=%u reason=%u video=%s` and its existing frames_run >= 60 && max_nonblack == 0 guard and black_warned flag.

3. First-frame status. Immediately after the `g.frames_run++;` line, add: if !g.first_frame_logged and g.frames_run == 1u, log once and set the flag. Choose the level RETRO_LOG_ERROR when nonblack == 0u, else RETRO_LOG_INFO. Use the format `duospool: first frame frame=%llu nonblack=%u records=%u bytes=%llu time=%llu status=%u reason=%u video=%s` with arguments g.frame_index, nonblack, (unsigned)sinks[0].count, (unsigned long long)sinks[0].bytes, (unsigned long long)g.machine_time, (unsigned)status, (unsigned)result.reason, and ds_video != NULL ? "present" : "absent". The prefix must be exactly `duospool: first frame`.

4. Frame-60 status. Also immediately after the increment, add: if !g.frame60_logged and g.frames_run == 60u, log once and set the flag. Choose RETRO_LOG_ERROR when nonblack == 0u || g.max_nonblack == 0u, else RETRO_LOG_INFO. Use the format `duospool: frame 60 frame=%llu nonblack=%u max_nonblack=%u records=%u bytes=%llu time=%llu status=%u reason=%u video=%s` with arguments g.frame_index, nonblack, g.max_nonblack, (unsigned)sinks[0].count, (unsigned long long)sinks[0].bytes, (unsigned long long)g.machine_time, (unsigned)status, (unsigned)result.reason, and the same video token. This is a distinct line from the black-screen alarm; keep both.

5. Log adapter-rejected video records once each at RETRO_LOG_ERROR. In ds_present_record, in the existing active_k == 0xFFFF || active_k >= DS_LIBRETRO_HEIGHT branch, before returning log once (guarded by skip_active_k_logged) `duospool: video record skipped reason=active_k active_k=%u active_w=%u record_bytes=%u` with (unsigned)active_k, (unsigned)raw_w, (unsigned)ds_u16(record + 16u), then set the flag. In the payload bounds branch, extend the guard to `raw_w == 0u || ((size_t)DS_LIBRETRO_VIDEO_HEADER + (size_t)raw_w * 4u > length)` and, before returning, log once (guarded by skip_bounds_logged) `duospool: video record skipped reason=bounds active_k=%u active_w=%u record_bytes=%u` with (unsigned)active_k, (unsigned)raw_w, (unsigned)ds_u16(record + 16u), then set the flag. In retro_run's video loop, in the `if (!ds_record_valid(record, sinks[0].bytes - offset))` branch, before setting video_ok = 0 and breaking, log once (guarded by malformed_record_logged) `duospool: video record malformed offset=%llu record_bytes=%u sink_bytes=%llu` with (unsigned long long)offset, (unsigned)ds_u16(record + 16u), (unsigned long long)sinks[0].bytes, then set the flag. The loop condition guarantees at least DS_LIBRETRO_VIDEO_HEADER bytes remain, so record + 16 is in bounds.

6. Keep every existing diagnostic and marker byte-for-byte except the two level changes. Do not add, remove or reorder any marker.
  </action>
  <verify>
    <automated>sh scripts/check --stage libretro</automated>
  </verify>
  <done>The adapter builds and the libretro stage exits 0; the failed-run and black-screen lines are RETRO_LOG_ERROR; the first-frame line fires once per load/reset at frames_run == 1 with the `duospool: first frame` prefix and ERROR level when nonblack is 0; the frame-60 line fires once at frames_run == 60 with nonblack, max_nonblack, records, bytes, time, status, reason and video; skipped/malformed record lines fire once each at ERROR; every existing marker is still present and unique.</done>
</task>

<task type="auto">
  <name>Task 2: Assert the first-frame diagnostic in the harness and gate checker</name>
  <files>hosts/libretro/libretro_harness.c, scripts/libretro-check</files>
  <action>
Edit hosts/libretro/libretro_harness.c and scripts/libretro-check.

1. In struct harness (hosts/libretro/libretro_harness.c), add an int first_frame_logged field.

2. In harness_log, after the formatted line is written to buffer, set h.first_frame_logged = 1 when strstr(buffer, "duospool: first frame") != NULL. Keep the existing h_last_log copy and stderr print unchanged.

3. In check_input, set h.first_frame_logged = 0 immediately before api->load_game(game). Immediately after the first three-frame neutral loop (the first `for (i = 0u; i < 3u; i++) harness_run(api);` that runs after load), require h.first_frame_logged: when set, print exactly `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1`; when not set, print `LIBRETRO_RESULT FAIL reason=first_frame_log\n`, call api->unload_game(), set h.quiet = 0 and return 1 (mirror the existing failure paths). Leave the rest of check_input, including the colour and per-button checks and the existing LIBRETRO_INPUT/LIBRETRO_COLOUR markers, unchanged.

4. In scripts/libretro-check, add the exact line `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1` to required_lines (so it must appear exactly once) and echo the same line in sample(). Do not change the existing `LIBRETRO_DIAGNOSTIC ok boot_refusal=load.size_unsupported size=524288` required line, the unique_markers list, or any other check.
  </action>
  <verify>
    <automated>sh scripts/check --stage libretro</automated>
  </verify>
  <done>The harness sets the first-frame flag from the adapter log, fails with reason=first_frame_log when the line is absent, and prints `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1` exactly once; scripts/libretro-check requires that exact line and emits it in --sample; the libretro stage exits 0.</done>
</task>

<task type="auto">
  <name>Task 3: Run the libretro stage and the full fail-closed gate, then report</name>
  <files>scripts/check</files>
  <action>
Verification only; do not modify any file. From the checkout root run `sh scripts/check --stage libretro`, then run the full gate with no stage filter as `sh scripts/check`. Report the exit status of each and, on any failure, the failing stage and its output. Do not cut the v1.5-preview.3 release in this task; the orchestrator cuts it after the docs commit.
  </action>
  <verify>
    <automated>sh scripts/check --stage libretro && sh scripts/check</automated>
  </verify>
  <done>`sh scripts/check --stage libretro` exits 0 and `sh scripts/check` exits 0 with every stage green, including libretro, with LIBRETRO_DIAGNOSTIC_FRAME required exactly once and no path leak in build/gate/libretro.out.</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| adapter -> frontend log | Diagnostic text leaves the core through the frontend log callback; it must not carry private paths or content. |
| guest DSVR records -> adapter | Untrusted guest video records are validated before use; the new lines only describe rejected records, never read past the sink. |
| harness log callback -> adapter | The harness supplies the log callback; the adapter guards ds_log for NULL at every call site. |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-TXP-01 | Information Disclosure | first-frame, frame-60 and record-skip log lines | medium | mitigate | Log only status names, numeric status, record fields, sizes, frame index and machine time; stage_libretro greps build/gate/libretro.out for the repo root, scratch HOME and TMPDIR and fails on a hit. |
| T-TXP-02 | Tampering | harness log callback wiring | medium | mitigate | env_cb keeps filling cb->log with harness_log and the adapter keeps a NULL guard around ds_log, so a frontend without the interface cannot crash. |
| T-TXP-03 | Denial of Service | ds_present_record bounds branch | low | accept | The existing ds_record_valid and the 64-byte-remaining loop guard already bound every read; this task only adds a one-shot log on the same branch. |
| T-TXP-SC | Tampering | package-manager installs | low | accept | No dependency, package or preset change in this plan. |
</threat_model>

<verification>
- Task 1: sh scripts/check --stage libretro exits 0; the combined log carries the ERROR-level failed-run and black-screen lines when they fire, one `duospool: first frame` line per load/reset and one `duospool: frame 60` line at the 60th run, with no path leak.
- Task 2: sh scripts/check --stage libretro exits 0; the log carries `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1` exactly once and the existing `LIBRETRO_DIAGNOSTIC` line once.
- Task 3: sh scripts/check exits 0 across every stage.
</verification>

<success_criteria>
- A frontend at the Error log level can no longer suppress the black-screen or failed-run diagnostic.
- The first-frame and frame-60 lines state nonblack/max_nonblack, record count and bytes, machine time, status, reason and video presence, so a black frame is diagnosable.
- Adapter-rejected video records are named once each at ERROR.
- The harness and gate assert the first-frame line, and the full gate passes.
- No core, fixture, DSVR format, palette, profile, ledger or evidence-tier change is made.
</success_criteria>

<output>
Create `.planning/quick/261210-txp-make-the-libretro-black-screen-diagnosti/261210-txp-SUMMARY.md` when done.
</output>
