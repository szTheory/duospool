---
phase: "18"
slug: "loader-and-mapper-size-classes"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-11"
---

# Phase 18 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| content bytes → loader | An untrusted image length and byte stream cross into `ds_boot`; the length must be classified and bounded before any copy or mapper read. | Image length and bytes |
| size enum → serialized record and snapshot | The enum value is written into the CONT region and compared on restore; a renumbering would silently change existing evidence. | Size class and serialized state |
| size table → mapper read | `size_row[cls]` selects a mirror function and a byte size; a wrong or partial row could compute an index outside the image. | Bank index and image offset |
| control rule → mutated core | A test-only mutation of the live core must make the named cases red; a control that passes proves nothing. | Control rule and expected outcomes |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-18-01 | Tampering | `src/core/mapper.c` `size_row` and `ds_mapper_read` | high | mitigate | The existing bounds checks are unchanged: bank at or above `DS_BANK_LIMIT` is `DS_MAP_UNMAPPED`, offset at or above `DS_BANK_BYTES` is `DS_MAP_BAD_OFFSET`, and the computed index must be below `size_row[cls].bytes` and `DS_ROM_CAP` or the read is refused without writing the output byte. The new rows are below the cap; `accept_unmapped_banks` and the banksig rows stay green. | closed |
| T-18-02 | Tampering | `mirror_128k`, `mirror_512k` | high | mitigate | Each rule is one line (`b % 16u`, `b % 64u`) and the independent oracle computes the same rules with its own arithmetic. The 256K/384K/1M banksig rows and the `wrong-mirror` control stay green; Phase 19's `accept_*banksig` cases will compare the new rows bank by bank. | closed |
| T-18-03 | Tampering | `enum ds_size`, `src/core/serial.c` R_CONT, `src/core/snapshot.c` dec_cont | medium | mitigate | The new members are appended after `DS_SIZE_1M`, so 1/2/3 and the serialized values are unchanged; no serial version is bumped. `digest_stream_prefix` and `record_skeleton_256k` stay green, and `dec_cont` still compares `size_class` and `ds_size_bytes`. | closed |
| T-18-04 | Tampering | `ds_size_classify`, `check_cap` and the loader boundary rows | high | mitigate | `ds_size_classify` still returns `DS_SIZE_NONE` for any length that is not an exact table size; the cap, short and bank-multiple checks are unchanged and precede the size rule. The committed `size-lenient` control turns `ref_size_8192`, `ref_size_192k` and `ref_size_768k` red, and the committed `size-cap` control turns `ref_too_large_1m_plus_8k`, `ref_size_2m_too_large`, `ref_too_large_2_5m_plain` and `ref_too_large_size_max` red. | closed |
| T-18-SC | Tampering | npm/pip/cargo installs | high | accept | This phase installs no package, changes no dependency or lockfile, and adds no CI job; the existing gate's supply-chain checks are unchanged. | closed — accepted risk |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| AR-18-01 | T-18-SC | The phase adds no package, dependency, lockfile or registry fetch; the supply-chain surface is unchanged from v1.5. | DuoSpool Authors (standing delegation) | 2026-12-11 |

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
