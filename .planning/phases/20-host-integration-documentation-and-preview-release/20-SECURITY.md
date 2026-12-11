---
phase: "20"
slug: "host-integration-documentation-and-preview-release"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-11"
---

# Phase 20 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| gate-emitted synthetic bytes → host adapter load | The stage emits the Phase 19 tagged images and passes their paths to the harness/fit-check; the adapter's real load API is the only thing that can prove the size is accepted. | Fixture bytes and size |
| two independent loads → digest comparison | A determinism check is only meaningful when the two compared runs are separate sessions, not the same run hashed twice. | Frame/audio digests |
| adapter markers → gate checker | The checker is the single place that decides whether the size markers are present, exact and unique; a hollow harness must not be able to print a passing log. | Marker lines |
| docs prose → docs-check | The README and the v1.6 report are claim surfaces; a dropped E0 label or an overstated word must turn the gate red. | Claim words and E0 table |
| release script → published assets | The release packages only the owned 0BSD fixture and the core/.info/checksums/revision/notes; no private content may enter an asset. | Release assets |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-20-01 | Repudiation | `hosts/libretro/libretro_harness.c`, `hosts/libfuturo/fitcheck.c` | high | mitigate | The `--check-sizes` modes read the actual `plain-128k`/`plain-512k` bytes emitted by `ds_runner --emit`, call the real `retro_load_game`/`lf_load` API, and require success; the checker requires the exact `size=131072` and `size=524288` lines, and the negatives stages remove the 512 KiB line and change the summary so a hollow or mislabeled check fails closed. | closed |
| T-20-02 | Repudiation | the two-load digest comparison in both harnesses | medium | mitigate | The libretro mode performs a second load after `retro_deinit` plus a callback re-install and `retro_init`; the LibFuturo mode performs a second `lf_create`/`lf_load`/`lf_advance`/`lf_destroy`. Each run finalises its own SHA-256 digests, the two are compared with `memcmp`, and a mismatch prints a typed failure and exits nonzero; no single run is hashed twice as a passing comparison. | closed |
| T-20-03 | Repudiation / Information Disclosure | `README.md`, `docs/integration/v1.6-integration-report.md`, `scripts/release-preview`, `docs/releases.md` | high | mitigate | `scripts/docs-check` applies the withheld-claim-word expression and the visible `Tier`/`Does not prove` E0-table rule to the v1.6 report as well as the README; the release `PREVIEW.md` and `REVISION` state E0 integration/repeatability only with no accuracy, compatibility or support claim, and no adoption claim is made for LibFuturo. | closed |
| T-20-04 | Information Disclosure | `scripts/release-preview` assets | high | mitigate | The release copies only `duospool_libretro.so`, `duospool_libretro.info`, the owned 0BSD `consumer-io.pce`, `SHA256SUMS`, `REVISION`, `PREVIEW.md` and the tarball; the synthetic `plain-128k`/`plain-512k` images are emitted to stage scratch and are never copied into the release, and no ROM, firmware, disc image, save or credential is added. | closed |
| T-20-SC | Tampering | npm/pip/cargo installs | high | accept | This phase installs no package, changes no dependency or lockfile, adds no CI job and does not change the release mechanic beyond the generated scope text. The package-legitimacy gate is not triggered; the reserved row records that no supply-chain surface was added. | closed — accepted risk |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| AR-20-01 | T-20-SC | The phase adds no package, dependency, lockfile or registry fetch; the supply-chain surface is unchanged from v1.5. | DuoSpool Authors (standing delegation) | 2026-12-11 |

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
