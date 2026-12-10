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
