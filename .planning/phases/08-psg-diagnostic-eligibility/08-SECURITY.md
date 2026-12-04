---
phase: "08"
slug: "psg-diagnostic-eligibility"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-04"
---

# Phase 08 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| Authored fixture and pin to conformance runner | Local fixture inputs determine the test the runner executes. | Authored diagnostic bytes, manifest size and SHA-256, and runner bindings. |
| Captured observation to claim ledger | The eligibility record mediates what current runner output can support. | Fresh case verdicts, raw PCM crossing lines, and one scoped E2 link. |
| Source and build inputs to version control | Manual scans, generated ROMs, and run scratch are outside the evidence deliverables. | Project-owned evidence records and the bounded ledger edit only. |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-08-01 | Tampering | AEXP literal, fixture input, and run capture | medium | mitigate | Independent manual-and-cadence derivation, manifest size/hash check, fresh positive and exact wrong-divisor control, and fail-closed record assertions; see `08-01-PLAN.md` and `08-ELIGIBILITY.md`. | closed |
| T-08-02 | Repudiation | Scoped E2 ledger record and Phase 7 verification | medium | mitigate | Attributable raw group lines and case results are recorded; the exact scoped link, assumed/open status, and current Phase 7 fingerprint passed verification. | closed |
| T-08-03 | Information disclosure | Source material and generated fixture | medium | mitigate | Reused the authored 0BSD fixture and pinned citation records; no manual scan or generated ROM was added, and task scratch was cleaned. | closed |
| T-08-SC | Tampering | Tool supply chain | low | accept | Accepted residual risk: this phase uses the existing repository toolchain without adding packages; it does not independently qualify that pre-existing toolchain. | closed |

*Status: open · closed.*
*Severity: critical > high > medium > low — only open threats at or above `workflow.security_block_on` count toward `threats_open`.*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party).* 

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| AR-08-01 | T-08-SC | Existing repository toolchain only; this phase adds no package installation, so qualifying the wider toolchain is outside this phase. | Project plan | 2026-12-04 |

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-04 | 4 | 4 | 0 | Codex, ASVS L1 plan-time mitigation check |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-04
