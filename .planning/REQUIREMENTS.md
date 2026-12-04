# Requirements: DuoSpool

**Defined:** 2026-12-04<br>
**Milestone:** v1.2 — Owner-first Host Workflow Discovery<br>
**Core Value:** For every hardware/content profile DuoSpool claims to support, a fresh, deterministic, headless run can reproduce the machine's behavior and show the evidence (guest progress, machine time, raw video, raw audio) that backs the claim.

The owner-approved primary scenario is local play of a HuCard image the owner
is entitled to use. This milestone discovers and documents the workflow and
produces a downstream consumer recommendation. It does not implement a host or
change the existing `pce-hucard-2btn@r1` profile. The target host, exact content
source, and any public interface changes remain unresolved until evidence and
the appropriate owner decisions support them. See the
[rolling roadmap](ROLLING-ROADMAP.md) for provenance and longer-term direction.

## v1.2 Requirements

### Workflow and Host

- [ ] **WF-01**: A maintainer can follow a documented start-to-finish scenario
  for owner-operated local play, from selecting a HuCard image through an
  observable guest result, including user actions and scenario assumptions.
- [ ] **HOST-01**: The discovery record recommends one target host with a
  rationale and maps content loading, input, video/audio output, and lifecycle
  responsibilities across host and core. Any host or platform decision that
  needs owner approval is called out without implementing it.
- [ ] **CONSUMER-01**: The scenario is mapped to the existing headless runner
  and installed C consumer, with concrete integration gaps and later consumer
  needs recorded. The public API remains provisional and unchanged in v1.2.

### Content and Evidence

- [ ] **CONTENT-01**: The owner-authorized content source and handling limits
  for the scenario are documented. Game and firmware payloads stay out of the
  repository and CI unless the required rights are explicitly established; a
  hash or public link is not treated as permission.
- [ ] **EVID-01**: The scenario has an acceptance and verification plan that
  distinguishes guest progress, machine time, raw video/audio, and host
  presentation, states the independent oracle for any correctness claim, and
  treats hashes or emulator agreement as repeatability/triage only.
- [ ] **HANDOFF-01**: A downstream consumer recommendation records the user
  outcome, candidate host and content path, acceptance evidence, automated
  checks, dependencies, major failure cases, cost considerations, and owner
  gates. It is direction-setting input; no downstream consumer is implemented
  in v1.2.

## Future Requirements

- Implement a host consumer after the target host, content path, and required
  authority decisions are clear.
- Make any production frontend, platform, package, or public API/ABI changes
  only after a consumer proves the need and the owner approves the direction.
- Add separate controller or hardware/media profiles only for a named user
  outcome with an evidence plan.
- Pursue physical-hardware qualification only with explicit owner authorization,
  a defined setup, and recorded calibration and uncertainty.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Production host, UI, or emulator feature implementation | v1.2 establishes the workflow and consumer boundary only. |
| New host platform, dependency, or public API/ABI freeze | No consumer proof establishes a need or stable interface yet. |
| Changing selected or open values in `pce-hucard-2btn@r1`; adding SuperGrafx, CD-ROM², Arcade Card, regional, revision, or multitap support | These require separate user outcomes, evidence plans, and owner decisions. |
| Commercial ROMs, firmware/system cards, disc images, private saves, or third-party payloads in the repository or CI without explicit rights | A hash, citation, or public mirror does not establish permission. |
| Hardware capture, physical qualification, hosted CI changes, or publication | These are separate authority/cost gates and are not needed to document the workflow. |
| Broad accuracy or compatibility claims based on a boot, title screen, hash, or emulator agreement | These do not establish correctness without an independent oracle. |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| WF-01 | Phase 10 | Pending |
| HOST-01 | Phase 10 | Pending |
| CONSUMER-01 | Phase 10 | Pending |
| CONTENT-01 | Phase 10 | Pending |
| EVID-01 | Phase 10 | Pending |
| HANDOFF-01 | Phase 10 | Pending |

**Coverage:** All 6 v1.2 requirements map to exactly one phase.

---
*Requirements defined: 2026-12-04*\
*Last updated: 2026-12-04 after mapping the approved requirements to Phase 10.*
