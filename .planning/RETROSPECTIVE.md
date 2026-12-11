# Retrospective

## Milestone: v1 — First Vertical Slice

**Shipped:** 2026-12-01 (locally; not pushed)
**Phases:** 8 (incl. 04.1 and 05.1) | **Plans:** 114

### What Was Built
A deterministic C11 PC Engine/TG-16 core for one named HuCard profile (`pce-hucard-2btn` r1): HuCard loader with typed refusals, HuC6280 CPU/bus/timer/IRQ/pad, VCE/VDC raw video with sprites, PSG raw audio with LFO, a headless runner with per-observation artifacts and `--verify`, an installed-package consumer proof, staged fuzz and bench workflows, and a fail-closed gate (`scripts/check`, 413 results, 33 controls, 228 selftest mutations).

### What Worked
- Pre-registered protocol and fail-closed gates; every checker has a must-fail control.
- Splitting oversized phases (4 → 4.1, 5 → 5.1) at explicit cuts.
- Re-verifying earlier phases after a late phase changed shared files.

### What Was Inefficient
- 114 plans for 8 phases; Phase 2 and 3 plan counts (22, 38) were high.
- Earlier phase verifications went stale when Phase 6 touched shared scripts, needing a re-verify pass.
- No hosted CI run since Phase 5.1; the push is gated on the owner.

### Patterns Established
- Evidence tier named on every claim; matching hashes are labelled repeatability only.
- Single source tables (`outcomes.def`, `refusals.def`) synced by gate stages.

### Key Lessons
- Push and observe CI earlier than the end of the milestone; 7 Phase 6 stages have never run on a hosted runner.
- Make stage inventory fail closed so a deleted `run_stage` line cannot pass.

### Cost Observations
- Model mix and session counts were not recorded.

## Milestone: v1.2 — Owner-first Host Workflow Discovery

**Shipped:** 2026-12-04 (locally; not pushed)
**Phases:** 1 | **Plans:** 1 | **Tasks:** 1

### What Was Built
A source-linked local HuCard play scenario, host/core responsibility map, current installed-consumer gap analysis, and acceptance evidence handoff for `pce-hucard-2btn@r1`. The recommendation is native macOS for a later consumer; no host, API, package, CI workflow, or content session was implemented.

### What Worked
- The source and code review distinguished existing installed-consumer evidence from operations the current API cannot expose.
- Semantic verification, review, integration checking, and milestone audit gave useful evidence for this documentation-only phase without human UAT.
- Rights boundaries and owner-only acceptance prerequisites stayed explicit.

### What Was Inefficient
- Review found a proof-order gap: a consumer cannot verify live input or raw video through an API that exposes neither. The handoff needed a correction pass to make the minimal interface candidate part of a separately approved feasibility proof.
- Quick-task folders have no milestone provenance, so they could not be safely grouped into this archive; they remain separate.

### Patterns Established
- When a required consumer operation is absent from the current API, include the smallest candidate interface as provisional proof material, then gather installed-consumer evidence before any stable API/ABI decision.
- Record semantic verification separately from conventional behavior-test coverage; the latter remains partial for this docs-only phase.

### Key Lessons
- A documented host direction is planning input, not implementation approval.
- Exact content identity, provenance, owner declarations, input action, expected response, and time bound remain prerequisites for any owner-content acceptance.
- Keep hashes as identifiers or repeatability evidence unless an independent oracle supports the correctness claim.

### Cost Observations
- The full local `sh scripts/check` gate passed before the archive checkpoint. No hosted CI run or push occurred.
- Model mix, session count, and token cost were not recorded, so no cost breakdown is available.

## Milestone: v1.3 — Installed Consumer Input and Raw Video Feasibility

**Completed:** 2026-12-05 (local; no hosted CI run or push)
**Phases:** 1 | **Plans:** 6 | **Tasks:** 13

### What Was Built
A relocated installed C consumer now exercises provisional timestamped input and bounded raw video using the project-authored 0BSD fixture. Correct, absent, wrong, and released input have distinct guest outcomes; queue refusals, snapshot continuation, caller schedule identity, and selected raw-video fields are covered. Verification, Nyquist validation, the integration audit, and the full local gate passed.

### What Worked
- The independent installed consumer kept package evidence separate from runner-private code paths and proved source/build relocation.
- Direct guest observations and negative controls supported the fixture-specific claim without treating matching hashes as a correctness oracle.
- Focused consumer stages gave quick feedback: 5 seconds each in isolation and 3 seconds each inside the full gate because the existing install was reused.
- The gate timing record showed no distinct failure class that would justify another dependency or recurring CI job.

### What Was Inefficient
- The verifier initially surfaced three human-needed judgment items even though the project already specified fixture-only evidence, the 0BSD-only content boundary, and provisional API/ABI status. The owner resolved them; apply these standing decisions automatically in future verification.
- The milestone state writer emitted an em-dash plan placeholder that failed the local rights-tree check on this Mac. Replacing that placeholder with an ASCII hyphen restored the check; use the ASCII placeholder after future milestone switches unless the checker is corrected.
- The full gate took about 505 seconds wall-clock. Keep using focused stages for iteration, then run the full gate before each commit as required.

### Patterns Established
- A minimal provisional interface is evaluated through an installed consumer before any stable API/ABI policy is considered.
- Keep fixture outcomes, guest machine time, raw output, host presentation, and hardware claims separate.
- Use focused checks for feedback, retain one full gate before each commit, and record stage measurements before changing CI or dependencies.

### Key Lessons
- Fixture success proves only the named fixture behavior; it does not establish broad game compatibility, hardware timing, or host needs.
- A real macOS host must exercise transient file selection and lifecycle behavior to advance the owner's local-play workflow; a fixture-only window is insufficient.
- Keep owner-game acceptance behind an explicit gate for image identity, provenance, declarations, action, response, and machine-time bounds.

### Cost Observations
- Full local gate: 67 stages, 504 summed stage seconds, 505 seconds wall-clock on the warm shared Darwin arm64 host.
- Conformance (80 s), sanitizers (203 s), and determinism (82 s) account for 365 summed stage seconds; no hosted-CI timing exists for v1.3.
- Model mix, session count, and token cost were not recorded.

## Milestone: v1.4 — Native macOS Local Play

**Completed:** 2026-12-09 (local; no hosted CI run or push)
**Phases:** 1 | **Plans:** 5 | **Tasks:** 9

### What Was Built
A separate Objective-C/AppKit host that builds and runs through the relocated installed C package with source and build trees absent. It opens a native one-file panel, boots a fresh machine read-only, delivers bounded keyboard input with zero-mask focus-loss release, validates and presents complete DSVR frames, routes raw PCM through a bounded lock-free ring to an `AVAudioSourceNode`, and resets/quits with full resource teardown. A fail-closed `native-host` gate, negative controls, a mutation selftest, and a non-proof production-build stage exercise it using only the project-authored 0BSD fixture.

### What Worked
- The relocated installed-package build kept the host honest: it links only through `pkg-config duospool`, with source/build trees removed.
- Distinct `NATIVE_*` markers kept guest outcome, machine time, raw video, raw audio, host presentation, and device callback as separate observations.
- Whole-batch DSVR validation before complete-frame-only publication made malformed/truncated/lost-input refusal a structural property, not a best-effort check.
- Focused native stages gave fast feedback (production build 6 s, negatives 1 s) while the full `native-host` stage (123 s) carried the integrated evidence.
- The integration checker traced all seven E2E stages through production code and found no blocker.

### What Was Inefficient
- The milestone audit was not run before the first close attempt; the owner chose to run it first, which added a full audit cycle at the end.
- `native-host` `lifecycle_device_callback` asserts the first audio callback in the same snapshot as an already-published frame; a fast boot flaked once (`callbacks=0`) before a re-run passed.
- The rendered system `NSOpenPanel` is not controllable by XCUIAutomation on this host, so one must-have truth stayed unverified; it was owner-waived as a labelled platform limitation (`WINDOWS.md` #6).
- `12-VERIFICATION.md` shipped with a `status: passed` frontmatter contradicting its `**Status:** human_needed` body (both in `dbaa09d`).
- Code-review info items IN-01..IN-05 remain open (dead fields, partial-init atomics, >2-buffer channel gap, non-atomic observation write, hardcoded `cases=10`).

### Patterns Established
- Keep raw guest observations and host presentation separate in the evidence stream; do not collapse them into one "it drew" marker.
- Validate a whole batch of DSVR records before publishing any frame; publish only complete frames.
- Keep the audio render callback a pure lock-free copy/silence leaf, with a whitelist that rejects blocking, allocation, file access, and emulator stepping.
- Exercise the production app-side picker seam in the gate even when the rendered system panel cannot be automated.

### Key Lessons
- XCUIAutomation cannot drive the system `NSOpenPanel` descendants on this host; panel-level coverage needs a different automation route, and the app-seam proof mode should be run by the gate rather than left opt-in.
- Gate assertions that span two asynchronous subsystems (video publication vs first audio callback) must wait on separate predicates or be classified as a harness error, not a nondeterministic pass/fail.
- Keep verification frontmatter `status` consistent with the body verdict so tooling and readers agree.
- Run `/gsd-audit-milestone` before `/gsd-complete-milestone`, not as a recovery step.

### Cost Observations
- Measured native stages: `native-production-build` 6 s, `native-host` 123 s (second run), `native-host-negatives` 1 s; the full `sh scripts/check` was not re-run in the final verification because only `UITests.m` changed.
- Model mix, session count, and token cost were not recorded.

## Milestone: v1.5 — Host Integration Breadth

**Shipped:** 2026-12-10
**Phases:** 4 | **Plans:** 15

### What Was Built
- Adapter-ready hygiene: the v1.4 gate gaps closed, the stale verification and broken-window records reconciled, the LibFuturo contract record refreshed against the local `f13f3a8` pin, and the bounded code-review items fixed.
- A libretro core in `hosts/libretro/`: 25 `retro_*` entry points, one fixed 256×240 XRGB8888 frame per `retro_run`, s16 stereo at 111,862 Hz, a 2-button pad, reset by re-boot, `serialize_size` 0, and a dlopen headless harness with fail-closed stages.
- A LibFuturo adapter fit-check in `hosts/libfuturo/`: the basic profile over the public C API, media and snapshots `LF_UNSUPPORTED`, a 60-frame comparison against direct runs, and the frame-boundary and HuCard-only limits documented.
- A durable v1.5 integration report, README `## Host adapters`, the vendored-notice and adapter-README gate assertions, and the measured local stage cost (13 of 599 s) with no new dependency or CI job.

### What Worked
- The fan-out discuss pass produced a plan set that survived the checker with only narrow, concrete revisions.
- The stale-verification route (`execute-phase` resuming at the gates) refreshed four phases without re-running any plan work.
- The code-review fix loop closed all three warnings, including two real gate weaknesses (a comment-based E0 bypass and a deletable report).
- The integration checker traced all ten requirements and five E2E flows through production code and found no blocker.
- The full gate stayed green at 74 stages; the four new adapter stages cost 13 s total.

### What Was Inefficient
- The verification-digest treadmill: every later edit to shared gate files (`scripts/check`, `scripts/docs-check`) invalidated the earlier phases' verification, so four verifier re-runs were needed before close.
- The archived v1.4 Phase 12 record had to be re-verified twice because `scripts/check` changed again after its first refresh.
- The planning artifacts carried several stale numbers (`steps=45`, the earlier `b3789da` timings, duplicate review ids) that had to be reconciled at audit time.
- The Phase 14 pre-existing deferred item resurfaced at the pre-close audit and had to be acknowledged.

### Patterns Established
- A report-level gate rule must strip HTML comments and require table structure, not just token presence.
- A gate rule that skips on a missing file needs a real-tree `--require-report` guard, or deleting the file silently disables the rule.
- Share one claim-word expression between the docs and adapter checkers rather than duplicating it.
- Enforce vendored notices inside the existing adapter stages, with one mutation control per assertion.

### Key Lessons
- Freeze the code and shared gate scripts before the final verification pass; any edit afterward restarts the digest chain.
- A durable measurement should be re-run on the final tree and the row note should describe the control set that run actually had.
- Archive re-verification is honest when it names the moved files and the reason; do not refresh a digest without saying what changed.
- Info-level review findings accumulate; record them once, with unique ids, and accept them explicitly at the audit.

### Cost Observations
- Final full gate: 74 stages, 599 summed stage seconds on the shared Darwin host; adapter stages `libretro` 3, `libretro-negatives` 3, `libfuturo` 3, `libfuturo-negatives` 4.
- Model mix, session count, and token cost were not recorded.

## Milestone: v1.6 — HuCard Size-Class Coverage

**Shipped:** 2026-12-11
**Phases:** 4 | **Plans:** 4 | **Tasks:** 12

### What Was Built
- The 128 KiB (`b mod 16`) and 512 KiB (`b mod 64`) plain-mapper mirror rules, recorded as assumed/E0 ledger entries (`LED-LOAD-0006`, `LED-LOAD-0007`) with cited sources and the 512K partial-mirror disagreement, and guarded clause-for-clause by the independent `mirror-oracle.awk`.
- `DS_SIZE_128K` (4) and `DS_SIZE_512K` (5) appended to the loader and mapper, with the two mirror rows selected at runtime; every unsupported size and boundary still returns a typed refusal, proved by size-lenient and size-cap controls.
- Deterministic `plain-128k` / `plain-512k` tagged fixtures with manifest hashes, oracle-backed banksig cases (256 assertions each), a five-size unmapped case (655 assertions), and four red-capable controls; both ledger pins resolve as `TEST:` in both directions.
- Both host adapters load the emitted bytes twice and compare independent frame/audio digests; README, the rolling roadmap, the v1.6 integration report, and the release notes state the five-size E0 scope; `v1.6-preview.1` is published with the module, `.info`, fixture, `SHA256SUMS`, `REVISION`, and `PREVIEW.md`.

### What Worked
- The ledger-clause ↔ oracle-guard ↔ independent-arithmetic pattern made the mirror rules change together: a reworded clause makes the oracle refuse to judge, and the drift control exits 1.
- Append-only enum values kept every existing 256K/384K/1M serialized value, digest, and snapshot unchanged.
- Tagged synthetic fixtures plus a freshly generated 640-row oracle gave the banksig cases a real independent comparison rather than a literal echo.
- The two-session adapter check (fresh `retro_init` after `deinit`; two independent `lf_create` runs) compares genuinely independent frame/audio digests.
- The integration checker traced all 15 expected connections and three E2E flows through production code and found no blocker.
- The stale-verification route (`execute-phase` resuming at the gates) refreshed Phases 17 and 18 without re-running any plan work.

### What Was Inefficient
- The verification-digest treadmill returned: Phase 19 changed the ledger pins and inventory covered by Phase 17, and Phase 20 changed the libretro harness/checker covered by Phase 18, so both reports were stale at audit time and needed a full re-verification cycle.
- The original Phase 17/18 execution produced no `REVIEW.md`, so the code review ran only at close. That review then found WR-01, a real coverage gap in the Phase 20 libretro size check (the two-load digest comparison can pass without hashing output).
- `18-01-SUMMARY.md` omitted `requirements-completed`, so LOAD-01..04 had to be verified from the PLAN and code.
- `20-VERIFICATION.md` frontmatter said `passed` while its body said `human_needed`; the completed UAT closed the human item, but the two records disagreed.
- The `boot_order.def` comment still said the supported set was "exactly its three members" long after the enum had five.

### Patterns Established
- A new size-class rule changes the ledger entry, the oracle guard, and the oracle arithmetic in one commit.
- A new size class earns evidence the same way as the existing ones: tagged synthetic recipe, manifest hash, banksig case against the awk oracle, and a control that turns it red.
- Append new enum members after the existing ones so serialized values, digests, and snapshots do not churn.
- A two-load adapter check must open a fresh frontend session for the second load, not hash one run twice.
- Keep a separate size log so the existing 60-frame marker inventories are unaffected.

### Key Lessons
- Freeze the shared gate scripts and ledger before the final verification pass; any later edit restarts the digest chain for the phases that covered those files.
- A digest-equality check needs an assertion that output was actually hashed. Equal digests over two empty streams are a vacuous pass; count hashed frames/batches and require them nonzero (Phase 18 WR-01).
- Run code review inside the phase, not at milestone close, so its findings can be fixed while the phase context is fresh.
- Record `requirements-completed` in every SUMMARY frontmatter; the 3-source cross-reference degrades to manual verification without it.
- Keep verification frontmatter and body status consistent; a `passed`/`human_needed` split is a record defect even when the UAT closes it.

### Cost Observations
- 49 commits, 78 files changed, +5,568/−185 across the milestone.
- The Phase 18 re-verification ran the full gate: 74/74 stages PASS, `CHECK RESULT PASS`, exit 0. The adapter stage cost stayed unchanged from v1.5 (13 summed seconds for the four adapter stages).
- Code review at close: Phase 17 found 1 warning and 5 info; Phase 18 found 2 warnings and 2 info. All are open, advisory, and recorded in the phase disposition ledgers.
- Model mix, session count, and token cost were not recorded.
