# Phase 11: Installed Consumer Input and Raw Video Proof - Context

**Gathered:** 2026-12-04
**Status:** Ready for planning

<domain>
## Phase Boundary

Prove that a separate C program using a relocated install of DuoSpool can submit logical input after execution starts and inspect raw, pre-host-conversion video records while independently judging one project-authored fixture. The proof covers this fixture and provisional API seam only. It does not build a native player, establish interactive latency, qualify hardware behavior, claim broad game compatibility, or freeze the public API/ABI.

</domain>

<decisions>
## Implementation Decisions

The owner directed the discussion to explore all relevant choices through technical fan-out, use high-quality sources where they can change a decision, challenge recommendations, and proceed with the synthesized recommendations. The choices below are agent recommendations carried forward under that direction; they are not new owner-recorded hardware or release decisions.

### Post-step input scheduling

- **D-01:** Keep input as timestamped absolute logical levels in master-clock time. A zero mask releases the pad. Accept post-step events at the actual returned machine time or later; reject an event earlier than the machine's current time. The run result's `machine_time`, not its requested bound, is authoritative because whole-instruction execution can overshoot.
- **D-02:** Use the existing fixed 1,024 event slots as a bound on *pending* events, not on all events since boot. When an accepted run returns, fold events at or before its returned `machine_time` into the current level for each port and compact those consumed events. Preserve the remaining future events. This prevents the append-only history from filling the queue during a normal session.
- **D-03:** Preserve already-scheduled future events. Insert new valid events in `(at, port)` order; allow equal timestamps for distinct ports in port order, and refuse a duplicate `(at, port)` rather than silently replacing an event. Validate the complete update and resulting capacity before changing machine state. Invalid, stale, duplicate, out-of-order, or full-queue refusals must leave the digest unchanged.
- **D-04:** Treat current per-port levels and the pending event list as the input state carried by digest and snapshot. Update the canonical state encoding/version and its snapshot/digest coverage when changing this representation. Restoring a snapshot must preserve both held levels and future events. The caller owns any boot-to-present input history needed for replay.
- **D-05:** The installed consumer should prove both post-step behavior and the pending-versus-lifetime limit: submit and consume more than 1,024 events across runs, then accept a further event and observe its guest-visible effect. Also fill the pending queue, verify the next event is refused, and compare digest before and after. Keep the sequence bounded and measure the consumer-proof stage cost.
- **D-06:** Do not claim physical-input latency, host polling cadence, focus-loss behavior, multi-port support, or a hardware-correct pad scan. Existing logical button masks have a documented BIOS byte layout, while electrical scan details remain project assumptions.

### Raw video consumer surface

- **D-07:** Add raw video as a kind in the existing tagged public sink array. Keep the common sink counters and range checks; document capacity by kind, with video capacity measured in bytes. This is the smallest consumer seam. A dedicated video sink type is a later option if consumer feedback shows the kind-specific unit is confusing.
- **D-08:** Expose the existing DSVR v1 whole-record line stream through caller-owned storage. The record format and public header remain provisional. Preserve the internal whole-record, drop-newest behavior and make `count`, `lost`, `seq`, and `bytes` visible for each run.
- **D-09:** Test valid byte capacity, deliberately undersized capacity, and invalid storage separately. Insufficient capacity must report whole-record loss without partial writes; invalid or overlapping storage must be refused before writing. Use canaries around the caller buffer.
- **D-10:** Keep the core free of frame assembly and host callbacks. A frame-ready snapshot adds host assembly and partial-frame rules; a callback would run host code during machine execution and conflict with the current non-reentrant, no-callback boundary. The consumer may inspect line metadata directly; native-host frame assembly remains later work.
- **D-11:** Judge selected video fields against literals authored outside the core. Label any field whose expected pixel/plane order or timing relies on `LED-VID-0010` or another open behavior as an assumption. A stream hash proves repeatability only, not hardware accuracy.

### Fixture, package proof, and verification

- **D-12:** Use one small, newly authored 0BSD fixture and the existing independent installed C consumer. Reuse the existing `consumer-proof` stage and its relocation/source-absence checks; generated ROM bytes stay in build scratch and do not enter the package.
- **D-13:** Run fresh instances for correct-input, no-input, and wrong-input controls. Keep guest input verdicts and raw-video literal checks separate so a failure identifies which seam failed. The video scene can stay static across the input controls; the phase does not require input to change the image.
- **D-14:** Keep fixture source, generation recipe, identity, license, and terms recorded in the existing fixture manifest pattern. Do not add a dependency or recurring CI job unless measurement shows a distinct failure class and acceptable cost. Report the added `consumer-proof` stage cost because the current CI projection is near its limit.
- **D-15:** Keep all claims fixture-specific and E0 repeatability or explicitly labeled model assumptions. No commercial ROM, firmware, private save, or unapproved third-party payload is in scope. Hardware capture, stable ABI, publication, and release remain owner-only gates outside this phase.

### The agent's Discretion

- The owner asked for full fan-out and authorized following the synthesized recommendations. Relevant lenses considered the C consumer, core boundaries, CPU/bus machine time, input queue lifetime, serialization, raw VDC/VCE record shape, bounds and refusal safety, independent fixture oracles, package relocation, licensing, performance, and local gate cost.
- The input recommendation changed after adversarial review: retaining the whole event history would make the existing 1,024 slots a short lifetime cap. A timestamped pending queue with compacted consumed events best preserves deterministic scheduling while avoiding that defect. This requires digest/snapshot changes; the added cost is accepted within this provisional feasibility proof.
- For video, the existing DSVR per-line byte stream won over a frame snapshot or callback. The generic sink kind with an explicit byte-capacity rule won over a second descriptor type because this proof is provisional and should add the smallest public surface.
- No new owner-only decision was found. Rights, hardware capture, external visibility, publication, and irreversible actions remain outside the authorized scope.

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Project direction and prior decisions
- `AGENTS.md` — Project-specific boundaries, evidence policy, rights rules, local gate, source research, and workflow preferences.
- `.planning/PROJECT.md` — Project goal, host/core boundary, profile scope, and non-goals.
- `.planning/REQUIREMENTS.md` — v1.3 requirements and future/out-of-scope requirements.
- `.planning/ROADMAP.md` — Approved v1.3 goal and Phase 11 success criteria.
- `.planning/ROLLING-ROADMAP.md` — Immediate through long-term emulator direction and the recommendation provenance.
- `.planning/milestones/v1.2-phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md` — Prior owner decisions for the host boundary and the provisional installed-consumer proof.
- `.planning/milestones/v1.2-phases/10-owner-first-host-workflow-discovery/10-WORKFLOW-DISCOVERY.md` — Source-linked host scenario, consumer gaps, and evidence handoff.
- `docs/decisions/0003-api-abi.md` — Owner-recorded no-freeze, provisional 0.x API/ABI posture.
- `docs/decisions/0005-fixture-rights.md` — Fixture rights and provenance boundary.
- `docs/decisions/0006-ci-provider.md` — CI and local-gate posture.
- `docs/decisions/0007-copied-code-provenance.md` — Dependency and copied-helper provenance policy.
- `docs/decisions/0008-evidence-tier-policy.md` — Evidence classes and claim limits.
- `docs/decisions/0009-host-package-format.md` — Installed package shape without an API/ABI freeze.

### Hardware-source and claim limits
- `fixtures/lib/TOOLS.md` — Recorded PC Engine/TG-16 manual sources and their provenance limits.
- `fixtures/lib/cites.txt` — Page-level citations, including the HuC6280 I/O port and CD BIOS input-mask references and the HuC6270 video references.
- `docs/claim-inventory/pce-hucard-2btn-r1.md` — Current owner-visible distinction between source-backed facts, assumptions, unknowns, and withheld claims.
- `ledger/entries/LED-IO-0002.toml` — Assumed controller scan/latch behavior; not a hardware measurement.
- `ledger/entries/LED-VID-0010.toml` — Assumed background pixel/plane ordering and burst behavior.
- External prior art: [Libretro input API](https://docs.libretro.com/development/input-api/) and [core development overview](https://docs.libretro.com/development/cores/developing-cores/) — examples of a different frontend callback/frame contract, not DuoSpool requirements or PC Engine hardware evidence.

### Existing API, core, and consumer seams
- `include/duospool/duospool.h` — Current provisional public C API, run contract, sinks, input schedule, and refusal guarantees.
- `src/api/duospool.c` — Public wrapper validation, input copy, and sink dispatch.
- `src/core/ds_core.h` — Machine state and fixed pre-run input schedule.
- `src/core/io.c` — Absolute-level input validation and timestamp lookup.
- `src/core/run.c` — Synchronous whole-instruction execution and returned machine-time overshoot.
- `src/core/ds_obs.h` and `src/core/obs.c` — Internal caller-owned sink shapes, bounds, counters, and whole-record overflow rules.
- `src/core/vid.c` and `src/core/beam.c` — DSVR v1 line encoding and the VDC/VCE line-production path.
- `src/core/serial.c` and `src/core/snapshot.c` — Canonical state digest and snapshot representation/restore validation.
- `consumer/main.c` and `consumer/build-cc.sh` — Independent installed C consumer and strict package-only build.
- `scripts/consumer-proof` — Relocated-install proof, source/build absence, repeatability and package-leak checks.
- `scripts/check` — Required local verification gate; use its existing consumer-proof stage and inspect measured cost.

### Fixture patterns
- `fixtures/manifest/pad_2btn.toml` and `fixtures/src/pad_2btn.s` — Authored input-fixture provenance and guest read-log pattern; existing electrical behavior is labeled E2/self-consistency.
- `fixtures/manifest/bg_basic.toml`, `fixtures/src/bg_basic.s`, and `fixtures/src/bg_basic.vexp` — Authored raw-video expectation pattern; model-dependent pixel ordering is labeled as an assumption.
- `scripts/fixture-build`, `scripts/fixture-check`, and `scripts/rights-check` — Build-scratch, identity, rights, and repository/package scanning boundaries.

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- `consumer/main.c` is already a separate C program built only from the installed package; `consumer/build-cc.sh` uses strict C11 warnings. Extend its installed-package flow instead of creating a second consumer.
- `scripts/consumer-proof` already removes the source/build trees, runs from a clean environment, relocates the install prefix, checks dependencies, and runs failure controls.
- The private core has a caller-owned DSVR byte sink that stores complete line records with drop-newest loss counters. The public wrapper already translates generic sink descriptors into private observer sinks.
- Existing fixture build/manifest tools keep generated ROMs in scratch and record source, recipe, hash, license, and redistribution terms.

### Established Patterns
- The core is deterministic, synchronous, caller-memory-owned, single-thread-per-machine, non-reentrant, and has no callbacks, allocation, host clock, filesystem, or device discovery.
- Input masks are absolute logical levels in timestamp order. Current `duospool_input_push` allows one complete schedule of at most 1,024 events before the first step; the schedule is currently retained in canonical digest/snapshot state.
- A run stops at a whole-instruction boundary and reports the actual `machine_time`, which can exceed `until_mclk`. Input updates must use the returned time for late-event checks.
- Video records are variable length: a 64-byte DSVR v1 header and aligned payload, up to 2,792 bytes. Internal video capacity is already measured in bytes; other public sink kinds currently count records.
- Refused calls promise no machine mutation. Direct digest comparison and caller-buffer canaries are established evidence patterns.

### Integration Points
- Public API changes flow through `include/duospool/duospool.h`, exact header pin/version checks, `src/api/duospool.c`, package metadata, and the installed consumer.
- Pending-event compaction changes live core state and the `SCHD` digest/snapshot region. Update serialization version, restore validation, digest literals, chunk-equivalence checks, and snapshot tests together.
- Video sink exposure connects the generic public sink dispatch to the existing private video sink; confirm byte units, 8-byte alignment, overlap/wrap checks, counters, and `lost` behavior at the public boundary.
- The new fixture and independent verdicts belong in the existing fixture-build and consumer-proof paths. Keep source/build absence and relocated-install checks intact.

</code_context>

<specifics>
## Specific Ideas

- At a run boundary, take the actual returned machine time as the next accepted input event's lower bound; an input level at exactly that time is eligible for the next guest read.
- Keep the existing absolute-level event model and explicit zero-mask release, but compact consumed events into current per-port levels so 1,024 is a pending limit rather than a lifetime limit.
- Treat the DSVR stream as raw line observations with byte capacity and whole-record loss reporting. Keep frame assembly outside the core and callbacks out of the run path.
- Keep input and raw-video judgments independent even when they use one fixture and one installed consumer. Use direct fixture-authored fields, not stream hashes, as the video oracle.
- Prefer the smallest useful interface and no new dependency; report stage-cost measurements before changing the CI shape.
</specifics>

<deferred>
## Deferred Ideas

Native macOS player, physical input mapping and focus-loss release, host pacing and presentation, host frame assembly, owner-selected game acceptance, multi-port or additional controller profiles, hardware capture, stable API/ABI guarantees, publication, and release remain outside this phase as recorded in the v1.3 requirements. No new deferred idea was introduced during discussion.

</deferred>

---

*Phase: 11-Installed Consumer Input and Raw Video Proof*
*Context gathered: 2026-12-04*
