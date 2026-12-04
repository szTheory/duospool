# Phase 10: Owner-first Host Workflow Discovery - Pattern Map

**Mapped:** 2026-12-04  
**Files analyzed:** 1 phase deliverable  
**Analogs found:** 3 / 1 deliverable; no exact local-play handoff exists.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `.planning/phases/10-owner-first-host-workflow-discovery/10-WORKFLOW-DISCOVERY.md` | workflow and architecture handoff | source-linked synthesis: owner decisions, repository observations, official platform facts, and proposals become a scenario and evidence matrix | `.planning/milestones/v1.1-phases/09-profile-inventory-and-support-verification/09-GATE-EVIDENCE.md` | partial; strong evidence-record structure, but no interactive host or start-to-finish play scenario |

## Pattern Assignments

### `10-WORKFLOW-DISCOVERY.md` (workflow and architecture handoff, source-linked synthesis)

**Primary analog:** `.planning/milestones/v1.1-phases/09-profile-inventory-and-support-verification/09-GATE-EVIDENCE.md`

The Phase 9 evidence record separates its subject into concrete sections and reports exact observations, then states the limits of those observations. Its control table at lines 16-30 is a useful pattern for listing scenario branches without collapsing their outcomes:

```markdown
## Positive and negative controls

The direct control captures preserve the checker output and exit code:

| Control | Exit | Exact output |
| --- | ---: | --- |
| Inventory positive | 0 | `STATUS profile inventory ok` |
| Inventory omitted row | 1 | `PROFILE_INVENTORY_DRIFT` |
```

Adapt this to distinguish a successful local selection and observable result from cancel, unsupported input, and unresolved owner-content cases. The workflow document should report user actions and expected outcomes, not claim that a command or UI exists today.

The evidence record also states the environment and raw-evidence boundary before making a conclusion (lines 67-87):

```markdown
## Full gate and environment

Baseline and final both used `/usr/bin/time -p sh scripts/check --timing` with no stage or selftest selector, in a fresh checkout with build outputs absent.

Both full gates exited 0 and ended in `CHECK RESULT PASS`. The 28.46-second difference is one pair of cold runs and is within full-run noise; it is not evidence of a reliable speedup.
```

For Phase 10, preserve the analogous boundary: say whether a statement is an owner decision, repository observation, official-source fact, proposal, or unknown; name the oracle for each acceptance dimension; explain what the evidence cannot establish. Keep claims about guest progress, machine time, raw video/audio, host presentation, and rights separate. Do not copy Phase 9's timing-heavy layout unless Phase 10 actually runs measurements.

**Secondary analog:** `.planning/milestones/v1.1-phases/09-profile-inventory-and-support-verification/09-VERIFICATION.md`

Its observable-truth table at lines 50-59 gives a compact, useful pattern for connecting a claim to status and evidence:

```markdown
| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 3 | `sh scripts/check` runs every new checker and required diagnostic case through the existing gate. Each has a negative control that produces the intended failure. | VERIFIED | The four focused inventory/docs stages passed, including omission, stale-status, hidden-comment, and outside-root symlink controls. |
```

The requirement coverage table at lines 122-130 ties each requirement to its evidence. In the workflow handoff, adapt this idea as one acceptance/evidence matrix that names the observable, the independent oracle or negative control, and the current seam/limitation. Avoid verification-report machinery such as scores, covered-file digests, or final status; those belong in the phase verification artifact.

### Evidence vocabulary

**Analog:** `docs/decisions/0008-evidence-tier-policy.md`

The decision's tier definitions and explicit rule that structural checks do not establish truth are relevant to the handoff's evidence matrix (lines 13-15 and 26-36):

```markdown
- E0 proves repeatability only and never counts toward `supported`.
- E4 never backs a correctness claim and never counts toward `supported`...
- A `supported` entry needs at least one E1, E2 or E3 item.
...
The check enforces structure, not truth.
```

Use the project's existing vocabulary when describing authored fixture judgments, cited literal expectations, hardware measurements, repeatability, and emulator differential. Do not define a new evidence tier or promote a hash, screenshot, successful boot, or emulator match into an independent correctness oracle.

## Shared Patterns

### Preserve provenance and uncertainty

**Sources:** `AGENTS.md`; Phase 9 `09-GATE-EVIDENCE.md:67-87, 102-112`; `docs/decisions/0008-evidence-tier-policy.md:13-36`.

- Mark owner choices, source-backed facts, code observations, recommendations, and unknowns distinctly.
- Link repository evidence near the claim it supports. Link official AppKit/AVFAudio documentation for framework roles; do not infer a deployment target or consumer API from those pages.
- Keep the owner-selected local image, provenance, format declarations, and content-specific guest response unresolved until confirmed.
- State that a content hash is an identifier/repeatability datum, not rights evidence or a correctness oracle.

### Separate machine observations from host presentation

**Sources:** Phase 10 `10-CONTEXT.md`; Phase 10 `10-RESEARCH.md`; `docs/decisions/0008-evidence-tier-policy.md`.

Keep independent rows for guest progress, machine time, raw video, raw audio, host presentation, and refusal/lifecycle behavior. For each, name the present runner/API seam and its limitation, plus the future oracle or control. A plausible screenshot or audible output is presentation evidence; it does not replace raw machine evidence.

## No Analog Found

| File | Role | Data Flow | Reason |
|------|------|-----------|--------|
| The owner-operated HuCard play scenario within `10-WORKFLOW-DISCOVERY.md` | workflow narrative | user actions and host/core responses | Existing records cover tests, decisions, or verification; no tracked document specifies a desktop session from local image selection through a content-specific guest response. The exact image and response are also intentionally unresolved. |
| A future interactive host proof inside `10-WORKFLOW-DISCOVERY.md` | consumer-boundary handoff | request/response and event-driven behavior | The current C API cannot expose live input after stepping or public raw video. Keep Phase 10 from inventing an interface; require a separately approved installed-consumer proof to include the smallest explicitly provisional candidate surface, without using private runner internals or freezing compatibility. |

## Metadata

**Analog search scope:** `.planning/milestones/v1.1-phases/09-profile-inventory-and-support-verification/`, `docs/decisions/`, `AGENTS.md`, and the Phase 10 context/research.  
**Tracked-source check:** All named analogs were confirmed by `git ls-files`; no ignored runtime mirror is referenced.  
**Project skills:** `.codex/skills/` and `.agents/skills/` were absent.  
**Pattern extraction date:** 2026-12-04
