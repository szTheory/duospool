# Phase 12: Native macOS Local Play - Pattern Map

**Mapped:** 2026-12-05  
**Files analyzed:** 8 inferred implementation areas  
**Analogs found:** 6 / 8; native UI and real-time audio have no in-repo analog

## Scope and Path Notes

CONTEXT.md and RESEARCH.md specify behavior and integration points but do not lock new source paths or target layout. The candidate paths below are suggestions for planning, not owner decisions. Existing analogs are references, not requested edits. Every analog named here was verified as tracked source with git ls-files.

## File Classification

| New/Modified File Candidate | Role | Data Flow | Closest Analog | Match Quality |
|-----------------------------|------|-----------|----------------|---------------|
| consumer/macos/PlayerApp.m | controller/component | event-driven, request-response | none | no analog |
| consumer/macos/MachineSession.m | service | event-driven, request-response, streaming | consumer/main.c and include/duospool/duospool.h | role-match |
| consumer/macos/DSVRFrame.c | utility | transform, streaming | consumer/main.c | exact parser, partial frame assembly |
| consumer/macos/AudioRing.c | utility | streaming | consumer/main.c | PCM accounting only |
| consumer/build-macos.sh | config/build | batch | consumer/build-cc.sh | role-match |
| consumer/macos/HostTests.m or equivalent | test | event-driven, transform | scripts/consumer-proof and fixtures | partial |
| scripts/consumer-proof | test/harness | request-response, file-I/O | existing scripts/consumer-proof | exact |
| scripts/check | config/test gate | batch | existing scripts/check | exact |

The test path is not named upstream; choose it during planning. Keep fixture source, manifest, and rights records unchanged. scripts/pkg-install is an existing package seam to reuse, not a new edit.

## Pattern Assignments

### consumer/macos/PlayerApp.m (controller/component, event-driven)

**Analog:** None. The tracked tree has no Objective-C/AppKit app, NSOpenPanel implementation, AVAudioSourceNode callback, or GUI automation target.

Keep AppKit work on the main thread. The window, file panel, status, and drawing should communicate with a session worker through host-owned state. A panel cancellation leaves the host idle; a failed load clears guest presentation and output. Never call the machine from UI callbacks. Use system frameworks only.

### consumer/macos/MachineSession.m (service, request-response and streaming)

**Analog:** consumer/main.c and include/duospool/duospool.h. consumer/main.c is the separately built public-package consumer, not runner-private code.

**Imports and bounded load contract** (consumer/main.c lines 35-45, 364-389):

    #include <duospool/duospool.h>
    #include <stdint.h>
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>

    #define ABI_PIN 3u
    #define ROM_CAP 1048576u
    #define ROM_READ_CAP (ROM_CAP + 513u)

The C consumer opens read-only, allocates a fixed cap plus one byte, rejects a read beyond the cap, and closes its file on success/error. Adapt this bounded-load behavior to the selected URL and platform file access; do not retain payload bytes after boot succeeds.

**Public boot/run pattern** (consumer/main.c lines 1303-1369):

    memset(&rq, 0, sizeof rq);
    rq.struct_size = (uint32_t)sizeof rq;
    rq.profile_id = "pce-hucard-2btn";
    rq.profile_rev = 1u;
    rq.binding_count = (uint32_t)(sizeof profile_binding / sizeof profile_binding[0]);
    rq.bindings = profile_binding;
    rq.mapper = "plain";
    rq.byte_order = DUOSPOOL_BYTE_ORDER_PCE;
    rq.header = DUOSPOOL_HEADER_NONE;
    rq.content = h->rom;
    rq.length = h->rom_len;
    st = duospool_boot(h->machine_memory, rounded, &rq, &br);

    memset(&rr, 0, sizeof rr);
    rr.struct_size = (uint32_t)sizeof rr;
    rr.until_mclk = o->until;
    rr.sink_count = sink_count;
    rr.sinks = sinks;
    st = duospool_run(br.machine, &rr, &res);
    if (st != DUOSPOOL_OK || res.reason != DUOSPOOL_RUN_UNTIL) {
        set_verdict(&v, OUT_HARNESS_FAILURE, st != DUOSPOOL_OK ? status_text(st) : "run_reason");
        return OUT_HARNESS_FAILURE;
    }

Use the installed header and explicit profile/content declarations. Keep machine memory and sinks host-owned and aligned as the public header requires. One worker owns a machine and serializes every public call. run.until_mclk is an absolute bound; result.machine_time is authoritative for the next input time (include/duospool/duospool.h lines 15-26, 92-128, 151-182).

**Input timestamp and release pattern** (consumer/main.c lines 1186-1198, 1222-1227):

    event_at = ready_run.machine_time;
    memset(&event, 0, sizeof event);
    event.at = event_at;
    event.port = 1u;
    event.mask = 1u;
    status = duospool_input_push(boot_result.machine, &event, 1u);

    release_at = proof_run.machine_time;
    event.at = release_at;
    event.mask = 0u;
    status = duospool_input_push(boot_result.machine, &event, 1u);

Queue logical levels on the worker at the actual returned machine time; zero means released. Focus loss uses the same zero-mask path. The header documents bit order and thread ownership (lines 15-24, 130-135).

### consumer/macos/DSVRFrame.c (utility, transform/streaming)

**Analog:** consumer/main.c lines 410-516, an independent consumer-side DSVR parser.

**Bounds-first record parsing** (consumer/main.c lines 425-463):

    if (bytes == NULL || length == 0u) return 0;
    while (offset < length) {
        if (length - offset < (uint64_t)VIDEO_HEADER_BYTES) return 0;
        record = bytes + (size_t)offset;
        record_bytes = (uint32_t)video_u16(record + 16u);
        line = (uint32_t)video_u16(record + 12u);
        frame_lines = (uint32_t)video_u16(record + 14u);
        active_w = (uint32_t)video_u16(record + 24u);
        if (active_w > VIDEO_MAX_DOTS || frame_lines == 0u || line >= frame_lines) return 0;
        payload_bytes = (4u * active_w + 7u) & ~7u;
        if (record[35] != 1u || record_bytes != VIDEO_HEADER_BYTES + payload_bytes ||
            (record_bytes & 7u) != 0u || (uint64_t)record_bytes > length - offset) return 0;
        offset += (uint64_t)record_bytes;
        seen++;
    }
    return offset == length && seen == count;

Decode byte fields explicitly; check remaining length before reading or advancing. Also retain current checks for nonzero timing, reserved fields, and full count. Do not cast attacker-controlled DSVR bytes to a struct.

**Complete-frame pattern** (consumer/main.c lines 465-509): candidate line zero must be later than readiness; scan at most VIDEO_COUNT_LIMIT ordered lines, require the same frame id and frame_lines on each line, and publish only if complete. Adapt this to a capped host assembler that carries bounded partial records across sink chunks and transfers an immutable complete frame to AppKit. Keep raw records and prepared pixels as separate observations. This format is provisional.

### consumer/macos/AudioRing.c (utility, streaming)

**Analog:** consumer/main.c lines 1322-1345 and 1378-1409; public PCM layout in include/duospool/duospool.h lines 70-88.

**PCM sink bounds and accounting:**

    uint64_t frames = o->until / DUOSPOOL_PCM_MCLK_PER_FRAME + PCM_SLACK;
    if (frames > PCM_FRAME_LIMIT) return OUT_HARNESS_FAILURE;
    h->pcm = (uint8_t *)malloc((size_t)frames * DUOSPOOL_PCM_FRAME_BYTES);
    sinks[1].kind = DUOSPOOL_SINK_PCM;
    sinks[1].capacity = (uint32_t)frames;
    sinks[1].data = h->pcm;

    pcm_frames = res.machine_time / DUOSPOOL_PCM_MCLK_PER_FRAME;
    pcm_ok = sinks[1].first == 0u && sinks[1].lost == 0u &&
             sinks[1].seq == sinks[1].count &&
             sinks[1].bytes == (uint64_t)sinks[1].count * DUOSPOOL_PCM_FRAME_BYTES;

Validate first/count/lost/seq/bytes and the count against returned machine time before converting. The public contract is one 8-byte stereo frame (left then right, little-endian u32) per 192 master clocks. Convert outside the render callback; callback only copies prepared samples or inserts silence. There is no in-repo SPSC ring, host conversion, or realtime callback to copy. Test overflow and underflow independently and report counters outside the callback.

### consumer/build-macos.sh (config/build, batch)

**Analog:** consumer/build-cc.sh lines 20-37.

    if command -v pkgconf > /dev/null 2>&1; then
      pc=pkgconf
    elif command -v pkg-config > /dev/null 2>&1; then
      pc=pkg-config
    else
      echo "build-cc: neither pkgconf nor pkg-config is installed" >&2
      exit 2
    fi
    "$pc" --exists duospool || exit 2
    cflags=$("$pc" --cflags duospool)
    libs=$("$pc" --libs --static duospool)
    cc -std=c11 -pedantic -Wall -Wextra -Wconversion -Werror \
      -MD -MF "$out.d" $cflags "$here/main.c" -o "$out" $libs

Keep installed-prefix pkg-config as the only DuoSpool dependency source. Adapt the command for Objective-C and link only AppKit/AVFoundation system frameworks. The existing script is a C build example, not an AppKit project. The relocated consumer proof should inspect compiler dependency paths against the prefix and system SDK roots.

### scripts/consumer-proof (test/harness, request-response and file-I/O)

**Analogs:** scripts/consumer-proof itself; scripts/pkg-install creates the prefix and removes its copied source/build tree; consumer/ is copied into a fresh work directory.

**Isolated run and dependency check** (scripts/consumer-proof lines 150-160, 181-211, 214-218):

    clean_run() {
      cr_pc=$1
      shift
      env -i "PATH=$PATH" "HOME=$home" "PKG_CONFIG_LIBDIR=$cr_pc" "$@"
    }

    work=$tmp/work
    proj=$work/proj
    mkdir -p "$proj/roms" "$work/out"
    cp -R "$root/consumer" "$proj/consumer"

Existing proof builds the copied consumer with only the installed prefix and accepts dependencies only under the copied consumer, prefix, or allowed system roots. Extend that path to compile and run the native app after source/build removal. Preserve its scratch cleanup, path isolation, and source-absence assertion. Test the actual selected-file flow; if GUI automation is unavailable, report a harness error, not a pass.

**Install/source-removal seam** (scripts/pkg-install lines 327-345):

    cd "$src"
    cmake --preset release
    cmake --build --preset release --target duospool ds_headless
    cmake --install build/release --prefix "$prefix"
    cd "$root"
    remove_under "$scratch" "$src"
    if [ -e "$src" ] || [ -e "$src/build/release" ]; then
      bad "PKG_SRC_PRESENT the scratch source or build tree still exists after the deletion: $src"
    fi

Reuse scripts/pkg-install's relocated public archive/header. Do not link runner-private code or add the native host to the installed package allow-list.

### scripts/check (config/test gate, batch)

**Analog:** scripts/check lines 2520-2565, 5294-5334, and 5440-5462.

The existing consumer proof stage runs fixture build, gate build, and pkg_build_once; then requires named CONSUMER_PROOF markers and an exact result count. The negative stage checks a minimum CONSUMER_NEG count plus named controls. Every stage function must be registered in the run list; inventory_missing reports any omitted function. run_stage treats exit 0 as PASS, 1 as FAIL, other codes as ERROR, and records elapsed seconds; --timing prints the duration.

Add focused host and negative-control stage functions, register each one, and check required markers/counts so missing or silent checks fail closed. Keep harness-unavailable separate from a tested malformed-media refusal. Use the existing per-run scratch convention and cleanup.

### Existing fixture generation and manifest checks (unchanged)

**Analogs:** fixtures/src/consumer_io.s, fixtures/src/consumer_io.checks, fixtures/manifest/consumer_io.toml, scripts/fixture-build, scripts/fixture-check, scripts/rights-check.

The consumer_io manifest declares the project-authored 0BSD source, recipe, 262144-byte generated image, hash, and generated-not-committed status (manifest lines 4-18). The assembly source explains the fixture's input/video assumptions. fixture-build assembles to ignored gate scratch and emits NAME SIZE SHA256 to fixtures-authored.used (scripts/fixture-build lines 216-242). fixture-check compares emitted size/hash against every manifest entry and rejects unlisted or stale entries (scripts/fixture-check lines 114-130). rights-check uses manifests as the authored-fixture allow-list.

Use generated fixture images only. consumer_io is the existing input/static-background exercise; psg_tone is the existing raw PCM sink-structure example. Preserve source/recipe/identity/terms checks, and do not interpret either as hardware qualification.

## Shared Patterns

### Public package and machine ownership

**Sources:** include/duospool/duospool.h lines 15-26, 70-88, 92-128, 130-182; consumer/main.c lines 1275-1369.  
**Apply to:** session, parser, and audio producer.

Use caller-owned aligned memory and the installed public header. One worker owns a machine and serializes calls. Run bounds are absolute; input timestamps use returned machine_time. Use refusal names and discard/reboot for reset; do not inspect opaque state or private snapshots.

### Bounds and complete publication

**Source:** consumer/main.c lines 425-516.  
**Apply to:** record assembly, file reads, and prepared video.

Bound before allocation, validate before pointer advancement, and publish only complete frames. Keep raw guest records separate from host presentation.

### Fixture and evidence discipline

**Sources:** scripts/fixture-build lines 216-242; scripts/fixture-check lines 114-153; scripts/consumer-proof lines 261-288; scripts/check lines 5307-5334.  
**Apply to:** native path and stage.

Build to ignored scratch, check fixture identity, exercise real selection, and report guest outcome, machine time, raw video/audio, presentation, UI responsiveness, and audio loss as distinct evidence. A hash or screenshot alone proves repeatability, not correctness. Keep --stage/--timing and fail-closed marker counts.

## No Analog Found

| File/area | Role | Data Flow | Reason |
|-----------|------|-----------|--------|
| consumer/macos/PlayerApp.m | controller/component | event-driven, request-response | No tracked AppKit UI or GUI automation implementation exists. |
| AVAudioSourceNode callback and SPSC ring | utility/provider | streaming | Existing C code validates PCM sink counters only; it has no callback, ring, or device conversion. |
| Native panel end-to-end automation | test | event-driven | Current consumer proof is headless; this phase must add real UI automation or clearly fail when that environment is unavailable. |

Use the Apple API references in 12-RESEARCH.md for the native host. No code under src/core or src/runner is an analog to link into the consumer; use only the installed header/archive.

## Metadata

**Analog search scope:** tracked consumer/, scripts/, include/duospool/, fixtures/, and phase context/research.  
**Tracked-source gate:** all in-repository analogs named above were checked with git ls-files; no ignored mirror path is cited.  
**Pattern extraction date:** 2026-12-05.
