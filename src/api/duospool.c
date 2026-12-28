/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * duospool.c - the wrapper that implements the provisional public header include/duospool/duospool.h over the private core (D-239 to D-245, D-247).
 * It includes the public header and ds_checkpoint.h, ds_core.h, ds_obs.h, ds_serial.h and ds_snapshot.h only. It never allocates, keeps no writable static, reads no clock, file or
 * environment, aborts nowhere and calls the host nowhere: the host owns the machine memory, the requests, the results and every sink buffer.
 * Every host struct is copied into a local of the core's own type before the core sees it, so the core never reads host pointers through a struct whose
 * layout it did not define, and sink memory is never remembered between calls (it may be freed or reused after a run).
 * A refusal is exactly a refusal of the core: the numbers are the core's own and go through unchanged in the domains LOAD, RUN, INPUT and SNAPSHOT, so
 * duospool_refusal_name and the drift check of the wrapper tests need no table. Where the wrapper refuses on its own (a request it cannot translate, a
 * host struct that overlaps the machine block or an output) it uses an existing core code and keeps the order of the core: the memory block is judged first.
 * No machine behaviour lives here (D-277); the version of the layout is DUOSPOOL_ABI_VERSION. E0: nothing in this file is a hardware claim.
 */
#include <stddef.h>
#include <stdint.h>

#include "duospool/duospool.h"
#include "ds_checkpoint.h"
#include "ds_core.h"
#include "ds_obs.h"
#include "ds_serial.h"
#include "ds_snapshot.h"

/* the sizes and the offsets of every public struct (D-243): a 64-bit host is assumed, there is no padding, and a change here is a change of DUOSPOOL_ABI_VERSION */
_Static_assert(sizeof(void *) == 8u && sizeof(size_t) == 8u, "a 64-bit host is assumed by the public header");
_Static_assert(sizeof(duospool_binding) == 16u && offsetof(duospool_binding, value) == 8u, "duospool_binding layout");
_Static_assert(sizeof(duospool_boot_request) == 80u && offsetof(duospool_boot_request, profile_id) == 8u && offsetof(duospool_boot_request, profile_rev) == 16u &&
                   offsetof(duospool_boot_request, bindings) == 24u && offsetof(duospool_boot_request, mapper) == 32u &&
                   offsetof(duospool_boot_request, byte_order) == 40u && offsetof(duospool_boot_request, content) == 48u &&
                   offsetof(duospool_boot_request, length) == 56u && offsetof(duospool_boot_request, powerup_seed) == 64u &&
                   offsetof(duospool_boot_request, has_seed) == 72u && offsetof(duospool_boot_request, reserved2) == 76u,
               "duospool_boot_request layout");
_Static_assert(sizeof(duospool_boot_result) == 16u && offsetof(duospool_boot_result, machine) == 8u, "duospool_boot_result layout");
_Static_assert(sizeof(duospool_input_event) == 16u && offsetof(duospool_input_event, port) == 8u && offsetof(duospool_input_event, mask) == 12u,
               "duospool_input_event layout");
_Static_assert(sizeof(duospool_sink) == 56u && offsetof(duospool_sink, kind) == 8u && offsetof(duospool_sink, data) == 16u && offsetof(duospool_sink, count) == 24u &&
                   offsetof(duospool_sink, seq) == 32u && offsetof(duospool_sink, bytes) == 40u && offsetof(duospool_sink, first) == 48u,
               "duospool_sink layout");
_Static_assert(sizeof(duospool_run_request) == 32u && offsetof(duospool_run_request, until_mclk) == 8u && offsetof(duospool_run_request, sink_count) == 16u &&
                   offsetof(duospool_run_request, sinks) == 24u,
               "duospool_run_request layout");
_Static_assert(sizeof(duospool_run_result) == 32u && offsetof(duospool_run_result, machine_time) == 8u && offsetof(duospool_run_result, steps) == 24u,
               "duospool_run_result layout");
_Static_assert(sizeof(duospool_restore_result) == 16u && offsetof(duospool_restore_result, held_mask) == 8u && offsetof(duospool_restore_result, pending_inputs) == 12u,
               "duospool_restore_result layout");

/* the public constants carry the numeric values of the core (D-243): a drift of either side breaks the build */
_Static_assert(DUOSPOOL_RAM_BYTES == DS_RAM8K_BYTES, "work RAM size");
_Static_assert(DUOSPOOL_DIGEST_BYTES == DS_DIGEST_BYTES, "digest size");
_Static_assert(DUOSPOOL_NO_FIELD == DS_NO_FIELD, "no-field index");
_Static_assert(DUOSPOOL_PSG_RECORD_BYTES == DS_PSG_RECORD_BYTES && DUOSPOOL_PCM_FRAME_BYTES == DS_PCM_FRAME_BYTES, "sink record sizes");
_Static_assert(DUOSPOOL_SINK_ALIGN == DS_PSG_ALIGN && DUOSPOOL_SINK_ALIGN == DS_PCM_ALIGN, "sink alignment");
_Static_assert(DUOSPOOL_SINK_ALIGN == DS_VID_ALIGN && DS_VID_SINK_MAX_BYTES == 67108864u, "video sink alignment and byte limit");
_Static_assert(DUOSPOOL_SINK_VIDEO == 4u, "video sink kind");
_Static_assert(DUOSPOOL_PCM_MCLK_PER_FRAME == 192u, "the PCM grid");
_Static_assert(DUOSPOOL_RUN_UNTIL == (uint32_t)DS_RUN_REASON_UNTIL, "run reason");
_Static_assert(DUOSPOOL_SNAPSHOT_HOST_MAX == DS_CHECKPOINT_HOST_MAX, "the largest host block of a checkpoint");

/* a status word of the domain, or 0 for a code of 0 */
static uint32_t status_of(uint32_t domain, uint32_t code)
{
    return code == 0u ? DUOSPOOL_OK : DUOSPOOL_STATUS_MAKE(domain, code);
}

/* do [a, a + an) and [b, b + bn) share a byte? integer addresses and differences only, so no sum can wrap; an empty range shares nothing */
static int overlaps(const void *a, size_t an, const void *b, size_t bn)
{
    uintptr_t x = (uintptr_t)a;
    uintptr_t y = (uintptr_t)b;

    if (an == 0u || bn == 0u) {
        return 0;
    }
    if (x <= y) {
        return (y - x) < (uintptr_t)an;
    }
    return (x - y) < (uintptr_t)bn;
}

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t rd64(const uint8_t *p)
{
    return (uint64_t)rd32(p) | ((uint64_t)rd32(p + 4) << 32);
}

uint32_t duospool_abi_version(void)
{
    return DUOSPOOL_ABI_VERSION;
}

size_t duospool_machine_size(void)
{
    return ds_instance_size();
}

size_t duospool_machine_align(void)
{
    return ds_instance_align();
}

/*
 * Bindings by name into the core's table by field index. False for a NULL array with a count, a count above the field count, a NULL name or value, a name that is
 * no field and a field bound twice: the boot is then refused as a bad request (field index none) after the memory check, like every other bad request.
 */
static int map_bindings(const duospool_boot_request *rq, struct ds_bindings *out)
{
    uint32_t i;
    uint32_t f;

    if (rq->binding_count == 0u) {
        return 1;
    }
    if (rq->bindings == NULL || rq->binding_count > (uint32_t)DS_FIELD_COUNT) {
        return 0;
    }
    for (i = 0u; i < rq->binding_count; i++) {
        const char *name = rq->bindings[i].name;
        const char *value = rq->bindings[i].value;

        if (name == NULL || value == NULL) {
            return 0;
        }
        for (f = 0u; f < (uint32_t)DS_FIELD_COUNT; f++) {
            if (ds_streq(name, ds_field_name(f))) {
                break;
            }
        }
        if (f == (uint32_t)DS_FIELD_COUNT || out->value[f] != NULL) {
            return 0;
        }
        out->value[f] = value;
    }
    return 1;
}

uint32_t duospool_boot(void *memory, size_t memory_size, const duospool_boot_request *request, duospool_boot_result *result)
{
    struct ds_boot_request creq;
    struct ds_boot_result cres;
    const struct ds_boot_request *use = NULL;
    uint32_t reason;

    if (request != NULL) {
        __builtin_memset(&creq, 0, sizeof creq);
        creq.struct_size = (uint32_t)sizeof creq;
        if (request->struct_size != (uint32_t)sizeof *request) {
            /* a struct of another size: nothing past struct_size is read, the memory the host declared is all that is touched; the core refuses it as load.request_invalid after the memory block was judged */
            creq.struct_size = 0u;
        } else {
            if (request->reserved != 0u || request->reserved2 != 0u || !map_bindings(request, &creq.bindings)) {
                creq.struct_size = 0u; /* the core refuses it as load.request_invalid, after the memory block was judged */
            }
            creq.profile_id = request->profile_id;
            creq.profile_rev = request->profile_rev;
            creq.mapper = request->mapper;
            creq.byte_order = request->byte_order;
            creq.header = request->header;
            creq.content = request->content;
            creq.len = request->length;
            creq.powerup_seed = request->powerup_seed;
            creq.has_seed = request->has_seed;
        }
        /*
         * The core judges the overlap of the block with the request, the content and the result last, over ITS request and result, which are locals here. The host's
         * own request and result structs are what must not overlap the block: when they do, a stand-in content pointer into the block (never read before the last
         * check) makes the core refuse with load.memory_invalid in its own order, and nothing is written.
         */
        if (creq.content != NULL && (overlaps(memory, ds_instance_size(), request, sizeof *request) ||
                                     (result != NULL && overlaps(memory, ds_instance_size(), result, sizeof *result)))) {
            creq.content = (const uint8_t *)memory;
        }
        use = &creq;
    }
    reason = ds_boot(memory, memory_size, use, &cres);
    if (result != NULL) {
        result->status = status_of(DUOSPOOL_DOMAIN_LOAD, reason);
        result->field_index = cres.field_index;
        result->machine = (duospool_machine *)(void *)cres.instance;
    }
    return status_of(DUOSPOOL_DOMAIN_LOAD, reason);
}

uint32_t duospool_input_push(duospool_machine *machine, const duospool_input_event *events, uint32_t count)
{
    struct ds_input_event ev[DS_INPUT_MAX];
    uint32_t i;

    /* the core judges the length first: a list above the limit, or a NULL list with a count, is queue_full */
    if (count > (uint32_t)DS_INPUT_MAX || (events == NULL && count != 0u)) {
        return status_of(DUOSPOOL_DOMAIN_INPUT, (uint32_t)DS_INPUTREF_queue_full);
    }
    __builtin_memset(ev, 0, sizeof ev);
    for (i = 0u; i < count; i++) {
        ev[i].at = events[i].at;
        ev[i].port = events[i].port;
        ev[i].mask = events[i].mask;
    }
    return status_of(DUOSPOOL_DOMAIN_INPUT, ds_input_push((struct ds_instance *)(void *)machine, count != 0u ? ev : NULL, count));
}

/* the bytes occupied by a sink capacity: video capacity is already bytes, audio capacities are records or frames */
static size_t sink_record_bytes(uint32_t kind)
{
    return kind == DUOSPOOL_SINK_PSG ? (size_t)DS_PSG_RECORD_BYTES : (kind == DUOSPOOL_SINK_PCM ? (size_t)DS_PCM_FRAME_BYTES : (size_t)0u);
}

static uint32_t sink_max_capacity(uint32_t kind)
{
    return kind == DUOSPOOL_SINK_PSG ? (uint32_t)DS_SINK_MAX_RECORDS
                                     : (kind == DUOSPOOL_SINK_PCM ? (uint32_t)DS_PCM_SINK_MAX_FRAMES : (uint32_t)DS_VID_SINK_MAX_BYTES);
}

static size_t sink_extent_bytes(uint32_t kind, uint32_t capacity)
{
    return kind == DUOSPOOL_SINK_VIDEO ? (size_t)capacity : (size_t)capacity * sink_record_bytes(kind);
}

/*
 * The checks of a run request that the core cannot make over its own locals: the descriptors (size, reserved word, kind, repeated kind, count) and the host memory
 * that the call writes (the result, the descriptor array, every buffer) against the machine block and against each other. A buffer with a NULL pointer or a capacity above the
 * core's limit is left to the core, which names it; a buffer against another buffer is the core's check too, it sees the real pointers. Returns 0 or a RUN refusal number.
 */
static uint32_t check_run_request(const duospool_machine *machine, const duospool_run_request *rq, const duospool_run_result *result)
{
    const size_t msize = ds_instance_size();
    uint32_t seen = 0u;
    uint32_t i;

    if (rq->sink_count > 2u) {
        return (uint32_t)DS_RUNREF_sink_unsupported;
    }
    if (rq->sink_count != 0u && rq->sinks == NULL) {
        return (uint32_t)DS_RUNREF_memory_invalid;
    }
    for (i = 0u; i < rq->sink_count; i++) {
        const duospool_sink *s = &rq->sinks[i];

        if (s->struct_size != (uint32_t)sizeof *s) {
            return (uint32_t)DS_RUNREF_struct_size;
        }
        if (s->reserved != 0u) {
            return (uint32_t)DS_RUNREF_reserved;
        }
        if ((s->kind != DUOSPOOL_SINK_PSG && s->kind != DUOSPOOL_SINK_PCM && s->kind != DUOSPOOL_SINK_VIDEO) || (seen & s->kind) != 0u) {
            return (uint32_t)DS_RUNREF_sink_unsupported;
        }
        seen |= s->kind;
    }
    if ((result != NULL && overlaps(machine, msize, result, sizeof *result)) || overlaps(machine, msize, rq, sizeof *rq) ||
        (rq->sink_count != 0u && overlaps(machine, msize, rq->sinks, (size_t)rq->sink_count * sizeof rq->sinks[0])) ||
        (result != NULL && rq->sink_count != 0u && overlaps(result, sizeof *result, rq->sinks, (size_t)rq->sink_count * sizeof rq->sinks[0]))) {
        return (uint32_t)DS_RUNREF_memory_invalid;
    }
    for (i = 0u; i < rq->sink_count; i++) {
        const duospool_sink *s = &rq->sinks[i];
        size_t bytes;

        if (s->data == NULL || s->capacity == 0u || s->capacity > sink_max_capacity(s->kind)) {
            continue;
        }
        bytes = sink_extent_bytes(s->kind, s->capacity);
        if (overlaps(machine, msize, s->data, bytes) || overlaps(rq, sizeof *rq, s->data, bytes) || (result != NULL && overlaps(result, sizeof *result, s->data, bytes)) ||
            overlaps(rq->sinks, (size_t)rq->sink_count * sizeof rq->sinks[0], s->data, bytes)) {
            return (uint32_t)DS_RUNREF_memory_invalid;
        }
    }
    return 0u;
}

uint32_t duospool_run(duospool_machine *machine, const duospool_run_request *request, duospool_run_result *result)
{
    struct ds_run_request creq;
    struct ds_run_result cres;
    struct ds_psg_sink psg;
    struct ds_pcm_sink pcm;
    struct ds_vid_sink vid;
    duospool_sink *psg_host = NULL;
    duospool_sink *pcm_host = NULL;
    duospool_sink *vid_host = NULL;
    uint32_t refusal;
    uint32_t reason;
    uint32_t i;

    if (machine == NULL) {
        return status_of(DUOSPOOL_DOMAIN_RUN, (uint32_t)DS_RUNREF_instance_null);
    }
    if (request == NULL) {
        return status_of(DUOSPOOL_DOMAIN_RUN, (uint32_t)DS_RUNREF_request_null);
    }
    if (request->struct_size != (uint32_t)sizeof *request) {
        return status_of(DUOSPOOL_DOMAIN_RUN, (uint32_t)DS_RUNREF_struct_size);
    }
    if (request->reserved != 0u || request->reserved2 != 0u) {
        return status_of(DUOSPOOL_DOMAIN_RUN, (uint32_t)DS_RUNREF_reserved);
    }
    refusal = check_run_request(machine, request, result);
    if (refusal != 0u) {
        return status_of(DUOSPOOL_DOMAIN_RUN, refusal);
    }
    __builtin_memset(&creq, 0, sizeof creq);
    __builtin_memset(&psg, 0, sizeof psg);
    __builtin_memset(&pcm, 0, sizeof pcm);
    __builtin_memset(&vid, 0, sizeof vid);
    creq.struct_size = (uint32_t)sizeof creq;
    creq.until_mclk = request->until_mclk;
    for (i = 0u; i < request->sink_count; i++) {
        duospool_sink *s = &request->sinks[i];

        if (s->kind == DUOSPOOL_SINK_PSG) {
            psg.records = (uint8_t *)s->data;
            psg.capacity = s->capacity;
            creq.psg = &psg;
            psg_host = s;
        } else if (s->kind == DUOSPOOL_SINK_PCM) {
            pcm.frames = (uint8_t *)s->data;
            pcm.capacity = s->capacity;
            creq.pcm = &pcm;
            pcm_host = s;
        } else {
            size_t extent_bytes = sink_extent_bytes(s->kind, s->capacity);

            vid.bytes = (uint8_t *)s->data;
            vid.capacity = (uint32_t)extent_bytes;
            creq.vid = &vid;
            vid_host = s;
        }
    }
    reason = ds_run((struct ds_instance *)(void *)machine, &creq, &cres);
    if (reason == (uint32_t)DS_RUN_REASON_REFUSED) {
        return status_of(DUOSPOOL_DOMAIN_RUN, cres.refusal);
    }
    if (result != NULL) {
        result->reason = DUOSPOOL_RUN_UNTIL;
        result->reserved = 0u;
        result->machine_time = cres.machine_time;
        result->overshoot = cres.overshoot;
        result->steps = cres.steps;
    }
    if (psg_host != NULL) {
        psg_host->count = rd32(psg.header);
        psg_host->lost = rd32(psg.header + 4);
        psg_host->seq = rd64(psg.header + 8);
        psg_host->bytes = (uint64_t)psg_host->count * (uint64_t)DS_PSG_RECORD_BYTES;
        psg_host->first = 0u;
    }
    if (pcm_host != NULL) {
        pcm_host->count = rd32(pcm.header);
        pcm_host->lost = rd32(pcm.header + 4);
        pcm_host->seq = rd64(pcm.header + 8);
        pcm_host->bytes = (uint64_t)pcm_host->count * (uint64_t)DS_PCM_FRAME_BYTES;
        pcm_host->first = rd64(pcm.header + 16);
    }
    if (vid_host != NULL) {
        vid_host->count = rd32(vid.header);
        vid_host->lost = rd32(vid.header + 4);
        vid_host->seq = rd64(vid.header + 8);
        vid_host->bytes = rd64(vid.header + 16);
        vid_host->first = 0u;
    }
    return DUOSPOOL_OK;
}

uint32_t duospool_peek_ram(const duospool_machine *machine, uint32_t offset, uint8_t *out, uint32_t length)
{
    const struct ds_instance *inst = (const struct ds_instance *)(const void *)machine;

    if (machine == NULL) {
        return status_of(DUOSPOOL_DOMAIN_RUN, (uint32_t)DS_RUNREF_instance_null);
    }
    if (out == NULL || offset > (uint32_t)DS_RAM8K_BYTES || length > (uint32_t)DS_RAM8K_BYTES - offset || overlaps(machine, ds_instance_size(), out, length)) {
        return status_of(DUOSPOOL_DOMAIN_RUN, (uint32_t)DS_RUNREF_memory_invalid);
    }
    if (length != 0u) {
        __builtin_memcpy(out, inst->ram8k + offset, length);
    }
    return DUOSPOOL_OK;
}

uint32_t duospool_digest(const duospool_machine *machine, uint8_t out[32])
{
    if (machine == NULL || out == NULL || overlaps(machine, ds_instance_size(), out, DS_DIGEST_BYTES)) {
        return status_of(DUOSPOOL_DOMAIN_RUN, (uint32_t)DS_RUNREF_memory_invalid);
    }
    return ds_digest((const struct ds_instance *)(const void *)machine, out) == (uint32_t)DS_OK ? DUOSPOOL_OK : status_of(DUOSPOOL_DOMAIN_RUN, (uint32_t)DS_RUNREF_memory_invalid);
}

const char *duospool_refusal_name(uint32_t status)
{
    const uint32_t code = DUOSPOOL_STATUS_CODE(status);

    if (code == 0u) {
        return NULL;
    }
    switch (DUOSPOOL_STATUS_DOMAIN(status)) {
    case DUOSPOOL_DOMAIN_LOAD:
        return ds_refusal_name(code);
    case DUOSPOOL_DOMAIN_RUN:
        return ds_run_refusal_name(code);
    case DUOSPOOL_DOMAIN_INPUT:
        return ds_input_refusal_name(code);
    case DUOSPOOL_DOMAIN_SNAPSHOT:
        return ds_snapshot_refusal_name(code);
    default:
        return NULL;
    }
}

size_t duospool_snapshot_size(uint32_t host_bytes)
{
    return ds_checkpoint_size(host_bytes);
}

uint32_t duospool_snapshot(const duospool_machine *machine, const uint8_t *host, uint32_t host_bytes, uint8_t *out, size_t capacity)
{
    return status_of(DUOSPOOL_DOMAIN_SNAPSHOT, ds_checkpoint_capture((const struct ds_instance *)(const void *)machine, host, host_bytes, out, capacity));
}

uint32_t duospool_restore(duospool_machine *machine, const uint8_t *data, size_t length, uint8_t *host_out, uint32_t host_bytes, duospool_restore_result *result)
{
    struct ds_checkpoint_result cres;
    uint32_t code;

    /* the core's argument checks again, so that the order stays argument, then overlap */
    if (machine == NULL || data == NULL || result == NULL || host_bytes > DUOSPOOL_SNAPSHOT_HOST_MAX || (host_out == NULL && host_bytes != 0u)) {
        return status_of(DUOSPOOL_DOMAIN_SNAPSHOT, (uint32_t)DS_SNAPREF_argument);
    }
    /* the core sees a local result, so the host's own result is judged here */
    if (overlaps(machine, ds_instance_size(), result, sizeof *result) || overlaps(data, length, result, sizeof *result) || overlaps(host_out, host_bytes, result, sizeof *result)) {
        return status_of(DUOSPOOL_DOMAIN_SNAPSHOT, (uint32_t)DS_SNAPREF_overlap);
    }
    code = ds_checkpoint_restore((struct ds_instance *)(void *)machine, data, length, host_out, host_bytes, &cres);
    if (code == (uint32_t)DS_SNAPREF_NONE) {
        result->machine_time = cres.machine_time;
        result->held_mask = cres.held_mask;
        result->pending_inputs = cres.pending_inputs;
    }
    return status_of(DUOSPOOL_DOMAIN_SNAPSHOT, code);
}
