---
phase: "15"
slug: "libfuturo-adapter-fit"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-10"
---

# Phase 15 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| Host → adapter | `lf_create`/`lf_load`/`lf_advance` receive content and output spans | Untrusted HuCard bytes; caller buffers |
| Adapter → core | Public DuoSpool API only | Content, input mask, machine time |
| Vendored header → build | `libfuturo.h` at pin `f13f3a8` | Hash-pinned Apache-2.0 text + provenance line |
| Fit-check log → checker | `LF_*` markers | Fixed literals; paths rejected |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-15-01 | Tampering | vendored `libfuturo.h` | high | mitigate | Re-verify commit, ancestor relation, empty remote list, and both SHA-256 values; fixed three-line notice; the stage re-checks the body hash and `PROV-0002`. | closed |
| T-15-02 | Tampering | `lf_load` content span | high | mitigate | Reject NULL/zero length (`LF_INVALID_ARGUMENT`) and >1,048,576 bytes (`LF_LIMIT_EXCEEDED`) before allocating; copy; boot; never retain the caller pointer. | closed |
| T-15-03 | Tampering | `lf_advance` output spans | high | mitigate | Preflight stride ≥768 and ≤ `SIZE_MAX/240`, video capacity ≥ stride×240, audio capacity ≥ declared samples; one computed extent; a huge stride is refused. | closed |
| T-15-04 | Tampering | malformed DSVR record | high | mitigate | Validate version 1, record size, `active_w ≤ 682`, record inside the sink, reserved zero; clip row/column; a malformed record presents black. | closed |
| T-15-05 | Tampering | input mask injection | medium | mitigate | `lf_set_input` rejects bits above bit 7 and contradictory UP+DOWN / LEFT+RIGHT with `LF_INVALID_ARGUMENT` before storing the pending mask. | closed |
| T-15-06 | Repudiation | adapter vs direct comparison | high | mitigate | Two independent conversion paths; all 60 frame digests and the whole audio digest compared; ≥2 distinct digests; the checker fails on a mismatch. | closed |
| T-15-07 | Information disclosure | fit-check log | medium | mitigate | `env -i` with scratch HOME/TMPDIR; the harness prints no paths; the stage rejects a log containing the repo, scratch, or package path. | closed |
| T-15-08 | Repudiation | gate stage registration and checker | high | mitigate | `run_stage` registration; every marker exactly once; a missing artifact or unrun stage fails closed. | closed |
| T-15-09 | Tampering | capability and refusal reporting | medium | mitigate | `LF_UNSUPPORTED` with `supported=0` for media, snapshot, hardware video, concurrent use; every media/snapshot operation observed; unloaded snapshot `LF_INVALID_ARGUMENT`. | closed |
| T-15-10 | Repudiation | `libfuturo-negatives` stage | high | mitigate | Seven log mutations produce typed failures; a passing control is `CONTROL BROKEN`; the source mutation fails `reason=geometry`; the README claim-word control is rejected. | closed |
| T-15-11 | Spoofing | adapter README | high | mitigate | Fixed required-text list plus the `docs-check` withheld-claim-word regex in `stage_libfuturo`; the negatives stage proves the check is live. | closed |
| T-15-SC | Tampering | third-party artifact copy | high | mitigate | No package-manager install; the only third-party artifact is a hash-verified Apache-2.0 file copy with a provenance row; a mismatch stops the task. | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above `workflow.security_block_on` count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

No accepted risks. Residual Info items (unused content buffer, rate-rational precision, latent stale carry, write-only local) are non-blocking and recorded in the review.

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-10 | 12 | 12 | 0 | gsd-secure-phase (ASVS L1, register authored at plan time) |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-10
