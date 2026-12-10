---
phase: "14"
slug: "libretro-core"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-09"
---

# Phase 14 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| Frontend → core | `retro_load_game` receives a content pointer and size | Untrusted HuCard bytes; bounded to 1 MiB |
| Core → frontend | Video/audio/input callbacks and the export table | DSVR-derived pixels, s16 PCM, a 32-bit pad mask |
| Vendored header → build | `libretro.h` from upstream | Hash-pinned MIT text + one provenance line |
| Gate log → checker | Harness `LIBRETRO_*` markers | Fixed literals; paths rejected |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-14-01 | Spoofing | module export table and dlsym | medium | mitigate | The harness resolves all 25 exact `retro_*` names and fails on NULL; hidden visibility keeps the export table to the ABI; the test-only diagnostic is excluded from a product build. | closed |
| T-14-02 | Tampering | `retro_load_game` content copy | high | mitigate | Non-NULL game/data, reject zero length and >1 MiB before allocating, copy, boot, return false on refusal, never retain the frontend pointer. | closed |
| T-14-03 | Tampering | vendored `libretro.h` | medium | mitigate | Verify the pinned commit, 384,327 bytes, SHA-256 `469b0fbe…`; record both hashes in PROVENANCE.md; preserve the MIT notice. | closed |
| T-14-04 | Tampering | DSVR record parser | high | mitigate | Validate version 1, `rec_bytes`, reserved zero, record inside the sink, `active_w ≤ 682`; clip row/column; a malformed record presents black and never reads out of bounds. | closed |
| T-14-05 | Tampering | PCM conversion | medium | mitigate | Require `bytes == count*8`, `count ≤ 2048`, `lost == 0`; `uint64_t` conversion into a fixed buffer; one batch call. Residual: a short batch return is ignored rather than retained (E0 integration; a future improvement is a bounded queue). | closed |
| T-14-06 | Tampering | input event push | medium | mitigate | Poll once per run; push only on a mask change at the last machine time; check the push status; release with zero; contradictory D-pad pairs are sanitized before the push. | closed |
| T-14-07 | Tampering | reset and unload lifecycle | high | mitigate | Copy content at load; reset re-boots from the copy; a failed reset releases and marks unloaded; unload/deinit free once and zero the singleton; a second cycle with equal digests proves no stale state. | closed |
| T-14-08 | Repudiation | gate checker and negatives | high | mitigate | Every marker exactly once, `--sample`, each mutation produces a typed `LIBRETRO_RESULTS FAIL reason=`, a passing control is `CONTROL BROKEN`, exit 2 for a missing module/harness/checker. | closed |
| T-14-09 | Information disclosure | harness log | medium | mitigate | `env -i` with scratch HOME/TMPDIR; reject a log containing the repo, scratch, or package path; the harness prints no paths. | closed |
| T-14-SC | Tampering | third-party artifact copy | high | mitigate | No package-manager install; the only third-party artifact is a hash-verified MIT file copy with a provenance row; a mismatch stops the task. | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above `workflow.security_block_on` count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

No accepted risks. The T-14-05 short-return residual is recorded in the register, not accepted as a claim.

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
