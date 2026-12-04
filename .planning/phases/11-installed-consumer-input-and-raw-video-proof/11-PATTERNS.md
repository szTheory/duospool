# Phase 11: Installed Consumer Input and Raw Video Proof - Pattern Map

**Mapped:** 2026-12-04  
**Analogs found:** 5 / 5 pattern groups

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| include/duospool/duospool.h | Public C contract | Request/response | Existing input and sink declarations | Direct |
| src/api/duospool.c | API adapter | Request/response | Existing validation and sink dispatch | Direct |
| api/duospool.api | API version/surface pin | Build metadata | Existing export list and header hash pin | Direct |
| src/core/ds_core.h, src/core/io.c, src/core/run.c | Machine state and input lifecycle | Timestamped event stream | Existing fixed input schedule; live compaction is new | Close |
| src/core/serial.c, src/core/snapshot.c | Canonical state and restore | State transform | SCHD region and two-pass decoder | Direct |
| src/core/ds_obs.h, src/core/obs.c, src/core/vid.c | Raw video sink and encoding | Bounded streaming | Private DSVR sink; public translation is new | Internal only |
| tests/api/api_test.c | Public seam tests | Request/response | Input and refusal tests | Direct |
| tests/conformance/inputkinds.c | Core input tests | Event stream | Input acceptance/refusal cases | Close |
| tests/conformance/snapkinds.c | Snapshot tests | State round-trip and transform | Hand-kept layout and poisoned restore | Direct |
| consumer/main.c, consumer/build-cc.sh | Independent C host | Installed package request/response | DSV1 judge and strict package-only build | Close |
| scripts/consumer-proof, scripts/check | Integration gate | Package/build/run pipeline | Relocated consumer stage | Direct |
| fixtures/src/<new-stem>.s, fixtures/manifest/<new-stem>.toml | Authored fixture and provenance | Generated artifact | pad_2btn and bg_basic | Direct |
| fixtures/src/<new-stem>.vexp | Independent video expectations | Literal record checks | bg_basic.vexp | Direct |
| consumer/expect/<new-case>.txt | Consumer output expectation | Exact output comparison | ds_proto.txt and psg_tone.txt | Direct |

All existing analog paths above were confirmed by git ls-files. The fixture stem and case names are not locked; choose one consistent lower-case stem and use it across the source, manifest, expectation, build output, and consumer command.

## Pattern Assignments

### Public request validation and kind-specific buffer extents

**Analogs:** include/duospool/duospool.h:70-83,132-154; src/api/duospool.c:198-257,261-334; api/duospool.api:1-8.

The header is the public contract source. Its sink documentation currently defines capacity in records and lists only PSG and PCM. Update the documentation, kind constant, and capacity rule together. Preserve the provisional layout/version policy and synchronize the exact public header pin.

The wrapper validates descriptors and memory overlap before calling the core. Its current extent calculation multiplies capacity by a fixed record size (src/api/duospool.c:245-257); video must take a checked byte extent directly. Reuse the same computed extent for wrap and overlap checks. Add a video branch to the existing translation and counter-copy path (261-334); keep refusal before any machine or sink write.

Input wrapper pattern (180-195): validate the public count/pointer, zero a bounded local event array, copy fields explicitly, then pass it to the core. Keep this adapter allocation-free.

    if (s->data == NULL || s->capacity == 0u || s->capacity > sink_max_records(s->kind)) {
        continue;
    }
    bytes = (size_t)s->capacity * sink_record_bytes(s->kind);
    if (overlaps(machine, msize, s->data, bytes) || overlaps(rq, sizeof *rq, s->data, bytes)) {
        return (uint32_t)DS_RUNREF_memory_invalid;
    }

**Apply to:** public kind and capacity documentation, wrapper extent validation and dispatch, API version/pin, and consumer setup. Do not widen the two-sink maximum unless the new consumer proves it needs more.

### Input event state, canonical serialization, and restore

**Analogs:** src/core/ds_core.h:118-157; src/core/io.c:64-134; src/core/run.c:117-129; src/core/serial.c:177-224,319-329; src/core/snapshot.c:510-556.

The current state embeds a fixed 1,024-entry event array, count, and reserved word in one serialized SCHD region. The input reader evaluates absolute levels from the ordered events. Implement the approved held-level plus pending-event state at the core boundary; use actual returned machine_time when folding consumed events and accepting subsequent updates. Preserve sorted pending keys and zero unused slots.

The serializer writes each field explicitly in little-endian order and declares a fixed tagged region. Update the state fields, canonical SCHD payload/length, and serialization version together. Do not serialize C struct bytes or padding.

Snapshot restore is a two-pass pattern: the first pass validates the count, reserved fields, each event's port/mask/order, and zero unused slots; the commit pass copies only after validation (src/core/snapshot.c:510-556). Extend that same validate-then-commit structure to held levels and pending events. Test held-level restore, future-event restore, malformed input, digest equality, and run chunk equivalence.

    if (slot >= count) {
        if (at != UINT64_C(0) || port != 0u || mask != 0u) {
            return (uint32_t)DS_SNAPREF_field;
        }
        continue;
    }
    if (slot > 0u && (at < prev_at || (at == prev_at && port <= prev_port))) {
        return (uint32_t)DS_SNAPREF_field;
    }

**Apply to:** ds_core state layout, input lookup/update, accepted-run compaction, SCHD serialization, snapshot decoder/version, and conformance tests. Avoid adding a second serialization path for snapshots.

### Raw video record storage and refusal rules

**Analogs:** src/core/ds_obs.h:128-155; src/core/obs.c:409-442; src/core/vid.c:317-376; src/api/duospool.c:214-257.

The private video sink already uses byte capacity, 8-byte alignment, a bounded maximum, address-wrap validation, and whole-record writes. On insufficient capacity it drops the entire record, saturates lost, increments seq, and remains full for the rest of the call. The DSVR writer explicitly writes little-endian header fields, variable payload, and zero padding. Expose that stream through the public tagged sink; do not add frame assembly or a callback.

    if (ch->full || (uint64_t)rec_bytes > (uint64_t)ch->capacity - ch->stored || ch->count == UINT32_MAX) {
        ch->full = 1;
        if (ch->lost < UINT32_MAX) {
            ch->lost = ch->lost + 1u;
        }
        return;
    }
    for (i = 0u; i < rec_bytes; i++) {
        ch->bytes[ch->stored + (uint64_t)i] = rec[i];
    }

**Apply to:** video kind translation, byte-range checks, record counters, and public/API tests. Test a valid buffer, a valid but undersized buffer (whole-record loss), invalid or overlapping storage (refusal before write), and canaries. Keep the parsed literal fields separate from stream hashes.

### Test structure for acceptance, refusal, and snapshot coverage

**Analogs:** tests/api/api_test.c:784-817; tests/conformance/inputkinds.c:173-197,272-319,321-444; tests/conformance/snapkinds.c:4-13,29-44,253-329.

Use public API tests for status and descriptor behavior, core conformance tests for input semantics and serialization, and the installed consumer for end-to-end behavior. The conformance refusal helper copies the full instance before a call and compares it after a refusal; extend that pattern to invalid, late, duplicate-key, ordering, and pending-full cases. Existing input acceptance tests prove exact event stamps, accepted equal-time events on distinct populated ports, and frozen-state refusal; replace frozen-after-first-step expectations with the approved live queue behavior.

Snapshot tests deliberately maintain an independent stream layout/version table and poison a fresh restore target before round-tripping. Update that table and add assertions for held input plus pending events so decoder omissions do not pass through the serializer's own region map.

    if (inst != NULL) {
        memcpy(copy, inst, size);
    }
    got = ds_input_push(inst, ev, count);
    check(c, got == want, "ds_input_push returned a code other than the one the case names");
    if (inst != NULL) {
        check(c, memcmp(copy, inst, size) == 0, "a refused ds_input_push changed the instance");
    }

### Independent installed consumer, fixture provenance, and stage wiring

**Analogs:** consumer/main.c:4-8,381-521; consumer/build-cc.sh:20-37; scripts/consumer-proof:251-333; scripts/check:2516-2544; fixtures/manifest/bg_basic.toml:4-17; fixtures/src/bg_basic.vexp:4-22,48-65; scripts/fixture-build:153-180,220-257.

Extend the existing consumer, not a test runner linked to the core. consumer/main.c independently parses the guest's documented progress block and reports machine_time and digest separately; retain direct guest input verdicts and add raw video decoding/literal comparison as a distinct result. consumer/build-cc.sh obtains flags from the installed pkg-config file and builds with strict C11 warnings.

consumer-proof already verifies that the source tree is deleted, builds under a clean environment against the package prefix, compares exact output, relocates the prefix, and scans package/build-path leaks. Extend its existing run flow and add explicit success lines for new proof steps; scripts/check asserts each named line so an omitted check cannot silently pass.

Follow the authored fixture convention: SPDX 0BSD, source and exact assembly recipe, toolchain identity, size/hash, no third-party notices, generated-not-committed terms, and a bounded meaning statement. Put literal video expectations in the authored .vexp source, not values harvested from emulator output. Existing bg_basic.vexp labels model-dependent pixel/plane expectations as assumptions and labels its golden digest as repeatability only.

    id = "bg_basic"
    kind = "authored"
    source = "fixtures/src/bg_basic.s"
    licence = "0BSD"
    redistribution = "generated-not-committed"

**Apply to:** consumer/main.c, consumer/expect, fixture source/manifest/video expectations, consumer-proof control cases, and the consumer-proof stage in scripts/check. Keep correct-input, no-input, and wrong-input runs fresh; keep the static video literal check independently diagnosable. Reuse existing fixture-build, fixture-check, and rights-check behavior before adding any helper.

## Shared Patterns

- Validate complete requests and all memory extents before mutation; refusals leave machine state unchanged.
- Keep public API, private core state, canonical serialization, and independent snapshot expectations in sync in one implementation slice.
- Build generated ROM bytes only under build scratch. Record the fixture provenance and use rights-check/package leak checks.
- Make the literal guest and video expectations independent of core output. Keep hashes as repeatability evidence only.
- Add no dependency or recurring job for this proof; use the existing gate stage and report measured duration.

## No Analog Found

The repo has no public video sink or installed consumer that schedules input after the first run. These are new public translations over existing private capabilities. Keep the new code aligned with the analogs above; do not copy or expose internal implementation structs as a shortcut.

## Metadata

**Analog search scope:** public header/API, core input and observer, canonical state/snapshot code, API/conformance tests, independent consumer, fixture tooling, and local gate.  
**Pattern extraction date:** 2026-12-04
