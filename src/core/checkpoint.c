/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * checkpoint.c - ds_checkpoint_size, ds_checkpoint_capture and ds_checkpoint_restore (SEAM-01, SEAM-02; T-73-01 to T-73-03, T-73-06, T-73-07). The layout of format 1 is in ds_checkpoint.h, the order of the checks in snapshot_refusals.def.
 * Every check runs before the first write: a refused capture writes nothing into out, and a refused restore writes nothing into the instance, host_out or result (ds_restore_bound is itself
 * validate-then-commit, so its refusal is still a refusal of the whole call; it also refuses a stream that would change what only boot sets). The stream inside the envelope is the one of ds_snapshot: there is no second serializer.
 */
#include <stddef.h>
#include <stdint.h>

#include "ds_checkpoint.h"
#include "ds_core.h"
#include "ds_sha256.h"
#include "ds_snapshot.h"

#define DS_CHECKPOINT_HEAD 24u /* the bytes before the host block */
#define DS_CHECKPOINT_FORMAT 1u

_Static_assert(DS_CHECKPOINT_HEAD + DS_SHA256_BYTES == DS_CHECKPOINT_OVERHEAD, "the overhead is the head and the seal");

static const uint8_t ds_checkpoint_magic[8] = {'D', 'S', 'C', 'K', 'P', 'T', 0, 0};

/* do [a, a + an) and [b, b + bn) share a byte? Integer addresses and differences only, so no sum can wrap (the same test as ranges_overlap of snapshot.c); an empty range shares nothing */
static int ranges_overlap(uintptr_t a, size_t an, uintptr_t b, size_t bn)
{
    if (an == 0u || bn == 0u) {
        return 0;
    }
    if (a <= b) {
        return (b - a) < (uintptr_t)an;
    }
    return (a - b) < (uintptr_t)bn;
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

size_t ds_checkpoint_size(uint32_t host_bytes)
{
    if (host_bytes > DS_CHECKPOINT_HOST_MAX) {
        return 0u;
    }
    return (size_t)DS_CHECKPOINT_OVERHEAD + (size_t)host_bytes + ds_snapshot_size();
}

uint32_t ds_checkpoint_capture(const struct ds_instance *inst, const uint8_t *host, uint32_t host_bytes, uint8_t *out, size_t capacity)
{
    size_t total;
    uint32_t code;

    if (inst == NULL || out == NULL || host_bytes > DS_CHECKPOINT_HOST_MAX || (host == NULL && host_bytes != 0u)) {
        return (uint32_t)DS_SNAPREF_argument;
    }
    if (ranges_overlap((uintptr_t)inst, sizeof *inst, (uintptr_t)out, capacity) || ranges_overlap((uintptr_t)inst, sizeof *inst, (uintptr_t)host, host_bytes) ||
        ranges_overlap((uintptr_t)out, capacity, (uintptr_t)host, host_bytes)) {
        return (uint32_t)DS_SNAPREF_overlap;
    }
    total = ds_checkpoint_size(host_bytes);
    if (capacity < total) {
        return (uint32_t)DS_SNAPREF_capacity;
    }
    /* the stream goes first: ds_snapshot writes nothing when it refuses, and nothing else has been written yet */
    code = ds_snapshot(inst, out + DS_CHECKPOINT_HEAD + host_bytes, ds_snapshot_size(), NULL);
    if (code != (uint32_t)DS_SNAPREF_NONE) {
        return code;
    }
    __builtin_memcpy(out, ds_checkpoint_magic, sizeof ds_checkpoint_magic);
    put32(out + 8, DS_CHECKPOINT_FORMAT);
    put32(out + 12, DS_BEHAVIOUR_EPOCH);
    put32(out + 16, host_bytes);
    put32(out + 20, (uint32_t)total);
    if (host_bytes != 0u) {
        __builtin_memcpy(out + DS_CHECKPOINT_HEAD, host, host_bytes);
    }
    ds_sha256(out, total - DS_SHA256_BYTES, out + total - DS_SHA256_BYTES);
    return (uint32_t)DS_SNAPREF_NONE;
}

uint32_t ds_checkpoint_restore(struct ds_instance *inst, const uint8_t *data, size_t length, uint8_t *host_out, uint32_t host_bytes, struct ds_checkpoint_result *result)
{
    uint8_t sum[DS_SHA256_BYTES];
    size_t total;
    uint32_t stored;
    uint32_t code;

    if (inst == NULL || data == NULL || result == NULL || host_bytes > DS_CHECKPOINT_HOST_MAX || (host_out == NULL && host_bytes != 0u)) {
        return (uint32_t)DS_SNAPREF_argument;
    }
    if (ranges_overlap((uintptr_t)inst, sizeof *inst, (uintptr_t)data, length) || ranges_overlap((uintptr_t)inst, sizeof *inst, (uintptr_t)host_out, host_bytes) ||
        ranges_overlap((uintptr_t)inst, sizeof *inst, (uintptr_t)result, sizeof *result) || ranges_overlap((uintptr_t)data, length, (uintptr_t)host_out, host_bytes) ||
        ranges_overlap((uintptr_t)data, length, (uintptr_t)result, sizeof *result) || ranges_overlap((uintptr_t)host_out, host_bytes, (uintptr_t)result, sizeof *result)) {
        return (uint32_t)DS_SNAPREF_overlap;
    }
    if (length < DS_CHECKPOINT_OVERHEAD) {
        return (uint32_t)DS_SNAPREF_truncated;
    }
    if (__builtin_memcmp(data, ds_checkpoint_magic, sizeof ds_checkpoint_magic) != 0) {
        return (uint32_t)DS_SNAPREF_prefix;
    }
    if (get32(data + 8) != DS_CHECKPOINT_FORMAT) {
        return (uint32_t)DS_SNAPREF_format;
    }
    total = (size_t)get32(data + 20);
    if (total > length) {
        return (uint32_t)DS_SNAPREF_truncated;
    }
    if (total < length) {
        return (uint32_t)DS_SNAPREF_trailing;
    }
    /* length is at least the overhead, so the subtraction cannot wrap; the stored count is bounded by what the length leaves before it takes part in any offset or difference */
    stored = get32(data + 16);
    if (stored > DS_CHECKPOINT_HOST_MAX || (size_t)stored > length - DS_CHECKPOINT_OVERHEAD) {
        return (uint32_t)DS_SNAPREF_host_size;
    }
    /* the seal before every field that the checks above did not need: a damaged byte is reported as damage and not as whatever it looks like */
    ds_sha256(data, length - DS_SHA256_BYTES, sum);
    if (__builtin_memcmp(sum, data + length - DS_SHA256_BYTES, DS_SHA256_BYTES) != 0) {
        return (uint32_t)DS_SNAPREF_damaged;
    }
    if (get32(data + 12) != DS_BEHAVIOUR_EPOCH) {
        return (uint32_t)DS_SNAPREF_epoch;
    }
    if (stored != host_bytes) {
        return (uint32_t)DS_SNAPREF_host_size;
    }
    if (length - DS_CHECKPOINT_OVERHEAD - (size_t)stored != ds_snapshot_size()) {
        return (uint32_t)DS_SNAPREF_version;
    }
    code = ds_restore_bound(inst, data + DS_CHECKPOINT_HEAD + host_bytes, ds_snapshot_size());
    if (code != (uint32_t)DS_SNAPREF_NONE) {
        return code;
    }
    /* committed: nothing below can fail */
    if (host_bytes != 0u) {
        __builtin_memcpy(host_out, data + DS_CHECKPOINT_HEAD, host_bytes);
    }
    result->machine_time = inst->machine_time;
    result->held_mask = inst->input_held[0];
    result->pending_inputs = inst->input_count;
    return (uint32_t)DS_SNAPREF_NONE;
}
