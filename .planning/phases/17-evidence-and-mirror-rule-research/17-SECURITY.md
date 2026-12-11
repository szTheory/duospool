---
phase: "17"
slug: "evidence-and-mirror-rule-research"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-11"
---

# Phase 17 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| ledger text → oracle verdict | The oracle reads the ledger statement as its rule source; a drifted clause is an untrusted input to the verdict. | Rule text and bank arithmetic |
| ledger → claim inventory | The inventory is a projection of the ledger; a stale projection can hide an unqualified claim. | Ledger status and claim counts |
| ledger pins ↔ conformance cases | A one-sided pin breaks the traceability link between a claim and its test. | Pin IDs and case IDs |
| external emulator sources → repository | Emulator code and content are untrusted for provenance and rights; only their stated behaviour may inform a `CODE` source label. | Source labels and short facts, no code or content |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-17-01 | Tampering | `tests/conformance/mirror-oracle.awk` vs `LED-LOAD-0006/0007` | high | mitigate | The oracle guards each clause literally and exits 1 with `ORACLE_RULE_TEXT_DRIFT` on a reword; its arithmetic is its own (`b % 16`, `b % 64`), not a copy of the clause; the Task 1 drift control proves the guard is live. | closed |
| T-17-02 | Repudiation | `ledger/REQUIRED`, `pinning_test`, case `pins` | medium | mitigate | `scripts/inventory-check` enforces both pin directions; the new entries use `PENDING:19` (skipped, not unresolved), `ref_size_768k` pins `LED-LOAD-0004`, and `ref_size_512k` stops pinning it; `sh scripts/check --stage inventory` passed. | closed |
| T-17-03 | Repudiation | `docs/claim-inventory/pce-hucard-2btn-r1.md`, README | high | mitigate | The inventory was regenerated with `profile-inventory --render` and checked byte-for-byte by `--check`; `docs-check` passed; no entry moved to `supported`. | closed |
| T-17-04 | Information Disclosure | repository tree, ledger `sources` | high | mitigate | Emulator sources were read as leads only; the ledger records `CODE`/`REPORT` labels and short facts, no copied code or content; no ROM, firmware, disc image or save was added; the phase-boundary check saw no `fixtures/` change. | closed |
| T-17-SC | Tampering | npm/pip/cargo installs | high | accept | This phase installs no package and changes no dependency, lockfile, or registry fetch; the existing gate's supply-chain checks are unchanged. | closed — accepted risk |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| AR-17-01 | T-17-SC | The phase adds no package, dependency, lockfile or registry fetch; the supply-chain surface is unchanged from v1.5. | DuoSpool Authors (standing delegation) | 2026-12-11 |

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-11 | 5 | 5 | 0 | gsd-secure-phase (L1, ASVS 1) |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-11
