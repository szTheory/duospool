/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * ds_checkpoint.h - the sealed checkpoint of a machine (SEAM-01, SEAM-02): an envelope over the unchanged snapshot stream of ds_snapshot.h, with room for bytes of the host's own. Internal to the core and its tests.
 * Format 1. Every integer is little-endian and is written and read one byte at a time, never through a struct or a size_t:
 *   offset 0             8 bytes  the magic "DSCKPT" and two NUL bytes
 *   offset 8             u32      the format, 1
 *   offset 12            u32      the behaviour epoch, DS_BEHAVIOUR_EPOCH
 *   offset 16            u32      host_bytes, the length of the host block
 *   offset 20            u32      the total length of the checkpoint
 *   offset 24            host_bytes bytes, opaque to the core
 *   offset 24 + host     the ds_snapshot stream, unchanged
 *   total - 32           the SHA-256 of every byte before it: it detects damage and is not authentication
 * The total is DS_CHECKPOINT_OVERHEAD + host_bytes + ds_snapshot_size(). The refusal numbers are those of snapshot_refusals.def. A restore evidence is E0: repeatability, no correctness claim.
 */
#ifndef DS_CHECKPOINT_H
#define DS_CHECKPOINT_H

#include <stddef.h>
#include <stdint.h>

#include "ds_core.h"

#define DS_CHECKPOINT_HOST_MAX 8192u /* the most bytes of its own a host may put into a checkpoint */
#define DS_CHECKPOINT_OVERHEAD 56u   /* the 24-byte head and the 32-byte seal */

/* what a committed restore reports: the machine time, the pad mask held on port 1 and the number of input events still queued */
struct ds_checkpoint_result {
    uint64_t machine_time;
    uint32_t held_mask;
    uint32_t pending_inputs;
};

/* the exact size of a checkpoint with host_bytes bytes of the host's own, or 0 when host_bytes is above DS_CHECKPOINT_HOST_MAX */
size_t ds_checkpoint_size(uint32_t host_bytes);

/* write the checkpoint of a booted instance into out (capacity bytes): DS_SNAPREF_NONE, or a refusal (argument, overlap, capacity) with nothing written. host may be NULL only when host_bytes is 0 */
uint32_t ds_checkpoint_capture(const struct ds_instance *inst, const uint8_t *host, uint32_t host_bytes, uint8_t *out, size_t capacity);

/*
 * restore a checkpoint of length bytes onto a booted instance of the same profile, content and boot-only values (ds_restore_bound). host_bytes must be the count the checkpoint stores; host_out may be NULL only when it is 0.
 * DS_SNAPREF_NONE, or the first refusal with the instance, host_out and result untouched
 */
uint32_t ds_checkpoint_restore(struct ds_instance *inst, const uint8_t *data, size_t length, uint8_t *host_out, uint32_t host_bytes, struct ds_checkpoint_result *result);

#endif
