# Phase 10: Owner-first Host Workflow Discovery - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md - this log preserves the alternatives considered.

**Date:** 2026-12-04
**Phase:** 10-Owner-first Host Workflow Discovery
**Areas discussed:** Host direction; local content path and handling; existing consumer and evidence seams

---

## Host direction

| Option | Description | Selected |
|--------|-------------|----------|
| macOS-native first | Uses the current arm64 environment and avoids a third-party host library, but limits the first playable host to macOS. | Agent recommendation accepted |
| Cross-platform SDL3 first | Keeps the host in C and broadens desktop ports, but adds a dependency plus packaging and platform-test work. | |
| You decide | Recommend one from the evidence and keep platform and dependency approval explicit before implementation. | User choice; follow the recommendation |

**User's choice:** "You decide," followed by "Follow your recommendations." The agent recommendation is a native macOS first host direction for the later consumer.
**Notes:** This is a direction-setting recommendation only. No host, package, dependency or public API is implemented in Phase 10.

---

## Local content path and handling

| Option | Description | Selected |
|--------|-------------|----------|
| Owner-selected local image | A local image the owner is entitled to use exercises the approved play scenario; the exact file and format declaration remain open. | Recommended for later local play |
| Local dump from a physical HuCard | Adds reader and dump-tool steps and needs its own supported format and user outcome. | Not selected; deferred |
| Authored diagnostic fixture | Provides repeatable automated guest checks but is not the owner's play content. | Automated checks only |

**User's choice:** Not asked. The local-play scenario is already owner-approved; the exact content source remains unresolved as allowed by CONTENT-01.
**Notes:** No game or firmware payload is added to the repository or CI. A hash is an identifier, not permission or correctness evidence.

---

## Existing consumer and evidence seams

| Option | Description | Selected |
|--------|-------------|----------|
| Headless runner | Bounded scripted input and separate progress, time, raw video, PSG and PCM artifacts. | Use as scripted reference |
| Installed C consumer | Independent installed-package and fixture-verdict proof; it has no live input or public raw-video presentation. | Use as package/API reference |

**User's choice:** Not asked. This is a code and evidence inventory, not a product choice.
**Notes:** Interactive use requires later proof of live input and raw-video access. The current public API is provisional and remains unchanged in this phase.

---

## the agent's Discretion

- Recommend a native macOS host first for the subsequent interactive consumer, based on existing macOS arm64 evidence, and keep implementation and packaging approval outside Phase 10.
- Keep the exact image, source/provenance, format values and content-specific success action as explicit owner confirmations for a later scope.

## Deferred Ideas

- Implement the host or alter the public API/profile.
- Add SDL3, expand supported package platforms, add hosted CI, use third-party game/firmware content, capture physical hardware, or publish a release.
