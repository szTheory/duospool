# Phase 11: Installed Consumer Input and Raw Video Proof - Research

**Researched:** 2026-12-04  
**Domain:** C API input scheduling, canonical state/snapshots, bounded raw-video output, independent fixture proof  
**Confidence:** HIGH for existing code and required seams; MEDIUM for implementation risk and external standards guidance

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

The owner directed the discussion to explore all relevant choices through technical fan-out, use high-quality sources where they can change a decision, challenge recommendations, and proceed with the synthesized recommendations. The choices below are agent recommendations carried forward under that direction; they are not new owner-recorded hardware or release decisions.

#### Post-step input scheduling

- **D-01:** Keep input as timestamped absolute logical levels in master-clock time. A zero mask releases the pad. Accept post-step events at the actual returned machine time or later; reject an event earlier than the machine's current time. The run result's `machine_time`, not its requested bound, is authoritative because whole-instruction execution can overshoot.
- **D-02:** Use the existing fixed 1,024 event slots as a bound on *pending* events, not on all events since boot. When an accepted run returns, fold events at or before its returned `machine_time` into the current level for each port and compact those consumed events. Preserve the remaining future events. This prevents the append-only history from filling the queue during a normal session.
- **D-03:** Preserve already-scheduled future events. Insert new valid events in `(at, port)` order; allow equal timestamps for distinct ports in port order, and refuse a duplicate `(at,port)` rather than silently replacing an event. Validate the complete update and resulting capacity atomically. Invalid, stale, duplicate, out-of-order, or full-queue refusals must leave the digest unchanged.
- **D-04:** Treat current per-port levels and the pending event list as the input state carried by digest and snapshot. Update the canonical state encoding/version and its snapshot/digest coverage when changing this representation. Restoring a snapshot must preserve both held levels and future events. The caller owns any boot-to-present input history needed for replay.
- **D-05:** The installed consumer should prove both post-step behavior and the pending-versus-lifetime limit: submit and consume more than 1,024 events across runs, then accept a further event and observe its guest-visible effect. Also fill the pending queue, verify the next event is refused, and compare digest before and after. Keep the sequence bounded and measure the consumer-proof stage cost.
- **D-06:** Do not claim physical-input latency, host polling cadence, focus-loss behavior, multi-port support, or a hardware-correct pad scan. Existing logical button masks have a documented BIOS byte layout, while electrical scan details remain project assumptions.

#### Raw video consumer surface

- **D-07:** Add raw video as a kind in the existing tagged public sink array. Keep the common sink counters and range checks; document capacity by kind, with video capacity measured in bytes. This is the smallest consumer seam. A dedicated video sink type is a later option if consumer feedback shows the kind-specific unit is confusing.
- **D-08:** Expose the existing DSVR v1 whole-record line stream through caller-owned storage. The record format and public header remain provisional. Preserve the internal whole-record, drop-newest behavior and make `count`, `lost`, `seq`, and `bytes` visible for each run.
- **D-09:** Test valid byte capacity, deliberately undersized capacity, and invalid storage separately. Insufficient capacity must report whole-record loss without partial writes; invalid or overlapping storage must be refused before writing. Use canaries around the caller buffer.
- **D-10:** Keep the core free of frame assembly and host callbacks. A frame-ready snapshot adds host assembly and partial-frame rules; a callback would run host code during machine execution and conflict with the current non-reentrant, no-callback boundary. The consumer may inspect line metadata directly; native-host frame assembly remains later work.
- **D-11:** Judge selected video fields against literals authored outside the core. Label any field whose expected pixel/plane order or timing relies on `LED-VID-0010` or another open behavior as an assumption. A stream hash proves repeatability only, not hardware accuracy.

#### Fixture, package proof, and verification

- **D-12:** Use one small, newly authored 0BSD fixture and the existing independent installed C consumer. Reuse the existing `consumer-proof` stage and its relocation/source-absence checks; generated ROM bytes stay in build scratch and do not enter the package.
- **D-13:** Run fresh instances for correct-input, no-input, and wrong-input controls. Keep guest input verdicts and raw-video literal checks separate so a failure identifies which seam failed. The video scene can stay static across the input controls; the phase does not require input to change the image.
- **D-14:** Keep fixture source, generation recipe, identity, license, and terms recorded in the existing fixture manifest pattern. Do not add a dependency or recurring CI job unless measurement shows a distinct failure class and acceptable cost. Report the added `consumer-proof` stage cost because the current CI projection is near its limit.
- **D-15:** Keep all claims fixture-specific and E0 repeatability or explicitly labeled model assumptions. No commercial ROM, firmware, private save, or unapproved third-party payload is in scope. Hardware capture, stable ABI, publication, and release remain owner-only gates outside this phase.

### the agent's Discretion

- The owner asked for full fan-out and authorized following the synthesized recommendations. Relevant lenses considered the C consumer, core boundaries, CPU/bus machine time, input queue lifetime, serialization, raw VDC/VCE record shape, bounds and refusal safety, independent fixture oracles, package relocation, licensing, performance, and local gate cost.
- The input recommendation changed after adversarial review: retaining the whole event history would make the existing 1,024 slots a short lifetime cap. A timestamped pending queue with compacted consumed events best preserves deterministic scheduling while avoiding that defect. This requires digest/snapshot changes; the added cost is accepted within this provisional feasibility proof.
- For video, the existing DSVR per-line byte stream won over a frame snapshot or callback. The generic sink kind with an explicit byte-capacity rule won over a second descriptor type because this proof is provisional and should add the smallest public surface.
- No new owner-only decision was found. Rights, hardware capture, external visibility, publication, and irreversible actions remain outside the authorized scope.

### Deferred Ideas (OUT OF SCOPE)

Native macOS player, physical input mapping and focus-loss release, host pacing and presentation, host frame assembly, owner-selected game acceptance, multi-port or additional controller profiles, hardware capture, stable API/ABI guarantees, publication, and release remain outside this phase as recorded in the v1.3 requirements. No new deferred idea was introduced during discussion.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| PKG-01 | A maintainer can build and run an independent C consumer against the installed package after the source/build trees are unavailable and the install prefix has been relocated. | Reuse consumer/build-cc.sh and scripts/consumer-proof; extend consumer-proof stage while retaining source absence, installed-only build, relocation, and leak checks. |
| INPUT-01 | A consumer can submit a logical input level after the machine has stepped, with explicit machine-time ordering, and observe the fixture's independently judged guest response. | Extend wrapper/core queue semantics, drive events from returned machine_time, and use fresh correct-input/no-input/wrong-input fixture instances. |
| INPUT-02 | A consumer can release held input with a zero mask and can distinguish invalid or late-update refusal from guest failure; a refused update leaves machine state unchanged. | Keep absolute levels and zero release; test API refusal status separately from fixture verdict and compare digest before/after each refusal. |
| VIDEO-01 | A consumer can receive raw, pre-host-conversion video records through caller-owned bounded storage with explicit capacity units and visible loss/refusal behavior. | Expose the existing private DSVR v1 sink as a public tagged sink kind with byte capacity, counters, alignment/range validation, whole-record overflow tests, and canaries. |
| EVID-01 | The authored fixture and independent consumer distinguish correct-input, no-input, and wrong-input outcomes, and check selected raw-video fields against expectations authored outside the core implementation. | Add one authored fixture and separate fixture-authored input/video literals from the independent consumer’s decoding and verdict logic. |
| EVID-02 | A maintainer can reproduce machine-time bounds, fresh-instance behavior, input release, video capacity/loss, and refusal results without relying on hashes alone or runner-private code paths. | Print/compare direct returned machine time, guest readback, public sink counters and literal video fields from the installed consumer; hash remains E0 repeatability evidence only. |
| RIGHTS-01 | Fixture source, generation recipe, identity, license, and use terms are recorded; generated ROM bytes stay in build scratch and no commercial content, firmware, private saves, or unapproved third-party payload enters the repository or package. | Match the manifest/fixture-build/fixture-check/rights-check pattern; retain scratch-only generated image and installed-package leak checks. |
| GATE-01 | The local sh scripts/check gate covers the installed-consumer proof and its negative controls, and reports the added stage cost. No new dependency or CI job is added without measured need and a distinct failure class. | Extend existing consumer-proof and negative controls; use full-gate timing/results and compare the historical stage baseline before any CI change. |
</phase_requirements>

## Summary

[VERIFIED: include/duospool/duospool.h:125-175; src/core/io.c:64-134] The present public API represents input as an ordered absolute-level schedule accepted before the first run. The implementation already has a fixed-size event array, rejects post-step updates, and evaluates held levels by scanning the full event list. The locked design changes that representation to current per-port levels plus a bounded future queue; the wrapper, run boundary, I/O lookup, digest encoder, and snapshot decoder must change as one state transition. The actual returned machine_time is required because the CPU completes whole instructions and can pass the requested bound [VERIFIED: src/core/run.c:117-129; include/duospool/duospool.h:156-162].

[VERIFIED: src/core/ds_obs.h:18-30, 52-61, 96-100; src/core/vid.c:4-15, 317-370] A byte-capacity whole-record video sink and variable-length DSVR v1 encoder already exist privately. The public wrapper currently dispatches only PSG and PCM and computes every buffer extent as capacity times fixed record size [VERIFIED: include/duospool/duospool.h:70-83, 132-154; src/api/duospool.c:198-257, 294-333]. Add a public kind and a video-specific byte extent path without changing the generic descriptor or adding a package. Keep header/version pinning and layout assertions synchronized because the public C structs are deliberately provisional.

**Primary recommendation:** Implement one allocation-free pending-event merge/compaction state, serialize held levels and future events canonically, expose DSVR through the existing caller-owned tagged sink with byte-specific bounds, and prove both through the existing relocated installed consumer and gate using one licensed authored fixture.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|---------------|-----------|
| Event validation, merge, compaction, and guest-visible input | Core / API wrapper | Installed consumer | The core owns machine-time and logical levels; the wrapper validates and translates the public C request. The consumer must observe only the installed API. [VERIFIED: src/api/duospool.c:180-195; src/core/io.c:64-134] |
| Canonical held-level and pending-event state | Core serialization | Snapshot decoder and API tests | Digest and snapshot share one framed canonical stream; state representation changes must update both serialization and restore validation. [VERIFIED: src/core/ds_serial.h:4-9; src/core/serial.c:177-183, 209-225, 319-329; src/core/snapshot.c:4-11, 501-556] |
| Raw DSVR production | Core video/observer | API wrapper | Core already creates whole raw line records and observer owns bounded byte storage; the wrapper must translate public descriptor capacity and counters. [VERIFIED: src/core/vid.c:4-15, 317-376; src/core/obs.c:128-142, 409-442] |
| Fixture-independent judgement | Installed C consumer | Fixture manifest and expectations | The consumer is built from the installed package alone; source-authored expectations must stay outside the emulator implementation and guest verdicts must remain distinct from video checks. [VERIFIED: consumer/build-cc.sh:5-10, 23-37; consumer/main.c:381-494; fixtures/src/bg_basic.vexp:4-10] |
| Relocated package and cost evidence | Existing gate scripts | CI wrapper | The existing stage deletes source/build trees, builds against the installed prefix, relocates it, and records per-stage seconds; keep one gate entry point and measure incremental cost. [VERIFIED: scripts/consumer-proof:251-278, 307-333; scripts/check:2516-2544, 5370-5374] |

### Data flow

Fixture source and manifest -> fixture-build in build scratch -> installed consumer built from relocated package + fixture image -> public input pushes -> core pending queue and guest reads -> independent guest verdict.

Core line production -> DSVR record -> private whole-record observer -> public byte-capacity sink -> caller buffer and counters -> consumer compares chosen fields with authored literals.

Held levels + pending events -> canonical SCHD serialization -> digest/snapshot; snapshot restore validates the same order and state invariants before commit.

Full scripts/check -> consumer-proof and negative controls -> build/gate/results.tsv timing row.

## Standard Stack

### Core

| Component | Version / state | Purpose | Recommendation |
|-----------|-----------------|---------|----------------|
| C API and core | Existing C11 implementation | Input scheduler, observer adapter, serializer and snapshot decoder. | Extend existing code; no new library. consumer/build-cc.sh compiles with -std=c11 -pedantic -Wall -Wextra -Wconversion -Werror [VERIFIED: consumer/build-cc.sh:35-37]. |
| CMake, Ninja, compiler | Present in this environment: CMake 4.4.3, Ninja 1.13.2, Apple Clang 21.0.0 | Build current package, API tests, and installed consumer. | Use existing gate presets and the compiler/toolchain selected by scripts/check. Versions are this-shell observations, not a portability claim. |
| cc65 fixture tools | ca65 and ld65 resolve at /opt/homebrew/bin; paths point into cc65 2.19 | Assemble the authored HuCard fixture in scratch. | Use existing fixture-build path; verify through the project preflight/gate. The symlink target was inspected; this research did not run the tools or build a fixture. |
| pkgconf | 3.0.9 in this environment | Locate installed package metadata for the independent consumer. | Reuse the existing package contract; do not add a package manager or dependency. |

[VERIFIED: include/duospool/duospool.h:6-10] The ABI is explicitly provisional and header edits require a version bump and matching API pin. The public header currently quotes “STATUS: provisional, 0.x” and says “a header edit needs a new pin and a version bump in the same commit”. WG14 N1570 §6.7.2.1 also makes struct member alignment implementation-defined and permits internal and trailing padding, so preserve exact compile-time size/offset assertions for the supported ABI rather than treating C declarations as a portable wire format [CITED: https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf].

### Dependencies

No external package is needed. The private video byte sink, observer counters, fixture builder, strict C consumer, package relocation proof, and gate are already present [VERIFIED: src/core/ds_obs.h:18-30, 96-100; scripts/fixture-build:1-24; consumer/build-cc.sh:5-37; scripts/consumer-proof:251-278, 307-333]. Keep the bounded helper logic local and simple; a dependency would add no capability needed for this phase. Package-legitimacy audit is not applicable because this scope installs no package.

## Architecture Patterns

### Pattern 1: Validate, merge, then commit input atomically

**What:** Treat each call as a transaction. Validate ports, logical mask, timestamp lower bound, ordering, duplicate keys, and the final pending count before changing any machine byte. Merge the accepted batch with existing future events in (at, port) order. After an accepted run, use the returned machine_time to fold consumed events into current per-port levels, compact the remainder, and keep future events intact. Seed the I/O lookup from held levels, then scan only remaining events.

**Why:** The current ds_input_push rejects after stepping and refuses a second schedule [VERIFIED: src/core/io.c:95-134]. The public caller already receives actual returned machine_time because whole instructions can overshoot [VERIFIED: include/duospool/duospool.h:156-162]. The existing fixed event bound is defined as:

> #define DS_INPUT_MAX 1024u
>
> #define DS_PORT_COUNT 5u

[VERIFIED: src/core/ds_core.h:118-130]. Keep the internal update bounded and allocation-free; do not mutate while still checking a batch.

Illustrative control flow (not an API declaration):

```c
candidate = validate_and_merge(current_state, incoming_events, count, returned_machine_time);
if (candidate.valid) {
    commit(candidate);
}
```

[RECOMMENDATION] Keep the existing public call shape and status naming where practical; update tests and docs so stale/out-of-order/duplicate/full distinctions remain observable and refused calls leave digest unchanged.

### Pattern 2: Treat digest and snapshot as one state contract

**What:** Extend the canonical SCHD region to encode current held levels and the pending queue, bump the stream version, update the fixed region length/table, emit/decode paths, snapshot test fixtures, malformed snapshot controls, and run-chunk equivalence checks together.

[VERIFIED: src/core/serial.c:177-183] The current schedule region is described as “16392 bytes: 1024 slots of 16 bytes, each the time (u64), the port (u32) and the button mask (u32), then the event count (u32) and the reserved word (u32, always 0).” The source defines:

> #define DS_SERIAL_VERSION 9u

[VERIFIED: src/core/ds_serial.h:20-22]. The stream is field-wise little-endian, not raw struct bytes [VERIFIED: src/core/ds_serial.h:4-9; src/core/serial.c:319-329]. The snapshot implementation documents validate-then-commit and tests schedule order and zero unused slots [VERIFIED: src/core/snapshot.c:4-11, 501-556].

**Implementation guidance:** Encode the live levels explicitly and keep unused pending slots canonical zero. Restore validation must reject malformed level masks, invalid ports/device types, past pending timestamps, duplicate or unsorted keys, count overflow, and nonzero unused slots before the commit pass. Round-trip restore must retain both levels and future events. Update independently hand-kept snapshot layout/length expectations in tests/conformance/snapkinds.c; otherwise a green digest test could miss a broken restore contract.

### Pattern 3: Keep video capacity units explicit at the API boundary

**What:** Translate a video descriptor into the existing internal byte sink. For range-overlap checks, the extent is video capacity in bytes; for PSG/PCM it remains capacity multiplied by the fixed record size. Preserve the common public counters and use the internal DSVR output header's zero field to keep public first at zero for video. Keep duplicate-kind and maximum descriptor checks.

[VERIFIED: include/duospool/duospool.h:70-83, 132-154] Current public sink documentation says “the capacity in records”, the only public kinds are PSG and PCM, and a run allows “at most two sinks, at most one of each kind”. [VERIFIED: src/api/duospool.c:198-257] Wrapper capacity conversion and overlap checking currently know only those record-based kinds. [VERIFIED: src/core/ds_obs.h:18-30, 52-61, 96-100] Internal DSVR capacity is bytes, the buffer must be aligned, the upper bound is 64 MiB, and the whole-record maximum is 2,792 bytes. Quote from the implementation:

> #define DS_VID_SINK_MAX_BYTES 67108864u
>
> #define DS_VID_MAX_DOTS 682u
>
> #define DS_VID_REC_HEADER_BYTES 64u
>
> #define DS_VID_MAX_REC_BYTES (DS_VID_REC_HEADER_BYTES + ((4u * DS_VID_MAX_DOTS + 7u) & ~7u))
>
> #define DS_VIDREC_VERSION 1u

The DSVR record header carries origin, frame/line metadata, dimensions, flags, register values, and reserved bytes; payload is variable-length and consists of index and colour arrays, with alignment padding [VERIFIED: src/core/vid.c:4-7, 317-370]. Do not parse it as a fixed-size pixel frame. Parse little-endian bytes using small local helpers and fixture-authored offsets/expectations.

**Capacity cases:** Use an aligned, valid caller buffer sized to retain the fixture's intended records; a byte capacity that fits a header but not a later payload to force whole-record loss; and separate invalid cases such as a NULL nonzero-capacity buffer, misalignment, overlap, or wrapped range. Keep canaries outside the declared capacity. Internal video output sets its full flag on the first record that does not fit and drops that and later records whole [VERIFIED: src/core/obs.c:409-442]. Do not assert one fixed stored count unless the fixture/run bound makes that count literal.

**Descriptor limit recommendation:** Retain the current two-descriptor maximum for this provisional proof. The authored input/video scenario needs video alongside at most one other sink, and changing that bound is not required by the locked requirement. Revisit only if the consumer proof demonstrates a simultaneous three-sink use case.

### Pattern 4: Independent fixture evidence stays separate by question

**What:** Keep the guest-input verdict and raw-video literal check as separate result lines/exit reasons even if one fixture and one consumer process exercise both. Fresh machine state for correct, no-input, and wrong-input controls. Put video expectations in a fixture-authored expectation file or equivalent authored record consumed by the independent program; do not derive expected fields from emulator output.

[VERIFIED: fixtures/src/bg_basic.vexp:4-10] Existing video expectations are hand-derived literals, state their source and assumptions, and explicitly say they do not come from a DuoSpool run or another emulator. [VERIFIED: fixtures/manifest/bg_basic.toml:4-17; docs/decisions/0005-fixture-rights.md:24-38] The manifest pattern records source, recipe, toolchain, hash, license, notices, redistribution, and meaning; authored fixtures are the default and generated binaries stay uncommitted. The independent consumer already parses its DSV1 guest block on its own [VERIFIED: consumer/main.c:4-18, 381-494].

**Fixture recommendation:** Author one compact HuCard program that gives the guest judge a deterministic input response and produces a static scene with a small number of selected literal DSVR fields. Keep any expected pixel order, plane order, or timing assumption explicitly labeled; do not promote the fixture's pass into hardware accuracy or broad compatibility.

### Anti-Patterns to Avoid

- Treating 1,024 as a lifetime total. It becomes the maximum pending future schedule only; compacted events move into held levels. [VERIFIED: src/core/ds_core.h:118-130]
- Appending updates while validating. A late or over-capacity batch could leave a partial state update, contradicting refusal atomicity. Use full prevalidation and digest-before/after checks. [VERIFIED: include/duospool/duospool.h:21-24]
- Comparing input timestamps to requested until_mclk. The whole-instruction result time is authoritative. [VERIFIED: src/core/run.c:117-129]
- Hashing C structs or using their padding as serialization. The digest format writes explicit fields little-endian and C struct padding is permitted. [VERIFIED: src/core/ds_serial.h:4-9; CITED: https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf]
- Multiplying video byte capacity by record size, treating video as fixed-size records, or omitting byte-count range-overlap checks. [VERIFIED: src/api/duospool.c:198-257; src/core/ds_obs.h:96-100]
- Truncating partial DSVR records, or treating a matching raw stream hash as the video oracle. [VERIFIED: src/core/obs.c:409-442; D-11]
- Adding a frame assembler or callback to core execution; keeping host assembly in the consumer preserves the existing synchronous, no-callback boundary. [VERIFIED: include/duospool/duospool.h:15-17]
- Reusing one machine across correct/no/wrong controls; stale RAM and held levels would contaminate the comparison. Use a fresh boot per control. [D-13]
- Copying commercial/test ROMs or firmware into fixtures/package. Keep only the newly authored 0BSD source and build generated bytes in scratch. [VERIFIED: docs/decisions/0005-fixture-rights.md:24-38; fixtures/manifest/bg_basic.toml:14-16]

## Don't Hand-Roll

| Problem | Avoid | Use |
|---------|-------|-----|
| Raw video capture | New frame API, callback, or copy of the rendering pipeline | Existing DSVR v1 record producer and private byte sink, surfaced through the public tagged sink. [VERIFIED: src/core/vid.c:317-376; src/core/ds_obs.h:96-100] |
| Fixture generation and rights metadata | Ad hoc binary or fixture-specific build script | Existing fixture-build, fixture-check, manifest, and rights-check path. [VERIFIED: scripts/fixture-build:1-24, 230-290; scripts/fixture-check:1-24; scripts/rights-check:5-30] |
| Installed-package proof | New consumer project, package install mode, or second gate entry point | Existing consumer/build-cc.sh, consumer-proof, and consumer-proof stage. [VERIFIED: consumer/build-cc.sh:5-37; scripts/consumer-proof:251-278, 307-333; scripts/check:2516-2544] |
| State serialization | Raw memory hashing or separate snapshot schema | Existing explicit canonical stream and shared snapshot decoder. [VERIFIED: src/core/ds_serial.h:4-9; src/core/snapshot.c:4-11] |

**Key insight:** The expensive edges are not missing components; they are two public translations over existing internal capabilities. Keep the new work at those seams and update their independent proofs.

## Project Constraints (from AGENTS.md)

- Treat the project seed as research input; distinguish owner decisions, source-backed facts, code observations, historical reports, proposals, and unknowns.
- Keep machine behavior independent of host clocks, filesystem, physical input discovery, UI, device output, and callbacks. Do not freeze the provisional API/ABI before this consumer proof.
- Prefer a small, flat dependency tree; record provenance if a helper is copied.
- Automate repeatable checks when they provide useful feedback. A CI job needs a distinct recurring failure class and reasonable cost; inspect measured gate time after each run.
- Before a commit, run the complete local gate: sh scripts/check. Targeted stage runs are useful but do not replace the full gate.
- Use deterministic input and fresh machine instances; distinguish guest progress, machine time, raw video/audio, and host presentation. A hash establishes repeatability only.
- Treat ROMs, firmware, system cards, disc images, saves, and archive parsers as security and rights boundaries. Do not commit commercial ROMs, firmware/system-card bytes, private saves, or credentials.
- Keep fixture and product claims bounded. A test card, boot, title, hash, or emulator agreement is not hardware accuracy or broad gameplay compatibility.
- Use current PC Engine/TG-16 primary sources only when they can change the implementation decision. Emulator prior art is not hardware evidence.
- Keep the rolling roadmap directional; requirements and phase plans carry implementation detail. For this phase, the approved context is binding and hardware capture, publication, release, and API freeze remain outside scope.
- Verification should be automated as far as it yields useful feedback; hand off only authority or judgement that cannot be automated. Use cheap consistency checks before long runs and keep evidence without retaining task scratch.

## Common Pitfalls

### Pitfall 1: Compaction boundary mismatch
**What goes wrong:** An event at the returned run boundary is lost, applied twice, or rejected as late.  
**Why it happens:** Requested and actual run times differ, and compaction changes the baseline level.  
**How to avoid:** Fold events at or before returned machine_time only after an accepted run; accept a new event at exactly the current returned time; seed subsequent guest reads from current held levels. Test at-boundary and one-tick-before cases using actual output time. [D-01, D-02; VERIFIED: src/core/run.c:117-129]

### Pitfall 2: Queue update is not atomic
**What goes wrong:** An invalid final event or capacity overflow leaves earlier events from the same call installed.  
**Why it happens:** Validation and mutation are interleaved.  
**How to avoid:** Validate the whole request and merged count first; compare digest before and after refusal. Include invalid, late, duplicate, out-of-order, and full-pending controls. [D-03; VERIFIED: include/duospool/duospool.h:21-24; src/core/io.c:95-134]

### Pitfall 3: Digest and restore drift apart
**What goes wrong:** State digests omit held levels, or restore loses a future event while ordinary execution still passes.  
**Why it happens:** The current SCHD payload and snapshot fixture layout hard-code the append-only array and count.  
**How to avoid:** Update state layout, serializer version, region length, emitter, decoder, snapshot negative cases, digest fixtures, restore round-trip, and run chunk-equivalence tests in the same change. [VERIFIED: src/core/serial.c:177-183, 209-225, 319-329; src/core/snapshot.c:501-556; tests/conformance/snapkinds.c:4-13]

### Pitfall 4: Public and private sink units differ
**What goes wrong:** Public overlap checks examine too few bytes or interpret byte capacity as record count; a buffer overrun can escape the wrapper's checks.  
**Why it happens:** Existing public helper assumes fixed-size PSG/PCM records while the private video observer uses byte capacity.  
**How to avoid:** Compute one checked byte extent by kind and use that same extent for overlap, wrap, and canary setup; preserve the private alignment and whole-record rules. Test a too-small but valid aligned buffer separately from invalid pointer storage. [VERIFIED: src/api/duospool.c:198-257; src/core/obs.c:128-155]

### Pitfall 5: Test compares emulator with itself
**What goes wrong:** A stream hash or runner agreement is mistaken for correctness.  
**Why it happens:** Existing proof already compares time/digest across paths for reproducibility.  
**How to avoid:** Use authored guest readback expectations and independently authored literal video fields. Keep digest only as a refusal/no-mutation and repeatability check. [VERIFIED: scripts/consumer-proof:264-299; fixtures/src/bg_basic.vexp:4-10; D-11]

### Pitfall 6: Cost or rights drift
**What goes wrong:** The consumer stage grows past the useful fast-path cost or generated media enters source/package artifacts.  
**Why it happens:** Repeating fixture builds and video checks for every control, or checking only the fixture's filename.  
**How to avoid:** Reuse the installed consumer binary and one generated fixture per stage; use fresh machine state for controls; run rights-check and package leak checks; capture the incremental consumer-proof duration before proposing CI changes. [D-12 to D-14; VERIFIED: scripts/check:2516-2544; scripts/consumer-proof:204-216, 330-333]

## Code Examples

Allocation-free transaction shape:

```c
candidate = validate_and_merge(machine_state, input_batch, returned_machine_time);
if (candidate.is_valid) {
    commit_candidate(machine_state, candidate);
}
```

Video range shape:

```c
extent_bytes = video_sink ? capacity_bytes : capacity_records * record_bytes;
validate_range(data, extent_bytes);
```

These are planning pseudocode, not public API names. Implement using the current wrapper/core conventions and keep checked arithmetic and overlap validation before any write [VERIFIED: src/api/duospool.c:198-257; src/core/obs.c:144-155].

## State of the Art

| Existing approach | Phase 11 approach | Impact |
|-------------------|-------------------|--------|
| One immutable append-only schedule accepted before first run. | A compacted current level plus sorted pending events; consumed events leave the bounded queue. | Input can continue after stepping while retaining only state needed for future behavior. [D-01 to D-04; VERIFIED: src/core/io.c:95-134] |
| Internal DSVR byte sink, private to the core. | Same DSVR stream through public generic sink descriptor with byte unit. | Installed consumers can judge raw records without adding a frame API. [D-07 to D-10; VERIFIED: src/core/ds_obs.h:96-100] |
| Public PSG/PCM sink capacities are records. | Video capacity is explicitly bytes; PSG/PCM remain records. | Range checks must branch by kind. [VERIFIED: include/duospool/duospool.h:70-83, 132-144; src/api/duospool.c:198-257] |

**Deprecated/outdated for this phase:** The header comment describing the pre-first-run single schedule and the public statement that only two sink kinds exist must be updated alongside implementation. Keep API/ABI versioning and API pin current in the same commit [VERIFIED: include/duospool/duospool.h:6-10, 70-83, 174-175; api/duospool.api:1-8].

## Validation Architecture

### Existing test and gate infrastructure

| Property | Value |
|----------|-------|
| Framework | Project C tests and shell gate; no external test framework is needed. |
| API executable | ds_api_test, built through CMake gate preset and run by public-api stage. [VERIFIED: CMakeLists.txt:58-60; scripts/check:1410-1442] |
| Conformance | Existing runner covers input and snapshot kinds; extend inputkinds.c and snapkinds.c for live queue and restore behavior. [VERIFIED: tests/conformance/inputkinds.c:273-320, 377-440; tests/conformance/snapkinds.c:4-13] |
| Consumer command | scripts/consumer-proof run, invoked by existing consumer-proof gate stage. [VERIFIED: scripts/check:2516-2544] |
| Full gate | sh scripts/check. Required before commit by AGENTS.md and documented by README.md:82-103. |
| Timing | sh scripts/check --timing records stage seconds and warns over the current configured threshold; results are also written to build/gate/results.tsv. [VERIFIED: scripts/check:1-16, 5370-5374; README.md:93-103] |

Historical same-day local baseline (not a prediction): build/gate/results.tsv records “consumer-proof	PASS	3” at line 66 and “consumer-negatives	PASS	2” at line 67; its mtime is 2026-12-04 16:25:42 [VERIFIED: build/gate/results.tsv:66-67]. Re-measure after the phase changes; this result predates them.

### Phase requirements to test map

| Requirement | Behavior | Test type | Automated command / extension | File exists? |
|-------------|----------|-----------|------------------------------|--------------|
| PKG-01 | Installed-only consumer build after source removal and prefix relocation. | Integration / packaging | Extend existing consumer-proof stage; retain its source absence, dependency, relocation, and leak checks. | Yes; extend scripts/consumer-proof and consumer/main.c. |
| INPUT-01 | Post-step accepted input at returned time yields the guest's independent expected readback. | API + consumer integration | Extend tests/api/api_test.c and tests/conformance/inputkinds.c; add consumer correct-input control. | Yes; fixture/consumer test logic is new. |
| INPUT-02 | Zero releases held level; stale/invalid calls refuse without state mutation. | API/conformance | Digest-before/after refusal tests; fresh no-input and wrong-input guest controls. | Yes; extend existing API/input tests. |
| VIDEO-01 | Valid byte sink, whole-record loss on undersized capacity, invalid storage refusal, canaries unchanged. | API + consumer integration | Extend public-api tests and installed consumer; add video kind to wrapper and negative controls. | Yes; private sink tests exist, public seam tests are new. |
| EVID-01 | Fresh correct/no/wrong guest outcomes plus independent literal video fields. | Fixture integration | Add one authored 0BSD fixture, manifest, video expectation, and separate consumer verdicts. | New fixture and expectations; reuse manifest pattern. |
| EVID-02 | Reproduce actual time, event release, fresh state, video counters, and refusal without hashes. | Integration / repeatability | Consumer output and controls report direct machine_time, guest bytes, counters, loss, and literal video comparisons. | Extend existing consumer proof. |
| RIGHTS-01 | Fixture provenance and generated artifact exclusion. | Rights/build integration | fixture-check, rights-check, package leak check, scratch-only output. | Existing tools; add manifest and source. |
| GATE-01 | Full gate includes proof and reports stage cost; no unjustified dependency/job. | Full gate | Run sh scripts/check --timing for measurement and sh scripts/check as final gate. | Existing stage; extend its assertions. |

**Shift-left recommendation:** After header edits, run the focused public-api stage to catch pin/layout drift before the longer gate; then exercise the consumer-proof stage during iteration and full sh scripts/check before commit. Do not turn the stage run into commit evidence or claim a full-gate pass until it actually ran. The parent owns that combined full-gate run for the planning artifacts, not this research task.

### Wave 0 gaps

- Add no test framework or external test dependency. Extend existing API and conformance tests.
- Add fixture source, manifest entry, and authored input/video expectations before the consumer stage can validate them.
- Add public video sink and input queue controls to the consumer proof and its negative-control inventory.
- Add snapshot/digest assertions for held-level state, pending queue restore, malformed queue rejection, and run chunk equivalence.
- Update API header documentation, version number/pin, and wrapper layout assertions when the public kind is added.

## Security Domain

Security enforcement is enabled and the configured ASVS level is 1 [VERIFIED: .planning/config.json:49-51]. OWASP ASVS 5.0.0 is the current stable release according to the project site; the relevant current families are V1 Encoding and Sanitization and V2 Validation and Business Logic, with V1 including unmanaged-code memory/string and V2 including input validation [CITED: https://asvs.owasp.org/; https://github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.json].

| ASVS area | Applies | Phase control |
|------------|---------|---------------|
| V1 memory/string safety | Yes | Validate capacity arithmetic, pointer ranges, alignment, overlap, and address wrap before writing to caller storage. Keep video extent in bytes. |
| V2 input validation/business rules | Yes | Validate entire event batch and merged queue bounds, time order, per-port mask, duplicate keys, and timestamp lower bound before commit. |
| Snapshot/deserialization | Yes | Keep validate-then-commit; reject malformed held levels/events and ensure failed restore leaves instance unchanged. |
| Authentication/session/access control | No phase surface | No user identity, network service, or authorization behavior is introduced by this local C package proof. |
| Cryptography | No new cryptographic operation | The existing digest is repeatability machinery; do not treat a hash as rights clearance or a correctness oracle. |

### Threat patterns and mitigations

| Pattern | Risk | Mitigation |
|---------|------|------------|
| Malformed caller event batch | Machine-state tampering or partial update | Whole-batch validation and capacity preflight, then one commit; refusal leaves digest unchanged. |
| Byte-capacity confusion | Out-of-bounds write or overlap escape | Kind-specific extent calculation with checked arithmetic, byte-range overlap validation, alignment, canaries, and undersized-buffer whole-record loss test. |
| Malformed snapshot | State corruption or invalid future event execution | Versioned canonical schema and validate-then-commit restore with queue-domain checks. |
| Fixture/media rights violation | Unauthorized content enters source, history, or installed package | Newly authored 0BSD fixture only; record source/recipe/identity/license/terms; scratch-only ROM; rights and leak scanners. |

## Environment Availability

| Dependency | Required by | Available | Version / observation | Fallback |
|------------|-------------|-----------|-----------------------|----------|
| POSIX sh | Gate and fixture scripts | Yes | System shell | None needed |
| C compiler | Core/API/consumer build | Yes | Apple Clang 21.0.0 | Existing CMake-selected compiler |
| CMake | Gate build | Yes | 4.4.3 | None |
| Ninja | Gate build | Yes | 1.13.2 | None |
| pkgconf | Installed consumer build | Yes | 3.0.9 | Existing script also accepts pkg-config |
| ca65 / ld65 | Fixture assembly | Yes | /opt/homebrew/bin; symlink target is cc65 2.19 | None needed in this shell |
| Python / Perl / awk / shasum | Existing fixture/check scripts | Yes | Python 3.15.2; Perl 5.34.1; shasum 6.02; awk resolves | None observed |

Availability is a read-only shell probe; no fixture build or test was run here. No missing dependency blocks planning.

## Assumptions Log

| # | Claim | Section | Risk if wrong |
|---|-------|---------|---------------|
| — | No unverified technical claim is promoted as fact. The planned video literals are proposals derived from writes the fixture plan requires; they remain unimplemented and source-unverified until that fixture is authored. Their hardware interpretation remains labeled as an assumption. The exact incremental stage cost is an execution measurement, not a planning estimate. | — | — |

## Open Questions

No planning questions remain unresolved. The following decisions close the research questions; execution-only observations are explicitly left unmeasured.

1. **(RESOLVED — execution measurement; value pending):** Measure `consumer-proof` before the phase, before the new fixture is introduced, and after the proof is integrated. Record the actual local stage duration and conditions with `sh scripts/check --timing`; report the incremental difference and whether it exceeds observed timing noise. Run and report the full local gate. The exact post-change value remains unknown until execution; do not substitute the historical 3-second result or a hosted-CI projection for that measurement [VERIFIED: build/gate/results.tsv:66; D-14; 11-06-PLAN.md].

2. **(RESOLVED — planned fixture literals, hardware interpretation remains assumed):** Plan 11-06 selects active width `256`, active x `24`, first solid pixel index `15`, and raw color `0x166`, with the authored fixture to encode the mode, tile, and palette writes that make those its expected values [PLAN: 11-06-PLAN.md]. These are implementation targets, not already verified source facts. The plan labels pixel/render/timing interpretation against `LED-VID-0010` and open timing rows as model assumptions. The existing `fixtures/src/bg_basic.vexp` demonstrates how to label assumed fields; it does not independently validate these new values. The new literals judge the authored scene and do not establish hardware accuracy.

3. **(RESOLVED — returned machine-time basis):** After a successful run, derive each event stamp from the actual returned `machine_time` plus a fixture-authored bounded offset. Use offset zero to prove equality at the accepted boundary and a stamp one master clock earlier for the late-refusal control. Print requested and returned bounds directly; no precomputed absolute timestamp is the authority [D-01; 11-06-PLAN.md].

## Sources

### Primary sources

- Project Phase 11 context, requirements, state, roadmap, AGENTS.md, and existing decision records 0003, 0005, 0006, 0008, 0009.
- include/duospool/duospool.h; src/api/duospool.c; src/core/ds_core.h; src/core/io.c; src/core/run.c.
- src/core/ds_obs.h; src/core/obs.c; src/core/vid.c; src/core/serial.c; src/core/snapshot.c.
- consumer/main.c; consumer/build-cc.sh; scripts/consumer-proof; scripts/check.
- fixtures/manifest/bg_basic.toml; fixtures/src/bg_basic.vexp; scripts/fixture-build; scripts/fixture-check; scripts/rights-check.
- WG14 N1570 C committee draft, §6.7.2.1: https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf
- OWASP ASVS 5.0.0 overview: https://asvs.owasp.org/
- OWASP ASVS 5.0.0 machine-readable requirements: https://github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.json

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — existing C11/package/fixture stack was opened directly; no new library is needed.
- Architecture: HIGH — API/core/observer/serialization and consumer seams were read in current source.
- Pitfalls: HIGH for atomicity, state serialization, buffer units and rights boundaries; MEDIUM for the runtime impact until a post-change timing run is available.

**Research date:** 2026-12-04  
**Valid until:** 2027-01-03 for standards guidance; re-read code citations before planning implementation if the source changes.

