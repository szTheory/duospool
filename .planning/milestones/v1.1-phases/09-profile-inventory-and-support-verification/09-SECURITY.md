---
phase: "09"
slug: "profile-inventory-and-support-verification"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-04"
---

# Phase 09 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| Ledger to inventory renderer | Profile and ledger TOML are parsed as data, validated by existing ledger rules, then rendered as Markdown. | Claim statements, evidence and source references |
| Repository paths to Markdown links | Only validated repository-relative files may become local links; symlink components and generated output paths are excluded. | Tracked path names and citation references |
| README policy to published support boundary | Visible Markdown is checked against the current profile, inventory target, supported IDs and evidence limits. | README Status section and inventory link |

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-09-01 | Tampering | Ledger or snapshot | medium | mitigate | Existing ledger validation, terminal parser sentinel, deterministic byte comparison, omission and stale-status controls; `profile-inventory-negatives` passes. | closed |
| T-09-02 | Tampering / elevation | Markdown and path handling | medium | mitigate | Markdown escaping, tracked regular-file allowlist, symlink-component rejection, inert URL references; controls cover untracked/build paths, comments and outside-root symlinks. | closed |
| T-09-03 | Repudiation | README or timing record | medium | mitigate | `docs-check` enforces visible support clauses and IDs; exact link-omission control and durable gate evidence are present. | closed |
| T-09-04 | Information disclosure | Evidence links and captures | medium | mitigate | Inventory links are restricted to safe project files; generated outputs are excluded and task-owned temporary captures are scheduled for cleanup. | closed |
| T-09-SC | Tampering | Tool supply chain | low | accept | No dependency was added. The existing POSIX tools and repository parser remain required local-gate inputs; the phase plan records this bounded toolchain risk. | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| R-09-SC | T-09-SC | Existing POSIX utilities and the project parser are trusted local-gate prerequisites; adding a new parser dependency would expand the supply-chain surface without a demonstrated need. | DuoSpool project owner through the approved Phase 09 plan | 2026-12-04 |

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-04 | 5 | 5 | 0 | Codex phase review |

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-04

## Security Audit 2026-12-04

| Metric | Count |
|---|---|
| Threats found | 5 |
| Closed | 5 |
| Open | 0 |
