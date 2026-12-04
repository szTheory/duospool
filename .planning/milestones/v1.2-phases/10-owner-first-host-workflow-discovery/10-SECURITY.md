---
phase: "10"
slug: "owner-first-host-workflow-discovery"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-04"
---

# Phase 10 — Security

> Security review for the documentation-only host workflow discovery.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| Local file to future host | The owner selects a local file; contents, size, and metadata are untrusted until checked. | Local path and HuCard bytes |
| Future host to deterministic core | The host supplies bounded bytes and explicit profile/content declarations. | Image bytes and declared machine configuration |
| Local session to evidence, repository, and CI | Paths and payloads must not escape the local handling scope by default. | Optional local observations; no game/firmware payload by default |

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-10-01 | Denial of service / Tampering | File and declaration admission | medium | mitigate | The discovery handoff requires a fixed upper read bound before allocation, explicit declarations, and refusal of oversized, malformed, unsupported, or ambiguous content without transforming it (`10-WORKFLOW-DISCOVERY.md`, steps 3-4 and CONTENT-01). This closes the Phase 10 documentation requirement; a future host still needs runtime implementation and separate verification. | closed |
| T-10-02 | Information disclosure | Path, artifact, and payload handling | medium | mitigate | The handoff requires read-only source handling, no selected-path logging or managed payload copy by default, local removable evidence, and separate rights before repository/CI payload use (`10-WORKFLOW-DISCOVERY.md`, steps 8 and CONTENT-01). This closes the Phase 10 documentation requirement; runtime behavior is a future consumer obligation. | closed |
| T-10-SC | Tampering | Tool supply chain | low | accept | The phase installs no tools, adds no dependency, and uses the existing project gate. This plan-level residual risk is below the configured high block threshold. | open — below high threshold (non-blocking) |

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| AR-10-01 | T-10-SC | Existing local GSD and repository verification tooling is used without installing or adding dependencies; the remaining low-severity process risk does not block this documentation phase. | Phase 10 plan disposition | 2026-12-04 |

*The plan disposition is recorded as an agent recommendation, not as a new owner decision.*

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-04 | 3 | 2 | 1 | Codex phase workflow |

The one open item is low severity and below the configured high blocking threshold; the frontmatter `threats_open: 0` counts only blocking threats.

## Sign-Off

- [x] All threats have a disposition
- [x] Accepted risk is documented in the Accepted Risks Log
- [x] `threats_open: 0` at the configured high blocking threshold
- [x] `status: verified` set in frontmatter

**Approval:** Verified 2026-12-04. The two medium threats are mitigated for the Phase 10 documentary objective. They do not claim runtime protections; future consumer implementation must honor and verify the handoff requirements.
