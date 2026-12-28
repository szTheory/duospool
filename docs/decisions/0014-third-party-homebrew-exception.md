---
status: owner-recorded
owner-statement: Owner answered "Follow your recommendations." to the Phase 58 discuss question in the coordinator session, 2026-12-19
owner-date: 2026-12-19
research-ref: record 0005 (exception rules); Phase 58 RESEARCH.md and CONTEXT.md
reopen-if: the upstream licence or provenance changes, the bytes change, or the title would enter a release
---

# 0014: Third-party homebrew HuCard, one per-title exception

## Context and gate

Record 0005 admits a third-party fixture only through a recorded exception. This is that exception for one title, Kaiju Siege: Manhattan. The fixture manifest `fixtures/manifest/kaiju_siege_manhattan.toml` is the single binding the gate reads: it names the path, the size, the SHA-256 and the licence, and `rights-check`, `audit-history`, `fixture-check` and `baseline-check` all compare the committed bytes against it. A text blob at the admitted path, a different binary, or a size or hash change is refused by the gate.

## Options considered

| Option | Reading | Evidence label |
|--------|---------|----------------|
| A. Admit as committed bytes | Commit the exact reviewed image once; the gate stays network-free and every check binds to path + size + SHA-256 | Owner decision (see `owner-statement`) |
| B. Fetch at gate time into an uncommitted cache | No bytes enter history, but the gate would depend on the network and a fetch failure must never read as a pass | Not selected |
| C. Decline | Leave the baseline corpus authored-only | Not selected: the owner declined it |

## Decision

Option A. The exception that record 0005 asks for:

- SPDX: `MIT` (Copyright (c) 2026 Xenocide21). The upstream repository `LICENSE` is the MIT licence.
- Source: `https://github.com/xenocide21/Kaiju-Siege-Manhattan`, commit `63996ed202fd0c8a0ef93887700ca11a5993981a`, path `rom/kaiju_siege_manhattan.pce`.
- Generated parts: the image is built by the upstream `build.sh` with `hucc -O2 -fno-recursive`, so it links HuC startup and library code, a generated part whose terms are not an SPDX licence. The grant relied on is the MIT licence the publisher put on the repository.
- Hashes: size 262144 bytes; SHA-256 `bcbe1c0881e858750dd8cf16e437fe6b47801069b55d29bd857f6f3934ce8a09`.
- Redistribution: the bytes are committed at `tests/baseline/homebrew/kaiju_siege_manhattan.pce`. They never appear in a release, a CI artifact or a package.
- Owner sign-off: the statement above.

Use: one baseline entry at evidence tier E0 (repeatability of one build on one input). The row is E0 and never a support claim; it never moves a ledger entry to `supported` and is never an accuracy or compatibility claim.

Excluded: no core or runner change, no second title, and no re-fetch or update to a newer upstream commit. A size or hash change without a new exception is refused by the gate.

## Consequences and what is not decided here

- The bytes enter git history permanently. Removing them later needs a history scrub.
- The release file list must exclude this path; the release assertion checks it.
- The exception list in record 0005 gains one line naming this record.
- Not decided here: a second permissive title, owner-library breadth, or any re-fetch of this title.
