/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * state_fields.c - every value a state file carries is validated or must equal the booted instance (SLOT-04). Every case is a
 * resealed file with one exact outcome: "ok" (loads, serializes back to the same bytes and runs a frame) or a refusal with its
 * reason and detail that leaves the serialized state byte-identical. Three completeness walks fail the run on a gap: the envelope
 * ranges of ds_state.h, the members of struct ds_instance (DS_INSTANCE_TILING) and the snapshot regions (ds_region_frame).
 * usage: state_fields consumer-io.pce [--omit MEMBER]
 * Core field domains are covered in depth by the snapshot_hostile conformance cases; here each member gets one case.
 * The adapter's "poweron" and "identity" comparisons have no mutation the core accepts under this profile (the core already binds
 * policy, seed, profile, content and size to the instance). They stay as defence in depth.
 */
#include "state_host.h"

#include "ds_serial.h"
#include "ds_snapshot.h"

/* 263 lines of 1365 master clocks */
#define FRAME_LINES UINT64_C(263)
#define CORE_MAX_REGIONS DS_REGION_COUNT

static uint8_t *baseline; /* the state after the five scripted frames */
static uint8_t *candidate;
static uint8_t *after;
static size_t state_size;
static struct ds_instance *pristine; /* the instance and adapter as they were when baseline was taken */
static struct ds_state_adapter pristine_adapter;
static unsigned cases;
static unsigned failures;
static const char *omit = "";

static void harness_stop(const char *what)
{
    fprintf(stderr, "HARNESS_ERROR state_fields: %s\n", what);
    exit(2);
}

static struct ds_instance *instance_copy(void)
{
    size_t align = ds_instance_align();
    struct ds_instance *copy = aligned_alloc(align, ((ds_instance_size() + align - 1u) / align) * align);

    if (copy == NULL) {
        harness_stop("out of memory");
    }
    memcpy(copy, ds_live_instance(), ds_instance_size());
    return copy;
}

/* put the running machine back by copy, not by the load under test, so a wrongly accepted case cannot spoil the next one */
static void reset_live(void)
{
    memcpy(ds_live_instance(), pristine, ds_instance_size());
    memcpy(g.carry, pristine_adapter.carry, sizeof g.carry);
    g.carry_len = pristine_adapter.carry_len;
    g.frame_index = pristine_adapter.frame_index;
    g.machine_time = pristine_adapter.machine_time;
    g.last_mask = pristine_adapter.last_mask;
    g.have_last_mask = pristine_adapter.have_last_mask;
    g.dc_l = pristine_adapter.dc_l;
    g.dc_r = pristine_adapter.dc_r;
}

static void case_fail(const char *name, const char *got, const char *want)
{
    printf("STATE_FIELDS_CASE_FAIL case=%s got=%s want=%s\n", name, got, want);
    failures++;
}

/* the player texts, written again here so that a changed or swapped text in the adapter is seen. The format case is not keyed by
 * reason alone: its two envelope directions have distinct texts, so they are judged separately below. */
#define FORMAT_OLDER_TEXT "DuoSpool: state not loaded: saved by an older DuoSpool version. Nothing changed. Start a new slot."
#define FORMAT_NEWER_TEXT "DuoSpool: state not loaded: saved by a newer DuoSpool version. Nothing changed. Update DuoSpool to load it."
static const struct {
    const char *reason;
    const char *text;
} messages[] = {
    {"not_ready", "DuoSpool: state not loaded. It cannot be loaded right now. Nothing changed."},
    {"not_state", "DuoSpool: state not loaded: not a DuoSpool state. Nothing changed."},
    {"length", "DuoSpool: state not loaded: the file is damaged or invalid. Nothing changed."},
    {"damaged", "DuoSpool: state not loaded: the file is damaged or invalid. Nothing changed."},
    {"emulator", "DuoSpool: state not loaded: made by an incompatible DuoSpool version. Nothing changed. Use the version that saved it."},
    {"profile", "DuoSpool: state not loaded: made with a different Console setting. Nothing changed. Set Console back and restart the content."},
    {"content", "DuoSpool: state not loaded: made with a different game. Nothing changed. Load that game first."},
    {"invalid", "DuoSpool: state not loaded: the file is damaged or invalid. Nothing changed."},
};
#define MESSAGE_COUNT (sizeof messages / sizeof messages[0])
static int message_seen[MESSAGE_COUNT];
static int format_seen[2]; /* [0] the older direction, [1] the newer one */

static void forget_messages(void)
{
    host_ext_messages = 0u;
    host_basic_messages = 0u;
    host_message_frames = 0u;
    host_message_text[0] = '\0';
    memset(&host_message, 0, sizeof host_message);
}

static void no_message(const char *name)
{
    if (host_ext_messages != 0u || host_basic_messages != 0u) {
        case_fail(name, "a message", "no message");
    }
}

/* one refused load asked for exactly one message, on the path this frontend offers, with the text of its reason. The format reason
 * carries a detail direction and two texts; every other reason is keyed by its reason alone. */
static void judge_message(const char *name, const char *want)
{
    const int basic = host_message_version == 0u || host_message_ext_refused;
    const char *expected_text = NULL;
    size_t i;

    if (strncmp(want + 7, "format", 6u) == 0 && want[13] == ' ') {
        const char *detail = strstr(want, " detail=");

        if (detail != NULL && strcmp(detail + 8, "older") == 0) {
            expected_text = FORMAT_OLDER_TEXT;
            format_seen[0] = 1;
        } else if (detail != NULL && strcmp(detail + 8, "newer") == 0) {
            expected_text = FORMAT_NEWER_TEXT;
            format_seen[1] = 1;
        } else {
            harness_stop("a format refusal without a direction");
        }
    } else {
        for (i = 0u; i < MESSAGE_COUNT; i++) {
            size_t len = strlen(messages[i].reason);

            if (strncmp(want + 7, messages[i].reason, len) == 0 && want[7u + len] == ' ') {
                expected_text = messages[i].text;
                message_seen[i] = 1;
                break;
            }
        }
        if (expected_text == NULL) {
            harness_stop("a refusal reason without an expected message");
        }
    }
    if (host_ext_messages + host_basic_messages == 0u) {
        case_fail(name, "no-message", want);
    } else if (host_ext_messages != (basic ? 0u : 1u) || host_basic_messages != (basic ? 1u : 0u) ||
               strcmp(host_message_text, expected_text) != 0 ||
               (basic ? host_message_frames != 240u
                      : host_message.duration != 4000u || host_message.priority != 2u || host_message.level != RETRO_LOG_WARN ||
                            host_message.target != RETRO_MESSAGE_TARGET_ALL ||
                            host_message.type != RETRO_MESSAGE_TYPE_NOTIFICATION || host_message.progress != -1)) {
        case_fail(name, "wrong-message", want);
    }
}

/* load len bytes of candidate onto the baseline machine and judge the exact outcome */
static void run_case(const char *name, size_t len, const char *want)
{
    char expected[128];

    cases++;
    reset_live();
    host_last_log[0] = '\0';
    forget_messages();
    if (retro_unserialize(candidate, len)) {
        no_message(name);
        if (strcmp(want, "ok") != 0) {
            case_fail(name, "accepted", want);
        } else if (!retro_serialize(after, state_size) || memcmp(after, candidate, state_size) != 0) {
            case_fail(name, "another state after the load", want);
        } else if (!host_frame(0)) {
            case_fail(name, "no frame after the load", want);
        }
        return;
    }
    (void)snprintf(expected, sizeof expected, "duospool: state load refused %s", want);
    if (strcmp(host_last_log, expected) != 0) {
        case_fail(name, host_last_log, want);
    } else if (!retro_serialize(after, state_size) || memcmp(after, baseline, state_size) != 0) {
        case_fail(name, "a refusal that changed the state", want);
    }
    judge_message(name, want);
}

static void put_le(uint8_t *p, unsigned width, uint64_t value)
{
    unsigned i;

    for (i = 0u; i < width; i++) {
        p[i] = (uint8_t)(value >> (8u * i));
    }
}

/* ---- (1) the envelope ---- */

struct range {
    const char *name;
    size_t off;
    size_t width;
    int covered;
};

#define HEADER_RANGE(n, o, w) {#n, (o), (w), 0},
#define CARRY_RANGE(n, o, w) {#n, DS_STATE_OFF_CARRY + (o), (w), 0},
#define FILTER_RANGE(n, o, w) {#n, DS_STATE_OFF_FILTER + (o), (w), 0},
static struct range ranges[] = {DS_STATE_HEADER_FIELDS(HEADER_RANGE) DS_STATE_CARRY_FIELDS(CARRY_RANGE)
                                    DS_STATE_FILTER_FIELDS(FILTER_RANGE)};
#define RANGE_COUNT (sizeof ranges / sizeof ranges[0])

static void cover(void)
{
    size_t i;

    for (i = 0u; i < RANGE_COUNT; i++) {
        if (memcmp(candidate + ranges[i].off, baseline + ranges[i].off, ranges[i].width) != 0) {
            ranges[i].covered = 1;
        }
    }
}

/* an envelope case is baseline with up to one edit of width bytes at off, resealed */
static void envelope_case(const char *name, size_t off, unsigned width, uint64_t value, const char *want)
{
    memcpy(candidate, baseline, state_size);
    put_le(candidate + off, width, value);
    cover();
    host_reseal(candidate, state_size);
    run_case(name, state_size, want);
}

static void flip_case(const char *name, size_t off, const char *want)
{
    envelope_case(name, off, 1u, (uint64_t)(baseline[off] ^ 0x01u), want);
}

/* the longest record the adapter can hold, on display line k; it must load, run a frame and be presentable */
static void max_carry_case(const char *name, uint32_t k)
{
    uint8_t *carry = candidate + DS_STATE_OFF_CARRY;
    size_t i;

    memcpy(candidate, baseline, state_size);
    memset(carry, 0, DS_STATE_CARRY_BYTES);
    put_le(candidate + DS_STATE_OFF_CARRY_LEN, 4u, DS_STATE_CARRY_BYTES);
    put_le(carry + 8u, 4u, pristine_adapter.frame_index);
    put_le(carry + 16u, 2u, DS_STATE_CARRY_BYTES);
    put_le(carry + 24u, 2u, 682u);
    put_le(carry + 28u, 2u, k);
    carry[35] = 1u;
    for (i = DS_LIBRETRO_VIDEO_HEADER; i < DS_STATE_CARRY_BYTES; i += 2u) {
        put_le(carry + i, 2u, 0x1FFu); /* white */
    }
    cover();
    host_reseal(candidate, state_size);
    run_case(name, state_size, "ok");
    /* the guest paints every row in the same frame, so the carried row is read from the adapter's own presentation of the record */
    reset_live();
    if (!retro_unserialize(candidate, state_size) || g.carry_len != DS_STATE_CARRY_BYTES) {
        case_fail(name, "the carried record was not restored", "ok");
        return;
    }
    memset(g.frame, 0, sizeof g.frame);
    ds_present_record(g.carry, g.carry_len);
    for (i = 0u; i < DS_LIBRETRO_WIDTH; i++) {
        if (g.frame[(size_t)k * DS_LIBRETRO_WIDTH + i] != 0x00FFFFFFu) {
            case_fail(name, "the carried record was not presented", "ok");
            break;
        }
    }
}

static void envelope_cases(void)
{
    const size_t carry = DS_STATE_OFF_CARRY;
    size_t next = 0u;
    size_t i;

    /* each list tiles its area: header from 0 to the header size, then the carry */
    for (i = 0u; i < RANGE_COUNT; i++) {
        if (ranges[i].off != next) {
            printf("STATE_RANGE_GAP range=%s offset=%zu expected=%zu\n", ranges[i].name, ranges[i].off, next);
            failures++;
        }
        next = ranges[i].off + ranges[i].width;
    }
    if (next != DS_STATE_OFF_CORE) {
        printf("STATE_RANGE_GAP range=end offset=%zu expected=%u\n", next, DS_STATE_OFF_CORE);
        failures++;
    }

    flip_case("magic", DS_STATE_OFF_MAGIC, "reason=not_state detail=-");
    envelope_case("envelope", DS_STATE_OFF_ENVELOPE, 4u, DS_STATE_ENVELOPE_VERSION + 1u, "reason=format detail=newer");
    envelope_case("envelope-older", DS_STATE_OFF_ENVELOPE, 4u, DS_STATE_ENVELOPE_VERSION - 1u, "reason=format detail=older");
    envelope_case("serial", DS_STATE_OFF_SERIAL, 4u, DS_SERIAL_VERSION + 1u, "reason=emulator detail=serial");
    envelope_case("epoch", DS_STATE_OFF_EPOCH, 4u, DS_BEHAVIOUR_EPOCH + 1u, "reason=emulator detail=epoch");
    envelope_case("total", DS_STATE_OFF_TOTAL, 4u, state_size + 1u, "reason=length detail=-");
    flip_case("profile", DS_STATE_OFF_PROFILE, "reason=profile detail=-");
    flip_case("content", DS_STATE_OFF_CONTENT, "reason=content detail=-");
    envelope_case("carry_len-0", DS_STATE_OFF_CARRY_LEN, 4u, 0u, "reason=invalid detail=carry_len");
    envelope_case("carry_len-63", DS_STATE_OFF_CARRY_LEN, 4u, 63u, "reason=invalid detail=carry_len");
    envelope_case("carry_len-65", DS_STATE_OFF_CARRY_LEN, 4u, 65u, "reason=invalid detail=carry_record");
    envelope_case("carry_len-2793", DS_STATE_OFF_CARRY_LEN, 4u, 2793u, "reason=invalid detail=carry_len");
    envelope_case("reserved", DS_STATE_OFF_RESERVED, 4u, 1u, "reason=invalid detail=reserved");

    envelope_case("rec_version", carry + 35u, 1u, 2u, "reason=invalid detail=carry_record");
    envelope_case("rec_active_w", carry + 24u, 2u, 683u, "reason=invalid detail=carry_record");
    envelope_case("rec_bytes", carry + 16u, 2u, pristine_adapter.carry_len + 8u, "reason=invalid detail=carry_record");
    flip_case("rec_frame", carry + 8u, "reason=invalid detail=carry_record");
    envelope_case("rec_line", carry + 12u, 2u, 1u, "reason=invalid detail=carry_record");
    envelope_case("rec_reserved", carry + 56u, 8u, 1u, "reason=invalid detail=carry_record");
    flip_case("carry_padding", carry + pristine_adapter.carry_len, "reason=invalid detail=carry_padding");
    /* the filter region: every byte is a value the load serializes back unchanged and the next frame continues from */
    flip_case("dc_l_acc", DS_STATE_OFF_FILTER + 0u, "ok");
    flip_case("dc_l_prev", DS_STATE_OFF_FILTER + 4u, "ok");
    flip_case("dc_r_acc", DS_STATE_OFF_FILTER + 6u, "ok");
    flip_case("dc_r_prev", DS_STATE_OFF_FILTER + 10u, "ok");
    /* the record bytes nothing reads: any value loads and a frame runs */
    flip_case("rec_other_0", carry + 0u, "ok");
    flip_case("rec_other_14", carry + 14u, "ok");
    flip_case("rec_other_18", carry + 18u, "ok");
    flip_case("rec_other_26", carry + 26u, "ok");
    flip_case("rec_active_k", carry + 28u, "ok");
    flip_case("rec_other_30", carry + 30u, "ok");
    flip_case("rec_other_36", carry + 36u, "ok");
    max_carry_case("carry_max-last-line", DS_LIBRETRO_HEIGHT - 1u);
    max_carry_case("carry_max-first-line", 0u);

    /* the hash itself, not resealed */
    memcpy(candidate, baseline, state_size);
    candidate[state_size - 1u] ^= 0x01u;
    run_case("hash", state_size, "reason=damaged detail=-");

    for (i = 0u; i < RANGE_COUNT; i++) {
        if (!ranges[i].covered) {
            printf("STATE_RANGE_UNCOVERED range=%s\n", ranges[i].name);
            failures++;
        }
    }
}

/* ---- (2) the instance members and (3) the snapshot regions ---- */

/* ADAPTER: the core accepts the stream (proved first) and the adapter refuses it. CORE: ds_restore refuses it. ANY: every value
 * is valid state. ABSENT: the member is not in the stream. */
enum disposition { ADAPTER, CORE, ANY, ABSENT };
enum edit_op { NO_EDIT = 0, SET, XOR, FROM_TIME /* the baseline machine time plus value */ };

struct edit {
    size_t off;
    unsigned width;
    enum edit_op op;
    uint64_t value;
};

struct member_case {
    const char *name;
    enum disposition disposition;
    const char *want;
    struct edit edit[3];
};

#define AT(m, op, v) {offsetof(struct ds_instance, m), (unsigned)sizeof(((struct ds_instance *)0)->m), op, (uint64_t)(v)}
#define STIM "reason=invalid detail=irq_stim"
#define MODEL "reason=invalid detail=model"
#define FIELD "reason=invalid detail=snapshot.field"
#define PROFILE "reason=invalid detail=snapshot.profile"
#define CONTENT "reason=invalid detail=snapshot.content"
#define RESERVED "reason=invalid detail=snapshot.reserved"

static const struct member_case member_cases[] = {
    /* one frame later with nothing else moved: the next video event is behind the clock */
    {"machine_time", CORE, FIELD, {AT(machine_time, FROM_TIME, DS_LIBRETRO_FRAME_MCLK)}},
    {"profile", CORE, PROFILE, {AT(profile.field[0].value[0], XOR, 1)}},
    {"content_id", CORE, CONTENT, {AT(content_id[0], XOR, 1)}},
    {"mapper", ABSENT, "ok", {AT(mapper[0], XOR, 1)}},
    {"size_class", CORE, CONTENT, {AT(size_class, XOR, 1)}},
    {"byte_order", ABSENT, "ok", {AT(byte_order, XOR, 3)}},
    {"header", ABSENT, "ok", {AT(header, XOR, 3)}},
    {"ram8k", ANY, "ok", {AT(ram8k[DS_RAM8K_BYTES - 1u], XOR, 0x5A)}},
    {"mpr", ANY, "ok", {AT(mpr[2], XOR, 1)}},
    {"powerup_policy", CORE, PROFILE, {AT(powerup_policy, SET, 2)}},
    {"has_seed", CORE, FIELD, {AT(has_seed, SET, 1)}},
    {"powerup_seed", CORE, FIELD, {AT(powerup_seed, SET, 1)}},
    /* a stimulus slot is in use only when its line is 1 or 2 */
    {"irq_stim_at", ADAPTER, STIM, {AT(irq_stim_at[0], SET, 5), AT(irq_stim_line[0], SET, 1)}},
    {"irq_stim_line", ADAPTER, STIM, {AT(irq_stim_line[0], SET, 1)}},
    {"irq_stim_level", ADAPTER, STIM, {AT(irq_stim_level[0], SET, 1), AT(irq_stim_line[0], SET, 1)}},
    {"input_ev", ADAPTER, "reason=invalid detail=input_queue",
     {AT(input_ev[0].at, FROM_TIME, 1000), AT(input_ev[0].port, SET, 1), AT(input_count, SET, 1)}},
    {"input_count", CORE, FIELD, {AT(input_count, SET, 1)}},
    {"input_reserved", CORE, RESERVED, {AT(input_reserved, SET, 1)}},
    /* the adapter's last mask is derived from this level */
    {"input_held", ANY, "ok", {AT(input_held[0], XOR, 3)}},
    {"input_held_reserved", CORE, RESERVED, {AT(input_held_reserved[0], SET, 1)}},
    {"timer_origin", CORE, FIELD, {AT(timer_origin, FROM_TIME, 1)}},
    {"timer_counter", CORE, FIELD, {AT(timer_counter, SET, 128)}},
    {"timer_reload", CORE, FIELD, {AT(timer_reload, SET, 128)}},
    {"timer_enabled", CORE, FIELD, {AT(timer_enabled, SET, 2)}},
    {"irq_disable", CORE, FIELD, {AT(irq_disable, SET, 8)}},
    {"tiq_latch", CORE, FIELD, {AT(tiq_latch, SET, 2)}},
    {"irq_i_sample", ADAPTER, MODEL, {AT(irq_i_sample, SET, 1)}},
    {"pc", ANY, "ok", {AT(pc, XOR, 1)}},
    {"a", ANY, "ok", {AT(a, XOR, 1)}},
    {"x", ANY, "ok", {AT(x, XOR, 1)}},
    {"y", ANY, "ok", {AT(y, XOR, 1)}},
    {"s", ANY, "ok", {AT(s, XOR, 1)}},
    {"p", CORE, RESERVED, {AT(p, XOR, 0x10)}},
    {"speed", CORE, FIELD, {AT(speed, SET, 2)}},
    {"io_buffer", ANY, "ok", {AT(io_buffer, XOR, 1)}},
    {"mpr_latch", ANY, "ok", {AT(mpr_latch, XOR, 1)}},
    {"tma_zero", ADAPTER, MODEL, {AT(tma_zero, SET, 1)}},
    {"blk_active", CORE, FIELD, {AT(blk_active, SET, 2)}},
    {"blk_opcode", CORE, FIELD, {AT(blk_opcode, SET, 1)}},
    {"blk_toggle", CORE, FIELD, {AT(blk_toggle, SET, 1)}},
    {"blk_remaining", CORE, FIELD, {AT(blk_remaining, SET, 65537)}},
    {"blk_src", CORE, FIELD, {AT(blk_active, SET, 0), AT(blk_src, SET, 1)}},
    {"blk_dst", CORE, FIELD, {AT(blk_active, SET, 0), AT(blk_dst, SET, 1)}},
    {"o_latch", ANY, "ok", {AT(o_latch, XOR, 1)}},
    {"slot_type", CORE, FIELD, {AT(slot_type[1], SET, 1)}},
    {"rom", ABSENT, "ok", {AT(rom[0], XOR, 1)}},
    {"tail_pad", ABSENT, "ok", {AT(tail_pad[0], XOR, 1)}},
    {"vdc_reg", CORE, FIELD, {AT(vdc_reg[3], SET, 1)}},
    {"vdc_rdbuf", ANY, "ok", {AT(vdc_rdbuf, XOR, 1)}},
    {"vdc_ar", CORE, FIELD, {AT(vdc_ar, SET, 32)}},
    {"vdc_status", CORE, FIELD, {AT(vdc_status, SET, 0x40)}},
    {"vdc_wlatch", ANY, "ok", {AT(vdc_wlatch, XOR, 1)}},
    {"stage", CORE, FIELD, {AT(stage, SET, 3)}},
    {"v_state", CORE, FIELD, {AT(v_state, SET, 4)}},
    {"burst", CORE, FIELD, {AT(burst, SET, 2)}},
    {"line_idx", CORE, FIELD, {AT(line_idx, XOR, UINT64_C(1) << 40)}},
    {"v_togo", CORE, FIELD, {AT(v_togo, SET, 513)}},
    {"display_k", CORE, FIELD, {AT(display_k, SET, 512)}},
    {"rcr_counter", CORE, FIELD, {AT(rcr_counter, SET, 0x8000)}},
    /* 262 is a legal length, but not the one this profile binds */
    {"frame_lines", CORE, PROFILE, {AT(frame_lines, SET, 262)}},
    {"bg_y", CORE, FIELD, {AT(bg_y, SET, 512)}},
    {"mwr_active", CORE, FIELD, {AT(mwr_active, SET, 0x100)}},
    {"vd_off", CORE, FIELD, {AT(vd_off, SET, 1365)}},
    {"rcr_off", CORE, FIELD, {AT(rcr_off, SET, 1365)}},
    {"line_dirty", CORE, FIELD, {AT(line_dirty, SET, 0x40)}},
    {"sprite_pend", CORE, FIELD, {AT(sprite_pend, SET, 4)}},
    {"lat_div", CORE, FIELD, {AT(lat_div, SET, 5)}},
    {"vd_pending", CORE, FIELD, {AT(vd_pending, SET, 2)}},
    {"vd_irq_phase", ADAPTER, MODEL, {AT(vd_irq_phase, SET, 1)}},
    {"rcr_origin", ADAPTER, MODEL, {AT(rcr_origin, SET, 1)}},
    {"satb_pending", CORE, FIELD, {AT(satb_pending, SET, 2)}},
    {"satb_done_valid", CORE, FIELD, {AT(satb_done_valid, SET, 2)}},
    {"satb_done_at", CORE, FIELD, {AT(satb_done_valid, SET, 1), AT(satb_done_at, SET, 1)}},
    {"dma_start", CORE, FIELD, {AT(dma_state, SET, 1), AT(dma_word_mclk, SET, 8), AT(dma_start, FROM_TIME, 1)}},
    {"dma_done", CORE, FIELD, {AT(dma_done, SET, 1)}},
    {"dma_word_mclk", CORE, FIELD, {AT(dma_state, SET, 1), AT(dma_word_mclk, SET, 5), AT(dma_start, SET, 0)}},
    {"dma_state", CORE, FIELD, {AT(dma_state, SET, 3)}},
    {"vce_cr", ANY, "ok", {AT(vce_cr, XOR, 0x80)}},
    {"vce_cta", CORE, FIELD, {AT(vce_cta, SET, 0x200)}},
    {"vce_pal", CORE, FIELD, {AT(vce_pal[1], SET, 2)}},
    {"vdc_vram", ANY, "ok", {AT(vdc_vram[0], XOR, 1)}},
    {"vdc_satb", ANY, "ok", {AT(vdc_satb[0], XOR, 1)}},
    {"vid_pad", ABSENT, "ok", {AT(vid_pad[0], XOR, 1)}},
    {"psg_freq", CORE, FIELD, {AT(psg_freq[0], SET, 0x1000)}},
    {"psg_select", CORE, FIELD, {AT(psg_select, SET, 8)}},
    {"psg_main_bal", ANY, "ok", {AT(psg_main_bal, XOR, 1)}},
    {"psg_lfo_freq", ANY, "ok", {AT(psg_lfo_freq, XOR, 1)}},
    {"psg_lfo_ctl", CORE, FIELD, {AT(psg_lfo_ctl, SET, 0x04)}},
    {"psg_ctl", CORE, FIELD, {AT(psg_ctl[0], XOR, 0x20)}},
    {"psg_bal", ANY, "ok", {AT(psg_bal[0], XOR, 1)}},
    {"psg_widx", CORE, FIELD, {AT(psg_widx[0], SET, 32)}},
    {"psg_dda", CORE, FIELD, {AT(psg_dda[0], SET, 32)}},
    {"psg_noise", CORE, FIELD, {AT(psg_noise[0], XOR, 0x20)}},
    {"psg_pad", ABSENT, "ok", {AT(psg_pad[0], XOR, 1)}},
    {"psg_wave", CORE, FIELD, {AT(psg_wave[0], SET, 32)}},
    /* above every channel period, and not 0 for a frozen channel */
    {"psg_rem", CORE, FIELD, {AT(psg_rem[0], SET, UINT32_MAX)}},
    {"psg_nrem", CORE, FIELD, {AT(psg_nrem[0], SET, 0)}},
    {"psg_lfsr", CORE, FIELD, {AT(psg_lfsr[0], SET, 0)}},
};
#define MEMBER_CASES (sizeof member_cases / sizeof member_cases[0])

#define MEMBER_NAME(m) #m,
static const char *const members[] = {DS_INSTANCE_TILING(MEMBER_NAME)};
#define MEMBERS (sizeof members / sizeof members[0])

static int region_changed[CORE_MAX_REGIONS];

static void apply(struct ds_instance *inst, const struct edit *e, uint64_t time)
{
    uint8_t *p = (uint8_t *)inst + e->off;
    uint8_t v8;
    uint16_t v16;
    uint32_t v32;
    uint64_t v64 = 0u;

    if (e->op == NO_EDIT) {
        return;
    }
    if (e->width == 1u) {
        memcpy(&v8, p, 1u);
        v64 = v8;
    } else if (e->width == 2u) {
        memcpy(&v16, p, 2u);
        v64 = v16;
    } else if (e->width == 4u) {
        memcpy(&v32, p, 4u);
        v64 = v32;
    } else if (e->width == 8u) {
        memcpy(&v64, p, 8u);
    } else {
        harness_stop("a member edit of an unsupported width");
    }
    v64 = e->op == XOR ? v64 ^ e->value : e->op == FROM_TIME ? time + e->value : e->value;
    v8 = (uint8_t)v64;
    v16 = (uint16_t)v64;
    v32 = (uint32_t)v64;
    if (e->width == 1u) {
        memcpy(p, &v8, 1u);
    } else if (e->width == 2u) {
        memcpy(p, &v16, 2u);
    } else if (e->width == 4u) {
        memcpy(p, &v32, 4u);
    } else {
        memcpy(p, &v64, 8u);
    }
}

/* the stream of inst over the core area of a copy of the baseline, not yet resealed */
static void splice(const struct ds_instance *inst)
{
    memcpy(candidate, baseline, state_size);
    if (ds_snapshot(inst, candidate + DS_STATE_OFF_CORE, ds_snapshot_size(), NULL) != (uint32_t)DS_SNAPREF_NONE) {
        harness_stop("ds_snapshot refused");
    }
}

/* the core takes this stream by itself, so a refusal of the file is the adapter's */
static int core_accepts(void)
{
    struct ds_instance *scratch = instance_copy();
    uint32_t status;

    memcpy(scratch, pristine, ds_instance_size());
    status = ds_restore(scratch, candidate + DS_STATE_OFF_CORE, ds_snapshot_size());
    free(scratch);
    return status == (uint32_t)DS_SNAPREF_NONE;
}

static void mark_regions(void)
{
    uint32_t prefix_len = 0u;
    size_t off;
    uint32_t i;

    (void)ds_stream_prefix(&prefix_len);
    off = DS_STATE_OFF_CORE + prefix_len + 4u;
    for (i = 0u; i < DS_REGION_COUNT; i++) {
        const char *tag = NULL;
        uint32_t len = 0u;

        if (ds_region_frame(i, &tag, &len) == 0u) {
            harness_stop("no region frame");
        }
        off += 8u;
        if (memcmp(candidate + off, baseline + off, len) != 0) {
            region_changed[i] = 1;
        }
        off += len;
    }
    if (off + DS_STATE_HASH_BYTES != state_size) {
        harness_stop("the region walk does not end at the hash");
    }
}

static void member_case_run(const struct member_case *c)
{
    struct ds_instance *inst;
    size_t i;
    int same;

    reset_live();
    inst = instance_copy();
    for (i = 0u; i < sizeof c->edit / sizeof c->edit[0]; i++) {
        apply(inst, &c->edit[i], pristine_adapter.machine_time);
    }
    splice(inst);
    free(inst);
    same = memcmp(candidate, baseline, state_size - DS_STATE_HASH_BYTES) == 0;
    if (c->disposition == ABSENT ? !same : same) {
        case_fail(c->name, same ? "an unchanged stream" : "a changed stream", c->disposition == ABSENT ? "absent" : c->want);
        return;
    }
    mark_regions();
    host_reseal(candidate, state_size);
    if (c->disposition == ADAPTER && !core_accepts()) {
        case_fail(c->name, "a stream the core refuses", c->want);
        return;
    }
    run_case(c->name, state_size, c->want);
}

static size_t member_cases_run(void)
{
    size_t covered = 0u;
    size_t i;
    size_t j;

    for (i = 0u; i < MEMBERS; i++) {
        for (j = 0u; j < MEMBER_CASES; j++) {
            if (strcmp(members[i], member_cases[j].name) == 0 && strcmp(members[i], omit) != 0) {
                break;
            }
        }
        if (j == MEMBER_CASES) {
            printf("STATE_FIELD_UNCOVERED member=%s\n", members[i]);
            failures++;
            continue;
        }
        covered++;
        member_case_run(&member_cases[j]);
    }
    for (j = 0u; j < MEMBER_CASES; j++) {
        for (i = 0u; i < MEMBERS && strcmp(members[i], member_cases[j].name) != 0; i++) {
        }
        if (i == MEMBERS) {
            printf("STATE_FIELD_STALE member=%s\n", member_cases[j].name);
            failures++;
        }
    }
    return covered;
}

/* ---- the adapter's time rule ---- */

/* the baseline machine moved frames whole frames ahead (the raster moves with it); rewrite_frame also renames the carried record */
static void time_case(const char *name, uint64_t frames, int rewrite_frame, const char *want)
{
    struct ds_instance *inst;

    reset_live();
    inst = instance_copy();
    inst->machine_time += frames * DS_LIBRETRO_FRAME_MCLK;
    inst->line_idx += frames * FRAME_LINES;
    splice(inst);
    free(inst);
    if (rewrite_frame) {
        put_le(candidate + DS_STATE_OFF_CARRY + 8u, 4u, pristine_adapter.frame_index + frames);
    }
    host_reseal(candidate, state_size);
    if (!core_accepts()) {
        case_fail(name, "a stream the core refuses", want);
        return;
    }
    run_case(name, state_size, want);
}

static void time_cases(void)
{
    const uint64_t t = pristine_adapter.machine_time;
    const uint64_t frame = DS_LIBRETRO_FRAME_MCLK;
    const uint64_t limit = UINT64_C(1) << 62;
    struct ds_instance *inst;
    uint64_t frames;

    /* a machine that has not run: t = 0 */
    reset_live();
    if (!ds_boot_machine()) {
        harness_stop("the second boot was refused");
    }
    inst = instance_copy();
    splice(inst);
    free(inst);
    host_reseal(candidate, state_size);
    if (((const struct ds_instance *)(const void *)g.machine)->machine_time != 0u || !core_accepts()) {
        case_fail("time-boot", "a fresh stream the core refuses", "reason=invalid detail=time");
    } else {
        run_case("time-boot", state_size, "reason=invalid detail=time");
    }

    /* mid-frame: the residue is past the longest step */
    reset_live();
    inst = instance_copy();
    inst->machine_time += ds_max_step_mclk();
    splice(inst);
    free(inst);
    host_reseal(candidate, state_size);
    if ((t + ds_max_step_mclk() - 1u) % frame < ds_max_step_mclk() || !core_accepts()) {
        case_fail("time-residue", "a precondition that does not hold", "reason=invalid detail=time");
    } else {
        run_case("time-residue", state_size, "reason=invalid detail=time");
    }

    /* the first even frame count at or above the limit: the sound tick grid refuses an odd one */
    frames = (limit - t + frame - 1u) / frame;
    frames += frames & 1u;
    if (t + frames * frame < limit || t + (frames - 2u) * frame >= limit) {
        case_fail("time-limit", "a precondition that does not hold", "reason=invalid detail=time");
    } else {
        time_case("time-limit", frames, 1, "reason=invalid detail=time");
    }
    time_case("time-stale-carry", 2u, 0, "reason=invalid detail=carry_record");
    /* far in the future but inside the limit */
    time_case("time-far", UINT64_C(1) << 40, 1, "ok");
}

/* ---- save refusals ---- */

/* the adapter members were set by the caller to a combination a load would refuse */
static void save_case(const char *name, const char *detail)
{
    char expected[128];
    size_t i;

    cases++;
    memset(after, 0xA5, state_size);
    host_last_log[0] = '\0';
    forget_messages();
    if (retro_serialize(after, state_size)) {
        case_fail(name, "saved", detail);
    } else {
        (void)snprintf(expected, sizeof expected, "duospool: state save refused reason=invalid detail=%s", detail);
        if (strcmp(host_last_log, expected) != 0) {
            case_fail(name, host_last_log, detail);
        }
        for (i = 0u; i < state_size; i++) {
            if (after[i] != 0xA5u) {
                case_fail(name, "a written buffer", detail);
                break;
            }
        }
    }
    no_message(name);
    reset_live();
}

/* ---- what the player is told ---- */

static void magic_case(const char *name)
{
    memcpy(candidate, baseline, state_size);
    candidate[DS_STATE_OFF_MAGIC] ^= 0x01u;
    host_reseal(candidate, state_size);
    run_case(name, state_size, "reason=not_state detail=-");
}

static void message_cases(void)
{
    size_t i;

    memcpy(candidate, baseline, state_size);
    run_case("message-short", state_size - 1u, "reason=length detail=-");
    candidate[DS_STATE_OFF_CORE] ^= 0x01u;
    run_case("message-unsealed", state_size, "reason=damaged detail=-");

    cases++;
    reset_live();
    host_last_log[0] = '\0';
    forget_messages();
    if (retro_unserialize(NULL, state_size)) {
        case_fail("message-null", "accepted", "reason=not_ready detail=-");
    } else {
        judge_message("message-null", "reason=not_ready detail=-");
    }

    /* a frontend without the extended interface, then one that offers it and refuses the call */
    host_message_version = 0u;
    magic_case("message-basic");
    host_message_version = 1u;
    host_message_ext_refused = 1;
    magic_case("message-ext-refused");
    host_message_ext_refused = 0;

    for (i = 0u; i < MESSAGE_COUNT; i++) {
        if (!message_seen[i]) {
            printf("STATE_MESSAGE_UNCOVERED reason=%s\n", messages[i].reason);
            failures++;
        }
    }
    /* the two format directions have distinct texts, so each must be seen */
    if (!format_seen[0]) {
        printf("STATE_MESSAGE_UNCOVERED reason=format detail=older\n");
        failures++;
    }
    if (!format_seen[1]) {
        printf("STATE_MESSAGE_UNCOVERED reason=format detail=newer\n");
        failures++;
    }

    /* last: RetroArch calls retro_set_environment again with every query refused; the log and the message must survive it */
    host_ignored = 1;
    retro_set_environment(host_environment);
    host_ignored = 0;
    magic_case("second-set-environment");
}

static void save_cases(void)
{
    reset_live();
    /* a run without usable video: the machine and the frame count move on, the old carry stays */
    if (!host_frame(0)) {
        harness_stop("no frame for the stale carry case");
    }
    memcpy(g.carry, pristine_adapter.carry, sizeof g.carry);
    g.carry_len = pristine_adapter.carry_len;
    save_case("save-stale-carry", "carry_record");
    g.carry_len = 0u;
    save_case("save-no-carry", "carry_len");
    g.machine_time += 1u;
    save_case("save-time", "adapter");
    g.frame_index += 1u;
    save_case("save-frame", "adapter");
    g.last_mask ^= 2u;
    g.have_last_mask = 1;
    save_case("save-mask", "adapter");
}

int main(int argc, char **argv)
{
    static uint32_t control_video[HOST_PIXELS];
    static int16_t control_audio[2u * DS_LIBRETRO_PCM_FRAMES];
    size_t control_frames;
    uint64_t control_time;
    uint8_t *rom;
    size_t rom_size = 0u;
    size_t covered;
    unsigned regions = 0u;
    uint32_t i;

    if (argc == 4 && strcmp(argv[2], "--omit") == 0) {
        omit = argv[3];
    } else if (argc != 2) {
        fprintf(stderr, "usage: %s consumer-io.pce [--omit MEMBER]\n", argv[0]);
        return 2;
    }
    rom = host_read_file(argv[1], &rom_size);
    if (rom == NULL || !host_boot(rom, rom_size, DS_CONSOLE_LABEL_TG16) || !host_warm_up()) {
        harness_stop("could not boot and run the ROM");
    }
    state_size = ds_state_size();
    if (state_size != (size_t)DS_STATE_HEADER_BYTES + DS_STATE_CARRY_BYTES + DS_STATE_FILTER_BYTES + ds_snapshot_size() + DS_STATE_HASH_BYTES ||
        state_size != retro_serialize_size()) {
        harness_stop("the state size is not header, carry, filter, snapshot and hash");
    }
    baseline = malloc(state_size);
    candidate = malloc(state_size);
    after = malloc(state_size);
    if (baseline == NULL || candidate == NULL || after == NULL || !retro_serialize(baseline, state_size)) {
        harness_stop("could not take the baseline state");
    }
    pristine = instance_copy();
    ds_live_adapter(&pristine_adapter);
    if (pristine->blk_active != 0u) {
        harness_stop("the block transfer cases need an idle baseline");
    }

    /* the unmutated reseal is accepted and continues as the saver did, so no case below fails merely because of the hash */
    if (!host_frame(0)) {
        harness_stop("no control frame");
    }
    memcpy(control_video, host_video, sizeof control_video);
    memcpy(control_audio, host_audio, sizeof control_audio);
    control_frames = host_audio_frames;
    control_time = g.machine_time;
    memcpy(candidate, baseline, state_size);
    host_reseal(candidate, state_size);
    run_case("reseal", state_size, "ok");
    if (g.machine_time != control_time || host_audio_frames != control_frames ||
        memcmp(host_video, control_video, sizeof control_video) != 0 ||
        memcmp(host_audio, control_audio, control_frames * 2u * sizeof control_audio[0]) != 0) {
        case_fail("reseal", "a different continuation", "ok");
    }

    time_cases(); /* first, so that a disabled time rule reports its own cases */
    envelope_cases();
    covered = member_cases_run();
    for (i = 0u; i < DS_REGION_COUNT; i++) {
        if (region_changed[i]) {
            regions++;
        } else {
            const char *tag = NULL;
            uint32_t len = 0u;

            (void)ds_region_frame(i, &tag, &len);
            printf("STATE_REGION_UNCOVERED region=%s\n", tag);
            failures++;
        }
    }
    save_cases();
    message_cases();

    if (failures == 0u) {
        printf("STATE_FIELDS_PASS bytes=%zu cases=%u members=%zu regions=%u/%u ranges=%zu\n", state_size, cases, covered, regions,
               (unsigned)DS_REGION_COUNT, (size_t)RANGE_COUNT);
    } else {
        printf("STATE_FIELDS_FAIL failures=%u cases=%u\n", failures, cases);
    }
    retro_deinit();
    free(pristine);
    free(after);
    free(candidate);
    free(baseline);
    free(rom);
    return failures == 0u ? 0 : 1;
}
