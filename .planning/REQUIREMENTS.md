# Requirements: DuoSpool

**Defined:** 2026-12-10
**Core Value:** For every hardware/content profile DuoSpool claims to support, a fresh, deterministic, headless run can reproduce the machine's behavior and show the evidence — guest progress, machine time, raw video, raw audio — that backs the claim.

## v1 Requirements

### Loader and mapper

- [x] **LOAD-01**: A 128 KiB plain HuCard image is accepted and classified as its own size class.
- [x] **LOAD-02**: A 512 KiB plain HuCard image is accepted and classified as its own size class.
- [x] **LOAD-03**: The 128 KiB and 512 KiB bank-mirror rules are implemented and match an independent oracle.
- [x] **LOAD-04**: Unsupported sizes and boundaries still return the typed loader refusals, with negative controls.

### Evidence

- [x] **EVID-01**: Ledger entries record the 128 KiB and 512 KiB mirror rules with their evidence tier, source, and pins.
- [x] **EVID-02**: The claim inventory and profile records stay accurate; no unqualified compatibility claim is added.

### Fixtures and conformance

- [x] **FIX-01**: `plain_128k` and `plain_512k` synthetic fixtures carry bank tags, manifest hashes, and provenance.
- [x] **FIX-02**: Conformance cases cover both sizes, mirror signatures, tracer reads, and boundary refusals.
- [x] **FIX-03**: Negative controls (wrong mirror, off-by-one, wrong size) turn the gate red.

### Host integration

- [x] **INT-01**: The libretro adapter loads and boots 128 KiB and 512 KiB content within its existing cap.
- [x] **INT-02**: The LibFuturo adapter/fit-check accepts the new sizes through the public API or records the same bounded limit.

### Documentation and release

- [x] **DOC-01**: README, the rolling roadmap, the integration report, and release notes state the new scope under E0.
- [x] **DOC-02**: `v1.6-preview.1` ships the new size classes for a Deck smoke test.

## Future Requirements

- **MAP-01**: Special HuCard mappers (SF2, Populous, Tennokoe, Arcade Card, MCGenjin) as separate mapper rules with their own evidence and fixtures.
- **CD-01**: CD-ROM² / Super CD-ROM² / Arcade Card support after separate media, firmware, storage, security, and fixture-rights decisions.
- **SGX-01**: SuperGrafx as a separate profile with HuC6270/HuC6202 work.
- **INP-01**: Multitap/turbo input as a separate profile with an independent protocol oracle.
- **SNAP-01**: Public snapshot/restore and save states.
- **VID-01**: Bonk's black-screen core triage once a rights-clean reproduction and deeper core video evidence are available.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Special HuCard mappers | The plain mapper only; each mapper needs its own evidence and fixture. |
| CD-ROM² / Super CD-ROM² / Arcade Card | Media, firmware, storage, security, and rights gates. |
| SuperGrafx | Separate hardware profile and composition work. |
| Multitap/turbo | Owner profile-scope decision and an independent protocol oracle. |
| Save states/rewind/run-ahead | Not required for the size-class outcome. |
| Broad compatibility or accuracy claims | The milestone stays at E0 repeatability/integration evidence for the named profile. |

## Traceability

Which phases cover which requirements. Updated during roadmap creation.

| Requirement | Phase | Status |
|-------------|-------|--------|
| LOAD-01 | Phase 18 | Complete |
| LOAD-02 | Phase 18 | Complete |
| LOAD-03 | Phase 18 | Complete |
| LOAD-04 | Phase 18 | Complete |
| EVID-01 | Phase 17 | Complete |
| EVID-02 | Phase 17 | Complete |
| FIX-01 | Phase 19 | Complete |
| FIX-02 | Phase 19 | Complete |
| FIX-03 | Phase 19 | Complete |
| INT-01 | Phase 20 | Complete |
| INT-02 | Phase 20 | Complete |
| DOC-01 | Phase 20 | Complete |
| DOC-02 | Phase 20 | Complete |

**Coverage:**
- v1 requirements: 13 total
- Mapped to phases: 13
- Unmapped: 0

---
*Requirements defined: 2026-12-10*
*Last updated: 2026-12-10 after v1.6 roadmap creation*
