---
phase: 11-installed-consumer-input-and-raw-video-proof
verified: 2026-12-05T14:10:18Z
status: passed
score: 13/13 must-haves verified
covered_files:
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-01-PLAN.md"
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-01-SUMMARY.md"
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-02-PLAN.md"
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-02-SUMMARY.md"
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-03-PLAN.md"
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-03-SUMMARY.md"
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-04-PLAN.md"
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-04-SUMMARY.md"
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-05-PLAN.md"
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-05-SUMMARY.md"
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-06-PLAN.md"
  - ".planning/phases/11-installed-consumer-input-and-raw-video-proof/11-06-SUMMARY.md"
  - "api/duospool.api"
  - "consumer/main.c"
  - "docs/ci-timings.md"
  - "fixtures/manifest/consumer_io.toml"
  - "fixtures/src/consumer_io.checks"
  - "fixtures/src/consumer_io.s"
  - "include/duospool/duospool.h"
  - "scripts/check"
  - "scripts/consumer-proof"
  - "src/api/duospool.c"
  - "src/core/ds_core.h"
  - "src/core/ds_serial.h"
  - "src/core/input_refusals.def"
  - "src/core/io.c"
  - "src/core/run.c"
  - "src/core/serial.c"
  - "src/core/snapshot.c"
  - "src/runner/main.c"
  - "src/text/ds_text.h"
  - "src/text/text.c"
  - "tests/api/CASES"
  - "tests/api/api_test.c"
  - "tests/bench/golden/fake-clock.toml"
  - "tests/bench/workloads.toml"
  - "tests/conformance/cases/digest_region.toml"
  - "tests/conformance/cases/digest_stream_blkt.toml"
  - "tests/conformance/cases/digest_stream_input.toml"
  - "tests/conformance/cases/digest_stream_irq.toml"
  - "tests/conformance/cases/digest_stream_model.toml"
  - "tests/conformance/cases/digest_stream_prefix.toml"
  - "tests/conformance/cases/input_refusal_rows.toml"
  - "tests/conformance/cases/record_input_shown.toml"
  - "tests/conformance/cases/snapshot_equals_digest.toml"
  - "tests/conformance/cases/snapshot_refusal_schedule.toml"
  - "tests/conformance/cases/snapshot_restore_pad.toml"
  - "tests/conformance/digkinds.c"
  - "tests/conformance/golden/accept_256k_zero.record.toml"
  - "tests/conformance/golden/accept_384k_seeded.record.toml"
  - "tests/conformance/inputkinds.c"
  - "tests/conformance/reckinds.c"
  - "tests/conformance/snapkinds.c"
covered_digest: "v4:sha256:f40d3d81ef4d1f88953687df010d786aa553d3d9d1642b6976d0a53a1223818f"
behavior_unverified: 0
overrides_applied: 0
decision_coverage:
  honored: 15
  total: 15
  not_honored: []
human_verification:
  - test: "Review the evidence boundary for hardware accuracy and compatibility claims."
    expected: "Keep the result limited to E0 repeatability and this authored fixture; retain the documented IO/video model assumptions and make no hardware-qualification or broad game-support claim."
    why_human: "This judgment-tier boundary is not decidable from automated source and report checks alone."
    resolution: "Resolved by the owner on 2026-12-05 through the follow-up approval, ‘Unblog us, follow your recommendations.’ Per the user-supplied project AGENTS.md instructions and the approved Phase 11 scope, evidence remains fixture-specific and E0 repeatability only; no hardware-accuracy or broad-compatibility claim is accepted."
  - test: "Review the fixture and package content boundary."
    expected: "Confirm that only the project-owned 0BSD fixture is in the build scratch path and that no commercial content, firmware, private saves, or unapproved third-party payload is part of the package."
    why_human: "This judgment-tier rights boundary is not decidable from automated source and report checks alone."
    resolution: "Resolved by the owner on 2026-12-05 through the follow-up approval, ‘Unblog us, follow your recommendations.’ Per the user-supplied project AGENTS.md instructions and the approved Phase 11 scope, only the project-authored 0BSD fixture is included; no owner or third-party payload is ingested or redistributed."
  - test: "Review the candidate public API/ABI stability boundary."
    expected: "Confirm the installed consumer is a feasibility proof and the candidate API/ABI remains provisional with no compatibility promise."
    why_human: "This judgment-tier policy boundary is not decidable from automated source and report checks alone."
    resolution: "Resolved by the owner on 2026-12-05 through the follow-up approval, ‘Unblog us, follow your recommendations.’ Per the user-supplied project AGENTS.md instructions and the approved Phase 11 scope, the API/ABI remains provisional and carries no stability promise."
---

# Phase 11: Installed Consumer Input and Raw Video Proof Verification Report

**Phase Goal:** A maintainer can use an independent consumer of the installed C package to judge whether provisional post-step input and raw-video calls meet the bounded needs of the authored fixture.
**Verified:** 2026-12-05T14:10:18Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

The implementation and recorded gate output satisfy all five roadmap success criteria and all plan-specific truths. The owner resolved the three judgment-tier boundaries recorded below; no runtime behavior or UAT remains outstanding.

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | A maintainer can build and run the separate C consumer from the relocated install with source/build trees unavailable; fixture provenance is complete; generated ROM bytes stay in scratch; prohibited content is excluded. | ✓ VERIFIED | `scripts/consumer-proof` checks source absence, dependency paths, relocation, and leaks; `consumer/INSTALLED_FILES` constrains the package. `fixtures/manifest/consumer_io.toml` records source, ca65/ld65 recipe, identity/hash, 0BSD, notices, and generated-not-committed terms. `build/gate/consumer-proof.out` records `sources-absent`, `relocation`, and `leak` PASS. `build/gate/fixtures/consumer-io.pce` is ignored under `build/`; it is not tracked. |
| 2 | The consumer can submit ordered logical input after the first step at machine time, observe the guest response, release with zero, and distinguish invalid/late refusal from guest failure while preserving state. | ✓ VERIFIED | `consumer-proof.out`: correct input at returned time 1000005 observes FE and release observes FF; no-input observes FF and wrong-input observes FD, both as `guest_failure`; queue controls report `input.late`, `input.bits`, `input.order`, and `input.queue_full` with equal before/after digest. `src/core/io.c` validates and merges before committing; `src/core/run.c` compacts at accepted run boundaries. |
| 3 | The consumer receives nonempty complete raw-video records before host conversion in caller-owned byte-capacity storage; constrained and invalid storage expose loss/refusal without overruns. | ✓ VERIFIED | `src/api/duospool.c` treats video capacity as bytes, validates extents/overlaps, attaches the private video sink, and returns counters. `src/core/vid.c` emits raw line records to `src/core/obs.c`. `consumer-proof.out` reports 528 records/529408 bytes and the constrained run reports 1 lost record with intact canaries and untouched suffix; invalid buffers return `run.memory_invalid` unchanged. |
| 4 | Invalid/overlapping or undersized video storage preserves the caller outputs and machine; complete-record loss is visible. | ✓ VERIFIED | `build/gate/api-test.txt` records `run_video_sink_bounds PASS` and `run_video_sink_refusals PASS`. The installed consumer independently reports `prefix_equal=1`, `canaries=ok`, `suffix=untouched`, `null_unchanged=1`, `overlap_unchanged=1`, and `digest_equal=1`. |
| 5 | The runner's identity uses the caller's original schedule, and independent tests remain authoritative across queue mutation and canonical layout changes. | ✓ VERIFIED | `src/runner/main.c` passes the accepted input list through `ds_text_run`; `src/text/text.c` validates and hashes those caller-owned fields. `build/gate/results.txt` records `record_input_shown`, `digest_region`, and the independent digest stream cases passing. |
| 6 | Versioned canonical state represents held and pending input, and restores both without loss. | ✓ VERIFIED | `src/core/serial.c` defines serializer version 10 and encodes SCHD held levels plus pending events; `src/core/snapshot.c` validates/decodes the same region. `snapshot_restore_pad` passes with 15,661 assertions in the recorded conformance output. |
| 7 | Invalid held state, reserved bytes, and obsolete snapshots are refused before destination state changes. | ✓ VERIFIED | The snapshot decoder validates held masks, populated ports, reserved bytes, and version before commit. The recorded `snapshot_refusal_schedule`, `snapshot_refusal_coverage`, and hostile snapshot cases pass. |
| 8 | Accepted runs compact consumed events; batch merges preserve strict `(time, port)` order; a refused batch cannot partially mutate state. | ✓ VERIFIED | `src/core/run.c` calls `ds_input_compact`; `src/core/io.c` preflights the ordered merge before the backward commit. `io-queue` and the `input_refusal_rows`/coverage cases pass, with direct guest bytes and matching digests after refusals. |
| 9 | Snapshot restoration preserves active held levels and future events through continued guest execution, while the caller record retains the original schedule after compaction. | ✓ VERIFIED | `snapshot_restore_pad` and `record_input_shown` pass in `build/gate/results.txt`; test expectations are rebuilt separately from the declared input case and the independently read pad state. |
| 10 | The installed consumer consumes more than 1,024 events across runs, observes later input, and separately refuses a full pending queue without state change. | ✓ VERIFIED | `consumer-proof.out` reports 1,024 accepted events, then observed events 1,025 and 1,026; direct bytes are FE, FF, FE. The next full-queue update returns `input.queue_full` with matching before/after digest. |
| 11 | The authored fixture and independent consumer separate correct/no/wrong input outcomes and judge selected raw video fields using expectations authored outside the core, with model assumptions labeled. | ✓ VERIFIED | `fixtures/src/consumer_io.s` derives the literals before examining captured output; `consumer/main.c` selects a complete active-background record using metadata/readiness and compares width 256, x 24, index 15, color 0x0166. `consumer-proof.out` shows the matching result. The wrong-literal control changes expected index to 14 and is rejected with `verdict=wrong_literal`, exit 1, reason `video_literal`. Fixture comments/manifest label LED-IO and LED-VID model assumptions; the verdict is E0 repeatability only. |
| 12 | The local gate requires the installed proof and negative controls, reports the added stage cost, and adds no unmeasured dependency or CI job. | ✓ VERIFIED | `scripts/check` requires all 14 consumer proof markers and at least 13 negative controls including `io-video-bad-literal`. `build/gate/consumer-neg.out` shows 14 passing controls. `docs/ci-timings.md` records 5 s focused consumer-proof/negative stages and 3 s each in the 67-stage full gate; it reports no hosted CI run and no new dependency/cache/job. |
| 13 | The installed API remains a candidate feasibility seam and evidence does not imply stable compatibility, hardware accuracy, or broad game support. | ✓ VERIFIED | `include/duospool/duospool.h`, `consumer/main.c`, and the gate output label the API provisional and all evidence E0. ABI is 3 after the later input addition, with header, API pin, consumer pin, and `abi_version_matches_macro` aligned. Hardware scan/render/timing expectations remain explicitly assumed. |

**Score:** 13/13 truths verified (0 present, behavior-unverified)

### Owner-resolved judgment-tier prohibitions

The owner explicitly accepted the verifier's recommendations. The user-supplied project `AGENTS.md` supplies the governing boundaries, and the follow-up approval resolves these judgment-tier items. The direct code, documentation, and gate evidence remains the basis for checking that implementation conforms to those boundaries.

| Prohibition | Evidence found | Owner resolution |
|---|---|---|
| Keep evidence fixture-specific and E0 repeatability only; make no hardware-accuracy or broad-compatibility claim. | Header, consumer, gate, fixture source, and manifest label E0/fixture-specific results and disclose model assumptions. | Resolved by the owner: no hardware or broad compatibility claim is accepted. |
| Include only the project-authored 0BSD fixture; do not ingest or redistribute owner or third-party payloads. | Manifest names project-owned sources/includes, generated-not-committed terms; generated image is ignored in `build/`; package allowlist and rights/leak controls pass. | Resolved by the owner: only the authored 0BSD fixture is included; no owner/third-party payload is ingested or redistributed. |
| Keep the API/ABI provisional with no stability promise. | Header explicitly states provisional/no stability promise; Decision 0003 keeps the API unfrozen; exact ABI checks establish only version agreement. | Resolved by the owner: no API/ABI stability promise is made. |

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `include/duospool/duospool.h` | Provisional video and post-step input API | ✓ VERIFIED | Substantive declarations, capacity units, refusal contract, and explicit no-stability/E0 boundary. |
| `src/api/duospool.c` | Validate and adapt public sinks/input | ✓ VERIFIED | Kind-specific byte extent, bounds/overlap checks, public-to-private sink mapping, and returned counters. |
| `scripts/consumer-proof` | Relocated proof and negative controls | ✓ VERIFIED | Checks absence/relocation, guest outcomes, raw-video records, queue/capacity limits, and exact negative controls. |
| `api/duospool.api` | Exact public API pin | ✓ VERIFIED | Version/pin agrees with header and installed consumer; API version advanced to 3 when input was added. |
| `src/text/ds_text.h` | Caller-owned schedule provenance | ✓ VERIFIED | Run context stores the original event pointer/count separately from machine state. |
| `src/core/serial.c` | Version 10 SCHD encoding | ✓ VERIFIED | Explicit field-wise held/pending serialization. |
| `src/core/snapshot.c` | Validate-then-commit restore | ✓ VERIFIED | Checks held and pending values before modifying the destination machine. |
| `tests/conformance/snapkinds.c` | Independent restore/refusal cases | ✓ VERIFIED | Includes held-plus-future-event restore and malformed snapshot controls. |
| `src/core/io.c` | Bounded ordered input queue | ✓ VERIFIED | Refusal preflight, strict key ordering, and consumed-event compaction. |
| `src/core/run.c` | Compaction on accepted return | ✓ VERIFIED | Compacts after completed run boundaries, including no-step accepted runs. |
| `tests/conformance/reckinds.c` | Original schedule identity after compaction | ✓ VERIFIED | Passes caller schedule to text record and checks identity after actual pending-count reduction. |
| `fixtures/manifest/consumer_io.toml` | Source, recipe, identity, license, terms | ✓ VERIFIED | Records all requested fields, disclaims hardware/broad compatibility, and keeps generated ROM uncommitted. |
| `consumer/main.c` | Independent installed-package checks | ✓ VERIFIED | Includes only public header and C library; uses bounded byte parsing and separate guest/harness verdicts. |
| `scripts/check` | Required gate markers and negative controls | ✓ VERIFIED | Requires 14 proof steps and 14 observed negative controls, including the wrong-literal control. |
| `docs/ci-timings.md` | Measured local stage cost | ✓ VERIFIED | Reports before/after and full-gate timings with host/load limits and no hosted-CI claim. |

### Key Link Verification

The installed `verify.key-links` heuristic reported some false negatives because these links cross C APIs or data contracts rather than textual include names. Manual tracing and execution evidence resolve them as wired.

| From | To | Via | Status | Details |
|---|---|---|---|---|
| `src/api/duospool.c` | `src/core/obs.c` | `duospool_run` → `ds_run` → video observer | ✓ WIRED | API sets `creq.vid`; `ds_run` validates/opens the video sink; `src/core/vid.c` emits records through `ds_obs_vid`. |
| `scripts/consumer-proof` | `consumer/main.c` | Relocated `--video` / `--io-proof` calls | ✓ WIRED | Script builds against moved prefix and requires each named output and exit status. |
| `src/runner/main.c` | `src/text/text.c` | `ds_text_run` with original schedule | ✓ WIRED | `finish_identity` passes original parsed events/count; formatter reads those caller fields. |
| `src/core/serial.c` | `src/core/snapshot.c` | Version 10 SCHD layout | ✓ WIRED | Shared version/tag/schema contract; decoder validates same pending and held bytes before restore commit. |
| `src/core/run.c` | `src/core/io.c` | `ds_input_compact` at return boundary | ✓ WIRED | Direct call is present after accepted runs; conformance and installed consumer observe the result. |
| `src/core/io.c` | `src/core/snapshot.c` | Canonical held levels and ordered pending slots | ✓ WIRED | Both operate on `ds_instance` fields; serial/snapshot tests exercise round-trip and refusal. |
| `tests/conformance/snapkinds.c` | `src/core/snapshot.c` | Held/future restore continuation | ✓ WIRED | Test invokes snapshot/restore and checks guest reads and pending event survival. |
| `scripts/fixture-build` | `fixtures/src/consumer_io.s` | Wildcard authored source discovery | ✓ WIRED | The build loops over every `fixtures/src/*.s`; gate output includes the authored image in the built inventory. |
| `scripts/check` | `scripts/consumer-proof` | `consumer-proof` and `consumer-negatives` stages | ✓ WIRED | Both stages invoke the proof script and fail closed on missing markers. |

### Data-flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|---|---|---|---|---|
| `consumer/main.c` | DSVR bytes and counters | `duospool_run` caller buffer → API adapter → core observer → raw video line producer | Yes; record bytes and counters are written from rendered line records; consumer walks only complete bounded records. | ✓ FLOWING |
| `consumer/main.c` | Guest pad byte at `$2410` | Fixture's guest read loop → machine RAM → `duospool_peek_ram` | Yes; installed run reports the direct guest byte and actual machine-time bounds. | ✓ FLOWING |
| `consumer/main.c` | Scheduled logical input | Consumer event → `duospool_input_push` → core pending/held state → guest pad read | Yes; correct, no-input, wrong-input, release, and late/refusal outputs are directly observed. | ✓ FLOWING |

### Behavioral Spot-Checks

The existing wave-level `sh scripts/check` was reported PASS by the orchestrator and its generated output files remain in `build/gate/`. I inspected those direct outputs instead of rerunning the full or focused gate, as requested. These are local repeatability checks, not hardware or game compatibility oracles.

| Behavior | Command / evidence | Result | Status |
|---|---|---|---|
| Correct input and zero-mask release | Existing `consumer-proof` stage; `build/gate/consumer-proof.out` | At returned time 1000005, guest reads FE; a zero-mask event is accepted and later reads FF. | ✓ PASS |
| No-input and wrong-input controls | Same output | No-input reads FF and wrong input reads FD; both fail the same FE guest judge as `guest_failure`, not harness/API refusal. | ✓ PASS |
| Raw video framing and authored fields | Same output | 528 complete records, 529408 bytes; active x=24, width=256, index=15, color=0x0166; distinct video verdict is `ok`. | ✓ PASS |
| Queue reuse and atomic refusals | Same output | Events 1025/1026 are observed; late/bits/order/full refusals are named; refusal digests match. | ✓ PASS |
| Constrained and invalid video storage | Same output | One whole record lost; canaries and suffix intact; null/overlap refusals preserve outputs and digest. | ✓ PASS |
| Wrong raw-video literal negative control | `build/gate/consumer-neg.out` | Expected index 14 against actual 15 produces `wrong_literal`, exit 1, `video_literal`. | ✓ PASS |
| Public video bounds/refusals | `build/gate/api-test.txt` | `run_video_sink_bounds` and `run_video_sink_refusals` both pass; API suite total 30. | ✓ PASS |
| Snapshot restore and schedule identity | `build/gate/results.txt` | `snapshot_restore_pad`, `snapshot_refusal_schedule`, and `record_input_shown` pass. | ✓ PASS |

### Probe Execution

No phase-declared or conventional `probe-*.sh` files were found. The phase's runnable proof is the required `sh scripts/check` consumer stage recorded above.

| Probe | Command | Result | Status |
|---|---|---|---|
| None discovered | N/A | No probe path to execute | N/A |

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|---|---|---|---|---|
| PKG-01 | 11-01, 11-06 | Separate C consumer uses relocated installed package with source/build absent. | ✓ SATISFIED | `consumer-proof.out`: sources absent, relocation, dependency/leak checks pass. |
| INPUT-01 | 11-02 through 11-06 | Post-step logical input at explicit machine time yields independently judged guest response. | ✓ SATISFIED | FE correct response, FF/FD controls, queue and compaction cases pass. |
| INPUT-02 | 11-02 through 11-06 | Zero mask releases; invalid/late refusal is distinct and leaves state unchanged. | ✓ SATISFIED | Release observes FF; named input refusals and equal digests; API refusal cases pass. |
| VIDEO-01 | 11-01, 11-06 | Raw video through bounded caller storage with byte capacity and visible loss/refusal. | ✓ SATISFIED | Nonempty DSVR output, counters, full-record loss, canaries, suffix, and invalid-storage checks pass. |
| EVID-01 | 11-06 | Correct/no/wrong input and selected raw-video fields use expectations outside core. | ✓ SATISFIED | Fixture source/check literals, independent consumer, and wrong-literal negative control. Model assumptions remain explicit. |
| EVID-02 | 11-02 through 11-06 | Reproducible bounds, fresh state, release, capacity/loss/refusal use direct observations. | ✓ SATISFIED | Consumer prints returned times, guest bytes, counters, reason names, and no-mutation digests. Hashes are used only for repeatability/state preservation. |
| RIGHTS-01 | 11-06 | Provenance/rights documented; generated ROM only in scratch; prohibited content excluded. | ✓ SATISFIED | 0BSD manifest, ignored scratch artifact, package allowlist, and rights/leak controls. Judgment-tier prohibition remains flagged as above. |
| GATE-01 | 11-06 | Local gate requires proof/negative controls and reports stage cost; no unjustified dependency/job. | ✓ SATISFIED | 14 proof markers, 14 negative controls, timing record; no dependency/CI job change in phase diff. |

**Orphaned requirements:** None. All eight Phase 11 requirements appear in the plans and have evidence above.

### Test Quality Audit

| Test File | Linked Requirement | Active | Skipped | Circular | Assertion Level | Verdict |
|---|---|---|---|---|---|---|
| `tests/api/api_test.c` / `tests/api/CASES` | VIDEO-01, INPUT-02 | Yes | 0 found | No | Value and behavioral | PASS; both new video cases and input refusal state checks pass. |
| `tests/conformance/inputkinds.c` | INPUT-01, INPUT-02 | Yes | 0 found | No | Behavioral/value | PASS; refusal rows and input coverage pass. |
| `tests/conformance/snapkinds.c` | INPUT-01, INPUT-02, EVID-02 | Yes | 0 found | No | Behavioral/value | PASS; held/pending restore, refusal, and guest reads are asserted. |
| `tests/conformance/reckinds.c` | INPUT-02, EVID-02 | Yes | 0 found | No | Value | PASS; caller-schedule count/hash are computed from the case input and checked after compaction. |
| `scripts/consumer-proof` | PKG-01, INPUT-01, INPUT-02, VIDEO-01, EVID-01 | Yes | 0 found | No | End-to-end/value | PASS; moved-prefix inputs/video and fail-closed negative controls produce direct values. |

No disabled requirement-linked tests were found. The test writer calls only write actual record/snapshot evidence files; expected case literals remain separately authored, so no circular oracle was found. No quantity criterion was unmet.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---:|---|---|---|
| None | — | No unresolved debt marker, placeholder implementation, console-only path, or hollow dynamic output found. | — | The `mktemp.XXXXXX` scratch-name template and normal `return NULL` error/look-up paths are not stubs or debt markers. |

### Decision Coverage

All trackable CONTEXT.md decisions are honored by shipped artifacts. **15/15 honored; none not honored.** The installed decision-coverage query returned `blocking: false` and no missing decisions.

### Owner-Resolved Judgment Checks

No manual guest-flow or UI UAT is outstanding. These owner decisions are also recorded as `resolution:` values on the corresponding `human_verification` entries in frontmatter, using the installed GSD parser's supported resolution field.

#### 1. Hardware and compatibility claim boundary

**Test:** Review the evidence labels and any claims derived from the fixture or matching hashes.
**Expected:** Evidence remains E0 and fixture-specific; model assumptions stay open; no hardware-qualification or broad game-support claim is made.
**Resolution:** The owner accepted the verifier's recommendation. Under project `AGENTS.md`, the evidence is E0 repeatability for this fixture only; it does not establish hardware accuracy or broad compatibility.

#### 2. Fixture and package content boundary

**Test:** Review the fixture manifest, generated artifact location, package file allowlist, and rights/leak controls.
**Expected:** Only the project-authored 0BSD fixture is generated in build scratch, and no commercial content, firmware, private saves, or unapproved third-party payload is packaged or persisted.
**Resolution:** The owner accepted the verifier's recommendation. Only the project-authored 0BSD fixture is included; no owner or third-party payload is ingested or redistributed.

#### 3. API/ABI stability boundary

**Test:** Review the public header, API pin, installed consumer, and Decision 0003.
**Expected:** This remains a provisional consumer feasibility proof; no API/ABI compatibility promise is inferred.
**Resolution:** The owner accepted the verifier's recommendation. The API/ABI remains provisional and no stability promise is made.

### Gaps Summary

No implementation or requirement gap was found. The installed consumer is wired to real core input and video paths, the positive and negative controls produce the expected direct observations, and the full local gate result is recorded as passing. The owner-resolved boundaries preserve the limits of that evidence: no broad emulator compatibility or hardware-accuracy conclusion, no owner/third-party payload, and no API/ABI stability promise.

---

_Verified: 2026-12-05T14:10:18Z_  
_Verifier: the agent (gsd-verifier)_
