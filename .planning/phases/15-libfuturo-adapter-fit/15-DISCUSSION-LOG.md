# Phase 15: LibFuturo Adapter Fit - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-09
**Phase:** 15-libfuturo-adapter-fit
**Areas discussed:** Video Format, Contract Source

---

## Video Format

| Option | Description | Selected |
|--------|-------------|----------|
| RGB24 | Direct 8-bit RGB from the 9-bit palette; no palette table; lossless at fit-check level | ✓ |
| INDEX8 | Smaller; needs a palette table | |
| GRAY8 | No colour | |

**User's choice:** Accept all
**Notes:** The fit-check frame digests depend on the format.

---

## Contract Source

| Option | Description | Selected |
|--------|-------------|----------|
| Vendor the pinned header | Apache-2.0 copy with provenance and a non-durable warning; reproducible | ✓ |
| Local clone path | No repo copy; not reproducible | |
| Vendor without warning | Reproducible but overstates durability | |

**User's choice:** Accept all
**Notes:** The pin is local/unpushed; the warning is part of the record.

---

## Claude's Discretion

- Adapter file layout and fit-check CLI.
- Exact comparison metrics.
- In-tree archive vs installed package, provided the public API is proven.

## Deferred Ideas

- LibFuturo adoption/contract change; snapshots/media import/non-frame time;
  INDEX8/GRAY8.
