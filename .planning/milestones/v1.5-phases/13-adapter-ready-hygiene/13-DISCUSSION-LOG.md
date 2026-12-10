# Phase 13: Adapter-Ready Hygiene - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-09
**Phase:** 13-adapter-ready-hygiene
**Areas discussed:** Verification Record, LibFuturo Contract Evidence, Code-Review Item Scope

---

## Verification Record

| Option | Description | Selected |
|--------|-------------|----------|
| `passed` with waiver | Frontmatter and body both `passed`; `behavior_unverified: 1`, `overrides_applied: 1`; owner waiver (`WINDOWS.md` #6) named | ✓ |
| `human_needed` in both | Leave the phase human-needed for tooling despite the owner waiver | |
| `passed_with_waiver` | Add a distinct status value | |

**User's choice:** Accept all
**Notes:** The milestone is closed and the owner accepted the rendered-panel limitation; `passed` with the waiver recorded keeps tooling and the archived record consistent.

---

## LibFuturo Contract Evidence

| Option | Description | Selected |
|--------|-------------|----------|
| `verified` + `local:` contract_ref | Mark rows verified with `local:f13f3a8|FILE|SHA256|DATE-READ`; README states no durable public ref exists | ✓ |
| New `verified-local` status | Extend the status schema and docs-check | |
| Keep `assumed` + local ref | Only add the local contract_ref without changing status | |

**User's choice:** Accept all
**Notes:** The `local:` prefix carries the non-durable nature without a schema change; Phase 15 consumes the status.

---

## Code-Review Item Scope

| Option | Description | Selected |
|--------|-------------|----------|
| Fix four, defer IN-03 | Fix IN-01/02/04/05; defer the unreachable trailing-channel gap with a reason | |
| Fix all five now | Also make the IN-03 trailing-channel assumption explicit in code | ✓ |
| Defer all five with reasons | Leave the source untouched | |
| You decide | Delegate the disposition | |

**User's choice:** "follow ur recs" → fix all five now
**Notes:** IN-03 is unreachable with the host's `interleaved:NO` single-channel buffers; the fix is an explicit guard or zero-fill that does not change behaviour under that format. The exact mechanism is Claude's discretion.

---

## Claude's Discretion

- IN-03 mechanism: explicit `channels == 1` guard versus zero-filling remaining channels.
- Exact `local:` contract_ref token shape and any `docs-check` extension.

## Deferred Ideas

None.
