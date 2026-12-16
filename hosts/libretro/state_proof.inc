/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */

/* Included only by the opt-in proof module, which shares the ordinary
 * adapter's frame, input and presentation path. */
#include "ds_sha256.h"
#include "ds_snapshot.h"

enum {
    PROOF_VERSION = 1,
    PROOF_VERSION_OFFSET = 8,
    PROOF_MASK_OFFSET = 12,
    PROOF_HAVE_MASK_OFFSET = 13,
    PROOF_CARRY_LEN_OFFSET = 14,
    PROOF_FRAME_OFFSET = 16,
    PROOF_CARRY_OFFSET = 24,
    PROOF_CORE_OFFSET = PROOF_CARRY_OFFSET + DS_LIBRETRO_CARRY_MAX,
    PROOF_RECEIPTS = 8
};

static const uint8_t proof_magic[PROOF_VERSION_OFFSET] = {'D', 'S', 'S', 'P', 'R', 'O', 'O', 'F'};
_Static_assert(DS_LIBRETRO_CARRY_MAX <= UINT16_MAX, "proof carry length must fit in the envelope");
static uint8_t proof_receipts[PROOF_RECEIPTS][DS_SHA256_BYTES];
static size_t proof_receipt_next;
static size_t proof_receipt_count;

static struct ds_instance *ds_proof_instance(void)
{
    return (struct ds_instance *)(void *)g.machine;
}

static void ds_proof_clear(void)
{
    proof_receipt_count = 0u;
    proof_receipt_next = 0u;
}

static bool ds_proof_emitted(const uint8_t *data, size_t len)
{
    uint8_t digest[DS_SHA256_BYTES];
    size_t i;

    ds_sha256(data, len, digest);
    for (i = 0u; i < proof_receipt_count; i++) {
        if (memcmp(proof_receipts[i], digest, sizeof digest) == 0) {
            return true;
        }
    }
    return false;
}

static bool ds_proof_refuse(const char *reason)
{
    ds_logf(RETRO_LOG_WARN, "duospool proof: restore refused reason=%s", reason);
    return false;
}

size_t retro_serialize_size(void)
{
    return g.loaded ? PROOF_CORE_OFFSET + ds_snapshot_size() : 0u;
}

bool retro_serialize(void *data, size_t len)
{
    uint8_t *out = data;
    size_t size = retro_serialize_size();
    unsigned i;

    if (size == 0u || out == NULL || len < size || g.machine_time != ds_proof_instance()->machine_time) {
        return false;
    }
    if (ds_snapshot(ds_proof_instance(), out + PROOF_CORE_OFFSET, ds_snapshot_size(), NULL) != DS_SNAPREF_NONE) {
        return false;
    }
    memset(out, 0, PROOF_CORE_OFFSET);
    memcpy(out, proof_magic, sizeof proof_magic);
    out[PROOF_VERSION_OFFSET] = PROOF_VERSION;
    out[PROOF_MASK_OFFSET] = (uint8_t)g.last_mask;
    out[PROOF_HAVE_MASK_OFFSET] = (uint8_t)g.have_last_mask;
    out[PROOF_CARRY_LEN_OFFSET] = (uint8_t)g.carry_len;
    out[PROOF_CARRY_LEN_OFFSET + 1u] = (uint8_t)(g.carry_len >> 8u);
    for (i = 0u; i < 8u; i++) {
        out[PROOF_FRAME_OFFSET + i] = (uint8_t)(g.frame_index >> (8u * i));
    }
    memcpy(out + PROOF_CARRY_OFFSET, g.carry, g.carry_len);

    /* Remember only the exact advertised bytes. RetroArch may also serialize
     * an undo state while loading the earlier slot. */
    ds_sha256(out, size, proof_receipts[proof_receipt_next]);
    proof_receipt_next = (proof_receipt_next + 1u) % PROOF_RECEIPTS;
    if (proof_receipt_count < PROOF_RECEIPTS) {
        proof_receipt_count++;
    }
    ds_logf(RETRO_LOG_INFO, "duospool proof: saved bytes=%zu frame=%llu", size,
            (unsigned long long)g.frame_index);
    return true;
}

bool retro_unserialize(const void *data, size_t len)
{
    const uint8_t *in = data;
    uint32_t status;
    size_t carry_len;

    if (!g.loaded || in == NULL || len != retro_serialize_size()) {
        return ds_proof_refuse("length");
    }
    if (memcmp(in, proof_magic, sizeof proof_magic) != 0) {
        return ds_proof_refuse("structure");
    }
    if (ds_u32(in + PROOF_VERSION_OFFSET) != PROOF_VERSION) {
        return ds_proof_refuse("version");
    }
    if (!ds_proof_emitted(in, len)) {
        return ds_proof_refuse("unissued");
    }

    /* Everything after admission is derived from an exact issued state.
     * ds_restore checks effective profile and content before modifying core
     * data. Update the adapter only when that transaction has succeeded. */
    carry_len = ds_u16(in + PROOF_CARRY_LEN_OFFSET);
    status = ds_restore(ds_proof_instance(), in + PROOF_CORE_OFFSET, ds_snapshot_size());
    if (status != DS_SNAPREF_NONE) {
        const char *reason = ds_snapshot_refusal_name(status);

        return ds_proof_refuse(reason != NULL ? reason : "snapshot");
    }
    g.frame_index = ds_u64(in + PROOF_FRAME_OFFSET);
    g.machine_time = ds_proof_instance()->machine_time;
    g.last_mask = in[PROOF_MASK_OFFSET];
    g.have_last_mask = in[PROOF_HAVE_MASK_OFFSET];
    g.carry_len = carry_len;
    memcpy(g.carry, in + PROOF_CARRY_OFFSET, carry_len);
    ds_logf(RETRO_LOG_INFO, "duospool proof: restored bytes=%zu frame=%llu", len,
            (unsigned long long)g.frame_index);
    return true;
}

/* Read-only observations for the module harness. The authored consumer-io
 * fixture reports its guest pad outcome at work RAM offset $0411. */
DS_LIBRETRO_EXPORT uint64_t duospool_state_proof_time(void)
{
    return g.loaded && g.machine_time == ds_proof_instance()->machine_time ? g.machine_time : 0u;
}

DS_LIBRETRO_EXPORT uint8_t duospool_state_proof_guest(void)
{
    return g.loaded ? ds_proof_instance()->ram8k[0x0411u] : 0u;
}

DS_LIBRETRO_EXPORT size_t duospool_state_proof_carry(void *out, size_t cap)
{
    if (out != NULL && cap >= g.carry_len) {
        memcpy(out, g.carry, g.carry_len);
    }
    return g.carry_len;
}
