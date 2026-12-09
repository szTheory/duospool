# Phase 13: Adapter-Ready Hygiene - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning

<domain>
## Phase Boundary

Close the v1.4 gate coverage holes, reconcile the verification and broken-window
records, refresh the LibFuturo integration record against the current local
header pin, and disposition the bounded IN-01..IN-05 code-review items. No
adapter is built in this phase; it makes the gate, records, and integration
notes trustworthy before Phases 14 and 15 depend on them. No behaviour change
beyond the listed defects.

</domain>

<decisions>
## Implementation Decisions

### Gate Coverage
- Add `ui-shell` to the `consumer-proof native … all` mode loop and require the
  five `NATIVE_APP_PICKER_*` markers in `scripts/native-host-check`, so a gate
  that skips the app-seam check fails instead of passing silently. No new stage.
- Replace the `lifecycle_device_callback` same-snapshot `callbacks > 0`
  assertion with a bounded deterministic wait for the first callback; fail only
  on timeout. The tracer and media stages already observe the callback
  independently.

### Verification Record
- Record `12-VERIFICATION.md` as `passed` in both frontmatter and body, with
  `behavior_unverified: 1`, `overrides_applied: 1`, and the owner waiver
  (`WINDOWS.md` #6) named — **Reversibility:** costly — the status is consumed by
  `init.manager`, the v1.4 audit, and the archived milestone record, so a later
  change needs a coordinated record update.
- Repoint `covered_files` to the archived
  `.planning/milestones/v1.4-phases/12-native-macos-local-play/` paths and
  recompute `covered_digest`.
- Close `WINDOWS.md` #5 as fixed with code evidence: `src/core/vdc.c` starts the
  LENR and DVSSR transfers and `ds_vdc_flag` has `beam.c`/`vdc.c` callers.

### LibFuturo Contract Evidence
- Mark the `MISMATCHES.tsv` rows `verified` with a
  `local:f13f3a8|FILE|SHA256|DATE-READ` contract_ref whose `local:` prefix
  states the pin is not durable — **Reversibility:** costly — `scripts/docs-check`
  validates the contract_ref shape and Phase 15 consumes the status, so changing
  the representation later touches every row and the checker.
- Add a README section stating no durable public ref exists and the pin must be
  re-verified before reliance.
- Pin values: header SHA-256
  `f02dfea378c724a1ba752ec262604d2c937cb6140f155889e5314dcc18d4bc9c`,
  `docs/contract.md` SHA-256
  `dab2463445469956236e85a460ae9a9bc1a5b0ceda14e1653f06bb47deb320bc`,
  date read 2026-12-09.

### Code-Review Scope
- Fix all five IN-01..IN-05 items this phase: remove dead frame-assembler
  fields (IN-01), initialize atomics on the partial-init path (IN-02), make the
  multi-buffer trailing-channel assumption explicit (IN-03), use temp+rename for
  `native-ui-observation` (IN-04), and compute the fixture case count instead of
  the hard-coded `cases=10` (IN-05).
- IN-03 is unreachable with the host's `interleaved:NO` single-channel buffers;
  the fix makes the assumption explicit (guard or zero-fill) without changing
  behaviour under the host's format.

### Decided autonomously
- [Gate] Q: "How should the app-seam mode enter the gate?" → Selected: "Add `ui-shell` to the `all` loop and require the `NATIVE_APP_PICKER_*` markers in `scripts/native-host-check`, no new stage" — one loop entry plus marker-list lines; no build or package change.
- [Gate] Q: "How to remove the device-callback flake?" → Selected: "Bounded deterministic wait for the first callback, fail only on timeout" — one assertion helper; the tracer and media stages already observe the callback.
- [Records] Q: "How to close `WINDOWS.md` #5?" → Selected: "Mark fixed with code evidence from `vdc.c` and `ds_vdc_flag` callers" — a ledger status edit, reversed by setting it open again.
- [Records] Q: "How to fix the `12-VERIFICATION.md` paths?" → Selected: "Repoint `covered_files` to the archived phase paths and recompute `covered_digest`" — path list and digest recompute only.
- [Docs] Q: "How to pin the local LibFuturo header?" → Selected: "Record `f13f3a8` with header and contract SHA-256 and date read in each contract_ref" — a docs row edit; no dependency or code change.

### Claude's Discretion
- The exact IN-03 mechanism (an explicit `channels == 1` guard versus zero-filling
  the remaining channels) is left to implementation; either is acceptable as long
  as behaviour under the host's single-channel format is unchanged.
- The exact shape of the `local:` contract_ref token and any corresponding
  `docs-check` extension is left to implementation, provided the row validates
  and the non-durable nature is explicit.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `scripts/consumer-proof` already defines the `ui-shell` mode and the
  `NATIVE_APP_PICKER_*` markers; `scripts/native-host-check` is the single
  marker-inventory checker.
- `scripts/check` stage `native-host` already creates a UI scratch and runs
  `consumer-proof native … all`.
- `consumer/macos/UITests.m` holds the `lifecycle_device_callback` assertion;
  `consumer/macos/MachineSession.m` already has the temp+rename pattern used for
  `native-ui-state`.
- `src/core/vdc.c` already implements LENR/DVSSR and calls `ds_vdc_flag`;
  `src/core/beam.c` calls it for VD/RR/CR/OR.
- `docs/integration/libfuturo/{README.md,MISMATCHES.tsv}` and
  `scripts/docs-check` resolve every pin.
- Local LibFuturo clone `<libfuturo-clone>` is at `62419a0`;
  `f13f3a8` is an ancestor and the header and contract are byte-identical.

### Established Patterns
- Gate stages print marker lines; checkers fail closed on a missing or
  duplicated marker.
- Docs pins are resolved by `scripts/docs-check`; a contract_ref of the
  documented shape is required to leave `assumed`.
- Evidence labels are E0 repeatability only.

### Integration Points
- `scripts/check` (stage registration and marker inventory)
- `scripts/consumer-proof`, `scripts/native-host-check`
- `consumer/macos/*` (UITests, MachineSession, HostMedia, AudioRender)
- `docs/integration/libfuturo/*` + `scripts/docs-check`
- `.planning/WINDOWS.md`,
  `.planning/milestones/v1.4-phases/12-native-macos-local-play/12-VERIFICATION.md`

</code_context>

<specifics>
## Specific Ideas

- The local header pin is `f13f3a8`; header SHA-256
  `f02dfea378c724a1ba752ec262604d2c937cb6140f155889e5314dcc18d4bc9c`;
  `docs/contract.md` SHA-256
  `dab2463445469956236e85a460ae9a9bc1a5b0ceda14e1653f06bb47deb320bc`;
  date read 2026-12-09.
- No durable public ref exists; the local clone has no remotes, and the pin is
  unpushed and subject to rewrite.

</specifics>

<deferred>
## Deferred Ideas

None — discussion stayed within phase scope.

</deferred>
