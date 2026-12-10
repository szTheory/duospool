# Phase 11: Installed Consumer Input and Raw Video Proof - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-04
**Phase:** 11-Installed Consumer Input and Raw Video Proof
**Areas discussed:** Post-step input scheduling, raw-video consumer surface, integrated proof and evidence

---

The owner directed a full technical fan-out across relevant lenses, requested primary-quality sources where they could affect the decision, asked for an adversarial challenge, and instructed the agent to follow the synthesized recommendations. That instruction selected all identified areas and delegated the technical choice; the recommendations below are agent recommendations, not new owner decisions about hardware, release, or public compatibility.

## Post-step input scheduling

| Option | Description | Selected |
|--------|-------------|----------|
| Append events and retain full history | Minimal extension to the existing event list, but the fixed 1,024 slots become a lifetime cap. | |
| Current-level setter at the run boundary | Simple and avoids history growth, but only changes input at a run boundary and cannot schedule future events. | |
| Per-run input batch | Couples events to execution, but instruction overshoot and persistence of future events complicate the contract. | |
| Timestamped bounded pending queue with consumed-event compaction | Preserves explicit machine-time ordering and future events while making 1,024 a pending-event limit; requires digest/snapshot updates. | ✓ Agent recommendation |

**User's choice:** Explore all areas, fan out, and follow the synthesized recommendation.

**Notes:** The first pass recommended timestamped append. Adversarial review found that retaining the current schedule history would consume all 1,024 slots in under nine seconds at 120 updates per second and would be unsuitable as a reusable live-input seam. A second review favored a current-level setter for a narrowly bounded demo, but that gives up future scheduling while the approved input requirement explicitly calls for machine-time ordering. The synthesis keeps timestamped absolute-level events and compacts events through the actual returned `machine_time` into held per-port levels after accepted runs. New events are ordered by `(at, port)`, may arrive before already queued future events, and are validated atomically. Zero mask releases input. Late, duplicate-key, malformed, and full-queue calls must leave state unchanged. Digest and snapshot state must represent current levels plus pending events; the installed proof should consume more than 1,024 lifetime events, reuse a slot, and separately verify the pending limit and refusal atomicity.

## Raw-video consumer surface

| Option | Description | Selected |
|--------|-------------|----------|
| DSVR v1 whole-record line stream in caller-owned byte storage | Reuses the existing line renderer and preserves line metadata; host parses variable-sized little-endian records and may assemble frames later. | ✓ Agent recommendation |
| Typed line or frame-ready snapshot | Easier to consume as a display image but adds conversion/assembly and partial-frame/loss rules to this proof. | |
| Per-line callback | Avoids a large buffer but invokes host code during machine execution and requires callback/reentrancy/backpressure rules. | |

**User's choice:** Explore all areas, fan out, and follow the synthesized recommendation.

**Notes:** The existing implementation already emits whole DSVR v1 line records of 64 to 2,792 bytes to a caller-owned byte buffer with drop-newest loss accounting. Phase 11 will expose that through the existing tagged public sink array, with video capacity explicitly measured in bytes and the shared count/lost/sequence/byte counters. A dedicated video descriptor would make the unit visible in a field name but adds a second descriptor path; the existing tagged sink is the smaller provisional surface if the capacity-by-kind rule is explicit and tested. Undersized capacity must report whole-record loss without partial writes; invalid storage must be refused; canaries check bounds. A frame snapshot would broaden the proof, and a callback conflicts with the current no-callback boundary. A matching hash is repeatability evidence only.

## Integrated proof and evidence

| Option | Description | Selected |
|--------|-------------|----------|
| One authored fixture with separate input and video verdicts in the existing consumer-proof stage | Matches the approved single-fixture goal and keeps failure paths diagnosable. | ✓ Agent recommendation |
| Separate existing pad and video fixtures | Reuses assets, but the existing installed consumer does not prove either post-step input or public raw video. | |
| Add a new test dependency or recurring CI job | Could isolate the proof but currently adds maintenance without a distinct failure class. | |
| Consume the pending queue across 1,025 events in a batch over a few runs | Proves queue reuse with bounded overhead; retain a separate pending-full refusal control. | ✓ Agent recommendation |
| One run/update call per event | Exercises many boundaries but adds 1,025 calls and noisy gate cost without proving more. | |

**User's choice:** Explore all areas, fan out, and follow the synthesized recommendation.

**Notes:** Use one new project-authored 0BSD fixture and the existing independently built C consumer, with fresh correct-input, no-input, and wrong-input instances. The input guest verdict and raw-video field judge remain separate even if they use the same source; the video can be static across input controls. Use externally authored literal video fields and label unresolved pixel/plane/timing rows as assumptions. Add a bounded queue-reuse/full-refusal proof to the existing `consumer-proof` path and measure its stage cost. Keep generated ROMs in build scratch. No new dependency, CI job, hardware capture, external publication, or owner-content acceptance is authorized by this discussion.

### Fan-out and adversarial synthesis

- Input/API and CPU/bus lenses compared timestamped events, current-level setter, and per-run batches. The core's synchronous whole-instruction run result makes returned `machine_time` the correct lower bound after overshoot.
- State, snapshot, digest, and test lenses identified the 1,024-event lifetime limit and required current-level plus pending-event serialization if the queue is to remain useful beyond one short session.
- Security/resource lenses kept event storage fixed and caller-owned, required full-batch validation before mutation, and used digest equality for refusal-state preservation.
- Video/rendering and API consumer lenses favored reusing the DSVR byte stream; a frame snapshot adds host contract questions, and callbacks cross the current non-reentrant boundary.
- Fixture/oracle, rights, build, DevOps, and performance lenses favored one authored fixture and the existing installed-consumer stage, with external expectations, no third-party ROM/firmware, and measured stage cost.
- PC Engine manual records support carefully scoped hardware facts, but cannot choose a host API. Libretro's official documentation is prior art for a deliberately frame/callback-oriented frontend and is not a DuoSpool requirement or a hardware source.
- The adversarial pass changed the input recommendation from retained append-only history to a compacted pending queue. It did not change the DSVR line-record recommendation. No further pass was expected to change the recommendation, risk, or evidence plan absent a real external consumer or a changed host-timing requirement.

---

## The agent's Discretion

The owner expressly delegated technical selection to the synthesized recommendations for these Phase 11 decisions. No owner-only gate emerged; all provisional interface choices remain revisable under the existing no-freeze decision.

## Deferred Ideas

Native host/player, physical input and focus handling, host frame assembly and presentation, owner-selected game acceptance, hardware capture, stable API/ABI, publication, and release remain outside the v1.3 scope.
