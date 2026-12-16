/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * ds_state.c - the save-state codec (ds_state.h). One admission function serves save and load. A load restores into a scratch copy
 * of the running instance and replaces the live one only after every check passed. No globals, no frontend header.
 */
#include "ds_state.h"

#include "ds_core.h"
#include "ds_serial.h"
#include "ds_sha256.h"
#include "ds_snapshot.h"

#include <stdlib.h>
#include <string.h>

static const uint8_t state_magic[8] = {'D', 'S', 'S', 'T', 'A', 'T', 'E', 0};

static uint32_t get_u16(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u);
}

static uint32_t get_u32(const uint8_t *p)
{
    return get_u16(p) | (get_u16(p + 2u) << 16u);
}

static void put_u32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
    p[2] = (uint8_t)(value >> 16u);
    p[3] = (uint8_t)(value >> 24u);
}

size_t ds_state_size(void)
{
    return (size_t)DS_STATE_OFF_CORE + ds_snapshot_size() + (size_t)DS_STATE_HASH_BYTES;
}

const char *ds_state_result_name(enum ds_state_result result)
{
    static const char *const names[] = {"ok",      "not_ready", "not_state", "format",  "length",
                                        "damaged", "emulator",  "profile",   "content", "invalid"};

    return (size_t)result < sizeof names / sizeof names[0] ? names[result] : "invalid";
}

static struct ds_instance *scratch_copy(const struct ds_instance *live)
{
    size_t align = ds_instance_align();
    size_t rounded = ((ds_instance_size() + align - 1u) / align) * align;
    struct ds_instance *scratch = aligned_alloc(align, rounded);

    if (scratch != NULL) {
        memcpy(scratch, live, ds_instance_size());
    }
    return scratch;
}

/*
 * The checks, in order. Nothing beyond the proven length is read, and live is only read. On DS_STATE_OK *scratch_out owns the
 * restored copy (the caller frees it) and *derived holds the adapter state of the file.
 */
static enum ds_state_result admit(const struct ds_instance *live, const struct ds_state_env *env, const uint8_t *in, size_t len,
                                  struct ds_instance **scratch_out, struct ds_state_adapter *derived, const char **detail)
{
    uint8_t digest[DS_SHA256_BYTES];
    uint8_t profile[DS_DIGEST_BYTES];
    const uint8_t *carry;
    struct ds_instance *scratch;
    uint32_t serial;
    uint32_t epoch;
    uint32_t carry_len;
    uint32_t status;
    uint64_t t;
    uint64_t frame_mclk;
    size_t size;
    size_t i;

    if (live == NULL || env == NULL || env->record_valid == NULL || env->frame_mclk == 0u || in == NULL) {
        return DS_STATE_NOT_READY;
    }
    if (len < sizeof state_magic || memcmp(in, state_magic, sizeof state_magic) != 0) {
        return DS_STATE_NOT_STATE;
    }
    if (len < (size_t)DS_STATE_OFF_ENVELOPE + 4u) {
        return DS_STATE_LENGTH;
    }
    if (get_u32(in + DS_STATE_OFF_ENVELOPE) != DS_STATE_ENVELOPE_VERSION) {
        return DS_STATE_FORMAT;
    }
    size = ds_state_size();
    if (len < (size_t)DS_STATE_HEADER_BYTES + (size_t)DS_STATE_HASH_BYTES || len > (size_t)DS_STATE_MAX_BYTES ||
        size > (size_t)DS_STATE_MAX_BYTES || (size_t)get_u32(in + DS_STATE_OFF_TOTAL) != len) {
        return DS_STATE_LENGTH;
    }
    ds_sha256(in, len - DS_STATE_HASH_BYTES, digest);
    if (memcmp(digest, in + len - DS_STATE_HASH_BYTES, sizeof digest) != 0) {
        return DS_STATE_DAMAGED;
    }
    serial = get_u32(in + DS_STATE_OFF_SERIAL);
    if (serial != DS_SERIAL_VERSION) {
        *detail = "serial";
        return DS_STATE_EMULATOR;
    }
    epoch = get_u32(in + DS_STATE_OFF_EPOCH);
    if (epoch != DS_BEHAVIOUR_EPOCH) {
        *detail = "epoch";
        return DS_STATE_EMULATOR;
    }
    /* after the versions: a file of another serial version may have another snapshot size */
    if (len != size) {
        return DS_STATE_LENGTH;
    }
    ds_profile_hash(&live->profile, profile);
    if (memcmp(in + DS_STATE_OFF_PROFILE, profile, sizeof profile) != 0) {
        return DS_STATE_PROFILE;
    }
    if (memcmp(in + DS_STATE_OFF_CONTENT, live->content_id, sizeof live->content_id) != 0) {
        return DS_STATE_CONTENT;
    }
    if (get_u32(in + DS_STATE_OFF_RESERVED) != 0u) {
        *detail = "reserved";
        return DS_STATE_INVALID;
    }
    scratch = scratch_copy(live);
    if (scratch == NULL) {
        *detail = "alloc";
        return DS_STATE_NOT_READY;
    }
    status = ds_restore(scratch, in + DS_STATE_OFF_CORE, ds_snapshot_size());
    if (status != (uint32_t)DS_SNAPREF_NONE) {
        const char *name = ds_snapshot_refusal_name(status);

        *detail = name != NULL ? name : "snapshot";
        goto invalid;
    }
    t = scratch->machine_time;
    frame_mclk = env->frame_mclk;
    if (t >= (UINT64_C(1) << 62) || t < frame_mclk + 1u || (t - 1u) % frame_mclk >= ds_max_step_mclk()) {
        *detail = "time";
        goto invalid;
    }
    derived->frame_index = (t - 1u) / frame_mclk;
    derived->machine_time = t;
    carry_len = get_u32(in + DS_STATE_OFF_CARRY_LEN);
    carry = in + DS_STATE_OFF_CARRY;
    if (carry_len < 64u || carry_len > DS_STATE_CARRY_BYTES) {
        *detail = "carry_len";
        goto invalid;
    }
    if (!env->record_valid(carry, carry_len) || get_u16(carry + 16u) != carry_len ||
        get_u32(carry + 8u) != (uint32_t)derived->frame_index || get_u16(carry + 12u) != 0u) {
        *detail = "carry_record";
        goto invalid;
    }
    for (i = carry_len; i < DS_STATE_CARRY_BYTES; i++) {
        if (carry[i] != 0u) {
            *detail = "carry_padding";
            goto invalid;
        }
    }
    if (scratch->input_count != 0u) {
        *detail = "input_queue";
        goto invalid;
    }
    /* the core accepts any well-formed value of the members below, so each must equal the booted instance */
    if (memcmp(scratch->irq_stim_at, live->irq_stim_at, sizeof live->irq_stim_at) != 0 ||
        memcmp(scratch->irq_stim_line, live->irq_stim_line, sizeof live->irq_stim_line) != 0 ||
        memcmp(scratch->irq_stim_level, live->irq_stim_level, sizeof live->irq_stim_level) != 0) {
        *detail = "irq_stim";
        goto invalid;
    }
    if (scratch->tma_zero != live->tma_zero || scratch->irq_i_sample != live->irq_i_sample ||
        scratch->vd_irq_phase != live->vd_irq_phase || scratch->rcr_origin != live->rcr_origin) {
        *detail = "model";
        goto invalid;
    }
    if (scratch->powerup_policy != live->powerup_policy || scratch->has_seed != live->has_seed ||
        scratch->powerup_seed != live->powerup_seed) {
        *detail = "poweron";
        goto invalid;
    }
    ds_profile_hash(&scratch->profile, digest);
    if (memcmp(digest, profile, sizeof profile) != 0 ||
        memcmp(scratch->content_id, live->content_id, sizeof live->content_id) != 0 || scratch->size_class != live->size_class) {
        *detail = "identity";
        goto invalid;
    }
    memcpy(derived->carry, carry, DS_STATE_CARRY_BYTES);
    derived->carry_len = carry_len;
    derived->last_mask = scratch->input_held[0];
    derived->have_last_mask = scratch->input_held[0] != 0u;
    *scratch_out = scratch;
    return DS_STATE_OK;

invalid:
    free(scratch);
    return DS_STATE_INVALID;
}

enum ds_state_result ds_state_load(struct ds_instance *live, struct ds_state_adapter *adapter, const struct ds_state_env *env,
                                   const uint8_t *in, size_t len, const char **detail)
{
    struct ds_instance *scratch = NULL;
    struct ds_state_adapter derived;
    const char *token = "-";
    enum ds_state_result result;

    result = adapter == NULL ? DS_STATE_NOT_READY : admit(live, env, in, len, &scratch, &derived, &token);
    if (result == DS_STATE_OK) {
        /* the single commit point */
        memcpy(live, scratch, ds_instance_size());
        *adapter = derived;
    }
    free(scratch);
    if (detail != NULL) {
        *detail = token;
    }
    return result;
}

enum ds_state_result ds_state_save(const struct ds_instance *live, const struct ds_state_adapter *adapter,
                                   const struct ds_state_env *env, uint8_t *out, size_t cap, const char **detail)
{
    struct ds_instance *scratch = NULL;
    struct ds_state_adapter derived;
    const char *token = "-";
    enum ds_state_result result;
    uint8_t *file = NULL;
    size_t size = ds_state_size();

    if (live == NULL || adapter == NULL || env == NULL || out == NULL) {
        result = DS_STATE_NOT_READY;
    } else if (cap < size) {
        result = DS_STATE_LENGTH;
    } else if (adapter->carry_len > DS_STATE_CARRY_BYTES) {
        token = "carry_len";
        result = DS_STATE_INVALID;
    } else if ((file = calloc(1u, size)) == NULL) {
        token = "alloc";
        result = DS_STATE_NOT_READY;
    } else {
        memcpy(file + DS_STATE_OFF_MAGIC, state_magic, sizeof state_magic);
        put_u32(file + DS_STATE_OFF_ENVELOPE, DS_STATE_ENVELOPE_VERSION);
        put_u32(file + DS_STATE_OFF_SERIAL, DS_SERIAL_VERSION);
        put_u32(file + DS_STATE_OFF_EPOCH, DS_BEHAVIOUR_EPOCH);
        put_u32(file + DS_STATE_OFF_TOTAL, (uint32_t)size);
        ds_profile_hash(&live->profile, file + DS_STATE_OFF_PROFILE);
        memcpy(file + DS_STATE_OFF_CONTENT, live->content_id, sizeof live->content_id);
        put_u32(file + DS_STATE_OFF_CARRY_LEN, (uint32_t)adapter->carry_len);
        memcpy(file + DS_STATE_OFF_CARRY, adapter->carry, adapter->carry_len);
        if (ds_snapshot(live, file + DS_STATE_OFF_CORE, ds_snapshot_size(), NULL) != (uint32_t)DS_SNAPREF_NONE) {
            token = "snapshot";
            result = DS_STATE_INVALID;
        } else {
            ds_sha256(file, size - DS_STATE_HASH_BYTES, file + size - DS_STATE_HASH_BYTES);
            result = admit(live, env, file, size, &scratch, &derived, &token);
        }
    }
    /* a save the adapter could not resume from is refused (a run without usable video keeps an old carry) */
    if (result == DS_STATE_OK &&
        (derived.frame_index != adapter->frame_index || derived.machine_time != adapter->machine_time ||
         (derived.have_last_mask ? derived.last_mask : 0u) != (adapter->have_last_mask ? adapter->last_mask : 0u))) {
        token = "adapter";
        result = DS_STATE_INVALID;
    }
    if (result == DS_STATE_OK) {
        memcpy(out, file, size);
    }
    free(scratch);
    free(file);
    if (detail != NULL) {
        *detail = token;
    }
    return result;
}
