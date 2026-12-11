---
phase: "19"
slug: "synthetic-fixtures-and-conformance"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-11"
---

# Phase 19 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| generated fixture bytes → manifest hash | The gate emits synthetic bytes and a host tool hashes them; the manifest must match exactly or a changed generator is silently accepted. | Fixture bytes and SHA-256 |
| independent oracle → banksig verdict | The expected first/last byte of every window bank comes from an awk implementation that shares no code with the core or the generator. | Bank signatures |
| case fixture key → used list → manifest | A case puts a recipe in the fixture used list; a manifest entry with no case is stale, and a used recipe with no entry is unlisted. | Recipe names and manifest rows |
| control rule → mutated core | A test-only mutation of the live core must turn the named case red; a control that passes proves nothing. | Control rules and expected outcomes |
| ledger pin → case pin | A `TEST:` pin must resolve to a required case that pins the ledger id back. | Ledger IDs and case pins |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-19-01 | Tampering | `tests/conformance/synth.c`, `fixtures/manifest/plain_128k.toml`, `plain_512k.toml` | high | mitigate | `scripts/conformance-run fixtures` hashes the bytes of `ds_runner --emit plain-128k`/`plain-512k` with the host sha tool into `build/gate/fixtures.used`, and `scripts/fixture-check` compares size and sha256 with the manifest; a changed generator, wrong recipe or undocumented image turns the stage red (`FIX_HASH_MISMATCH`, `FIX_SIZE_MISMATCH`, `FIX_UNLISTED`, `FIX_STALE`). Both entries carry `kind = "synthetic"`, `licence = "0BSD"`, `redistribution = "generated-not-committed"` and a `verdict_source` literal; no game or firmware bytes are committed. | closed |
| T-19-02 | Repudiation | `accept_128k_banksig`, `accept_512k_banksig`, `kind_banksig` | high | mitigate | The expected rows come from `tests/conformance/mirror-oracle.awk`, which carries its own arithmetic (`b % 16`, `b % 64`) and its own tag formula and refuses to judge if the ledger clause drifts (`ORACLE_RULE_TEXT_DRIFT`). Each case asserts first and last byte of all 128 banks (256 assertions), and the `wrong-mirror-128k`/`wrong-mirror-512k`/`bank-off-by-one-128k` controls prove the comparison can fail. | closed |
| T-19-03 | Repudiation | `tests/controls/wrong-mirror-128k`, `wrong-mirror-512k`, `bank-off-by-one-128k`, `size-class-off-by-one` | medium | mitigate | `scripts/control-mutate` requires each anchor to occur exactly once and exits 2 otherwise; `controls_mode` requires every EXPECT id to be guest_failure and prints `CONTROL NAME RED_OK`, otherwise the conformance stage fails with `CONTROL NAME NOT_RED`. The existing `wrong-mirror`, `size-lenient` and `size-cap` controls stay RED_OK. | closed |
| T-19-04 | Repudiation | `ledger/entries/LED-LOAD-0006.toml`, `LED-LOAD-0007.toml`, the new case `pins` | medium | mitigate | `scripts/inventory-check` resolves both directions: a `TEST:ID` pin must name a required case (`INV_PIN_UNRESOLVED`, `INV_NOT_REQUIRED`), and a case `pins` entry must name a ledger id whose `pinning_test` is exactly `TEST:that-case` (`INV_PIN_BACKLINK`). The claim inventory is regenerated and `profile-inventory --check` passes. | closed |
| T-19-SC | Tampering | npm/pip/cargo installs | high | accept | This phase installs no package, changes no dependency or lockfile, adds no CI job and no release. The package-legitimacy gate is not triggered; the reserved row records that no supply-chain surface was added. | closed — accepted risk |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| AR-19-01 | T-19-SC | The phase adds no package, dependency, lockfile or registry fetch; the supply-chain surface is unchanged from v1.5. | DuoSpool Authors (standing delegation) | 2026-12-11 |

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
