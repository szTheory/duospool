---
phase: "16"
slug: "evidence-and-documentation"
status: verified
# threats_open = count of OPEN threats at or above workflow.security_block_on severity (the blocking gate)
threats_open: 0
asvs_level: 1
created: "2026-12-10"
---

# Phase 16 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| authored report to checker | The report is untrusted prose read by `scripts/docs-check`; a withheld claim word or an unknown provenance marker crosses here. | Markdown text, provenance ids |
| mini-root to checker | A `tests/docs/` control supplies a README, AGENTS stub, and nested report to the same checker. | Markdown text |
| checker to gate | `scripts/check` treats a silent exit 0 as a dead checker and a missing file as a typed error. | Exit codes, marker lines |
| README prose to checker | `scripts/docs-check` treats every README line as untrusted text and enforces claim words, the gate line, tool names, and the bounded-support section. | Markdown text |
| README edit to repository index | A removed line or a new heading can break a line-sensitive rule elsewhere in the file. | Markdown structure |
| vendored file to gate | `hosts/libretro/libretro.h` and `hosts/libfuturo/libfuturo.h` are third-party bytes crossing into the repository and into every adapter build. | Header bytes, licence text |
| stage to helper | The stage passes a real path; the negatives pass a scratch copy that may be mutated. | File paths, header bytes |
| helper to gate exit class | A missing file or drift must return 2 (harness error), never 0. | Exit codes |
| local measurement to durable record | A local timing reading can be mistaken for a CI claim or a pass/fail criterion. | Whole-second timings |
| report to reader | A snapshot without its local-not-CI label can read as a hosted CI result. | Markdown tables |
| repository to CI | A new workflow job would add recurring cost without an owner decision. | Workflow YAML |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-16-01 | Repudiation | `docs/integration/v1.5-integration-report.md` | high | mitigate | The `DOCS_REPORT_CLAIM_WORD` rule scans the report with the existing `$claim_re`; `tests/docs/report-claim-word` holds a withheld word and the selftest deletes the tagged rule to prove it is what turns the control red. | closed |
| T-16-02 | Elevation of privilege | the new docs-check rule on a missing report | high | mitigate | The rule is guarded by `[ -f "$root/$rpt_rel" ]`; `tests/docs/report-no-e0` proves the E0-label rule fires when the file exists; `--expect` refuses an empty expectation and `checker` refuses a silent exit 0. | closed |
| T-16-03 | Tampering | report provenance ids | medium | mitigate | Every `PROV-NNNN` id is written in backticks, never as a line-leading marker; the `provenance` stage passes. | closed |
| T-16-04 | Denial of evidence | README `## Local gate` block and tool prerequisites | medium | mitigate | The gate block and tool-prerequisite paragraph are untouched; `docs-claims` and `docs-claims-negatives` pass. | closed |
| T-16-05 | Repudiation | README `## Host adapters` | high | mitigate | The section was checked against the exact `claim_re`; `sh scripts/docs-check` prints `STATUS docs ok`; `## Status` is untouched and no `Supported entries` line was started. | closed |
| T-16-06 | Tampering | vendored `libretro.h` and `libfuturo.h` | high | mitigate | `libretro_notice_ok` and `libfuturo_notice_ok` pin the body hash after the fixed notice and require the marker, SPDX, pin-pointer, grant, and copyright lines; any drift returns 2 before the harness runs. | closed |
| T-16-07 | Elevation of privilege | notice helper on a missing or mutated file | high | mitigate | Both helpers return 2 for a missing file or drift; `libretro-negatives` (controls=10) and `libfuturo-negatives` (controls=12) require the baseline to pass and each mutated copy to be rejected. | closed |
| T-16-08 | Repudiation | `docs/ci-timings.md` and the report snapshot | medium | mitigate | Every reading is labelled local and not CI; the section states no hosted run includes the stages, makes no CI row or projection, and records whole-second resolution. | closed |
| T-16-09 | Resource exhaustion | `.github/workflows/gate.yml` | medium | mitigate | No workflow file changed; the new work is `run_stage` lines inside the existing `sh scripts/check` step; the `workflow` stage passes and the workflow gate refuses an unaggregated job. | closed |
| T-16-SC | Tampering | package installs | high | mitigate | No package-manager install ran; the only third-party artifacts are the already-registered PROV-0001 and PROV-0002 vendored headers; no new dependency was added. | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|

*No accepted risks.*

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-10 | 10 | 10 | 0 | gsd-secure-phase (ASVS L1) |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-10
