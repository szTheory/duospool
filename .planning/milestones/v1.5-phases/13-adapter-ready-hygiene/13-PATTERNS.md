# Phase 13: Adapter-Ready Hygiene - Pattern Map

**Mapped:** 2026-12-09
**Files analyzed:** 15 core files + 3 optional supporting files
**Analogs found:** 18 / 18

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `scripts/consumer-proof` | gate script | batch / request-response | same file: `native_proof all` loop + `ui-shell` branch | exact |
| `scripts/native-host-check` | checker | batch (marker inventory) | same file: `required_steps`/`required_lines` + loops | exact |
| `scripts/check` | gate stage runner | request-response | same file: `stage_native_host`, `stage_native_host_negatives`, selftest | exact |
| `consumer/macos/UITests.m` | test | async polling | same file: `waitForStatePredicate:timeout:` | exact |
| `consumer/macos/PlayerHost.h` | header / data model | data structure | same file: `DSVideoCursor`/`DSFrameAssembler`; `AudioRender.h` ring struct | exact |
| `consumer/macos/HostMedia.m` | host service | event-driven / ring | same file: `DSAudioOutput init` atomic block; `DSFrameAssembler` | exact |
| `consumer/macos/AudioRender.c` | core service | streaming / batch | same file: `DSAudioRingReset`, `DSAudioRender` | exact |
| `consumer/macos/MachineSession.m` | host service | request-response | same file: `DSHostWriteNativeUIState` temp+rename | exact |
| `consumer/macos/FixtureTests.m` | test | batch | `MediaTests.m`: `ds_media_case` + result print | exact |
| `consumer/macos/MediaTests.m` | test | batch / streaming | same file: `g_cases`, `ds_media_case`, `ds_media_ring` | exact |
| `docs/integration/libfuturo/README.md` | docs | static | same file + `docs-check` README claim scan | role-match |
| `docs/integration/libfuturo/MISMATCHES.tsv` | data record | static | same file rows; `tests/docs/ok-lfm` fixture | exact |
| `scripts/docs-check` | checker | awk / static | same file: verified-row grammar + `claim_re` | exact |
| `.planning/WINDOWS.md` | planning record | tool-owned mutation | same file plus `gsd-tools windows fixed` header | role-match |
| `.planning/milestones/v1.4-phases/12-native-macos-local-play/12-VERIFICATION.md` | verification record | tool-owned digest | same file frontmatter + `gsd-tools verification fingerprint/status` | exact |
| *(optional)* `tests/docs/ok-lfm-local-verified/` | test fixture | static | `tests/docs/ok-lfm/` + `tests/docs/lfm-verified-no-ref/` | exact |
| *(optional)* `consumer/macos/MediaTests.m` IN-03 case | test | streaming | same file `audio-*` cases (`ds_media_pcm`, 440-447) | exact |
| *(optional)* `scripts/check` absent-picker control | checker control | batch | `stage_native_host_negatives` absent control, 2636-2638 | exact |

## Pattern Assignments

### `scripts/consumer-proof` (gate script, batch)

**Analog:** `scripts/consumer-proof` (self)

**`all` dispatch loop** (lines 269-277):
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
Change: add `ui-shell` to the loop (order it before `ui`, mirroring the `ui-shell`/`ui` branch order at 472/520) and change the emitted total to `steps=45`. Steps arithmetic: 7+7+8+8+8+7=45.

**`ui-shell` mode + markers already exist** (lines 472-518; markers 490-501, result 516):
```sh
    for native_app_picker_marker in \
      'NATIVE_APP_PICKER_CONFIG ok' \
      'NATIVE_APP_PICKER_CANCEL_IDLE ok' \
      'NATIVE_APP_PICKER_SELECTION ok' \
      'NATIVE_APP_PICKER_CANCEL_RUNNING ok' \
      'NATIVE_APP_PICKER_REFUSAL_RECOVERY ok' \
      'NATIVE_APP_PICKER_RESULT ok cases=5 coverage=app-side-only rendered-panel=unsupported'; do
      if ! grep -Fqx "$native_app_picker_marker" "$native_root/ui-shell.log"; then
        step_fail native-app-picker "the app-side picker marker inventory is incomplete"
      fi
    done
```
`ui-shell` ends with `step_ok native-app-picker` and `CONSUMER_PROOF_NATIVE_RESULT ok mode=ui-shell steps=8 ...` (line 516). The default case list at 244-268 already validates `ui-shell`.

**Error-handling convention:** `harness` for harness/usage errors, `step_fail <step> "<message>"` for evidence failures, `step_ok <step>` per proof step.

---

### `scripts/native-host-check` (checker, batch marker inventory)

**Analog:** `scripts/native-host-check` (self)

**Inventory lists** (lines 18-42) — extend `required_steps` with `native-app-picker` and `required_lines` with the five picker markers plus the updated `all` result:
```sh
required_steps='native-relocated-package native-sources-absent native-fixture-identity
native-dependencies-contained native-payload-free native-source-isolation native-tracer
native-fixture native-callback-safety native-media native-ui-lifecycle'
...
required_lines='NATIVE_FIXTURE_CONTROL wrong-expected ok
...
CONSUMER_PROOF_NATIVE_RESULT ok mode=all steps=37 evidence=E0-repeatability-only rendered-panel=unsupported
...
```

**Fail-closed loops** (lines 80-94):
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

**`sample()` must stay self-consistent** (lines 49-62). If IN-05 moves the exact `NATIVE_FIXTURE_RESULT ok cases=N` line out of `required_lines` into a shape regex, `sample()` must still emit a valid line (Pitfall 4 in RESEARCH).

**Validation convention:** `fail "<reason>"` prints `NATIVE_HOST_RESULTS FAIL reason=...` and exits 1; usage exits 2.

---

### `scripts/check` (gate stage runner, request-response)

**Analog:** `scripts/check` (self)

**Stage pattern** (`stage_native_host`, lines 2569-2606):
```sh
stage_native_host() {
  if [ "$(uname -s)" != Darwin ]; then
    echo "NATIVE_HOST_SKIP platform=non-macOS coverage=not-exercised"
    return 77
  fi
  pkg_build_once || return $?
  ...
  if TMPDIR="$nh_ui_scratch" sh "$here/consumer-proof" native "$pkg_dir/prefix" "$nh_fixture_dir/fixtures" all > build/gate/native-host.out 2>&1; then nh_r=0; else nh_r=$?; fi
  cat build/gate/native-host.out
  if [ "$nh_r" -ne 0 ]; then return "$nh_r"; fi
  if ! sh "$here/native-host-check" build/gate/native-host.out > "$tmp/native-host-check.out" 2>&1; then
    cat "$tmp/native-host-check.out"
    echo "HARNESS_ERROR the native-host marker inventory is incomplete or duplicated"
    return 2
  fi
```

**Negative-control pattern** (`stage_native_host_negatives`, lines 2612-2666) — the model for an absent-marker/absent-picker control:
```sh
  # absent marker
  grep -v '^NATIVE_UI_LIFECYCLE_BOOT ok$' "$nh_log" > "$nh_neg/absent.out"
  if sh "$here/native-host-check" "$nh_neg/absent.out" > "$nh_neg/absent.check" 2>&1; then nh_bad=1; echo "CONTROL BROKEN native-host-absent"; fi
```
A skip/fallback pattern to preserve when adding `ui-shell` (lines 2620-2629): use the real combined log when valid, otherwise `native-host-check --sample` so focused `--stage` runs stay runnable.

**Selftest pattern** (`--selftest native-host-results`, lines 5423-5462): copies `scripts/`, runs `--sample`, asserts valid passes and each mutation fails, then mutates the checker's rule lines to prove each rule is load-bearing. Any new required line/marker added for GATE-03 should be covered here (or by the absent-picker control) so the new requirement can actually fail.

**Stage registration** (lines 5626-5628):
```sh
run_stage native-host stage_native_host
run_stage native-host-negatives stage_native_host_negatives
run_stage native-production-build stage_native_production_build
```
No new stage is added (CONTEXT lock).

**Docs stage pattern** for DOC-01 fixture work (lines 2026-2034):
```sh
stage_docs_claims() {
  checker sh "$here/docs-check"
}
stage_docs_claims_negatives() {
  dc_rc=0
  run_controls --ok-prefix --require-negative --need HARNESS_NO_FILE @DIR@scripts/check tests/docs tests/docs sh "$here/docs-check" --root @DIR@ @EXPECT@ || dc_rc=$?
```

---

### `consumer/macos/UITests.m` (test, async polling)

**Analog:** `consumer/macos/UITests.m` (self)

**Bounded deterministic wait helper** (lines 539-550):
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

**Convenience wrappers** (lines 552-557, 568-573):
```objc
- (NSString *)waitForStateField:(NSString *)key equals:(NSString *)expected timeout:(NSTimeInterval)timeout
{
    return [self waitForStatePredicate:^BOOL(NSString *state) {
        return [[self observationValue:key fromRecord:state] isEqualToString:expected];
    } timeout:timeout];
}
```

**Current flaky assertion to replace** (lines 642, 651):
```objc
    uint64_t callbacks = (uint64_t)[[self observationValue:@"callbacks" fromRecord:bootState] longLongValue];
...
        ![self require:callbacks > 0u caseName:@"lifecycle_device_callback"] ||
```
Replacement shape (RESEARCH Code Examples):
```objc
    NSString *callbackState = [self waitForStatePredicate:^BOOL(NSString *state) {
        return [[self observationValue:@"callbacks" fromRecord:state] longLongValue] > 0;
    } timeout:15.0];
    if (![self require:callbackState.length != 0u caseName:@"lifecycle_device_callback"]) return;
```
Drop the now-unused `callbacks` local if nothing else uses it. Failure is timeout-only, exactly as the decision requires.

**Convention:** `require:caseName:` records a typed case failure; `monotonicNanoseconds` never sleeps past the bound; 20 ms poll cadence.

---

### `consumer/macos/PlayerHost.h` (header, data structure — IN-01)

**Analog:** `consumer/macos/PlayerHost.h` (self) `DSVideoCursor`/`DSFrameAssembler` (lines 14-41)

```objc
enum {
    DSHostVideoBytes = 96 * 1024,
    DSHostFrameMaxLines = 263,
    DSHostFrameMaxWidth = 682,
    DSHostFrameAssemblerBytes = 768 * 1024
};

typedef struct DSVideoCursor {
    ...
    uint32_t recordCount;
} DSVideoCursor;

typedef struct DSFrameAssembler {
    ...
    uint32_t publishedFrames;
    uint64_t lostRecords;
    uint64_t refusedBatches;
    uint32_t resyncs;
} DSFrameAssembler;
```

**Dead-field evidence (verified this session):**
- `DSHostFrameAssemblerBytes` (line 18): declaration only, no other reference.
- `recordCount` (line 28): written at `HostMedia.m:167,174,193`, never read.
- `refusedBatches` (line 39): written at `HostMedia.m:409,415`, never read.
- `resyncs` (line 40): written/passed at `HostMedia.m:149-177,380,403`, never read as a value.

Keep `publishedFrames` and `lostRecords`: they are read by `MediaTests.m:194,334`. Remove only the four verified-unused symbols and their writes, with no behaviour change.

**Convention:** structs are POD with explicit widths; proof-only fields are documented in comments; keep the `DSVideoCursor` layout otherwise intact.

---

### `consumer/macos/HostMedia.m` (host service, event-driven/ring — IN-01/IN-02/IN-03)

**Analog:** `consumer/macos/HostMedia.m` (self)

**Atomic-init block** (lines 431-464) — IN-02 model:
```objc
- (instancetype)init
{
    self = [super init];
    if (self != nil) {
        _ring = calloc(1u, sizeof(*_ring));
        _context = calloc(1u, sizeof(*_context));
        if (_ring == NULL || _context == NULL) {
            return nil;
        }
        atomic_init(&_ring->readCursor, 0u);
        atomic_init(&_ring->writeCursor, 0u);
        atomic_init(&_ring->generation, 0u);
        atomic_init(&_ring->inFlight, 0u);
        atomic_init(&_ring->callbacks, 0u);
        atomic_init(&_ring->consumedFrames, 0u);
        atomic_init(&_ring->underflowFrames, 0u);
        atomic_init(&_ring->overflowFrames, 0u);
        atomic_init(&_ring->coreLostFrames, 0u);
        _context->ring = _ring;
        _context->generation = 0u;
```
`DSAudioRing` also declares `_Atomic uint64_t staleCallbacks` (`AudioRender.h:46`); it is absent from this init list and is the partial-init atomic the finding names. Initialise it in the same block (`atomic_init(&_ring->staleCallbacks, 0u);`) and ensure the `_ring == NULL || _context == NULL` early return does not leave an allocation uninitialised/leaked.

**Ring reset/stop precedent** (`AudioRender.c:83-103`) shows the full set of atomics that must be initialised for a ring to be usable, including `staleCallbacks`.

**Dead-counter write sites to remove under IN-01:** lines 167,174,193 (`cursor->recordCount`), 409,415 (`assembler->refusedBatches`), and the `resyncs` argument at 149-177/380/403.

---

### `consumer/macos/AudioRender.c` (core service, streaming — IN-03)

**Analog:** `consumer/macos/AudioRender.c` (self)

**Channel validation guard** (lines 245-262) — pattern for an explicit `channels == 1` multi-buffer guard:
```c
    for (bufferIndex = 0u; bufferIndex < outputData->mNumberBuffers; bufferIndex++) {
        AudioBuffer *buffer = &outputData->mBuffers[bufferIndex];
        uint32_t channels = buffer->mNumberChannels;
        float *samples = (float *)buffer->mData;
        size_t needed;

        if (samples == NULL || channels == 0u || channels > (uint32_t)DSHostAudioMaxChannels ||
            (size_t)frameCount > SIZE_MAX / sizeof(float) / (size_t)channels) {
            if (samples != NULL) {
                memset(samples, 0, buffer->mDataByteSize);
            }
            continue;
        }
```

**The implicit multi-buffer assumption** (lines 273-283):
```c
            if (outputData->mNumberBuffers == 1u && channels >= 2u) {
                uint32_t channel;

                samples[(size_t)frame * (size_t)channels] = left;
                samples[(size_t)frame * (size_t)channels + 1u] = right;
                for (channel = 2u; channel < channels; channel++) {
                    samples[(size_t)frame * (size_t)channels + (size_t)channel] = 0.0f;
                }
            } else {
                samples[frame] = bufferIndex == 0u ? left : (bufferIndex == 1u ? right : 0.0f);
            }
```
The `else` branch assumes each non-interleaved buffer is single-channel (`channels == 1`) and maps buffer 0→left, 1→right, others→0. Under the host's `interleaved:NO` stereo format it is correct. IN-03 may make this explicit by guarding `channels != 1u` (zero-fill and continue, mirroring the validation guard above) or by zero-filling trailing channels; either is acceptable as long as the host format's output is byte-identical.

**Preservation constraint:** the callback leaf must stay lock-free/allocation-free; only copy or `memset` (the `DS_AUDIO_RENDER_LEAF_BEGIN/END` whitelist at 191/296 is checked by `build-macos.sh --check-callback-safety`).

---

### `consumer/macos/MachineSession.m` (host service, request-response — IN-04)

**Analog:** `consumer/macos/MachineSession.m` (self)

**Temp+rename proof writer** (lines 302-337) — copy this shape for `native-ui-observation`:
```objc
/* Write one bounded key=value proof record into the run-owned channel. The
 * write goes to a sibling temp file and is renamed into place, so the XCTest
 * reader never sees a truncated record. */
BOOL DSHostWriteNativeUIState(NSString *record)
{
    ...
    pathLength = snprintf(statePath, sizeof(statePath), "%s/native-ui-state", resolved);
    tempLength = snprintf(tempPath, sizeof(tempPath), "%s/native-ui-state.tmp", resolved);
    ...
    descriptor = open(tempPath, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (descriptor < 0) return NO;
    written = write(descriptor, text, length);
    (void)close(descriptor);
    ok = written == (ssize_t)length ? YES : NO;
    if (ok && rename(tempPath, statePath) != 0) {
        (void)unlink(tempPath);
        return NO;
    }
    return ok;
}
```

**Current outlier to fix** (`ds_write_proof_observation`, lines 406-436):
```c
    pathLength = snprintf(observationPath, sizeof(observationPath), "%s/native-ui-observation", resolved);
    ...
    descriptor = open(observationPath, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
```
Apply the sibling `native-ui-observation.tmp` + `rename()` pattern above, preserving the existing fixed `record` format, the 4096-byte bound, `O_CLOEXEC`, and the `0611`/`0600` mode. Use `unlink(tempPath)` on rename failure.

**Path-safety precedent:** `ds_resolve_proof_channel` and the fixed-name/lexical checks in `DSHostProofConsumeCommand` (lines 339-364).

---

### `consumer/macos/FixtureTests.m` (test, batch — IN-05)

**Analog:** `consumer/macos/MediaTests.m` computed counter

**Counter + print pattern** (`MediaTests.m:32-33,55-59,896-901`):
```objc
static int g_cases;
...
static void ds_media_case(const char *name)
{
    g_cases++;
    printf("NATIVE_MEDIA_CASE name=%s\n", name);
}
...
            printf("NATIVE_MEDIA_VIDEO_RESULT %s cases=%d evidence=E0-repeatability-only\n", g_failures == 0 ? "ok" : "FAIL",
                   g_cases);
```

**Hard-coded literal to replace** (`FixtureTests.m:498`):
```objc
            printf("NATIVE_FIXTURE_RESULT %s cases=10 evidence=E0-repeatability-only\n", code == 0 ? "ok" : "FAIL");
```
Add a global counter incremented by the fixture case-start helper (mirror `ds_media_case`) and print it. Mirror the casing/result shape. Then update `native-host-check` so the result stays exactly-once: either keep a literal that matches the computed value or move it to a shape regex `cases=[1-9][0-9]*` and add a valid line to `sample()`.

---

### `consumer/macos/MediaTests.m` (test, batch/streaming — IN-03 optional case)

**Analog:** `consumer/macos/MediaTests.m` (self)

**Ring helper** (lines 449-457):
```objc
static DSAudioRing *ds_media_ring(void)
{
    DSAudioRing *ring = calloc(1u, sizeof(*ring));

    if (ring != NULL) {
        DSAudioRingReset(ring, 1u);
    }
    return ring;
}
```

**Multi-buffer AudioBufferList builder** (lines 440-447) — reuse for a trailing-channel/`channels != 1` case:
```objc
    list->mNumberBuffers = 2u;
    list->mBuffers[0].mNumberChannels = 1u;
    list->mBuffers[0].mDataByteSize = frames * (UInt32)sizeof(float);
    list->mBuffers[0].mData = left;
    list->mBuffers[1].mNumberChannels = 1u;
    list->mBuffers[1].mDataByteSize = frames * (UInt32)sizeof(float);
    list->mBuffers[1].mData = right;
```
A new optional audio case should use `ds_media_case("audio-...")`, `ds_media_assert(...)`, run under the sanitizer stage, and follow the existing `audio-format`/`audio-pcm` case layout (lines 467-479).

**Result reporting:** `NATIVE_MEDIA_AUDIO_RESULT ok cases=%d ...` (lines 896-901); `g_cases` is incremented per `ds_media_case`.

---

### `docs/integration/libfuturo/MISMATCHES.tsv` (data record, static — DOC-01)

**Analog:** same file rows 6-17; fixture `tests/docs/ok-lfm/docs/integration/libfuturo/MISMATCHES.tsv`

**Row shape** (existing, 11 TAB fields):
```
id	area	ds_side	ds_ref	lf_side	lf_source	verdict	status	contract_ref	reproducer	revisit
LFM-01	input-mask-width	...	header:...;case:...;const:...;calc:...	...	secondhand:.planning/bootstrap/EMULATOR-DNA.md#LibFuturo	candidate-mismatch	assumed		case:input_refusal_rows	decision 7; fit is not accuracy, compatibility or qualification
```
For a `verified` row, field 9 must be four `|`-separated pieces whose field 1 matches `^[^@ ]+@[^ ]+$` (see `docs-check` below). Two valid shapes:
- **Option A (no checker change):** `local@f13f3a8|include/libfuturo/libfuturo.h|f02dfea378c724a1ba752ec262604d2c937cb6140f155889e5314dcc18d4bc9c|2026-12-09`
- **Option B (literal `local:`):** `local:f13f3a8|include/libfuturo/libfuturo.h|<sha>|2026-12-09` **plus** a `docs-check` grammar extension and a new positive fixture (below).

Keep `lf_source` as `secondhand:FILE#SECTION` (Pitfall 5); the four-field grammar holds one FILE + one SHA (Pitfall 6), so record the `docs/contract.md` SHA `dab2463445469956236e85a460ae9a9bc1a5b0ceda14e1653f06bb47deb320bc` in the README, not a row. Every row stays ≤520 ASCII chars (the docs-check per-line cap, raised from 399 for the `local:` contract_ref rows) and keeps the fixed `revisit` disclaimer.

**Fixture analog** (`tests/docs/lfm-verified-no-ref/`): same mini-root layout (`AGENTS.md`, `README.md`, `api/`, `docs/`, `scripts/`, `src/`, `tests/`) with an `EXPECT` file naming the expected code. The positive fixture (Option B) copies `tests/docs/ok-lfm/` and adds exactly one verified row with the accepted `local:` ref. `ok-lfm` (all-`assumed`) is the clean-pass fixture shape.

---

### `docs/integration/libfuturo/README.md` (docs, static — DOC-01)

**Analog:** same file (lines 19-23, "If a contract path is supplied later")

**Existing prose to extend, not replace** (lines 21-23):
```
No contract access is granted (decision 7 is deferred). If the owner supplies one, a row flips to `verified` one at a time, and only with a `contract_ref`
of the form `REPO-OR-DOC@COMMIT-OR-VERSION|FILE|SHA256|DATE-READ`. Record the commit or version, the file names, the SHA-256 and the date read, and short cited
facts; copy no text. Without that `contract_ref` the row stays `assumed` and the gate refuses it.
```
Add a section stating: no durable public ref exists; the pin is `f13f3a8` (unpushed, subject to rewrite); the header SHA and `docs/contract.md` SHA; date read 2026-12-09; the pin must be re-verified before reliance.

**Constraint:** `docs-check` scans this README with `claim_re` (lines 343-349), so avoid withheld claim words (accurate, compatible, boots, etc.). Do not claim the fit is verified beyond the recorded local read.

---

### `scripts/docs-check` (checker, awk — DOC-01, only if Option B)

**Analog:** same file (lines 294-298, 343-349)

**Verified-row grammar** (lines 294-298):
```awk
      if ($8 == "verified") {
        np = split($9, cr, "|")
        good = (np == 4 && cr[1] ~ /^[^@ ]+@[^ ]+$/ && cr[2] != "" && length(cr[3]) == 64 && cr[3] ~ /^[0-9a-f]+$/ && cr[4] ~ /^[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]$/)
        if (!good) viol("LFM_VERIFIED_NO_REF", $1 " is verified without a contract_ref of the form REPO-OR-DOC@COMMIT-OR-VERSION|FILE|SHA256|DATE-READ") # rule-lfm-verified
      }
```
Option A needs no change. Option B rewrites `good` so field 1 is a parenthesized alternation inside the conjunction — `(cr[1] ~ /^[^@ ]+@[^ ]+$/ || cr[1] ~ /^local:[0-9a-f]+$/)` — and adds a positive fixture so the accepted shape is gate-tested (do not append the `local:` test as a disjunct of the whole expression, or the FILE/SHA-256/DATE checks stop applying to `local:` rows). Keep the `# rule-lfm-verified` comment tag (selftest mutation depends on rule tags).

**README claim scan** (lines 343-349):
```sh
  lfm_readme="$root/docs/integration/libfuturo/README.md"
  if [ -f "$lfm_readme" ]; then
    lfm_rh=$(awk -v re="$claim_re" 'tolower($0) ~ re { print NR }' "$lfm_readme")
    for lfm_n in $lfm_rh; do
      addv docs/integration/libfuturo/README.md LFM_CLAIM_WORD "$lfm_n" "a withheld claim word" # rule-lfm-claim-readme
    done
  fi
```

**Convention:** `addv FILE CODE LINE DETAIL` accumulates violations; `viol()` inside the TSV awk; `--expect CODE` returns `EXPECT_OK`; clean exit prints `INTG rows=N ...` then `STATUS docs ok`.

---

### `.planning/WINDOWS.md` (planning record, tool-owned — EVID-04 #5)

**Analog:** same file table/JSON (lines 16-23, 79-91) + tool contract (lines 12-14)

```
> Mark fixed with `gsd-tools windows fixed <id>`.
```
Use the tool, not a hand edit. It updates the table row, the JSON block, `fixed_count`/`open_count`, and `last_updated` atomically. The row for item 5 currently reads `open` with the LENR/DVSSR stub description; after the tool runs, the description should carry code evidence: `src/core/vdc.c` starts the LENR and DVSSR transfers (`vdc.c:152-191,255-263`) and `ds_vdc_flag` has `beam.c`/`vdc.c` callers (`beam.c:228-231,263-292`).

Verification: `gsd_run windows status` should report `open_count: 0` after the change.

---

### `.planning/milestones/v1.4-phases/12-native-macos-local-play/12-VERIFICATION.md` (verification record, tool-owned — EVID-04)

**Analog:** same file frontmatter (lines 1-58) + body (lines 60-77, 215-223)

**Frontmatter shape to reconcile:**
```yaml
---
phase: 12-native-macos-local-play
verified: 2026-12-09T15:15:26Z
status: passed
score: 25/26 must-haves verified
covered_files:
  - .planning/phases/12-native-macos-local-play/12-01-PLAN.md
  ...
covered_digest: "v4:sha256:3f7f08cb37b5c75445c082c8b6928355b97a376cfc23ea202a3061663d69381e"
behavior_unverified: 1
overrides_applied: 0
```
Three coordinated changes: (1) `status: passed` in frontmatter **and** body (`**Status:** human_needed` at line 64 currently contradicts it); (2) `overrides_applied: 1` and the owner waiver (`WINDOWS.md` #6) named; (3) repoint every `covered_files` entry from `.planning/phases/12-...` to `.planning/milestones/v1.4-phases/12-native-macos-local-play/...`, then recompute `covered_digest`.

**Digest recipe** (RESEARCH, from `gsd-tools` `verification.cjs:723-851`):
```sh
P=.planning/milestones/v1.4-phases/12-native-macos-local-play
gsd_run verification fingerprint "$P" \
  "$P/12-01-PLAN.md" "$P/12-01-SUMMARY.md" ... "$P/12-05-SUMMARY.md" \
  README.md consumer/build-macos.sh consumer/macos/AudioRender.c consumer/macos/AudioRender.h \
  consumer/macos/FixtureTests.m consumer/macos/HostMedia.m consumer/macos/MachineSession.m \
  consumer/macos/MediaTests.m consumer/macos/PlayerApp.m consumer/macos/PlayerHost.h \
  consumer/macos/UITests.m consumer/macos/ui-proof.sh fixtures/manifest/consumer_io.toml \
  fixtures/src/consumer_io.checks fixtures/src/consumer_io.s scripts/check scripts/consumer-proof \
  scripts/native-host-check
gsd_run verification status "$P"   # must be status: passed, not stale
```

**Ordering constraint (critical):** the covered set includes the very files GATE-03/CODE-01 edit. Recompute the fingerprint **last**, after all code/doc edits, and re-run it if any covered file changes again. Never hard-code the plan-time digest.

## Shared Patterns

### Fail-closed marker inventory
**Source:** `scripts/native-host-check:80-94`; consumed by `scripts/check:2594-2598`
**Apply to:** all new required markers in `native-host-check`
A missing, silent, duplicated or wrong marker is `FAIL`, never a pass. Every positive must appear exactly once; required lines use `grep -Fxc` and must equal 1.

### Bounded deterministic polling
**Source:** `consumer/macos/UITests.m:539-550` (`waitForStatePredicate:timeout:`)
**Apply to:** `lifecycle_device_callback` and any asynchronous proof state
Poll an app-written record on a monotonic clock at a 20 ms cadence; return empty on timeout so `require:` records a typed case failure. No fixed `sleep`-until-likely assertions.

### Temp+rename proof records
**Source:** `consumer/macos/MachineSession.m:302-337` (`DSHostWriteNativeUIState`)
**Apply to:** `native-ui-observation`, any new proof record
Write sibling `NAME.tmp` with `O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC, 0600`, `write`, `close`, then `rename()`; `unlink` the temp on rename failure. Readers never see a truncated record.

### Computed case counters
**Source:** `consumer/macos/MediaTests.m:32-33,55-59,896-901`
**Apply to:** `FixtureTests.m` result line (IN-05) and any new case group
Increment a global in the case-start helper; print it in the result marker instead of a literal. A hard-coded `cases=N` is a label, not a measurement.

### Lock-free audio callback
**Source:** `consumer/macos/AudioRender.c:191-296` (leaf bounded by `DS_AUDIO_RENDER_LEAF_BEGIN/END`)
**Apply to:** any AudioRender change
No lock, wait, allocation, Objective-C message, file I/O or emulator call. Validate buffers/channels first; copy or `memset` only. `build-macos.sh --check-callback-safety` fails the gate on a planted call.

### Tool-owned record math
**Source:** `gsd-tools windows fixed` / `gsd-tools verification fingerprint`/`status`
**Apply to:** `WINDOWS.md` #5, `12-VERIFICATION.md`
Never hand-edit counts, JSON status, or `covered_digest`. The CLI owns CRLF-normalised v4 digests, stage/summary union, containment checks, and atomic ledger updates.

### Docs pin discipline
**Source:** `scripts/docs-check:294-298,343-349`
**Apply to:** `MISMATCHES.tsv` + LibFuturo `README.md`
`verified` requires a four-field `contract_ref`; `lf_source` stays `secondhand:`; every row ≤520 ASCII (the raised per-line cap); fixed `revisit` disclaimer; no withheld claim words in the README.

## No Analog Found

None. Every target and optional file has a concrete in-repo analog; two are tool-owned (`WINDOWS.md`, `12-VERIFICATION.md`) and must be mutated through `gsd-tools`, not pattern-copied.

## Metadata

**Analog search scope:** `scripts/`, `consumer/macos/`, `docs/integration/libfuturo/`, `tests/docs/`, `.planning/`
**Files scanned (read this session):** `scripts/consumer-proof`, `scripts/native-host-check`, `scripts/check` (targeted ranges 2023-2044, 2568-2697, 5415-5469, 5615-5649), `scripts/docs-check`, `consumer/macos/UITests.m`, `PlayerHost.h`, `HostMedia.m`, `AudioRender.c`, `AudioRender.h`, `MachineSession.m`, `FixtureTests.m`, `MediaTests.m`, `docs/integration/libfuturo/{README.md,MISMATCHES.tsv}`, `tests/docs/{ok-lfm,lfm-verified-no-ref}`, `.planning/WINDOWS.md`, `12-VERIFICATION.md`
**Tracked-source check:** every named analog is git-tracked (`git ls-files --error-unmatch`); no gitignored capability mirrors are referenced.
**Pattern extraction date:** 2026-12-09
