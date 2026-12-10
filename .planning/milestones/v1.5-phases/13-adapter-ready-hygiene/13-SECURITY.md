---
phase: "13"
slug: "adapter-ready-hygiene"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-09"
---

# Phase 13 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| Gate marker log → checker | `consumer-proof` emits markers; `native-host-check` / `scripts/check` decide pass | Untrusted log text; fixed literals only |
| Integration record → docs-check | `MISMATCHES.tsv` rows carry a local contract_ref | Pinned header path, SHA-256, date; no contract text copied |
| Audio callback → device buffer | Multi-buffer `AudioBufferList` from the host | Raw PCM; channel count from the device |
| Observation record → poller | `native-ui-observation` read by the proof harness | Proof-only status text |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-13-01 | Tampering | scripts/native-host-check (marker inventory) | medium | mitigate | Fail-closed exact-match inventory: each required step (`grep -qx`), marker (`grep -c == 1`) and line (`grep -Fxc == 1`) appears exactly once; duplicates and omissions are typed failures. | closed |
| T-13-02 | Tampering | scripts/consumer-proof (native all loop) | medium | mitigate | Fixed-literal marker emission with quoted paths; the checker re-verifies the picker markers and the all-mode step total independently. The total was corrected from the plan's 45 to the measured 44 (review BL-01). | closed |
| T-13-05 | Tampering | consumer/macos/AudioRender.c (multi-buffer interleave) | medium | mitigate | Explicit `channels != 1u` guard zero-fills and continues before any sample write; a hostile channel count cannot overrun `mData` or write the wrong channel. Guard-skipped requests are counted as underflow (review WR-03). | closed |
| T-13-06 | Elevation | consumer/macos/HostMedia.m (ring init) | medium | mitigate | `atomic_init(&_ring->staleCallbacks, 0u)` on every init path plus the fail-closed early return removes the uninitialized-atomic read (IN-02). | closed |
| T-13-07 | Tampering | consumer/macos/MachineSession.m (observation record) | low | mitigate | Sibling `native-ui-observation.tmp` + `rename()`, with `unlink` on short-write and rename failure, so a poller never reads a truncated record. | closed |
| T-13-08 | Tampering | scripts/docs-check (contract_ref) | medium | mitigate | The extended grammar keeps exactly four `\|`-separated fields, a non-empty FILE, a 64-char lowercase-hex SHA-256, and a YYYY-MM-DD date inside the conjunction; the per-line cap is 520 with a 521-char boundary control and a malformed-`local:` control. | closed |
| T-13-09 | Repudiation | docs/integration/libfuturo/README.md | low | mitigate | The `claim_re` scan flags withheld claim words; the refreshed section avoids them and records the pin as non-durable. | closed |
| T-13-10 | Repudiation | .planning/milestones/v1.4-phases/12-native-macos-local-play/12-VERIFICATION.md | medium | mitigate | `gsd_run verification status` recomputes the v4 covered-input digest and fails closed to `stale`; the digest is tool-computed and was refreshed after the review fixes. | closed |
| T-13-11 | Repudiation | .planning/WINDOWS.md | low | mitigate | Item 5 is closed only after checking the actual `vdc.c`/`beam.c` call sites; the ledger mutation goes through `gsd_run windows fixed` so counts cannot drift. | closed |
| T-13-SC | Tampering | npm/pip/cargo installs | high | mitigate | This phase installs no packages and copies no external text; the reserved supply-chain row is retained but no package-legitimacy gate fires. | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above `workflow.security_block_on` count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

No accepted risks.

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-09 | 10 | 10 | 0 | gsd-secure-phase (ASVS L1, register authored at plan time) |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-09
