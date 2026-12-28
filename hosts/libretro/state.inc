/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */

/* The serialization entry points of libretro.c, included by it: they share the
 * adapter's frame, input and presentation path. */
#include "ds_snapshot.h"
#include "ds_state.h"

_Static_assert(DS_STATE_CARRY_BYTES == DS_LIBRETRO_CARRY_MAX, "the state file carries the adapter's one pending record");

static struct ds_instance *ds_live_instance(void)
{
    return (struct ds_instance *)(void *)g.machine;
}

/* the codec's frame length, record validator and the scratch instance made at content load */
static struct ds_state_env ds_live_env(void)
{
    struct ds_state_env env = {DS_LIBRETRO_FRAME_MCLK, ds_record_valid, (struct ds_instance *)(void *)g.scratch_mem};

    return env;
}

static void ds_live_adapter(struct ds_state_adapter *adapter)
{
    memcpy(adapter->carry, g.carry, sizeof adapter->carry);
    adapter->carry_len = g.carry_len;
    adapter->frame_index = g.frame_index;
    adapter->machine_time = g.machine_time;
    adapter->last_mask = g.last_mask;
    adapter->have_last_mask = g.have_last_mask;
    adapter->dc_l = g.dc_l;
    adapter->dc_r = g.dc_r;
}

static bool ds_state_refuse(const char *action, enum ds_state_result result, const char *detail)
{
    ds_logf(RETRO_LOG_WARN, "duospool: state %s refused reason=%s detail=%s", action, ds_state_result_name(result), detail);
    return false;
}

/* what the player is told. Fixed literals only: nothing from a state file or a path enters a message. The format case is split by the
 * file's envelope direction, so a pre-milestone slot and a future one each get text that names the right action. */
static const char *ds_refusal_text(enum ds_state_result result, const char *detail)
{
    switch (result) {
        case DS_STATE_OK:
            break;
        case DS_STATE_NOT_READY:
            return "DuoSpool: state not loaded. It cannot be loaded right now. Nothing changed.";
        case DS_STATE_NOT_STATE:
            return "DuoSpool: state not loaded: not a DuoSpool state. Nothing changed.";
        case DS_STATE_FORMAT:
            if (detail != NULL && strcmp(detail, "older") == 0) {
                return "DuoSpool: state not loaded: saved by an older DuoSpool version. Nothing changed. Start a new slot.";
            }
            if (detail != NULL && strcmp(detail, "newer") == 0) {
                return "DuoSpool: state not loaded: saved by a newer DuoSpool version. Nothing changed. Update DuoSpool to load it.";
            }
            return "DuoSpool: state not loaded: made by an incompatible DuoSpool version. Nothing changed. Use the version that saved it.";
        case DS_STATE_EMULATOR:
            return "DuoSpool: state not loaded: made by an incompatible DuoSpool version. Nothing changed. Use the version that saved it.";
        case DS_STATE_LENGTH:
        case DS_STATE_DAMAGED:
        case DS_STATE_INVALID:
            return "DuoSpool: state not loaded: the file is damaged or invalid. Nothing changed.";
        case DS_STATE_PROFILE:
            return "DuoSpool: state not loaded: made with a different Console setting. Nothing changed. Set Console back and restart the content.";
        case DS_STATE_CONTENT:
            return "DuoSpool: state not loaded: made with a different game. Nothing changed. Load that game first.";
    }
    return NULL;
}

/* RetroArch reports a slot as loaded before the core can refuse it, so the core says that it was not. A refusal is shown through the
 * shared player message, so it and a failure notice take the same two-call path */
static void ds_refusal_message(enum ds_state_result result, const char *detail)
{
    ds_player_message(ds_refusal_text(result, detail));
}

static bool ds_load_refuse(enum ds_state_result result, const char *detail)
{
    (void)ds_state_refuse("load", result, detail);
    ds_refusal_message(result, detail);
    return false;
}

size_t retro_serialize_size(void)
{
    return g.loaded ? ds_state_size() : 0u;
}

bool retro_serialize(void *data, size_t len)
{
    const struct ds_state_env env = ds_live_env();
    struct ds_state_adapter adapter;
    const char *detail = "-";
    enum ds_state_result result;

    if (!g.loaded || data == NULL) {
        return ds_state_refuse("save", DS_STATE_NOT_READY, detail);
    }
    ds_live_adapter(&adapter);
    result = ds_state_save(ds_live_instance(), &adapter, &env, data, len, &detail);
    if (result != DS_STATE_OK) {
        return ds_state_refuse("save", result, detail);
    }
    ds_logf(RETRO_LOG_INFO, "duospool: state saved bytes=%zu frame=%llu time=%llu", ds_state_size(),
            (unsigned long long)g.frame_index, (unsigned long long)g.machine_time);
    return true;
}

bool retro_unserialize(const void *data, size_t len)
{
    const struct ds_state_env env = ds_live_env();
    struct ds_state_adapter adapter;
    const char *detail = "-";
    enum ds_state_result result;

    if (!g.loaded || data == NULL) {
        return ds_load_refuse(DS_STATE_NOT_READY, detail);
    }
    ds_live_adapter(&adapter);
    result = ds_state_load(ds_live_instance(), &adapter, &env, data, len, &detail);
    if (result != DS_STATE_OK) {
        return ds_load_refuse(result, detail);
    }
    memcpy(g.carry, adapter.carry, sizeof g.carry);
    g.carry_len = adapter.carry_len;
    g.frame_index = adapter.frame_index;
    g.machine_time = adapter.machine_time;
    g.last_mask = adapter.last_mask;
    g.have_last_mask = adapter.have_last_mask;
    g.dc_l = adapter.dc_l;
    g.dc_r = adapter.dc_r;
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
