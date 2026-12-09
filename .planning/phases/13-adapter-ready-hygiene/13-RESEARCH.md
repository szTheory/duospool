# Phase 13: Adapter-Ready Hygiene - Research

**Researched:** 2026-12-09
**Domain:** Gate coverage (native macOS proof markers), verification/ledger record reconciliation, local-contract documentation pins, bounded Objective-C/C defect fixes
**Confidence:** HIGH for in-repo mechanics; MEDIUM for the docs contract_ref representation choice; HIGH for the verified LibFuturo local pin

## Summary

Phase 13 is a bounded hygiene phase with no new feature and no new gate stage. The work splits cleanly into five mechanical units that map to GATE-03, EVID-04, DOC-01 and CODE-01. Every target file was read this session, and the exact line-level change mechanics are recorded below.

The single largest hidden trap is **ordering**: `12-VERIFICATION.md`'s `covered_digest` hashes the Phase 12 evidence files, and several of them (`scripts/consumer-proof`, `scripts/native-host-check`, `scripts/check`, `consumer/macos/UITests.m`, `consumer/macos/FixtureTests.m`, `PlayerHost.h`, `HostMedia.m`, `AudioRender.c`, `MachineSession.m`, `MediaTests.m`) are exactly the files Phase 13 edits. The digest must therefore be recomputed **last**, after all code edits, and re-run every time a covered file changes again. The digest value computed at plan time will not survive the phase.

The second trap is the DOC-01 contract_ref grammar. `scripts/docs-check` accepts a `verified` row only when field 1 matches `^[^@ ]+@[^ ]+$`. The CONTEXT's literal token `local:f13f3a8` **fails** this grammar; `local@f13f3a8` **passes** it. The implementation must either use `local@…` (no checker change, no new fixture) or extend `docs-check` to accept `local:` and add a positive `tests/docs/ok-*` fixture, because no positive verified-row fixture exists today. This is the one genuine judgment call left to the planner.

**Primary recommendation:** Do GATE-03 code first, then CODE-01 fixes (same files), then DOC-01 docs/checker, then EVID-04 records and digest recompute last; run `scripts/check --stage native-host`, `--stage native-host-negatives`, `--selftest native-host-results`, `--stage docs-claims`, `--stage docs-claims-negatives`, `gsd-tools windows fixed 5`, and `gsd-tools verification status` on the archived Phase 12 dir as the final proof set.

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Gate Coverage
- Add `ui-shell` to the `consumer-proof native … all` mode loop and require the
  five `NATIVE_APP_PICKER_*` markers in `scripts/native-host-check`, so a gate
  that skips the app-seam check fails instead of passing silently. No new stage.
- Replace the `lifecycle_device_callback` same-snapshot `callbacks > 0`
  assertion with a bounded deterministic wait for the first callback; fail only
  on timeout. The tracer and media stages already observe the callback
  independently.

#### Verification Record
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

#### LibFuturo Contract Evidence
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

#### Code-Review Scope
- Fix all five IN-01..IN-05 items this phase: remove dead frame-assembler
  fields (IN-01), initialize atomics on the partial-init path (IN-02), make the
  multi-buffer trailing-channel assumption explicit (IN-03), use temp+rename for
  `native-ui-observation` (IN-04), and compute the fixture case count instead of
  the hard-coded `cases=10` (IN-05).
- IN-03 is unreachable with the host's `interleaved:NO` single-channel buffers;
  the fix makes the assumption explicit (guard or zero-fill) without changing
  behaviour under the host's format.

### Claude's Discretion
- The exact IN-03 mechanism (an explicit `channels == 1` guard versus zero-filling
  the remaining channels) is left to implementation; either is acceptable as long
  as behaviour under the host's single-channel format is unchanged.
- The exact shape of the `local:` contract_ref token and any corresponding
  `docs-check` extension is left to implementation, provided the row validates
  and the non-durable nature is explicit.

### Deferred Ideas (OUT OF SCOPE)
None — discussion stayed within phase scope.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| GATE-03 | Gate closes v1.4 holes: `consumer-proof all` runs `ui-shell` and enforces `NATIVE_APP_PICKER_*`; `native-host` device-callback assertion waits deterministically for the first callback. | Exact loop line (`scripts/consumer-proof:272`), steps arithmetic (7+7+8+8+8+7=45), checker lists (`native-host-check:18-42`), callback assertion (`UITests.m:642,651`) and wait helper (`UITests.m:539-550`). See "GATE-03 mechanics". |
| EVID-04 | Close `WINDOWS.md` #5 with code evidence; make `12-VERIFICATION.md` frontmatter status and `covered_files` agree with body and archived location. | WINDOWS #5 verified against `src/core/vdc.c:152-191,255-263` and `src/core/beam.c:228-231,263-292`. Digest recipe and archive path verified via `gsd-tools verification fingerprint/status`. See "EVID-04 mechanics". |
| DOC-01 | Refresh `docs/integration/libfuturo/` against local pin `f13f3a8`; record no durable public ref; replace assumed/no-repo framing with contract-ref rows. | `docs-check:294-302` grammar, local clone pin verified (HEAD `4051d87`, `f13f3a8` ancestor, both hashes match, no remotes). Full header/contract read. See "DOC-01 mechanics". |
| CODE-01 | Fix or explicitly defer IN-01..IN-05 with no behaviour change beyond listed defects. | Each finding traced to code: `PlayerHost.h:18,28,39,40`, `HostMedia.m:149-199,380-418,431-464`, `AudioRender.c:281-283`, `MachineSession.m:406-436`, `FixtureTests.m:498`, `MediaTests.m:449-457`. See "CODE-01 mechanics". |
</phase_requirements>

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Gate marker inventory | Build/CI scripts (`scripts/consumer-proof`, `scripts/native-host-check`) | Gate runner (`scripts/check`) | Marker emission is the proof producer; the checker is the fail-closed consumer; the gate registers the stage. |
| Deterministic UI wait | Native test (XCTest, `UITests.m`) | App proof channel (`PlayerApp.m`, `MachineSession.m`) | The test polls the app-owned `native-ui-state` record; the app writes it. No production behavior change. |
| Verification/ledger records | Planning records (`.planning/`) | GSD tooling (`gsd-tools verification`, `windows`) | Records are consumed by the verifier, milestone audit and `init.manager`; the CLI owns digest/window math. |
| LibFuturo integration record | Docs (`docs/integration/libfuturo/`) | Docs checker (`scripts/docs-check`) | The record is prose+TSV; the checker is the only enforcement point. Contract facts are external (not in repo). |
| Bounded host defect fixes | Native host (`consumer/macos/`) | Native gate stages | Defects are in the AppKit/audio host, exercised by native-host/media/fixture stages. |

## Standard Stack

This phase installs **no packages**. It edits existing shell, Objective-C/C, Markdown and TSV, and uses existing tooling.

### Core
| Tool | Version/Path | Purpose | Why Standard |
|------|--------------|---------|--------------|
| POSIX `sh` + gate scripts | in repo | `scripts/check`, `scripts/consumer-proof`, `scripts/native-host-check`, `scripts/docs-check` | One-command gate; marker-based fail-closed checks. |
| Xcode toolchain | `xcrun`/`xcodebuild` present on this host | native-host and ui-proof modes | The native host is AppKit/AVFoundation; XCTest drives the UI. |
| `gsd-tools` | `<home>/.claude/gsd-core/bin/gsd-tools.cjs` | `verification fingerprint`, `verification status`, `windows fixed/status` | Single owner of digest math, verification staleness, and ledger serialization. |
| `shasum -a 256` | `/usr/bin/shasum` | fixture/header digest checks | Already used by `consumer-proof` and `ui-proof.sh`. |
| POSIX `awk` | `/usr/bin/awk` | `docs-check` TSV/claims validation | Portable awk rules already implemented. |

### Supporting
| Tool | Version | Purpose | When to Use |
|------|---------|---------|-------------|
| `git` | Homebrew | Verify the local LibFuturo pin ancestry/hash | DOC-01 evidence check. |
| `node` | asdf shim | Run `gsd-tools` | EVID-04 digest/status and WINDOWS close. |

### Alternatives Considered
| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| `gsd-tools verification fingerprint` | Hand-computing SHA-256 over the covered set | Forbidden: the tool defines the v4 CRLF-normalised aggregate and the v3+ union with live phase artifacts; hand math drifts. |
| `gsd-tools windows fixed 5` | Hand-editing the table + JSON block | Error-prone; the tool recomputes counts and `last_updated` atomically. |
| A new gate stage | Existing `native-host` stage | CONTEXT locks "No new stage." |

**Installation:** none.

## Package Legitimacy Audit

No external packages are installed by this phase. No registry lookups are required. The only external artifacts referenced are the local LibFuturo clone at `<libfuturo-clone>` (inspected, not installed) and the project's own gate scripts.

## Architecture Patterns

### System Architecture Diagram

```
                 scripts/check (stage runner)
                        |
        +---------------+----------------+
        |                                |
  --stage native-host              --stage docs-claims
        |                                |
  consumer-proof native ... all     scripts/docs-check
        |                                |
  tracer -> fixture -> media-video      docs/integration/libfuturo/
       -> media -> ui-shell -> ui        README.md + MISMATCHES.tsv
        |                                |
  combined native-host.out          violations / STATUS docs ok
        |
  scripts/native-host-check
  (required steps + unique markers + exact required lines)
        |
  NATIVE_HOST_RESULTS ok

  gsd-tools windows fixed 5  ---> .planning/WINDOWS.md (table + JSON + counts)
  gsd-tools verification fingerprint ---> covered_digest
  gsd-tools verification status <archived phase 12 dir> ---> passed|stale
```

### Recommended Project Structure (touched files)

```
scripts/
├── consumer-proof        # native_proof all loop, fixture marker, steps counts
├── native-host-check     # required steps/markers/lines + sample
├── check                 # stage_native_host, native-host-negatives, selftest
└── docs-check            # contract_ref grammar (only if local: extension chosen)
consumer/macos/
├── UITests.m             # lifecycle_device_callback deterministic wait
├── MachineSession.m      # native-ui-observation temp+rename
├── PlayerHost.h          # remove dead frame-assembler fields
├── HostMedia.m           # remove dead counters; ring init atomic safety
├── AudioRender.c/.h      # multi-buffer channel guard; atomics
├── FixtureTests.m        # computed case count
└── MediaTests.m          # ds_media_ring atomic_init; optional IN-03 case
docs/integration/libfuturo/
├── README.md             # local pin, non-durable warning
└── MISMATCHES.tsv        # verified rows + contract_ref
.planning/
├── WINDOWS.md            # item 5 fixed
└── milestones/v1.4-phases/12-native-macos-local-play/12-VERIFICATION.md
```

### Pattern 1: Fail-closed marker inventory
**What:** The gate stage writes one combined log; the checker requires each positive marker exactly once and each required line exactly once; a duplicate or missing line is a failure, never a pass.
**When to use:** Any new proof marker or mode.
**Example (verbatim from `scripts/native-host-check:80-94`):**
```sh
for step in $required_steps; do
  grep -qx "CONSUMER_PROOF $step ok" "$file" || fail "missing_step_$step"
done
for marker in $unique_markers; do
  count=$(grep -c "^$marker " "$file" || true)
  [ "$count" -eq 1 ] || fail "marker_${marker}_count_$count"
done
while IFS= read -r line; do
  if [ -n "$line" ]; then
    count=$(grep -Fxc "$line" "$file" || true)
    [ "$count" -eq 1 ] || fail "line_${line%% *}_count_$count"
  fi
done <<EOF
$required_lines
EOF
```

### Pattern 2: Bounded deterministic wait in XCTest
**What:** Poll an app-written proof record on a monotonic clock; return the record when the predicate holds; return empty on timeout so `require:` records a typed case failure.
**When to use:** The device-callback assertion and any state that publishes asynchronously.
**Example (verbatim from `consumer/macos/UITests.m:539-550`):**
```objc
- (NSString *)waitForStatePredicate:(BOOL (^)(NSString *state))predicate timeout:(NSTimeInterval)timeout
{
    uint64_t start = [self monotonicNanoseconds];
    uint64_t duration = (uint64_t)(timeout * 1000000000.0);
    while (start != 0u && [self monotonicNanoseconds] - start < duration) {
        NSString *state = [self readProofFile:@"native-ui-state"];
        if (state.length != 0u && predicate(state)) return state;
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    return @"";
}
```

### Pattern 3: Temp+rename proof records
**What:** Write a sibling `.tmp` then `rename()` so a polling reader never sees a truncated record.
**Example (verbatim from `consumer/macos/MachineSession.m:302-337`):** `DSHostWriteNativeUIState` opens `%s/native-ui-state.tmp`, writes, then `rename(tempPath, statePath)`. `ds_write_proof_observation` (`MachineSession.m:406-436`) is the outlier that writes `native-ui-observation` directly with `O_TRUNC`; IN-04 applies the same pattern.

### Pattern 4: Computed case counters
**What:** Increment a global in the case-start helper and print it in the RESULT line instead of a literal.
**Example (verbatim from `consumer/macos/MediaTests.m:54-58`):**
```objc
static void ds_media_case(const char *name)
{
    g_cases++;
    printf("NATIVE_MEDIA_CASE name=%s\n", name);
}
```
`FixtureTests.m` has no equivalent; IN-05 mirrors this pattern.

### Anti-Patterns to Avoid
- **Pinning a hand-counted literal as evidence:** `cases=10` was a label, not a measurement. Compute it (or use a named token) and keep the checker honest.
- **Hand-editing `WINDOWS.md` or `covered_digest`:** use `gsd-tools windows fixed` and `gsd-tools verification fingerprint`; both own consistency.
- **Recomputing the Phase 12 digest before Phase 13's edits finish:** every covered-file edit re-stales it.
- **Using `local:f13f3a8` without extending `docs-check`:** it fails the existing `^[^@ ]+@[^ ]+$` grammar (proven below).

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| covered-input digest | SHA-256 over a path list | `gsd-tools verification fingerprint <phaseDir> <paths...>` | v4 CRLF normalisation, v3+ plan/summary union, containment checks, sorted union output. |
| verification staleness | grep frontmatter | `gsd-tools verification status <phaseDir>` | Recomputes the stored version, fails closed on malformed pairs. |
| broken-windows mutation | edit table + JSON | `gsd-tools windows fixed 5` | Atomic table/JSON/counts/`last_updated`; lock-serialized. |
| Local pin evidence | paraphrase the contract | Read the header/contract and cite exact clause IDs (`LC-INPUT-01`, `LC-TIME-01`, …) | The row must be a verified read, not a restated secondhand paragraph. |
| Test timeout | sleep-until-likely | `waitForStatePredicate:timeout:` | Existing helper already used throughout `UITests.m`. |

**Key insight:** Every consistency-sensitive artifact in this phase already has a single owner (the gate checker, `docs-check`, `gsd-tools`). Duplicating that math in a plan task is the main source of drift.

## Runtime State Inventory

> This is not a rename/refactor, but EVID-04 is a record migration (archived paths + digest) and DOC-01 changes what consumers read. The canonical question — "after every file is updated, what runtime systems still hold the old state?" — is answered here.

| Category | Items Found | Action Required |
|----------|-------------|------------------|
| Stored data | None — no database/datastore keys embed phase-12 paths. | None. |
| Live service config | None. | None. |
| OS-registered state | None. | None. |
| Secrets/env vars | None. `gsd-tools` resolves the project root; `DUOSPOOL_PKG_ROOT` only matters for mutated script copies. | None. |
| Build artifacts | `build/gate/native-host.out` is regenerated each gate run; no persistent artifact depends on the old digest. | Re-run the gate; no cleanup needed. |
| Record consumers | `gsd-tools verification status` (recomputes stored digest), `init.manager`, v1.4 audit, archived milestone record consume `12-VERIFICATION.md` frontmatter `status`/`covered_digest`. | Recompute digest **after** all code edits; verify `passed`. |

## Common Pitfalls

### Pitfall 1: Digest recomputed too early
**What goes wrong:** `covered_digest` matches the pre-edit evidence, then GATE-03/CODE-01 edits `scripts/consumer-proof`, `scripts/native-host-check`, `UITests.m`, `FixtureTests.m`, etc., and `verification status` returns `stale` again.
**Why it happens:** Phase 12's evidence set includes the very files Phase 13 changes.
**How to avoid:** Treat the fingerprint as the final task, after all code/doc edits, and re-run it whenever a covered file changes again.
**Warning signs:** `verification status` → `stale` with `next_command: /gsd-execute-phase 12`.

### Pitfall 2: `local:` contract_ref fails the checker
**What goes wrong:** `local:f13f3a8|...|...|...` is rejected with `LFM_VERIFIED_NO_REF` because field 1 must match `^[^@ ]+@[^ ]+$`.
**Why it happens:** The grammar was written for `REPO-OR-DOC@COMMIT`.
**How to avoid:** Either use `local@f13f3a8` (validates today) or extend the awk `good` test to accept `^local:[0-9a-f]+$` and add a positive `tests/docs/ok-lfm-local-verified` fixture.
**Warning signs:** `docs-check` prints `LFM_VERIFIED_NO_REF`.

### Pitfall 3: `steps=` and marker literals drift
**What goes wrong:** Adding `ui-shell` changes the `all` step total from `37` to `45`; forgetting either the emitter (`scripts/consumer-proof:275`) or the checker (`scripts/native-host-check:40`) fails the gate.
**How to avoid:** Change both in the same commit; recompute 7+7+8+8+8+7=45.

### Pitfall 4: `docs-check --sample` lacks a newly shape-checked line
**What goes wrong:** If `NATIVE_FIXTURE_RESULT` is moved out of `required_lines` into a shape regex (IN-05), the checker's `--sample` no longer emits a valid fixture-result line, and `native-host-negatives`/selftest fall back to a sample that fails its own checker.
**How to avoid:** Add an explicit valid `NATIVE_FIXTURE_RESULT ok cases=N evidence=E0-repeatability-only` line to `sample()`.

### Pitfall 5: `lf_source` still must be `secondhand:`
**What goes wrong:** Marking a row `verified` and changing `lf_source` to a `local:` form violates `LFM_SOURCE`.
**Why it happens:** The checker hard-requires `^secondhand:[^#]+#.+$` for every row.
**How to avoid:** Keep `lf_source` as the historical secondhand origin (`secondhand:.planning/bootstrap/EMULATOR-DNA.md#LibFuturo`) and put the verified local read in `contract_ref`; explain the distinction in the README. Alternatively extend the checker and add fixtures.

### Pitfall 6: Contract_ref can hold only one FILE + one SHA
**What goes wrong:** The CONTEXT lists both the header SHA and the `docs/contract.md` SHA, but the four-field grammar allows one `FILE` and one `SHA256`.
**How to avoid:** Put the header (`include/libfuturo/libfuturo.h` + `f02d…`) in each row's `contract_ref` and record the `docs/contract.md` hash (`dab2…`) in the README; or choose one canonical file per row and document the other hash in README. Do not try to squeeze two hashes into field 3.

### Pitfall 7: ui-shell 180-second bound
**What goes wrong:** `consumer-proof` gives `ui-shell` a 1800-tick (180 s) bound while `ui` gets 3600 (360 s). Adding ui-shell to `all` on a loaded host could make the new mode the first timeout flake.
**How to avoid:** Measure `scripts/check --stage native-host --timing` before/after; raise the ui-shell bound only if measured headroom is thin.

## Code Examples

### GATE-03: `all` loop and steps (verbatim)
Source: `scripts/consumer-proof:269-276`
```sh
  if [ "$native_mode" = all ]; then
    # One relocated install per mode, but no repeated GUI happy path: the UI
    # suite runs once. Each sub-mode owns its scratch and fails fast.
    for native_all_mode in tracer fixture media-video media ui; do
      native_proof "$native_all_mode"
    done
    echo "CONSUMER_PROOF_NATIVE_RESULT ok mode=all steps=37 evidence=E0-repeatability-only rendered-panel=unsupported"
    return 0
  fi
```
Change the loop to include `ui-shell` and the emitted total to `45`. The ui-shell branch emits `mode=ui-shell steps=8` at `scripts/consumer-proof:516` and the six picker markers at `:490-501`.

### GATE-03: callback assertion (verbatim)
Source: `consumer/macos/UITests.m:642,651`
```objc
    uint64_t callbacks = (uint64_t)[[self observationValue:@"callbacks" fromRecord:bootState] longLongValue];
...
        ![self require:callbacks > 0u caseName:@"lifecycle_device_callback"] ||
```
`callbacks` is read **live** from `[_audioOutput callbackCount]` at each 50 ms proof-timer tick (`PlayerApp.m:884`), while `bootState` was captured when `frame_published=1` and `presented>0`; the first audio callback can be one tick later. Replace with:
```objc
    NSString *callbackState = [self waitForStatePredicate:^BOOL(NSString *state) {
        return [[self observationValue:@"callbacks" fromRecord:state] longLongValue] > 0;
    } timeout:15.0];
    if (![self require:callbackState.length != 0u caseName:@"lifecycle_device_callback"]) return;
```
(and drop the now-unused `callbacks` local if nothing else uses it). This fails only on timeout, exactly as the decision requires.

### EVID-04: covered digest recipe
Source: `gsd-tools` `verification.cjs:723-851`; CLI `verification fingerprint`.
```sh
P=.planning/milestones/v1.4-phases/12-native-macos-local-play
gsd_run verification fingerprint "$P" \
  "$P/12-01-PLAN.md" "$P/12-01-SUMMARY.md" "$P/12-02-PLAN.md" "$P/12-02-SUMMARY.md" \
  "$P/12-03-PLAN.md" "$P/12-03-SUMMARY.md" "$P/12-04-PLAN.md" "$P/12-04-SUMMARY.md" \
  "$P/12-05-PLAN.md" "$P/12-05-SUMMARY.md" \
  README.md consumer/build-macos.sh consumer/macos/AudioRender.c consumer/macos/AudioRender.h \
  consumer/macos/FixtureTests.m consumer/macos/HostMedia.m consumer/macos/MachineSession.m \
  consumer/macos/MediaTests.m consumer/macos/PlayerApp.m consumer/macos/PlayerHost.h \
  consumer/macos/UITests.m consumer/macos/ui-proof.sh fixtures/manifest/consumer_io.toml \
  fixtures/src/consumer_io.checks fixtures/src/consumer_io.s scripts/check scripts/consumer-proof \
  scripts/native-host-check
```
Expected `covered_files` = exactly those 28 entries (verified this session; no extras). Pre-edit digest computed this session was `v4:sha256:bf2b90f5f435604610580e81068f73224cd20fca4be068248f711200a68288ec` — **do not hard-code it**; recompute after Phase 13 edits. Then:
```sh
gsd_run verification status "$P"   # must be status: passed, not stale
```

### DOC-01: verified-row grammar (verbatim)
Source: `scripts/docs-check:294-298`
```awk
      if ($8 == "verified") {
        np = split($9, cr, "|")
        good = (np == 4 && cr[1] ~ /^[^@ ]+@[^ ]+$/ && cr[2] != "" && length(cr[3]) == 64 && cr[3] ~ /^[0-9a-f]+$/ && cr[4] ~ /^[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]$/)
        if (!good) viol("LFM_VERIFIED_NO_REF", $1 " is verified without a contract_ref of the form REPO-OR-DOC@COMMIT-OR-VERSION|FILE|SHA256|DATE-READ") # rule-lfm-verified
      }
```
Options:
- **A (no checker change):** `local@f13f3a8|include/libfuturo/libfuturo.h|f02d…|2026-12-09` — matches the existing grammar (confirmed by direct `awk` test).
- **B (honours the literal `local:`):** extend `good` to accept `cr[1] ~ /^local:[0-9a-f]+$/` and add `tests/docs/ok-lfm-local-verified/` (copy of `ok-lfm` with one verified row) so the accepted shape is gate-tested.

The row body also keeps its existing `#` header comment skippable; `lf_source` must stay `secondhand:FILE#SECTION`; every row ≤512 ASCII chars (the per-line cap is raised from 399 for the `local:` contract_ref rows) and must retain the fixed disclaimer in `revisit`.

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| `cases=10` literal in FixtureTests | Computed counter (MediaTests precedent) | This phase (IN-05) | Count becomes truthful; checker must accept/update it. |
| Same-snapshot `callbacks > 0` | Bounded wait for first callback | This phase (GATE-03) | Removes boot-timing flake. |
| `local:` pin in docs | Local pin with explicit non-durable framing | This phase (DOC-01) | Phase 15 consumes verified rows. |

**Deprecated/outdated:**
- The Phase 12 report's `Status: human_needed` body text and "cannot be marked passed" prose: superseded by the owner waiver (WINDOWS #6) and `overrides_applied: 1`.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The `local@f13f3a8` form is acceptable to the owner as "non-durable explicit" (option A). | DOC-01 | Planner/user may prefer the literal `local:` token; then option B + a new positive fixture is required. |
| A2 | The header SHA belongs in `contract_ref` and the `docs/contract.md` SHA may live in README prose (one FILE/SHA slot). | DOC-01 | If both must appear per row, the grammar must be extended beyond four fields — a larger checker change with no current fixture. |
| A3 | "Computed fixture case count" may be shape-checked (`cases=[1-9][0-9]*`) rather than pinned to a literal. | CODE-01/IN-05 | If exact pinning is required, the new computed value becomes a new hard-coded literal and will drift again. |
| A4 | The Phase 12 archived directory is the correct `phaseDir` for fingerprinting. | EVID-04 | If the project expects a live `.planning/phases/12-…` dir, the paths must be re-mapped; that directory does not exist. |
| A5 | Adding `ui-shell` keeps the 180 s bound safe on the gate host. | GATE-03 | Needs a measured timing run; otherwise raise the bound. |

**If the table is non-empty:** A1–A3 are the ones the planner should confirm or decide explicitly; A4/A5 are verifiable within the phase.

## Open Questions (RESOLVED)

1. **DOC-01 token shape (A1)**
   - What we know: `local:f13f3a8` fails the current grammar; `local@f13f3a8` passes; CONTEXT locks the `local:` prefix wording but leaves shape to implementation.
   - What's unclear: whether the owner wants the literal colon or will accept `local@`.
   - Resolved: the literal `local:` form (option B) wins — the CONTEXT decision locks the `local:` prefix. `scripts/docs-check` is extended to accept `^local:[0-9a-f]+$`, a positive fixture `tests/docs/ok-lfm-local-verified/` is added, and the per-line cap is raised 399 → 512 for the longer `local:<pin>|FILE|SHA256|DATE` rows (a 513-char boundary negative control keeps the cap load-bearing).

2. **Which file's SHA per row (A2)**
   - What we know: four-field grammar allows one `FILE` and one `SHA256`; both header and `docs/contract.md` hashes are known.
   - What's unclear: whether per-row evidence should cite the header or the contract document.
   - Resolved: header (`include/libfuturo/libfuturo.h`, `f02d…`) in each row's `contract_ref`; `docs/contract.md` (`dab2…`) recorded once in the README.

3. **IN-05 acceptance shape (A3)**
   - What we know: `MediaTests` computes `g_cases` and the checker shape-matches media results; fixture results are pinned literally.
   - What's unclear: whether the planner wants a new literal or a shape regex.
   - Resolved: mirror MediaTests — compute the fixture case count (`g_fixture_cases` + a `ds_fixture_case` helper), print it with `%d`, and shape-check it (remove the exact fixture line from `required_lines`, add `fixture_result_shape` plus an explicit `NATIVE_FIXTURE_RESULT ok cases=1 …` sample line).

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| macOS + Xcode (`xcrun`, `xcodebuild`) | native-host, ui-shell, media | ✓ (Darwin 25.6.0) | Apple toolchain | non-Darwin stage records `NATIVE_HOST_SKIP` (exit 77); GATE-03 cannot be proven there |
| `shasum` | fixture/header hashes | ✓ | `/usr/bin/shasum` | `sha256sum` also present |
| `awk`, `grep`, `mktemp` | docs-check / gate | ✓ | POSIX tools | — |
| `git` | libfuturo pin check | ✓ | Homebrew | — |
| `node` | gsd-tools | ✓ | asdf shim | — |
| Local LibFuturo clone | DOC-01 | ✓ | HEAD `4051d87`; `f13f3a8` ancestor | none — pin values must be recorded as text; if the clone moves, re-verify hashes |

**Missing dependencies with no fallback:** none.
**Missing dependencies with fallback:** none (non-Darwin can only record SKIP, which is the existing named platform gap).

## Validation Architecture

### Test Framework
| Property | Value |
|----------|-------|
| Framework | Project shell gate (`scripts/check`) + XCTest (`ui-proof.sh`), plus `gsd-tools` record commands |
| Config file | `scripts/check` stage registry; `consumer/macos/NativeHostProof.xcodeproj` |
| Quick run command | `sh scripts/check --stage native-host --timing` (macOS) |
| Full suite command | `sh scripts/check` (the documented fast gate; ~540 s budget) |

### Phase Requirements → Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| GATE-03 (ui-shell in all) | Combined log carries `NATIVE_APP_PICKER_*`, `all steps=45`, `native-app-picker` step | integration | `sh scripts/check --stage native-host` then `sh scripts/native-host-check build/gate/native-host.out` | ✅ |
| GATE-03 (skip must fail) | Removing a picker marker makes the checker fail | negative | `sh scripts/check --stage native-host-negatives` (add an absent-picker control) | ➕ add control |
| GATE-03 (callback wait) | Lifecycle passes without a same-tick callback race; fails only on timeout | integration, repeated | `sh scripts/check --stage native-host` (run ≥3 locally) | ✅ (flake removed by wait) |
| EVID-04 (#5 fixed) | Ledger open_count 1→0; item 5 status fixed with code evidence | record | `gsd_run windows status` (open_count 0) | ✅ |
| EVID-04 (digest/status) | Frontmatter `passed` + digest matches; body agrees | record | `gsd_run verification status .planning/milestones/v1.4-phases/12-native-macos-local-play` → `passed` | ✅ (currently `stale`) |
| DOC-01 (TSV validates) | Verified rows + non-durable README | static | `sh scripts/check --stage docs-claims` (runs `docs-check`) | ✅ |
| DOC-01 (negative controls) | Existing `lfm-verified-no-ref` still fails; new positive fixture (if option B) passes | negative/positive | `sh scripts/check --stage docs-claims-negatives` | ✅ / ➕ if option B |
| CODE-01 (IN-01..05) | Dead fields gone; atomics initialized; multi-buffer safe; observation atomic; computed count | unit + integration | `sh scripts/check --stage native-host`; `--stage native-production-build`; `--stage consumer-proof` | ✅ |
| CODE-01 (IN-03) | Multi-buffer multi-channel trailing channels zeroed (or guard) | unit | add a `MediaTests` audio case; run within `--stage native-host` (media mode) | ➕ add case (recommended) |

### Sampling Rate
- **Per task commit:** `sh scripts/check --stage native-host` (macOS) or the focused stage for the edited artifact.
- **Per wave merge:** `sh scripts/check` (full fast gate).
- **Phase gate:** full suite green, `docs-claims`/`docs-claims-negatives` green, `verification status` `passed`, `windows status` open_count 0.

### Wave 0 Gaps
- [ ] Optional: `consumer/macos/MediaTests.m` case for IN-03 multi-buffer multi-channel trailing channels (negative control for the assumption).
- [ ] Optional: `tests/docs/ok-lfm-local-verified/` positive fixture (only if option B extends the grammar).
- [ ] Optional: `scripts/check` `native-host-negatives` absent-picker control (needed to prove the new marker requirement can fail).
- [ ] No new framework install needed.

## Security Domain

`security_enforcement` is enabled (`security_asvs_level: 1`). This phase changes no untrusted-content parser; it edits gate scripts, test code, docs and records.

### Applicable ASVS Categories
| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | — |
| V3 Session Management | no | — |
| V4 Access Control | no | — |
| V5 Input Validation | yes (limited) | `docs-check` validates TSV shape/ASCII/length and pin arithmetic; `consumer-proof` validates markers and paths; the proof channel accepts only fixed command names (`MachineSession.m:341-364`). |
| V6 Cryptography | no | SHA-256 is used for identity/digest only, via `shasum`; no crypto is hand-rolled. |

### Known Threat Patterns for this stack
| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Shell injection via paths/args in gate scripts | Tampering/Elevation | All paths quoted; marker lines fixed literals; `env -i` for native runs. |
| Proof-channel path escape / symlink | Tampering | `ds_resolve_proof_channel`, fixed names, `O_CLOEXEC`, temp+rename, no symlinked marker. |
| Docs record smuggling (newline/`|`/non-ASCII) | Tampering | `docs-check` rejects >512 chars (raised from 399 for the `local:` contract_ref rows), non-ASCII, wrong field count. |
| Claim inflation in docs | Repudiation | `docs-check` `claim_re` rejects withheld claim words in TSV and the LibFuturo README. |
| Stale verification accepted as passed | Repudiation | `gsd-tools verification status` recomputes the digest and fails closed to `stale`. |

## Sources

### Primary (HIGH confidence)
- In-repo files read this session with line anchors: `scripts/consumer-proof`, `scripts/native-host-check`, `scripts/check` (2568-2677, 2023-2044, 5415-5474), `scripts/docs-check` (1-373), `consumer/macos/UITests.m`, `MachineSession.m`, `PlayerApp.m`, `PlayerHost.h`, `HostMedia.m`, `AudioRender.c`, `AudioRender.h`, `MediaTests.m`, `FixtureTests.m`, `consumer/macos/ui-proof.sh`, `.planning/WINDOWS.md`, `.planning/milestones/v1.4-phases/12-native-macos-local-play/12-VERIFICATION.md`, `.planning/milestones/v1.4-phases/12-native-macos-local-play/12-REVIEW.md`, `docs/integration/libfuturo/README.md`, `docs/integration/libfuturo/MISMATCHES.tsv`, `src/core/vdc.c`, `src/core/beam.c`.
- GSD runtime: `<home>/.claude/gsd-core/bin/lib/verification.cjs` (723-851), `broken-windows.cjs` (1125-1146), `references/verification-overrides.md`.
- Local LibFuturo clone `<libfuturo-clone>`: `include/libfuturo/libfuturo.h`, `docs/contract.md`; git ancestry/hashes verified with `git show`/`shasum` (HEAD `4051d87`, pin `f13f3a8`, no remotes).
- `gsd-tools verification fingerprint/status` and `windows status` exercised this session.

### Secondary (MEDIUM confidence)
- None needed; no web sources used.

### Tertiary (LOW confidence)
- None.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — all tooling present and exercised.
- Architecture: HIGH — every change site read with line anchors.
- Pitfalls: HIGH — the digest ordering and contract_ref grammar were reproduced with the actual tools.
- DOC-01 representation choice: MEDIUM — two valid shapes, owner/planner judgment.

**Research date:** 2026-12-09
**Valid until:** 2026-12-16 (the local LibFuturo clone is unpushed and subject to rewrite; re-verify the pin before relying)
