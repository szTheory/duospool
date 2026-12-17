/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */

/* The serialization entry points of libretro.c, included by it: they share the
 * adapter's frame, input and presentation path. */
#include "ds_snapshot.h"
#include "ds_state.h"

_Static_assert(DS_STATE_CARRY_BYTES == DS_LIBRETRO_CARRY_MAX, "the state file carries the adapter's one pending record");

static const struct ds_state_env ds_live_env = {DS_LIBRETRO_FRAME_MCLK, ds_record_valid};

static struct ds_instance *ds_live_instance(void)
{
    return (struct ds_instance *)(void *)g.machine;
}

static void ds_live_adapter(struct ds_state_adapter *adapter)
{
    memcpy(adapter->carry, g.carry, sizeof adapter->carry);
    adapter->carry_len = g.carry_len;
    adapter->frame_index = g.frame_index;
    adapter->machine_time = g.machine_time;
    adapter->last_mask = g.last_mask;
    adapter->have_last_mask = g.have_last_mask;
}

static bool ds_state_refuse(const char *action, enum ds_state_result result, const char *detail)
{
    ds_logf(RETRO_LOG_WARN, "duospool: state %s refused reason=%s detail=%s", action, ds_state_result_name(result), detail);
    return false;
}

size_t retro_serialize_size(void)
{
    return g.loaded ? ds_state_size() : 0u;
}

bool retro_serialize(void *data, size_t len)
{
    struct ds_state_adapter adapter;
    const char *detail = "-";
    enum ds_state_result result;

    if (!g.loaded || data == NULL) {
        return ds_state_refuse("save", DS_STATE_NOT_READY, detail);
    }
    ds_live_adapter(&adapter);
    result = ds_state_save(ds_live_instance(), &adapter, &ds_live_env, data, len, &detail);
    if (result != DS_STATE_OK) {
        return ds_state_refuse("save", result, detail);
    }
    ds_logf(RETRO_LOG_INFO, "duospool: state saved bytes=%zu frame=%llu time=%llu", ds_state_size(),
            (unsigned long long)g.frame_index, (unsigned long long)g.machine_time);
    return true;
}

bool retro_unserialize(const void *data, size_t len)
{
    struct ds_state_adapter adapter;
    const char *detail = "-";
    enum ds_state_result result;

    if (!g.loaded || data == NULL) {
        return ds_state_refuse("load", DS_STATE_NOT_READY, detail);
    }
    ds_live_adapter(&adapter);
    result = ds_state_load(ds_live_instance(), &adapter, &ds_live_env, data, len, &detail);
    if (result != DS_STATE_OK) {
        return ds_state_refuse("load", result, detail);
    }
    memcpy(g.carry, adapter.carry, sizeof g.carry);
    g.carry_len = adapter.carry_len;
    g.frame_index = adapter.frame_index;
    g.machine_time = adapter.machine_time;
    g.last_mask = adapter.last_mask;
    g.have_last_mask = adapter.have_last_mask;
    ds_logf(RETRO_LOG_INFO, "duospool: state restored bytes=%zu frame=%llu time=%llu", len,
            (unsigned long long)g.frame_index, (unsigned long long)g.machine_time);
    return true;
}

#ifdef DS_LIBRETRO_TEST
/* Read-only observations for the module harness. The authored consumer-io
 * fixture reports its guest pad outcome at work RAM offset $0411. */
DS_LIBRETRO_EXPORT uint64_t duospool_state_proof_time(void)
{
    return g.loaded && g.machine_time == ds_live_instance()->machine_time ? g.machine_time : 0u;
}

DS_LIBRETRO_EXPORT uint8_t duospool_state_proof_guest(void)
{
    return g.loaded ? ds_live_instance()->ram8k[0x0411u] : 0u;
}

DS_LIBRETRO_EXPORT size_t duospool_state_proof_carry(void *out, size_t cap)
{
    if (out != NULL && cap >= g.carry_len) {
        memcpy(out, g.carry, g.carry_len);
    }
    return g.carry_len;
}
#endif
