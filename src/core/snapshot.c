/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * snapshot.c - ds_snapshot_size, ds_snapshot, ds_restore and ds_restore_bound (CORE-05; plan 03-30; D-121, D-122, Pitfall 20, T-03-83 to T-03-85; SEAM-03, T-73-06).
 * The snapshot is the canonical digest stream: ds_snapshot writes it with ds_digest_stream into the caller's buffer, so there is no second serializer and the SHA-256 of a snapshot is the digest of the instance. The size is the sum of the fixed lengths of the one region table of serial.c
 * (the prefix, the version and the frame and payload of every region). The ROM and the three boot-derived members (mapper, byte_order, header) are not in the stream and are not restored.
 * ds_restore is validate-then-commit over the caller's buffer in place, with no allocation and no copy of the instance. Pass 1 refuses a bad argument, an overlap of the buffer with the instance, a length other than the fixed size (truncated, trailing), a wrong prefix or version, and then, region by
 * region in stream order, a wrong tag or frame length and every field outside its domain; it writes nothing. Pass 2 walks the same bytes and copies every field into the instance; it checks nothing and so cannot fail. Each region has ONE decoder that does both: it reads its fields in stream order, and
 * either (commit) stores them or (validate) judges them, so the two passes cannot disagree about where a field is. The decoders are the mirror of emit_payload in serial.c: the round trip (restore, then snapshot, equal bytes) and the poisoned-target comparison of the runner (snapkinds.c) are what catch a drift.
 * ds_restore_bound is the same walk with one more judgement in pass 1: a value that only boot sets (the stimulus slots, the model selections tma_zero, irq_i_sample, vd_irq_phase and rcr_origin, the power-on policy, its seed flag and seed) must be the instance's own, or it is boot_state. Each decoder makes it after its domain checks.
 * The pending input queue and the held levels are not boot-only (ds_input_push sets them) and are restored.
 * Field domains (the instance can reach all of them and only them): the tests of the decoders below. A power-on policy must be the one the instance's profile binds, a block transfer is all zero unless active, a stimulus or pending-event list is a valid declared list followed by all-zero slots, held input levels match populated ports and button-mask rules, all reserved bytes are zero, and the machine time is below 2^63 so that
 * no step or deadline can wrap it (Pitfall 20; ds_run refuses a deadline within one step of 2^64 on top of that).
 */
#include <stddef.h>
#include <stdint.h>

#include "ds_core.h"
#include "ds_mapper.h"
#include "ds_poweron.h"
#include "ds_psg.h"
#include "ds_serial.h"
#include "ds_snapshot.h"
#include "ds_vdc.h"

/* the refusal names, generated from snapshot_refusals.def */
#define DS_SNAPREF(name, number) [number] = "snapshot." #name,
static const char *const ds_snapshot_refusal_names[DS_SNAPREF_SLOTS] = {
    [0] = "ok",
#include "snapshot_refusals.def"
};
#undef DS_SNAPREF

/* the slot ceiling (F4): the rows are numbered 1..N without a gap or a reuse, so N is the row count and must leave a slot below DS_SNAPREF_SLOTS */
#define DS_SNAPREF(name, number) +1
enum { DS_SNAPREF_ROWS = 0
#include "snapshot_refusals.def"
};
#undef DS_SNAPREF
_Static_assert(DS_SNAPREF_ROWS < (int)DS_SNAPREF_SLOTS, "snapshot_refusals.def has more rows than DS_SNAPREF_SLOTS slots");

const char *ds_snapshot_refusal_name(uint32_t number)
{
    return number < (uint32_t)DS_SNAPREF_SLOTS ? ds_snapshot_refusal_names[number] : NULL;
}

/* ---- the size and the writer ---- */

size_t ds_snapshot_size(void)
{
    uint32_t prefix = 0u;
    size_t total;
    uint32_t i;

    (void)ds_stream_prefix(&prefix);
    total = (size_t)prefix + sizeof(uint32_t); /* the prefix and the version */
    for (i = 0u; i < DS_REGION_COUNT; i++) {
        const char *tag = NULL;
        uint32_t len = 0u;

        if (ds_region_frame(i, &tag, &len) != 0u) {
            total += 4u + sizeof(uint32_t) + (size_t)len; /* the tag, the length and the payload */
        }
    }
    return total;
}

/* do [a, a + an) and [b, b + bn) share a byte? Integer addresses and differences only, so no sum can wrap (the same test as ranges_overlap of boot.c); an empty range shares nothing */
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

struct snap_out {
    uint8_t *buf;
    size_t cap;
    size_t pos;
};

static void snap_sink(void *ctx, const uint8_t *data, size_t len)
{
    struct snap_out *o = (struct snap_out *)ctx;
    size_t i;

    for (i = 0u; i < len && o->pos < o->cap; i++) { /* the capacity was checked before the stream starts, so the bound never drops a byte; it keeps the writer inside the buffer whatever the stream does */
        o->buf[o->pos] = data[i];
        o->pos++;
    }
}

uint32_t ds_snapshot(const struct ds_instance *inst, uint8_t *buf, size_t cap, size_t *written)
{
    struct snap_out o;
    size_t size = ds_snapshot_size();

    if (inst == NULL || buf == NULL) {
        return (uint32_t)DS_SNAPREF_argument;
    }
    if (ranges_overlap((uintptr_t)inst, sizeof *inst, (uintptr_t)buf, cap)) {
        return (uint32_t)DS_SNAPREF_overlap;
    }
    if (cap < size) {
        return (uint32_t)DS_SNAPREF_capacity;
    }
    o.buf = buf;
    o.cap = size;
    o.pos = 0u;
    ds_digest_stream(inst, snap_sink, &o);
    if (written != NULL) {
        *written = o.pos;
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

/* ---- the reader: u8-sized pieces, little-endian integers, from the caller's buffer; the buffer is exactly the fixed size, checked before any read ---- */

struct rd {
    const uint8_t *p;
};

static uint8_t r_u8(struct rd *r)
{
    uint8_t v = r->p[0];

    r->p += 1;
    return v;
}

static uint16_t r_u16(struct rd *r)
{
    uint16_t v = (uint16_t)((uint32_t)r->p[0] | ((uint32_t)r->p[1] << 8));

    r->p += 2;
    return v;
}

static uint32_t r_u32(struct rd *r)
{
    uint32_t v = (uint32_t)r->p[0] | ((uint32_t)r->p[1] << 8) | ((uint32_t)r->p[2] << 16) | ((uint32_t)r->p[3] << 24);

    r->p += 4;
    return v;
}

static uint64_t r_u64(struct rd *r)
{
    uint64_t v = UINT64_C(0);
    unsigned i;

    for (i = 0u; i < 8u; i++) {
        v |= (uint64_t)r->p[i] << (8u * i);
    }
    r->p += 8;
    return v;
}

/* ---- the field domains ---- */

#define SNAP_TIME_LIMIT (UINT64_C(1) << 63)  /* a machine time at or above this is refused (Pitfall 20) */
#define SNAP_P_B_BIT 0x10u                   /* the B bit of P: pushed by BRK and PHP, never stored (H8-12) */
#define SNAP_IRQ_REG_MASK 0x07u              /* the three bits of the interrupt disable register */
#define SNAP_BLK_MAX 65536u                  /* the most bytes a block transfer has left (the length operand 0 is 65536, H8-6) */
#define SNAP_PAD_BITS 0xFFu                  /* the eight buttons of the two-button pad; every bit above is reserved */
#define SNAP_UP_DOWN 0x50u
#define SNAP_LEFT_RIGHT 0xA0u
#define SNAP_VDC_AR_MAX 31u                  /* the address register keeps its low 5 bits (D-146) */
#define SNAP_VDC_STATUS_MAX 0x3Fu            /* status flags 0 to 5; BSY (bit 6) and bit 7 read 0 (D-144) */
#define SNAP_VCE_ENTRY_MAX 0x1FFu            /* a colour table address or entry is 9 bits (D-153) */
#define SNAP_V_TOGO_MAX 512u                 /* VDW is a 9-bit register, so a state can have 512 lines left; no clamp (F-1) */
#define SNAP_BEAM_NONE 0xFFFFu               /* display_k outside the display state, and vd_off or rcr_off for "no event" */
#define SNAP_BEAM_LINE_MAX 0x7FFFu           /* the RCR counter saturates here (D-142) */

/* the number of values of model parameter index: its allowed list is values separated by a vertical bar */
static uint32_t model_values(uint32_t index)
{
    const char *allowed = ds_model_allowed(index);
    uint32_t n = 1u;

    if (allowed == NULL) {
        return 0u;
    }
    while (*allowed != '\0') {
        if (*allowed == '|') {
            n++;
        }
        allowed++;
    }
    return n;
}

/* what pass 1 learns from one region that a later region is judged against: the device kind of each port (IOPT, judged before SCHD) and the machine time of the stream (TIME, judged before TIMR: the timer origin may not lie after it) */
struct vctx {
    uint8_t slot_type[DS_PORT_COUNT];
    uint64_t time;
    uint8_t psg_ctl[6]; /* PSG0, judged before PSGT: which channel counters are frozen (plan 05-03, D-203) */
    uint8_t psg_lfo_ctl;
    uint32_t bound; /* nonzero for ds_restore_bound: what only boot sets must equal the instance's (read in pass 1 only) */
};

/* a decoder reads its region from r in stream order and, when commit is nonzero, stores every field into inst and returns DS_SNAPREF_NONE; otherwise it writes nothing and returns the refusal of the first field outside its domain */
typedef uint32_t (*dec_fn)(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit);

static uint32_t dec_prof(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint8_t want[DS_DIGEST_BYTES];
    uint32_t i;
    uint32_t same = 1u;

    (void)v;
    if (commit) {
        r->p += DS_DIGEST_BYTES; /* the profile hash names the profile the instance already holds: nothing to store */
        return (uint32_t)DS_SNAPREF_NONE;
    }
    ds_profile_hash(&inst->profile, want);
    for (i = 0u; i < DS_DIGEST_BYTES; i++) {
        if (r_u8(r) != want[i]) {
            same = 0u;
        }
    }
    return same != 0u ? (uint32_t)DS_SNAPREF_NONE : (uint32_t)DS_SNAPREF_profile;
}

static uint32_t dec_cont(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint32_t same = 1u;
    uint32_t bytes;
    uint32_t size_class;
    uint32_t i;

    (void)v;
    for (i = 0u; i < DS_CONTENT_ID_BYTES; i++) {
        if (r_u8(r) != inst->content_id[i]) {
            same = 0u;
        }
    }
    bytes = r_u32(r);
    size_class = r_u32(r);
    if (commit) {
        return (uint32_t)DS_SNAPREF_NONE; /* the content identity is the instance's own: nothing to store */
    }
    if (same == 0u || size_class != inst->size_class || bytes != ds_size_bytes(inst->size_class)) {
        return (uint32_t)DS_SNAPREF_content;
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_powr(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint32_t policy = r_u32(r);
    uint64_t seed = r_u64(r);
    uint32_t has_seed = r_u32(r);
    uint32_t profile_policy;

    if (commit) {
        inst->powerup_policy = policy;
        inst->powerup_seed = seed;
        inst->has_seed = has_seed;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    profile_policy = ds_policy_of(inst->profile.field[DS_FIELD_powerup_policy].value);
    if (policy < (uint32_t)DS_POLICY_ZERO || policy > (uint32_t)DS_POLICY_SEEDED_V4) {
        return (uint32_t)DS_SNAPREF_field; /* a policy outside 1 to 5 (seeded-prng-v4 is 5 since plan 05-03, D-228) */
    }
    if (policy != profile_policy) {
        return (uint32_t)DS_SNAPREF_profile; /* a valid policy that is not the one the instance's profile binds: the snapshot of another profile */
    }
    if (has_seed > 1u || (has_seed == 0u && seed != UINT64_C(0)) || (ds_policy_is_seeded(policy) != 0u) != (has_seed != 0u)) {
        return (uint32_t)DS_SNAPREF_field; /* the seed is present exactly under the two seeded policies, and is 0 when absent (D-79(b)) */
    }
    /* only the seed can differ here: another policy is refused above as profile, and the policy fixes the seed flag. The other two comparisons stay, so that loosening a check above does not open the bound restore */
    if (v->bound != 0u && (policy != inst->powerup_policy || has_seed != inst->has_seed || seed != inst->powerup_seed)) {
        return (uint32_t)DS_SNAPREF_boot_state;
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_time(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint64_t t = r_u64(r);

    if (commit) {
        inst->machine_time = t;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    v->time = t; /* kept for dec_timr: pass 1 only, the commit pass judges nothing */
    return t >= SNAP_TIME_LIMIT ? (uint32_t)DS_SNAPREF_time : (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_ram8(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint32_t i;

    (void)v;
    for (i = 0u; i < DS_RAM8K_BYTES; i++) {
        uint8_t b = r_u8(r);

        if (commit) {
            inst->ram8k[i] = b;
        }
    }
    return (uint32_t)DS_SNAPREF_NONE; /* every byte value is a legal RAM byte */
}

static uint32_t dec_mprs(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint32_t i;

    (void)v;
    for (i = 0u; i < DS_MPR_COUNT; i++) {
        uint8_t b = r_u8(r);

        if (commit) {
            inst->mpr[i] = b;
        }
    }
    return (uint32_t)DS_SNAPREF_NONE; /* every byte value is a legal mapping register */
}

static uint32_t dec_cpu0(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint8_t a = r_u8(r);
    uint8_t x = r_u8(r);
    uint8_t y = r_u8(r);
    uint8_t s = r_u8(r);
    uint8_t p = r_u8(r);
    uint16_t pc = r_u16(r);
    uint8_t speed = r_u8(r);

    (void)v;
    if (commit) {
        inst->a = a;
        inst->x = x;
        inst->y = y;
        inst->s = s;
        inst->p = p;
        inst->pc = pc;
        inst->speed = speed;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    if (((uint32_t)p & SNAP_P_B_BIT) != 0u) {
        return (uint32_t)DS_SNAPREF_reserved;
    }
    return speed > 1u ? (uint32_t)DS_SNAPREF_field : (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_bus0(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint8_t io_buffer = r_u8(r);
    uint8_t mpr_latch = r_u8(r);
    uint8_t tma_zero = r_u8(r);

    if (commit) {
        inst->io_buffer = io_buffer;
        inst->mpr_latch = mpr_latch;
        inst->tma_zero = tma_zero;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    if ((uint32_t)tma_zero >= model_values((uint32_t)DS_MODEL_tma_zero)) {
        return (uint32_t)DS_SNAPREF_field; /* the selection is an index into the allowed list of the model parameter */
    }
    return v->bound != 0u && tma_zero != inst->tma_zero ? (uint32_t)DS_SNAPREF_boot_state : (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_timr(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint64_t origin = r_u64(r);
    uint8_t counter = r_u8(r);
    uint8_t reload = r_u8(r);
    uint8_t enabled = r_u8(r);

    if (commit) {
        inst->timer_origin = origin;
        inst->timer_counter = counter;
        inst->timer_reload = reload;
        inst->timer_enabled = enabled;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    /* no origin can wrap the closed form (it only subtracts the origin from a later stamp when that is above it), but a reachable origin is never after the machine time: every write that sets it uses a stamp inside the instruction that
     * did the write and ds_timer_settle only moves it to a step boundary at or below the stamp it is given, so between steps origin <= machine time, enabled or not (a stopped timer keeps its stale origin). An origin after the time of the
     * same stream is a machine that never counts or borrows and that no guest can reach: refused as a field outside its domain (WR-03) */
    return counter > 127u || reload > 127u || enabled > 1u || origin > v->time ? (uint32_t)DS_SNAPREF_field : (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_irqc(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint8_t disable = r_u8(r);
    uint8_t tiq = r_u8(r);
    uint8_t sample = r_u8(r);

    if (commit) {
        inst->irq_disable = disable;
        inst->tiq_latch = tiq;
        inst->irq_i_sample = sample;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    if (((uint32_t)disable & ~SNAP_IRQ_REG_MASK) != 0u || tiq > 1u || (uint32_t)sample >= model_values((uint32_t)DS_MODEL_irq_i_sample)) {
        return (uint32_t)DS_SNAPREF_field;
    }
    return v->bound != 0u && sample != inst->irq_i_sample ? (uint32_t)DS_SNAPREF_boot_state : (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_irqs(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint32_t slot;
    uint64_t prev = UINT64_C(0);
    uint32_t unused_seen = 0u;
    uint32_t used = 0u;

    for (slot = 0u; slot < DS_IRQ_STIM_MAX; slot++) {
        uint64_t at = r_u64(r);
        uint8_t line = r_u8(r);
        uint8_t level = r_u8(r);

        if (commit) {
            inst->irq_stim_at[slot] = at;
            inst->irq_stim_line[slot] = line;
            inst->irq_stim_level[slot] = level;
            continue;
        }
        if (line == 0u) { /* an unused slot is all zero, and no used slot follows one */
            if (at != UINT64_C(0) || level != 0u) {
                return (uint32_t)DS_SNAPREF_field;
            }
            unused_seen = 1u;
        } else {
            if (unused_seen != 0u || line > 2u || level > 1u || (used != 0u && at < prev)) { /* a declared list: lines 1 and 2, levels 0 and 1, times that do not decrease */
                return (uint32_t)DS_SNAPREF_field;
            }
            prev = at;
            used++;
        }
        /* bound: the declared stimulus is the instance's own, slot by slot, the unused ones included */
        if (v->bound != 0u && (at != inst->irq_stim_at[slot] || line != inst->irq_stim_line[slot] || level != inst->irq_stim_level[slot])) {
            return (uint32_t)DS_SNAPREF_boot_state;
        }
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_blkt(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint8_t active = r_u8(r);
    uint8_t opcode = r_u8(r);
    uint8_t toggle = r_u8(r);
    uint32_t remaining = r_u32(r);
    uint16_t src = r_u16(r);
    uint16_t dst = r_u16(r);

    (void)v;
    if (commit) {
        inst->blk_active = active;
        inst->blk_opcode = opcode;
        inst->blk_toggle = toggle;
        inst->blk_remaining = remaining;
        inst->blk_src = src;
        inst->blk_dst = dst;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    if (active > 1u) {
        return (uint32_t)DS_SNAPREF_field;
    }
    if (active == 0u) { /* no transfer: every field is 0 */
        return opcode != 0u || toggle != 0u || remaining != 0u || src != 0u || dst != 0u ? (uint32_t)DS_SNAPREF_field : (uint32_t)DS_SNAPREF_NONE;
    }
    /* a transfer in progress: TII, TDD, TIN, TIA or TAI; the alternation state is 0 or 1 and is always 0 for the three that do not alternate; 0 bytes left is legal (the epilogue is next), 65536 is the most */
    if ((opcode != 0x73u && opcode != 0xC3u && opcode != 0xD3u && opcode != 0xE3u && opcode != 0xF3u) || toggle > 1u || (toggle != 0u && opcode != 0xE3u && opcode != 0xF3u) || remaining > SNAP_BLK_MAX) {
        return (uint32_t)DS_SNAPREF_field;
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_iopt(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint8_t latch = r_u8(r);
    uint8_t kind[DS_PORT_COUNT];
    uint32_t port;
    uint8_t port1;

    for (port = 0u; port < DS_PORT_COUNT; port++) {
        kind[port] = r_u8(r);
    }
    if (commit) {
        inst->o_latch = latch;
        for (port = 0u; port < DS_PORT_COUNT; port++) {
            inst->slot_type[port] = kind[port];
        }
        return (uint32_t)DS_SNAPREF_NONE;
    }
    /* port 1 holds the pad that the profile names and the other four ports are empty, as ds_io_poweron leaves them (r1 populates port 1 only); nothing changes a slot after boot */
    port1 = ds_streq(inst->profile.field[DS_FIELD_input_port1].value, "pad2") ? (uint8_t)DS_SLOT_PAD2 : (uint8_t)DS_SLOT_NONE;
    if (kind[0] != port1) {
        return (uint32_t)DS_SNAPREF_field;
    }
    for (port = 1u; port < DS_PORT_COUNT; port++) {
        if (kind[port] != (uint8_t)DS_SLOT_NONE) {
            return (uint32_t)DS_SNAPREF_field;
        }
    }
    for (port = 0u; port < DS_PORT_COUNT; port++) {
        v->slot_type[port] = kind[port];
    }
    return (uint32_t)DS_SNAPREF_NONE; /* the latch of port O is any byte */
}

static uint32_t dec_schd(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    struct rd tail;
    uint32_t count;
    uint32_t reserved;
    uint32_t slot;
    uint32_t port_index;
    uint32_t i;
    uint64_t prev_at = UINT64_C(0);
    uint32_t prev_port = 0u;

    tail.p = r->p + (size_t)DS_INPUT_MAX * 16u; /* the count and the reserved word follow the slots; the validation needs the count first */
    count = r_u32(&tail);
    reserved = r_u32(&tail);
    if (!commit) {
        if (count > DS_INPUT_MAX) {
            return (uint32_t)DS_SNAPREF_field;
        }
        if (reserved != 0u) {
            return (uint32_t)DS_SNAPREF_reserved;
        }
    }
    for (slot = 0u; slot < DS_INPUT_MAX; slot++) {
        uint64_t at = r_u64(r);
        uint32_t port = r_u32(r);
        uint32_t mask = r_u32(r);

        if (commit) {
            inst->input_ev[slot].at = at;
            inst->input_ev[slot].port = port;
            inst->input_ev[slot].mask = mask;
            continue;
        }
        if (slot >= count) { /* an unused slot is all zero */
            if (at != UINT64_C(0) || port != 0u || mask != 0u) {
                return (uint32_t)DS_SNAPREF_field;
            }
            continue;
        }
        /* a declared event: a port with a pad behind it (judged against the device kinds of the same stream), a mask of the two-button pad with no opposite directions, and the order of ds_input_push (times do not decrease; an equal time needs a greater port) */
        if (port < 1u || port > DS_PORT_COUNT || v->slot_type[port - 1u] != (uint8_t)DS_SLOT_PAD2) {
            return (uint32_t)DS_SNAPREF_field;
        }
        if ((mask & ~(uint32_t)SNAP_PAD_BITS) != 0u || (mask & SNAP_UP_DOWN) == SNAP_UP_DOWN || (mask & SNAP_LEFT_RIGHT) == SNAP_LEFT_RIGHT) {
            return (uint32_t)DS_SNAPREF_field;
        }
        if (at < v->time) {
            return (uint32_t)DS_SNAPREF_field;
        }
        if (slot > 0u && (at < prev_at || (at == prev_at && port <= prev_port))) {
            return (uint32_t)DS_SNAPREF_field;
        }
        prev_at = at;
        prev_port = port;
    }
    r->p += 8; /* the count and the reserved word, read above through the second reader */
    for (port_index = 0u; port_index < DS_PORT_COUNT; port_index++) {
        uint8_t held = r_u8(r);

        if (!commit) {
            if ((v->slot_type[port_index] == (uint8_t)DS_SLOT_NONE && held != 0u) ||
                ((held & (uint8_t)SNAP_UP_DOWN) == (uint8_t)SNAP_UP_DOWN) ||
                ((held & (uint8_t)SNAP_LEFT_RIGHT) == (uint8_t)SNAP_LEFT_RIGHT)) {
                return (uint32_t)DS_SNAPREF_field;
            }
        } else {
            inst->input_held[port_index] = held;
        }
    }
    for (i = 0u; i < 3u; i++) {
        uint8_t value = r_u8(r);

        if (!commit && value != 0u) {
            return (uint32_t)DS_SNAPREF_reserved;
        }
        if (commit) {
            inst->input_held_reserved[i] = value;
        }
    }
    if (commit) {
        inst->input_count = count;
        inst->input_reserved = reserved;
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

/* the dot clock dividers the VCE can latch (review fix L-02): the one table of vce.c, read through ds_vce_divider, so a changed constants.def row changes the core and the restore rule together. 1 when div is one of the four entries */
static int snap_divider_ok(uint32_t div)
{
    uint32_t cr;

    for (cr = 0u; cr < 4u; cr++) {
        if (ds_vce_divider(cr) == div) {
            return 1;
        }
    }
    return 0;
}

/* the largest divider of the table (the SATB transfer window is 256 words of it) */
static uint32_t snap_divider_max(void)
{
    uint32_t cr;
    uint32_t m = 0u;

    for (cr = 0u; cr < 4u; cr++) {
        if (ds_vce_divider(cr) > m) {
            m = ds_vce_divider(cr);
        }
    }
    return m;
}

static uint32_t dec_vce0(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint8_t cr = r_u8(r);
    uint16_t cta = r_u16(r);

    (void)v;
    if (commit) {
        inst->vce_cr = cr;
        inst->vce_cta = cta;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    return (uint32_t)cta > SNAP_VCE_ENTRY_MAX ? (uint32_t)DS_SNAPREF_field : (uint32_t)DS_SNAPREF_NONE; /* the control register is any byte */
}

static uint32_t dec_palt(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint32_t i;

    (void)v;
    for (i = 0u; i < DS_PAL_BYTES; i++) {
        uint8_t b = r_u8(r);

        if (commit) {
            inst->vce_pal[i] = b;
        } else if ((i & 1u) != 0u && (uint32_t)b > (SNAP_VCE_ENTRY_MAX >> 8)) { /* entry i / 2 is the u16 of bytes 2i and 2i + 1: at most 9 bits, so the odd byte is 0 or 1 */
            return (uint32_t)DS_SNAPREF_field;
        }
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_vdc0(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint8_t ar = r_u8(r);
    uint8_t status = r_u8(r);
    uint16_t reg[20];
    uint16_t rdbuf;
    uint8_t wlatch;
    uint32_t i;

    (void)v;
    for (i = 0u; i < 20u; i++) {
        reg[i] = r_u16(r);
    }
    rdbuf = r_u16(r);
    wlatch = r_u8(r);
    if (commit) {
        inst->vdc_ar = ar;
        inst->vdc_status = status;
        for (i = 0u; i < 20u; i++) {
            inst->vdc_reg[i] = reg[i];
        }
        inst->vdc_rdbuf = rdbuf;
        inst->vdc_wlatch = wlatch;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    if ((uint32_t)ar > SNAP_VDC_AR_MAX || (uint32_t)status > SNAP_VDC_STATUS_MAX) {
        return (uint32_t)DS_SNAPREF_field;
    }
    for (i = 0u; i < 20u; i++) {
        if (((uint32_t)reg[i] & ~(uint32_t)ds_vdc_reg_mask(i)) != 0u) { /* the one mask table of vdc.c (D-146, review fix L-02): a stored register has every bit outside its mask 0; R03 and R04 stay 0 */
            return (uint32_t)DS_SNAPREF_field;
        }
    }
    return (uint32_t)DS_SNAPREF_NONE; /* the read buffer and the write latch are any value */
}

static uint32_t dec_beam(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint64_t line_idx = r_u64(r);
    uint8_t stage = r_u8(r);
    uint8_t v_state = r_u8(r);
    uint16_t v_togo = r_u16(r);
    uint16_t display_k = r_u16(r);
    uint16_t rcr_counter = r_u16(r);
    uint16_t frame_lines = r_u16(r);
    uint16_t bg_y = r_u16(r);
    uint16_t mwr_active = r_u16(r);
    uint8_t burst = r_u8(r);
    uint8_t line_dirty = r_u8(r);
    uint8_t sprite_pend = r_u8(r);
    uint16_t vd_off = r_u16(r);
    uint16_t rcr_off = r_u16(r);
    uint8_t lat_div = r_u8(r);
    uint8_t vd_pending = r_u8(r);
    uint8_t vd_irq_phase = r_u8(r);
    uint8_t rcr_origin = r_u8(r);

    if (commit) {
        inst->line_idx = line_idx;
        inst->stage = stage;
        inst->v_state = v_state;
        inst->v_togo = v_togo;
        inst->display_k = display_k;
        inst->rcr_counter = rcr_counter;
        inst->frame_lines = frame_lines;
        inst->bg_y = bg_y;
        inst->mwr_active = mwr_active;
        inst->burst = burst;
        inst->line_dirty = line_dirty;
        inst->sprite_pend = sprite_pend;
        inst->vd_off = vd_off;
        inst->rcr_off = rcr_off;
        inst->lat_div = lat_div;
        inst->vd_pending = vd_pending;
        inst->vd_irq_phase = vd_irq_phase;
        inst->rcr_origin = rcr_origin;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    /* the line count is judged against the machine time of the same stream (v->time is set by dec_time in pass 1 only, F-34a), before any multiplication by the line length (D-166: a count far ahead of the time would make the next fold loop for as many lines) */
    if (line_idx > v->time / (uint64_t)DS_CONST_line_mclk + UINT64_C(2)) {
        return (uint32_t)DS_SNAPREF_field;
    }
    if ((uint32_t)stage > 2u || (uint32_t)v_state > 3u || (uint32_t)v_togo > SNAP_V_TOGO_MAX) {
        return (uint32_t)DS_SNAPREF_field;
    }
    if (v_state == 1u ? (uint32_t)display_k >= 512u : (uint32_t)display_k != SNAP_BEAM_NONE) { /* a display line inside VDW, 0xFFFF everywhere else */
        return (uint32_t)DS_SNAPREF_field;
    }
    if ((uint32_t)rcr_counter > SNAP_BEAM_LINE_MAX || (frame_lines != 262u && frame_lines != 263u) || (uint32_t)bg_y > 511u || (uint32_t)mwr_active > 0xFFu) {
        return (uint32_t)DS_SNAPREF_field;
    }
    /* the frame length is the bound lines_per_frame of the profile, constant for the run (D-136, review fix M-01): a value of the domain that is not the one the instance's profile binds is the snapshot of another profile (the profile hash does not cover it), refused like a policy of another profile in dec_powr */
    if ((uint32_t)frame_lines != ds_vdc_frame_lines(inst)) {
        return (uint32_t)DS_SNAPREF_profile;
    }
    if (burst > 1u || (uint32_t)line_dirty > 0x3Fu || (uint32_t)sprite_pend > 3u || vd_pending > 1u) {
        return (uint32_t)DS_SNAPREF_field;
    }
    /* the sprite flags wait only on a display line (Phase 4.1 review fix L-02, security flag U-01): ev_line sets sprite_pend at the EV_LINE of a display line (v_state 1) and the next EV_LINE overwrites it, so a run never holds it
     * outside VDW, where it would raise OR or CR at the EV_RCR of a non-display line. The stage is not judged: a display line whose window ends at or past 1365 clocks has no EV_RCR, so its flags stay pending at the stage 0 (EV_LINE) until that event
     * overwrites them (LED-VID-0012), and a restore at such a stop must be accepted */
    if (sprite_pend != 0u && v_state != 1u) {
        return (uint32_t)DS_SNAPREF_field;
    }
    if (((uint32_t)vd_off >= (uint32_t)DS_CONST_line_mclk && (uint32_t)vd_off != SNAP_BEAM_NONE) || ((uint32_t)rcr_off >= (uint32_t)DS_CONST_line_mclk && (uint32_t)rcr_off != SNAP_BEAM_NONE)) {
        return (uint32_t)DS_SNAPREF_field;
    }
    /* the divider latched at EV_LINE multiplies vd_off, rcr_off and dma_word_mclk: 2, 3 or 4, or 0 before the first line event (line_idx 0), so no restored state reaches a zero divisor */
    if (lat_div == 0u ? line_idx != UINT64_C(0) : !snap_divider_ok((uint32_t)lat_div)) {
        return (uint32_t)DS_SNAPREF_field;
    }
    /* the event order a run produces (review fix L-01): VD is outstanding only under the phase hdw_start (line_start raises it at EV_LINE), only as the next stage (EV_LINE makes EV_VD the next stage when it leaves one outstanding, and EV_VD clears it), and when the RCR event of the same line is still to come it is later than the VD event
     * (the window end (HDS+HDW+2)*8*div is after the window start (HDS+1)*8*div, beam.c), so the stage order VD then RCR is the time order. The offsets are not recomputed from HSR and HDR: a register write after the EV_LINE legally changes the registers and not the offsets of that line */
    if (vd_pending != 0u && (vd_irq_phase == 0u || stage != 1u || ((uint32_t)rcr_off != SNAP_BEAM_NONE && (uint32_t)rcr_off <= (uint32_t)vd_off))) {
        return (uint32_t)DS_SNAPREF_field;
    }
    /* the fold window (D-166, T-04-14), judged after the divider rule so that a divider of 0 after line 0 is refused for its own reason: the next event the members name is not before machine_time and is less than two lines after it, because a live run folds every step to its last clock (F-9),
     * so the next event is at most one line ahead; a time far behind machine_time would make the next fold loop for as many lines. The helper returns 0 for members that name no event (refused too) and never overflows; the difference is taken only after the order is known. */
    {
        uint64_t pending = 0u;

        if (!ds_vdc_pending_time(&pending, line_idx, (uint32_t)stage, (uint32_t)vd_pending, (uint32_t)vd_off, (uint32_t)rcr_off) || pending < v->time || pending - v->time >= UINT64_C(2) * (uint64_t)DS_CONST_line_mclk) {
            return (uint32_t)DS_SNAPREF_field;
        }
    }
    if ((uint32_t)vd_irq_phase >= model_values((uint32_t)DS_MODEL_vd_irq_phase) || (uint32_t)rcr_origin >= model_values((uint32_t)DS_MODEL_rcr_origin)) {
        return (uint32_t)DS_SNAPREF_field;
    }
    return v->bound != 0u && (vd_irq_phase != inst->vd_irq_phase || rcr_origin != inst->rcr_origin) ? (uint32_t)DS_SNAPREF_boot_state : (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_vdma(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint8_t satb_pending = r_u8(r);
    uint8_t satb_done_valid = r_u8(r);
    uint64_t satb_done_at = r_u64(r);
    uint8_t dma_state = r_u8(r);
    uint64_t dma_start = r_u64(r);
    uint16_t dma_word_mclk = r_u16(r);
    uint32_t dma_done = r_u32(r);

    if (commit) {
        inst->satb_pending = satb_pending;
        inst->satb_done_valid = satb_done_valid;
        inst->satb_done_at = satb_done_at;
        inst->dma_state = dma_state;
        inst->dma_start = dma_start;
        inst->dma_word_mclk = dma_word_mclk;
        inst->dma_done = dma_done;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    /* the progress member is 0 between folds: the closed form is re-based at every apply (review fix H-01), so any other value is a state no run reaches */
    if (satb_pending > 1u || satb_done_valid > 1u || dma_state > 2u || dma_done != 0u) {
        return (uint32_t)DS_SNAPREF_field;
    }
    /* the master clocks per word are DS_CONST_vdc_dma_dots_per_word dots of the divider latched at the start (8, 12 or 16 with the rows of today): the divisor of the closed form of the transfer, so a transfer in progress never has any other (D-151); derived from the core's constant and divider table (review fix L-02) */
    if (dma_state != 0u && ((uint32_t)dma_word_mclk % (uint32_t)DS_CONST_vdc_dma_dots_per_word != 0u || !snap_divider_ok((uint32_t)dma_word_mclk / (uint32_t)DS_CONST_vdc_dma_dots_per_word))) {
        return (uint32_t)DS_SNAPREF_field;
    }
    /* the time windows (D-166, T-04-14): a SATB transfer that is valid ends from machine_time to 256 words of the largest divider after it (4096 clocks with the rows of today, ds_vdc_satb_copy), and a transfer in progress started at or before machine_time; both are judged by comparison first, so no sum can overflow */
    if (satb_done_valid != 0u && (satb_done_at < v->time || satb_done_at - v->time > UINT64_C(256) * (uint64_t)DS_CONST_vdc_dma_dots_per_word * (uint64_t)snap_divider_max())) {
        return (uint32_t)DS_SNAPREF_field;
    }
    if (dma_state != 0u && dma_start > v->time) {
        return (uint32_t)DS_SNAPREF_field;
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_vram(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint32_t i;

    (void)v;
    if (!commit) {
        r->p += DS_VRAM_BYTES; /* every byte value is a legal VRAM byte */
        return (uint32_t)DS_SNAPREF_NONE;
    }
    for (i = 0u; i < DS_VRAM_BYTES; i++) {
        inst->vdc_vram[i] = r_u8(r);
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_satb(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint32_t i;

    (void)v;
    if (!commit) {
        r->p += DS_SATB_BYTES; /* every byte value is a legal SATB byte */
        return (uint32_t)DS_SNAPREF_NONE;
    }
    for (i = 0u; i < DS_SATB_BYTES; i++) {
        inst->vdc_satb[i] = r_u8(r);
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

/*
 * The PSG regions (plan 05-03; D-202, D-203, D-231, F-59). Pass 1 refuses as field, before any arithmetic, every PSG0 byte outside its register mask (the one table ds_psg_reg_mask of psg.c that the write path stores through), a wave index or DDA latch
 * above 31, a DDA channel whose wave index is not 0 (R4 with DDA 1 resets it), every wave byte above 31, an LFSR outside 1..$3FFFF (0 is the locked state no step leaves), a channel distance that is not 0 exactly when the channel is frozen (chON 0, DDA 1, or
 * select 1 under TRG), a running distance outside 1..d x 4096 (24,576 at d = 6, 12,288 at d = 3; select 1 has the coupled bound, see below), a noise distance outside 1..d x 64 x 31 (11,904 at d = 6, 5,952 at d = 3), and a running or noise counter whose next event
 * machine_time + r - 1 is off the tick grid of the restoring instance's d (computed only once r >= 1 is known, so it never wraps). d is the restoring instance's (D-223: a snapshot of the other d is refused by the profile identity first), so the bounds are the
 * reachable ones of that d (review WR-02). A running select 1 has the coupled bound d x 4096 x 256 (6,291,456 at d = 6, 3,145,728 at d = 3; D-203, plan 05.1-01, 05.1-CONTEXT C-09) whatever the current coupling, because a pending coupled distance outlives an R9
 * or R4 write that ends the coupling until its next reload. D-231 dropped the rule "TRG implies widx[1] = 0": R6 writes under TRG 1 advance widx[1] legally. The PSG0 values pass 1 has read are kept in struct vctx for the PSGT judgement.
 */
static uint32_t psg_frozen(const struct vctx *v, uint32_t ch)
{
    return (v->psg_ctl[ch] & 0x80u) == 0u || (v->psg_ctl[ch] & 0x40u) != 0u || (ch == 1u && (v->psg_lfo_ctl & 0x80u) != 0u) ? 1u : 0u;
}

static uint32_t dec_psg0(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint16_t freq[6];
    uint8_t sel;
    uint8_t main_bal;
    uint8_t lfo_freq;
    uint8_t lfo_ctl;
    uint8_t ctl[6];
    uint8_t bal[6];
    uint8_t widx[6];
    uint8_t dda[6];
    uint8_t noise[2];
    uint32_t ch;
    uint32_t bad = 0u;

    for (ch = 0u; ch < 6u; ch++) {
        freq[ch] = r_u16(r);
    }
    sel = r_u8(r);
    main_bal = r_u8(r);
    lfo_freq = r_u8(r);
    lfo_ctl = r_u8(r);
    for (ch = 0u; ch < 6u; ch++) {
        ctl[ch] = r_u8(r);
    }
    for (ch = 0u; ch < 6u; ch++) {
        bal[ch] = r_u8(r);
    }
    for (ch = 0u; ch < 6u; ch++) {
        widx[ch] = r_u8(r);
    }
    for (ch = 0u; ch < 6u; ch++) {
        dda[ch] = r_u8(r);
    }
    noise[0] = r_u8(r);
    noise[1] = r_u8(r);
    if (commit) {
        for (ch = 0u; ch < 6u; ch++) {
            inst->psg_freq[ch] = freq[ch];
            inst->psg_ctl[ch] = ctl[ch];
            inst->psg_bal[ch] = bal[ch];
            inst->psg_widx[ch] = widx[ch];
            inst->psg_dda[ch] = dda[ch];
        }
        inst->psg_select = sel;
        inst->psg_main_bal = main_bal;
        inst->psg_lfo_freq = lfo_freq;
        inst->psg_lfo_ctl = lfo_ctl;
        inst->psg_noise[0] = noise[0];
        inst->psg_noise[1] = noise[1];
        return (uint32_t)DS_SNAPREF_NONE;
    }
    bad |= ((uint32_t)sel & ~ds_psg_reg_mask(0u)) != 0u ? 1u : 0u;      /* select > 7 */
    bad |= ((uint32_t)lfo_ctl & ~ds_psg_reg_mask(9u)) != 0u ? 1u : 0u;  /* lfo_ctl & $7C */
    for (ch = 0u; ch < 6u; ch++) {
        bad |= (((uint32_t)freq[ch] >> 8) & ~ds_psg_reg_mask(3u)) != 0u ? 1u : 0u; /* freq > $FFF */
        bad |= ((uint32_t)ctl[ch] & ~ds_psg_reg_mask(4u)) != 0u ? 1u : 0u;          /* ctl & $20 */
        bad |= ((uint32_t)widx[ch] & ~ds_psg_reg_mask(6u)) != 0u ? 1u : 0u;         /* widx > 31 */
        bad |= ((uint32_t)dda[ch] & ~ds_psg_reg_mask(6u)) != 0u ? 1u : 0u;          /* dda > 31 */
        bad |= (ctl[ch] & 0x40u) != 0u && widx[ch] != 0u ? 1u : 0u;                 /* DDA set with widx != 0 */
        v->psg_ctl[ch] = ctl[ch];
    }
    bad |= ((uint32_t)noise[0] & ~ds_psg_reg_mask(7u)) != 0u ? 1u : 0u; /* noise & $60 */
    bad |= ((uint32_t)noise[1] & ~ds_psg_reg_mask(7u)) != 0u ? 1u : 0u;
    v->psg_lfo_ctl = lfo_ctl;
    return bad != 0u ? (uint32_t)DS_SNAPREF_field : (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t dec_psgw(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint32_t i;
    uint32_t bad = 0u;

    (void)v;
    for (i = 0u; i < 192u; i++) {
        uint8_t b = r_u8(r);

        if (commit) {
            inst->psg_wave[i] = b;
        } else {
            bad |= ((uint32_t)b & ~ds_psg_reg_mask(6u)) != 0u ? 1u : 0u; /* a wave byte > 31 */
        }
    }
    return bad != 0u ? (uint32_t)DS_SNAPREF_field : (uint32_t)DS_SNAPREF_NONE;
}

_Static_assert(DS_PSG_CHAN_REM_MAX % 6u == 0u && DS_PSG_COUPLED_REM_MAX % 6u == 0u && DS_PSG_NOISE_REM_MAX % 6u == 0u, "the d = 6 bounds of ds_psg.h must divide by 6 for the per-d bounds of dec_psgt");

/* the next event machine_time + r - 1 of a counter with r >= 1 lies on the tick grid of d (D-185, D-203) */
static uint32_t psg_on_grid(const struct vctx *v, uint32_t rem, uint32_t d)
{
    return (v->time + (uint64_t)rem - 1u) % d == 0u ? 1u : 0u;
}

static uint32_t dec_psgt(struct ds_instance *inst, struct vctx *v, struct rd *r, int commit)
{
    uint32_t rem[6];
    uint32_t nrem[2];
    uint32_t lfsr[2];
    uint32_t k;
    uint32_t d;
    uint32_t chan_max;
    uint32_t coupled_max;
    uint32_t noise_max;
    uint32_t bad = 0u;

    for (k = 0u; k < 6u; k++) {
        rem[k] = r_u32(r);
    }
    nrem[0] = r_u32(r);
    nrem[1] = r_u32(r);
    lfsr[0] = r_u32(r);
    lfsr[1] = r_u32(r);
    if (commit) {
        for (k = 0u; k < 6u; k++) {
            inst->psg_rem[k] = rem[k];
        }
        for (k = 0u; k < 2u; k++) {
            inst->psg_nrem[k] = nrem[k];
            inst->psg_lfsr[k] = lfsr[k];
        }
        return (uint32_t)DS_SNAPREF_NONE;
    }
    d = ds_psg_divisor(inst);
    chan_max = d * (DS_PSG_CHAN_REM_MAX / 6u);       /* d x 4096, the largest step at this d */
    coupled_max = d * (DS_PSG_COUPLED_REM_MAX / 6u); /* d x 4096 x 256, the largest coupled select-1 step at this d (C-09) */
    noise_max = d * (DS_PSG_NOISE_REM_MAX / 6u);     /* d x 64 x 31, the largest noise period at this d */
    for (k = 0u; k < 6u; k++) {
        if (psg_frozen(v, k) != 0u) {
            bad |= rem[k] != 0u ? 1u : 0u; /* a frozen counter has no pending event */
        } else if (rem[k] == 0u || rem[k] > (k == 1u ? coupled_max : chan_max)) {
            bad |= 1u; /* a running counter has one, within its largest period (select 1: the coupled one, whatever the coupling) */
        } else {
            bad |= psg_on_grid(v, rem[k], d) == 0u ? 1u : 0u;
        }
    }
    for (k = 0u; k < 2u; k++) {
        if (nrem[k] == 0u || nrem[k] > noise_max) {
            bad |= 1u;
        } else {
            bad |= psg_on_grid(v, nrem[k], d) == 0u ? 1u : 0u;
        }
        bad |= lfsr[k] == 0u || lfsr[k] > DS_PSG_LFSR_MASK ? 1u : 0u; /* LFSR outside 1..$3FFFF */
    }
    return bad != 0u ? (uint32_t)DS_SNAPREF_field : (uint32_t)DS_SNAPREF_NONE;
}

/* the decoders in the order of the region table of serial.c; the tag is checked against that table at every step, so a table that drifts from the stream fails closed */
static const struct {
    const char tag[5];
    dec_fn fn;
} decoders[DS_REGION_COUNT] = {
    {"PROF", dec_prof}, {"CONT", dec_cont}, {"POWR", dec_powr}, {"TIME", dec_time}, {"RAM8", dec_ram8}, {"MPRS", dec_mprs}, {"CPU0", dec_cpu0},
    {"BUS0", dec_bus0}, {"TIMR", dec_timr}, {"IRQC", dec_irqc}, {"IRQS", dec_irqs}, {"BLKT", dec_blkt}, {"IOPT", dec_iopt}, {"SCHD", dec_schd},
    {"VCE0", dec_vce0}, {"PALT", dec_palt}, {"VDC0", dec_vdc0}, {"BEAM", dec_beam}, {"VDMA", dec_vdma}, {"VRAM", dec_vram}, {"SATB", dec_satb},
    {"PSG0", dec_psg0}, {"PSGW", dec_psgw}, {"PSGT", dec_psgt},
};

/* one walk over the stream: pass 1 (commit 0) checks the prefix, the version, every frame and every field; pass 2 (commit 1) repeats the walk and stores. The frame checks are made in both passes, but in pass 2 they cannot fail: pass 1 has accepted these same bytes. */
static uint32_t walk(struct ds_instance *inst, const uint8_t *buf, int commit, uint32_t bound)
{
    struct rd r;
    struct vctx v;
    uint32_t prefix_len = 0u;
    const char *prefix = ds_stream_prefix(&prefix_len);
    uint32_t i;
    uint32_t k;

    r.p = buf;
    for (k = 0u; k < DS_PORT_COUNT; k++) {
        v.slot_type[k] = 0u;
    }
    v.time = 0u;
    for (k = 0u; k < 6u; k++) {
        v.psg_ctl[k] = 0u;
    }
    v.psg_lfo_ctl = 0u;
    v.bound = bound;
    for (i = 0u; i < prefix_len; i++) {
        if (r_u8(&r) != (uint8_t)prefix[i]) {
            return (uint32_t)DS_SNAPREF_prefix;
        }
    }
    if (r_u32(&r) != DS_SERIAL_VERSION) {
        return (uint32_t)DS_SNAPREF_version;
    }
    for (i = 0u; i < DS_REGION_COUNT; i++) {
        const char *tag = NULL;
        uint32_t want_len = 0u;
        uint32_t code;

        if (ds_region_frame(i, &tag, &want_len) == 0u) {
            return (uint32_t)DS_SNAPREF_tag;
        }
        for (k = 0u; k < 4u; k++) {
            if (r_u8(&r) != (uint8_t)tag[k] || (uint8_t)decoders[i].tag[k] != (uint8_t)tag[k]) {
                return (uint32_t)DS_SNAPREF_tag;
            }
        }
        if (r_u32(&r) != want_len) {
            return (uint32_t)DS_SNAPREF_region_length;
        }
        code = decoders[i].fn(inst, &v, &r, commit);
        if (code != (uint32_t)DS_SNAPREF_NONE) {
            return code;
        }
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

/* the one body of ds_restore and ds_restore_bound */
static uint32_t restore(struct ds_instance *inst, const uint8_t *buf, size_t len, uint32_t bound)
{
    size_t size;
    uint32_t code;

    if (inst == NULL || buf == NULL) {
        return (uint32_t)DS_SNAPREF_argument;
    }
    if (ranges_overlap((uintptr_t)inst, sizeof *inst, (uintptr_t)buf, len)) {
        return (uint32_t)DS_SNAPREF_overlap;
    }
    size = ds_snapshot_size();
    if (len < size) {
        return (uint32_t)DS_SNAPREF_truncated;
    }
    if (len > size) {
        return (uint32_t)DS_SNAPREF_trailing;
    }
    code = walk(inst, buf, 0, bound); /* pass 1: validate every byte, write nothing */
    if (code != (uint32_t)DS_SNAPREF_NONE) {
        return code;
    }
    (void)walk(inst, buf, 1, bound); /* pass 2: commit; the same bytes that pass 1 accepted */
    return (uint32_t)DS_SNAPREF_NONE;
}

uint32_t ds_restore(struct ds_instance *inst, const uint8_t *buf, size_t len)
{
    return restore(inst, buf, len, 0u);
}

uint32_t ds_restore_bound(struct ds_instance *inst, const uint8_t *buf, size_t len)
{
    return restore(inst, buf, len, 1u);
}
