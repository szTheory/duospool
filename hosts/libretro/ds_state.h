/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * ds_state.h - the save-state file of the libretro adapter (SLOT-01, SLOT-04). Private to this adapter: not a public API or ABI.
 * Layout, all integers little-endian: a 96-byte header, 2792 carry bytes (zero padded), a 12-byte DC-blocker region (dc_block.h),
 * the core snapshot (ds_snapshot.h), then the SHA-256 of every preceding byte. The hash detects damage only; anyone can recompute
 * it, so admission is the security boundary.
 * A state loads only when envelope version, serial version, behaviour epoch, profile and content all match. No migration.
 * No build id, frame index or input mask is stored: the last two are derived from the restored machine. A change to the adapter's
 * frame-loop semantics must bump DS_STATE_ENVELOPE_VERSION.
 */
#ifndef DS_STATE_H
#define DS_STATE_H

#include <stddef.h>
#include <stdint.h>

#include "dc_block.h"

struct ds_instance;

#define DS_STATE_ENVELOPE_VERSION 2u
#define DS_STATE_CARRY_BYTES 2792u
#define DS_STATE_FILTER_BYTES 12u
#define DS_STATE_HEADER_BYTES 96u
#define DS_STATE_HASH_BYTES 32u
/* a bound on any admitted length, well above the size of this build */
#define DS_STATE_MAX_BYTES (1024u * 1024u)

#define DS_STATE_OFF_MAGIC 0u
#define DS_STATE_OFF_ENVELOPE 8u
#define DS_STATE_OFF_SERIAL 12u
#define DS_STATE_OFF_EPOCH 16u
#define DS_STATE_OFF_TOTAL 20u
#define DS_STATE_OFF_PROFILE 24u
#define DS_STATE_OFF_CONTENT 56u
#define DS_STATE_OFF_CARRY_LEN 88u
#define DS_STATE_OFF_RESERVED 92u
#define DS_STATE_OFF_CARRY 96u
#define DS_STATE_OFF_FILTER 2888u
#define DS_STATE_OFF_CORE 2900u

_Static_assert(DS_STATE_OFF_ENVELOPE == DS_STATE_OFF_MAGIC + 8u, "magic is eight bytes");
_Static_assert(DS_STATE_OFF_SERIAL == DS_STATE_OFF_ENVELOPE + 4u, "envelope version is a u32");
_Static_assert(DS_STATE_OFF_EPOCH == DS_STATE_OFF_SERIAL + 4u, "serial version is a u32");
_Static_assert(DS_STATE_OFF_TOTAL == DS_STATE_OFF_EPOCH + 4u, "behaviour epoch is a u32");
_Static_assert(DS_STATE_OFF_PROFILE == DS_STATE_OFF_TOTAL + 4u, "total size is a u32");
_Static_assert(DS_STATE_OFF_CONTENT == DS_STATE_OFF_PROFILE + 32u, "profile hash is 32 bytes");
_Static_assert(DS_STATE_OFF_CARRY_LEN == DS_STATE_OFF_CONTENT + 32u, "content id is 32 bytes");
_Static_assert(DS_STATE_OFF_RESERVED == DS_STATE_OFF_CARRY_LEN + 4u, "carry length is a u32");
_Static_assert(DS_STATE_OFF_CARRY == DS_STATE_OFF_RESERVED + 4u && DS_STATE_OFF_CARRY == DS_STATE_HEADER_BYTES, "header size");
_Static_assert(DS_STATE_OFF_FILTER == DS_STATE_OFF_CARRY + DS_STATE_CARRY_BYTES, "the filter region follows the carry");
_Static_assert(DS_STATE_OFF_CORE == DS_STATE_HEADER_BYTES + DS_STATE_CARRY_BYTES + DS_STATE_FILTER_BYTES,
               "core follows the carry and the filter");

/* named ranges as (name, offset, width); each list tiles its area with no gap, so a mutation test can walk every byte by name */
#define DS_STATE_HEADER_FIELDS(X) \
    X(magic, DS_STATE_OFF_MAGIC, 8u) X(envelope, DS_STATE_OFF_ENVELOPE, 4u) X(serial, DS_STATE_OFF_SERIAL, 4u) \
    X(epoch, DS_STATE_OFF_EPOCH, 4u) X(total, DS_STATE_OFF_TOTAL, 4u) X(profile, DS_STATE_OFF_PROFILE, 32u) \
    X(content, DS_STATE_OFF_CONTENT, 32u) X(carry_len, DS_STATE_OFF_CARRY_LEN, 4u) X(reserved, DS_STATE_OFF_RESERVED, 4u)
/* offsets within the carry region: the adapter's one pending DSVR v1 line record */
#define DS_STATE_CARRY_FIELDS(X) \
    X(rec_other_0, 0u, 8u) X(rec_frame, 8u, 4u) X(rec_line, 12u, 2u) X(rec_other_14, 14u, 2u) X(rec_bytes, 16u, 2u) \
    X(rec_other_18, 18u, 6u) X(rec_active_w, 24u, 2u) X(rec_other_26, 26u, 2u) X(rec_active_k, 28u, 2u) \
    X(rec_other_30, 30u, 5u) X(rec_version, 35u, 1u) X(rec_other_36, 36u, 20u) X(rec_reserved, 56u, 8u) \
    X(rec_payload, 64u, 2728u)
/* offsets within the filter region: the two DC blockers, an int32 Q16 accumulator then an int16 previous input per channel */
#define DS_STATE_FILTER_FIELDS(X) \
    X(dc_l_acc, 0u, 4u) X(dc_l_prev, 4u, 2u) X(dc_r_acc, 6u, 4u) X(dc_r_prev, 10u, 2u)

/* the refusals, in check order */
enum ds_state_result {
    DS_STATE_OK = 0,
    DS_STATE_NOT_READY,
    DS_STATE_NOT_STATE,
    DS_STATE_FORMAT,
    DS_STATE_LENGTH,
    DS_STATE_DAMAGED,
    DS_STATE_EMULATOR,
    DS_STATE_PROFILE,
    DS_STATE_CONTENT,
    DS_STATE_INVALID
};

/* the adapter members a state carries or implies */
struct ds_state_adapter {
    uint8_t carry[DS_STATE_CARRY_BYTES];
    size_t carry_len;
    uint64_t frame_index;
    uint64_t machine_time;
    uint32_t last_mask;
    int have_last_mask;
    struct ds_dc_state dc_l;
    struct ds_dc_state dc_r;
};

/* what the adapter lends the codec: its frame length, its record validator and a scratch instance, so that neither a load nor the
 * admission of a save allocates one. scratch is storage of at least ds_instance_size() bytes at ds_instance_align(); NULL refuses
 * as not_ready */
struct ds_state_env {
    uint64_t frame_mclk;
    int (*record_valid)(const uint8_t *record, uint64_t remaining);
    struct ds_instance *scratch;
};

/* the exact size of every state this build writes and accepts */
size_t ds_state_size(void);

/* "ok", "not_ready", ... "invalid" */
const char *ds_state_result_name(enum ds_state_result result);

/*
 * Write a state of live and adapter into out (cap bytes). The written bytes have passed the same admission as a load; on any refusal
 * out is untouched. *detail (when not NULL) receives a fixed token or "-".
 */
enum ds_state_result ds_state_save(const struct ds_instance *live, const struct ds_state_adapter *adapter,
                                   const struct ds_state_env *env, uint8_t *out, size_t cap, const char **detail);

/* Admit len bytes of an untrusted state. live and *adapter are written only after every check passed. */
enum ds_state_result ds_state_load(struct ds_instance *live, struct ds_state_adapter *adapter, const struct ds_state_env *env,
                                   const uint8_t *in, size_t len, const char **detail);

#endif
