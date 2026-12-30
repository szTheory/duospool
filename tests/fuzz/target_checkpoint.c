/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * target_checkpoint.c - ds_fuzz_checkpoint, the fuzz target of the provider restore (REFU-03). TEST CODE. It drives lf_restore_snapshot,
 * which reaches the host block, the envelope and the core stream in one call; the input format is in target_checkpoint.h.
 *
 * Invariants:
 *   a refusal is invalid_argument or limit_exceeded and leaves the captured bytes of the live session identical;
 *   an accepted state survives one advance (limit_exceeded only at the session maximum), and the seed then restores again, to the
 *   seed's own bytes apart from the session counter and the seal.
 * The session counter never goes back, so an accepted input that raised it gets a fresh instance. The live session therefore captures
 * as the seed, byte for byte, before every input, and that is what a refusal is compared with. Evidence tier E0: the target can only
 * crash or break an invariant.
 */
#include "ds_serial.h"
#include "ds_sha256.h"
#include "libfuturo.h"

#include <duospool/duospool.h>

#include "fuzz.h"
#include "target_checkpoint.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CK_PROFILE_ID "duospool-pce-hucard-2btn-v1"
#define CK_CONFIG_ID "duospool-hucard-default"
#define CK_ROM_BYTES 131072u /* the smallest image that the loader is given here; every reload hashes it twice */
#define CK_STRIDE ((size_t)256u * 3u)
#define CK_VIDEO_BYTES (CK_STRIDE * 240u)
#define CK_AUDIO_SAMPLES 4096u
#define CK_WARM_UP 3u

/* the envelope (src/core/ds_checkpoint.h) and the adapter's own host block offsets; the fit check keeps the same copy */
#define CK_HEAD 24u
#define CK_SEAL 32u
#define CK_AT_UNITS 172u
#define CK_AT_CARRY_LEN 184u
#define CK_AT_CARRY 188u
#define CK_CARRY_MAX 2792u
#define CK_SESSION_UNITS UINT64_C(1000000)

#define CK_OPS_MAX 16u
#define CK_EXTEND_MAX 64u
#define CK_FIXED_AREAS 5u

struct ds_fuzz_checkpoint_counts ds_fuzz_checkpoint_counts;

static struct {
    size_t at;
    size_t len;
} areas[CK_FIXED_AREAS + DS_REGION_COUNT];
static size_t area_count;

static uint8_t *rom;
static uint8_t *video;
static int16_t *audio;
static uint8_t *seed;
static uint8_t *input;
static uint8_t *after;
static size_t state_size;
static lf_instance *live;
static int reseal_on = 1;
static int drift_planted;

void ds_fuzz_checkpoint_set_reseal(int on)
{
    reseal_on = on;
}

void ds_fuzz_checkpoint_plant_drift(void)
{
    drift_planted = 1;
}

static lf_instance *open_session(void)
{
    lf_instance *inst = NULL;
    lf_load_request request;
    lf_load_result result;

    if (lf_create(CK_PROFILE_ID, NULL, &inst) != LF_OK) {
        return NULL;
    }
    memset(&request, 0, sizeof request);
    request.struct_size = sizeof request;
    request.content_data = rom;
    request.content_size_bytes = CK_ROM_BYTES;
    request.configuration_id = CK_CONFIG_ID;
    memset(&result, 0, sizeof result);
    if (lf_load(inst, &request, &result) != LF_OK) {
        lf_destroy(&inst);
    }
    return inst;
}

static lf_status advance(void)
{
    lf_run_request request;
    lf_run_result result;

    memset(&request, 0, sizeof request);
    request.struct_size = sizeof request;
    request.work_units = 1u;
    request.video_data = video;
    request.video_capacity_bytes = CK_VIDEO_BYTES;
    request.video_stride_bytes = CK_STRIDE;
    request.audio_data = audio;
    request.audio_capacity_samples = CK_AUDIO_SAMPLES;
    memset(&result, 0, sizeof result);
    return lf_advance(live, &request, &result);
}

static int capture(uint8_t *out)
{
    return lf_capture_snapshot(live, out, state_size) == LF_OK;
}

static uint64_t le64(const uint8_t *p)
{
    uint64_t v = 0u;
    size_t i;

    for (i = 0u; i < 8u; i++) {
        v |= (uint64_t)p[i] << (8u * i);
    }
    return v;
}

static void add_area(size_t at, size_t len)
{
    areas[area_count].at = at;
    areas[area_count].len = len;
    area_count++;
}

/* the fixed areas, then the judged regions from the region table; 0 when the walk does not end at the seal */
static int find_areas(size_t host_bytes)
{
    const size_t core = CK_HEAD + host_bytes;
    uint32_t prefix = 0u;
    size_t at;
    uint32_t i;

    add_area(0u, CK_HEAD);
    add_area(CK_HEAD, host_bytes);
    add_area(CK_HEAD + CK_AT_CARRY, CK_CARRY_MAX);
    add_area(0u, 0u); /* the length area has no bytes of its own */
    add_area(core, state_size - CK_SEAL - core);
    (void)ds_stream_prefix(&prefix);
    at = core + prefix + 4u; /* the prefix and the serial version */
    for (i = 0u; i < DS_REGION_COUNT; i++) {
        const char *tag = NULL;
        uint32_t len = 0u;

        if (ds_region_frame(i, &tag, &len) == 0u) {
            return 0;
        }
        at += 8u; /* the tag and the length */
        if (strcmp(tag, "SCHD") == 0) { /* after the slots: the count, the reserved word and the held levels */
            add_area(at + len - 16u, 16u);
        } else if (strcmp(tag, "RAM8") != 0 && strcmp(tag, "VRAM") != 0 && strcmp(tag, "SATB") != 0) {
            add_area(at, len);
        }
        at += len;
    }
    return at + CK_SEAL == state_size;
}

static int harness(const char *what)
{
    fprintf(stderr, "HARNESS_ERROR checkpoint target: %s\n", what);
    return -1;
}

int ds_fuzz_checkpoint_start(void)
{
    lf_input pad;
    size_t host_bytes;
    size_t i;

    if (area_count != 0u) {
        return 0;
    }
    /* a 128 KiB image that branches to itself: no fixture, no assembler and no file */
    rom = malloc(CK_ROM_BYTES);
    video = malloc(CK_VIDEO_BYTES);
    audio = malloc(CK_AUDIO_SAMPLES * sizeof *audio);
    if (rom == NULL || video == NULL || audio == NULL) {
        return harness("out of memory");
    }
    memset(rom, 0xEA, CK_ROM_BYTES);
    rom[0x1000] = 0x80u; /* BRA to itself at $F000 */
    rom[0x1001] = 0xFEu;
    rom[0x1FFE] = 0x00u; /* the reset vector */
    rom[0x1FFF] = 0xF0u;
    live = open_session();
    memset(&pad, 0, sizeof pad);
    pad.struct_size = sizeof pad;
    pad.buttons = 0x01u;
    if (live == NULL || lf_set_input(live, &pad) != LF_OK) {
        return harness("the provider did not load the image");
    }
    for (i = 0u; i < CK_WARM_UP; i++) {
        if (advance() != LF_OK) {
            return harness("a warm-up advance failed");
        }
    }
    if (lf_get_snapshot_size(live, &state_size) != LF_OK) {
        return harness("no snapshot size");
    }
    seed = malloc(state_size);
    after = malloc(state_size);
    input = malloc(state_size + CK_EXTEND_MAX);
    if (seed == NULL || after == NULL || input == NULL || !capture(seed)) {
        return harness("the seed was not captured");
    }
    host_bytes = state_size - duospool_snapshot_size(0u);
    /* without a carried video line the adapter's record rules would never see a seed that satisfies them */
    if ((le64(seed + CK_HEAD + CK_AT_CARRY_LEN) & UINT64_C(0xFFFFFFFF)) == 0u) {
        return harness("the seed carries no video line: change the image until it does");
    }
    if (!find_areas(host_bytes)) {
        area_count = 0u;
        return harness("the region walk does not end at the seal");
    }
    return 0;
}

size_t ds_fuzz_checkpoint_areas(void)
{
    return area_count;
}

/* 1 when this input gets a recomputed seal */
static int reseals(const uint8_t *d, size_t n)
{
    return reseal_on && (n == 0u || (d[0] & 1u) == 0u);
}

/* apply the patch list of d to a copy of the seed in input[], without the seal, and return the new length */
static size_t apply(const uint8_t *d, size_t n)
{
    size_t len = state_size;
    size_t pos = 1u;
    size_t ops;

    memcpy(input, seed, state_size);
    for (ops = 0u; ops < CK_OPS_MAX && n >= 4u && pos <= n - 4u; ops++) {
        const size_t area = d[pos] % area_count;
        const size_t bank = (size_t)(d[pos] / area_count) << 16u;
        const size_t offset = (size_t)d[pos + 1u] | ((size_t)d[pos + 2u] << 8u);
        const size_t count = d[pos + 3u];
        const uint8_t *bytes;
        size_t at;
        size_t end;

        if (count > n - pos - 4u) {
            break;
        }
        bytes = d + pos + 4u;
        pos += 4u + count;
        if (area == DS_FUZZ_CHECKPOINT_AREA_LENGTH) {
            if (count == 0u) {
                len = len != 0u ? (bank + offset) % len : 0u;
            } else {
                size_t more = count < CK_EXTEND_MAX ? count : CK_EXTEND_MAX;

                more = more < state_size + CK_EXTEND_MAX - len ? more : state_size + CK_EXTEND_MAX - len;
                memcpy(input + len, bytes, more);
                len += more;
            }
            continue;
        }
        at = areas[area].at + (area == DS_FUZZ_CHECKPOINT_AREA_CORE ? bank + offset : offset) % areas[area].len;
        end = areas[area].at + areas[area].len;
        end = end < len ? end : len;
        if (at < end) {
            memcpy(input + at, bytes, count < end - at ? count : end - at);
        }
    }
    return len;
}

int ds_fuzz_checkpoint_changes(const uint8_t *d, size_t n)
{
    const size_t len = apply(d, n);

    /* a recomputed seal undoes a patch of the seal bytes, so they do not count then */
    return len != state_size || memcmp(input, seed, reseals(d, n) ? len - CK_SEAL : len) != 0;
}

static int broken(const char *what)
{
    fprintf(stderr, "INVARIANT checkpoint: %s\n", what);
    return 1;
}

/* 1 when the captured bytes are those of the seed apart from the session counter and the seal that covers it */
static int is_seed_apart_from_units(const uint8_t *got)
{
    const size_t units = CK_HEAD + CK_AT_UNITS;

    return memcmp(got, seed, units) == 0 && memcmp(got + units + 8u, seed + units + 8u, state_size - CK_SEAL - units - 8u) == 0;
}

/* after an accepted input: the seed restores again, and a raised session counter gets a fresh instance */
static int back_to_seed(void)
{
    if (lf_restore_snapshot(live, seed, state_size) != LF_OK || !capture(after)) {
        return broken("the seed did not restore after an accepted state");
    }
    if (!is_seed_apart_from_units(after)) {
        return broken("the seed restored to another state after an accepted state");
    }
    if (le64(after + CK_HEAD + CK_AT_UNITS) == le64(seed + CK_HEAD + CK_AT_UNITS)) {
        return 0;
    }
    lf_destroy(&live);
    live = open_session();
    /* the next refusal is judged against the seed, so the fresh session must capture as it */
    if (live == NULL || lf_restore_snapshot(live, seed, state_size) != LF_OK || !capture(after) || memcmp(after, seed, state_size) != 0) {
        return broken("a fresh instance did not restore the seed");
    }
    return 0;
}

int ds_fuzz_checkpoint(const uint8_t *d, size_t n)
{
    lf_status status;
    uint64_t units;
    uint64_t saved;
    size_t len;

    if (ds_fuzz_checkpoint_start() != 0) {
        return broken("the target could not start");
    }
    len = apply(d, n);
    if (reseals(d, n) && len >= CK_SEAL) {
        ds_sha256(input, len - CK_SEAL, input + len - CK_SEAL);
    }
    ds_fuzz_checkpoint_counts.unchanged += len == state_size && memcmp(input, seed, len) == 0 ? 1u : 0u;
    status = lf_restore_snapshot(live, input, len);
    if (status != LF_OK) {
        ds_fuzz_checkpoint_counts.refused++;
        if (status != LF_INVALID_ARGUMENT && status != LF_LIMIT_EXCEEDED) {
            return broken("a refusal with a status other than invalid_argument or limit_exceeded");
        }
        if (drift_planted) {
            (void)advance();
        }
        if (!capture(after) || memcmp(after, seed, state_size) != 0) {
            return broken("a refused input changed the live session");
        }
        return 0;
    }
    ds_fuzz_checkpoint_counts.accepted++;
    /* the restored counter is the larger of the saved one and the session's own */
    units = le64(seed + CK_HEAD + CK_AT_UNITS);
    saved = le64(input + CK_HEAD + CK_AT_UNITS);
    units = saved > units ? saved : units;
    status = advance();
    if (status != LF_OK && !(status == LF_LIMIT_EXCEEDED && units >= CK_SESSION_UNITS)) {
        return broken("an accepted state did not survive one advance");
    }
    return back_to_seed();
}
