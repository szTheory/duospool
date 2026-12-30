/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * fitcheck.c - the project-owned LibFuturo fit-check (phase 15; LF-01, LF-02, LF-03). It runs the adapter path (lf_create,
 * lf_get_profile, lf_get_capability, lf_load, lf_set_input, lf_advance) and an independent direct duospool_* path on the same owned
 * 262,144-byte consumer_io fixture, the same machine time and the same fixed 60-frame input schedule (30 neutral, 10 holding I, 20
 * released), converts each path's raw DSVR video to RGB24 and raw PCM to 48000 Hz interleaved S16 with its OWN copy of the documented
 * rules (the adapter converts per frame with a running phase; the direct path converts the whole native stream afterwards from
 * absolute output indices), and prints one typed marker per check. The two paths share no conversion helper on purpose, so a bug in the adapter cannot hide
 * behind a shared implementation. The media capability and operations and the unloaded snapshot calls are exercised so their
 * refusals are observed, never declared. Every result is E0 repeatability/integration evidence only, never an accuracy,
 * compatibility or adoption claim.
 *
 * usage: libfuturo_fitcheck --rom PATH [--frames 60] [--check-contract] [--continuation] [--continuation-quick]
 *        [--continuation-write DIR | --continuation-read DIR | --continuation-refuse DIR] [--check-state-refusals]
 *        [--check-capture-refusal failed-run|stale-carry] [--dump-pcm FILE] | --check-sizes ROM_A ROM_B | --check-resampler
 *   --check-contract  runs the boundary-refusal checks (profile struct_size, the lf_advance preflight including a wrapping
 *                     stride) instead of the 60-frame run
 *   --continuation    saves a session of each configuration at four points, restores every state into a fresh instance and into
 *                     instances that have counted more or fewer frames, and compares each frame by frame with a session that was
 *                     never saved, instead of the 60-frame run. The ROM must be the lf_resume fixture.
 *   --continuation-quick
 *                     the same for the default configuration only
 *   --continuation-write DIR
 *                     saves the states of --continuation as files in DIR and prints what the saved session did after each
 *   --continuation-read DIR
 *                     restores those files in this process and prints the same lines, to be compared byte for byte
 *   --continuation-refuse DIR
 *                     requires this build to refuse every one of those files, as a build with another identifier must
 *   --check-state-refusals
 *                     checks that a short, long, damaged, foreign or out-of-range state, or one with a wrong host block, is
 *                     refused and leaves the session in step with one that never saw it, that after a reload only a state of the
 *                     new load restores, and that a restore never lowers the session counter, instead of the 60-frame run
 *   --check-capture-refusal failed-run|stale-carry
 *                     for a build with that fault injected into the adapter: requires the capture after the spoiled frame to be
 *                     refused and to write nothing. A build without the fault accepts the capture and fails.
 *   --dump-pcm FILE   advances 60 frames with no input and writes the adapter's raw s16 stereo to FILE, instead of the 60-frame run
 *   --check-sizes     runs two independent create/load/advance/destroy sequences per image and compares their frame and audio digests
 *   --check-resampler checks the adapter's rate converter alone on synthetic input (counts, a constant, tones and a control)
 * exit : 0 pass | 1 a check failed | 2 usage or a missing artifact
 */
#include "libfuturo.h"
#include "ds_libfuturo_limits.h"
#include "ds_lf_resample.h" /* only --check-resampler uses it; the direct path below keeps its own copy of the rules */
#include "ds_core.h"
#include "ds_sha256.h"

#include <duospool/duospool.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* IN-04 (phase 14 analog): the adapter's cap and the core's structural limit must agree, so a core change cannot silently make the
 * adapter accept content the core refuses or refuse content it accepts. */
_Static_assert(DS_LIBFUTURO_MAX_CONTENT == DS_ROM_CAP, "the libfuturo content cap must equal the core DS_ROM_CAP");

#define LF_WIDTH 256u
#define LF_HEIGHT 240u
#define LF_STRIDE ((size_t)LF_WIDTH * 3u)
#define LF_EXTENT (LF_STRIDE * (size_t)LF_HEIGHT)
#define LF_FRAME_MCLK UINT64_C(358995)
#define LF_LINE_MCLK UINT64_C(1365)
#define LF_VIDEO_CAP (1024u * 1024u)
#define LF_CARRY_MAX 2792u
#define LF_VIDEO_HEADER 64u
#define LF_PCM_FRAMES 2048u
#define LF_PCM_BYTES ((size_t)LF_PCM_FRAMES * (size_t)DUOSPOOL_PCM_FRAME_BYTES)
#define LF_PCM_MAX_AMPLITUDE UINT64_C(6094848)
#define LF_AUDIO_CAP 4096u
#define LF_PROFILE_ID "duospool-pce-hucard-2btn-v1"
#define LF_SAMPLE_ROW 120u
#define LF_SAMPLE_COLUMN 0u
#define LF_SCHEDULE_FRAMES 60u
#define LF_SIZE_FRAMES 8u

/* the fixed 60-frame schedule, identical on both paths: frames 0-29 neutral, 30-39 holding I (bit 0), 40-59 released */
static const uint32_t lf_schedule[LF_SCHEDULE_FRAMES] = {
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0x01u, 0x01u, 0x01u, 0x01u, 0x01u, 0x01u, 0x01u, 0x01u, 0x01u, 0x01u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
};

/* The default console is TurboGrafx-16, so io_1000_d6_value binds 0; this fit check has no console option in this phase. */
static const duospool_binding lf_bindings[7] = {
    {"io_1000_d6_value", "0"}, {"io_1000_d7_value", "1"}, {"lines_per_frame", "263"}, {"psg_tick_divisor", "6"},
    {"content_byte_order", "pce"}, {"content_copier_header", "refuse"}, {"powerup_policy", "zero"},
};

/* ---- shared small helpers (not a conversion helper: only integer readers and hex) ---- */

static uint16_t lf_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}

static uint32_t lf_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) | ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

static uint64_t lf_u64(const uint8_t *p)
{
    return (uint64_t)lf_u32(p) | ((uint64_t)lf_u32(p + 4u) << 32u);
}

static void hex32(const uint8_t digest[32], char out[65])
{
    static const char digits[] = "0123456789abcdef";
    size_t i;

    for (i = 0u; i < 32u; i++) {
        out[2u * i] = digits[digest[i] >> 4u];
        out[2u * i + 1u] = digits[digest[i] & 0x0Fu];
    }
    out[64] = '\0';
}

static const char *lf_status_name(lf_status s)
{
    switch (s) {
    case LF_OK:
        return "ok";
    case LF_INVALID_ARGUMENT:
        return "invalid_argument";
    case LF_UNSUPPORTED:
        return "unsupported";
    case LF_LIMIT_EXCEEDED:
        return "limit_exceeded";
    case LF_BUFFER_TOO_SMALL:
        return "buffer_too_small";
    case LF_RESOURCE_EXHAUSTED:
        return "resource_exhausted";
    default:
        return "other";
    }
}

static int read_rom(const char *path, uint8_t **data, size_t *size)
{
    FILE *file;
    uint8_t *buffer;
    size_t got;

    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    buffer = (uint8_t *)malloc((size_t)DS_LIBFUTURO_MAX_CONTENT + 1u);
    if (buffer == NULL) {
        fclose(file);
        return 0;
    }
    got = fread(buffer, 1u, (size_t)DS_LIBFUTURO_MAX_CONTENT + 1u, file);
    if (ferror(file) != 0) {
        fclose(file);
        free(buffer);
        return 0;
    }
    fclose(file);
    if (got > (size_t)DS_LIBFUTURO_MAX_CONTENT) {
        free(buffer);
        return 0;
    }
    *data = buffer;
    *size = got;
    return 1;
}

/* ---- the direct path: an independent duospool_* run with its own conversion copies ---- */

struct lf_direct {
    void *mem;
    size_t mem_size;
    duospool_machine *machine;
    uint8_t *video_sink;
    uint8_t *pcm_sink;
    uint8_t frame[LF_EXTENT];
    int16_t pcm[2u * LF_PCM_FRAMES];
    uint8_t carry[LF_CARRY_MAX];
    size_t carry_len;
    uint64_t frame_index;
    uint64_t machine_time;
    uint32_t pcm_frames;
    uint32_t last_mask;
};

/* the 9-bit VCE colour GGGRRRBBB (green bits 8-6, red bits 5-3, blue bits 2-0), expanded by the integer rule
 * (v * 255 + 3) / 7 into 3 RGB bytes; the direct path's own copy */
static void lf_direct_rgb24(uint16_t colour, uint8_t out[3])
{
    uint32_t green = ((uint32_t)colour >> 6u) & 7u;
    uint32_t red = ((uint32_t)colour >> 3u) & 7u;
    uint32_t blue = (uint32_t)colour & 7u;

    out[0] = (uint8_t)((red * 255u + 3u) / 7u);
    out[1] = (uint8_t)((green * 255u + 3u) / 7u);
    out[2] = (uint8_t)((blue * 255u + 3u) / 7u);
}

/* the unipolar integer map (sample * 32767) / 6,094,848 into S16; the direct path's own copy */
static int16_t lf_direct_pcm_s16(uint32_t sample)
{
    return (int16_t)(((uint64_t)sample * 32767u) / LF_PCM_MAX_AMPLITUDE);
}

/* the direct path's own copy of the 48000 Hz conversion: the same ratio and 63 taps written again, applied to the whole native
 * stream at once. Output m falls at time (m + 1) * den; n is the first native frame at or after it, and the value is the linear
 * interpolation of the filtered values at n - 1 and n, with silence before the start. */
#define LF_DIRECT_OUT_STEP INT64_C(9216000000)
#define LF_DIRECT_OUT_DEN INT64_C(21477234870)
#define LF_DIRECT_TAPS 63

static const int16_t lf_direct_taps[LF_DIRECT_TAPS] = {
    -7, 22, 29, 1, -40, -44, 13, 80, 65, -50, -147, -81, 126, 241, 71, -258, -356, -9, 469, 481, -146,
    -793, -602, 473, 1323, 703, -1214, -2448, -770, 4026, 9372, 11708, 9372, 4026, -770, -2448, -1214, 703, 1323, 473, -602, -793,
    -146, 481, 469, -9, -356, -258, 71, 241, 126, -81, -147, -50, 65, 80, 13, -44, -40, 1, 29, 22, -7,
};

static int64_t lf_direct_filtered(const int16_t *native, unsigned channel, int64_t n)
{
    int64_t sum = 0;
    int j;

    for (j = 0; j < LF_DIRECT_TAPS; j++) {
        if (n - j >= 0) {
            sum += (int64_t)lf_direct_taps[j] * (int64_t)native[2 * (n - j) + (int64_t)channel];
        }
    }
    return sum / 32768;
}

static size_t lf_direct_output_frames(size_t native_frames)
{
    return (size_t)((uint64_t)native_frames * (uint64_t)LF_DIRECT_OUT_STEP / (uint64_t)LF_DIRECT_OUT_DEN);
}

/* out holds 2 * lf_direct_output_frames(native_frames) values */
static void lf_direct_resample(const int16_t *native, size_t native_frames, int16_t *out)
{
    size_t count = lf_direct_output_frames(native_frames);
    size_t m;

    for (m = 0u; m < count; m++) {
        int64_t at = ((int64_t)m + 1) * LF_DIRECT_OUT_DEN;
        int64_t n = (at + LF_DIRECT_OUT_STEP - 1) / LF_DIRECT_OUT_STEP - 1;
        int64_t phase = (n + 1) * LF_DIRECT_OUT_STEP - at;
        unsigned channel;

        for (channel = 0u; channel < 2u; channel++) {
            int64_t before = lf_direct_filtered(native, channel, n - 1);
            int64_t after = lf_direct_filtered(native, channel, n);
            int64_t value = before + (after - before) * (LF_DIRECT_OUT_STEP - phase) / LF_DIRECT_OUT_STEP;

            if (value > INT16_MAX) {
                value = INT16_MAX;
            } else if (value < INT16_MIN) {
                value = INT16_MIN;
            }
            out[2u * m + channel] = (int16_t)value;
        }
    }
}

/* validate one DSVR v1 record with the same rules as the adapter, but written here independently. The field offsets (frame at 8,
 * line at 12, size at 16, active_w at 24, active_k at 28, version at 35, reserved at 56) are duplicated from
 * hosts/libretro/libretro.c on purpose, so the two conversion copies stay independent. */
static int lf_direct_record_valid(const uint8_t *record, uint64_t remaining)
{
    uint32_t active_w;
    uint32_t record_bytes;
    uint64_t payload;

    if (remaining < (uint64_t)LF_VIDEO_HEADER || record[35] != 1u) {
        return 0;
    }
    active_w = (uint32_t)lf_u16(record + 24u);
    if (active_w > 682u) {
        return 0;
    }
    payload = (((uint64_t)4u * (uint64_t)active_w) + 7u) & ~(uint64_t)7u;
    record_bytes = (uint32_t)lf_u16(record + 16u);
    if ((uint64_t)record_bytes != (uint64_t)LF_VIDEO_HEADER + payload) {
        return 0;
    }
    if ((uint64_t)record_bytes > remaining) {
        return 0;
    }
    return lf_u64(record + 56u) == 0u;
}

static void lf_direct_present(struct lf_direct *d, const uint8_t *record, size_t length)
{
    uint32_t raw_w = (uint32_t)lf_u16(record + 24u);
    uint32_t active_k = (uint32_t)lf_u16(record + 28u);
    uint32_t draw_w = raw_w > LF_WIDTH ? LF_WIDTH : raw_w;
    const uint8_t *colours;
    uint32_t j;

    if (active_k == 0xFFFFu || active_k >= LF_HEIGHT) {
        return;
    }
    if ((size_t)LF_VIDEO_HEADER + (size_t)raw_w * 4u > length) {
        return;
    }
    colours = record + LF_VIDEO_HEADER + (size_t)raw_w * 2u;
    for (j = 0u; j < draw_w; j++) {
        uint8_t rgb[3];
        uint8_t *pixel = d->frame + (size_t)active_k * LF_STRIDE + (size_t)j * 3u;

        lf_direct_rgb24(lf_u16(colours + (size_t)j * 2u), rgb);
        pixel[0] = rgb[0];
        pixel[1] = rgb[1];
        pixel[2] = rgb[2];
    }
}

static int lf_direct_boot(struct lf_direct *d, const uint8_t *rom, size_t rom_size)
{
    duospool_boot_request request;
    duospool_boot_result result;
    size_t size = duospool_machine_size();
    size_t align = duospool_machine_align();
    size_t rounded;
    uint32_t status;

    if (size == 0u || align == 0u || (align & (align - 1u)) != 0u || size > SIZE_MAX - (align - 1u)) {
        return 0;
    }
    rounded = ((size + align - 1u) / align) * align;
    d->mem = aligned_alloc(align, rounded);
    if (d->mem == NULL) {
        return 0;
    }
    memset(d->mem, 0, rounded);
    d->mem_size = rounded;
    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.profile_id = "pce-hucard-2btn";
    request.profile_rev = 1u;
    request.binding_count = (uint32_t)(sizeof lf_bindings / sizeof lf_bindings[0]);
    request.bindings = lf_bindings;
    request.mapper = "plain";
    request.byte_order = DUOSPOOL_BYTE_ORDER_PCE;
    request.header = DUOSPOOL_HEADER_NONE;
    request.content = rom;
    request.length = rom_size;
    memset(&result, 0, sizeof result);
    status = duospool_boot(d->mem, d->mem_size, &request, &result);
    if (status != DUOSPOOL_OK || result.machine == NULL) {
        return 0;
    }
    d->machine = result.machine;
    return 1;
}

static int lf_direct_skip_boot_frame(struct lf_direct *d)
{
    duospool_run_request request;
    duospool_run_result result;
    duospool_sink sink;
    uint64_t offset;
    uint32_t status;

    memset(&sink, 0, sizeof sink);
    sink.struct_size = (uint32_t)sizeof sink;
    sink.kind = DUOSPOOL_SINK_VIDEO;
    sink.capacity = LF_VIDEO_CAP;
    sink.data = d->video_sink;
    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.until_mclk = LF_FRAME_MCLK + UINT64_C(1);
    request.sink_count = 1u;
    request.sinks = &sink;
    memset(&result, 0, sizeof result);
    status = duospool_run(d->machine, &request, &result);
    if (status != DUOSPOOL_OK || result.reason != DUOSPOOL_RUN_UNTIL || sink.lost != 0u || sink.bytes > (uint64_t)LF_VIDEO_CAP) {
        return 0;
    }
    d->machine_time = result.machine_time;
    d->carry_len = 0u;
    d->frame_index = 1u;
    offset = 0u;
    while (offset + (uint64_t)LF_VIDEO_HEADER <= sink.bytes) {
        const uint8_t *record = d->video_sink + (size_t)offset;
        uint32_t record_bytes;
        uint32_t frame_field;
        uint32_t line;

        if (!lf_direct_record_valid(record, sink.bytes - offset)) {
            return 0;
        }
        record_bytes = (uint32_t)lf_u16(record + 16u);
        frame_field = lf_u32(record + 8u);
        line = (uint32_t)lf_u16(record + 12u);
        if (frame_field == 1u && line == 0u && (size_t)record_bytes <= (size_t)LF_CARRY_MAX) {
            memcpy(d->carry, record, (size_t)record_bytes);
            d->carry_len = (size_t)record_bytes;
        }
        offset += (uint64_t)record_bytes;
    }
    return 1;
}

/* the direct path's input schedule: one event at the last returned machine time only when the mask changes, exactly like the adapter */
static int lf_direct_set_mask(struct lf_direct *d, uint32_t mask)
{
    duospool_input_event event;

    if (mask == d->last_mask) {
        return 1;
    }
    memset(&event, 0, sizeof event);
    event.at = d->machine_time;
    event.port = 1u;
    event.mask = mask;
    if (duospool_input_push(d->machine, &event, 1u) != DUOSPOOL_OK) {
        return 0;
    }
    d->last_mask = mask;
    return 1;
}

static int lf_direct_advance(struct lf_direct *d)
{
    duospool_run_request request;
    duospool_run_result result;
    duospool_sink sinks[2];
    uint64_t boundary;
    uint64_t offset;
    uint32_t status;
    uint32_t pcm_frames;
    uint32_t i;
    int video_ok;
    int pcm_ok;

    boundary = (d->frame_index + UINT64_C(1)) * LF_FRAME_MCLK;
    memset(sinks, 0, sizeof sinks);
    sinks[0].struct_size = (uint32_t)sizeof sinks[0];
    sinks[0].kind = DUOSPOOL_SINK_VIDEO;
    sinks[0].capacity = LF_VIDEO_CAP;
    sinks[0].data = d->video_sink;
    sinks[1].struct_size = (uint32_t)sizeof sinks[1];
    sinks[1].kind = DUOSPOOL_SINK_PCM;
    sinks[1].capacity = LF_PCM_FRAMES;
    sinks[1].data = d->pcm_sink;
    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.until_mclk = boundary + UINT64_C(1);
    request.sink_count = 2u;
    request.sinks = sinks;
    memset(&result, 0, sizeof result);
    status = duospool_run(d->machine, &request, &result);
    if (status != DUOSPOOL_OK || result.reason != DUOSPOOL_RUN_UNTIL) {
        return 0;
    }
    d->machine_time = result.machine_time;
    memset(d->frame, 0, sizeof d->frame);
    video_ok = sinks[0].lost == 0u && sinks[0].bytes <= (uint64_t)LF_VIDEO_CAP;
    pcm_frames = (uint32_t)sinks[1].count;
    pcm_ok = sinks[1].lost == 0u && sinks[1].bytes == (uint64_t)pcm_frames * (uint64_t)DUOSPOOL_PCM_FRAME_BYTES &&
             pcm_frames <= LF_PCM_FRAMES && sinks[1].seq == (uint64_t)pcm_frames + (uint64_t)sinks[1].lost;
    if (video_ok) {
        if (d->carry_len > 0u) {
            lf_direct_present(d, d->carry, d->carry_len);
            d->carry_len = 0u;
        }
        offset = 0u;
        while (offset + (uint64_t)LF_VIDEO_HEADER <= sinks[0].bytes) {
            const uint8_t *record = d->video_sink + (size_t)offset;
            uint32_t record_bytes;
            uint32_t frame_field;
            uint32_t line;

            if (!lf_direct_record_valid(record, sinks[0].bytes - offset)) {
                video_ok = 0;
                break;
            }
            record_bytes = (uint32_t)lf_u16(record + 16u);
            frame_field = lf_u32(record + 8u);
            line = (uint32_t)lf_u16(record + 12u);
            if (frame_field == (uint32_t)d->frame_index) {
                lf_direct_present(d, record, (size_t)record_bytes);
            } else if (frame_field == (uint32_t)(d->frame_index + UINT64_C(1)) && line == 0u && (size_t)record_bytes <= (size_t)LF_CARRY_MAX) {
                memcpy(d->carry, record, (size_t)record_bytes);
                d->carry_len = (size_t)record_bytes;
            }
            offset += (uint64_t)record_bytes;
        }
        if (!video_ok) {
            memset(d->frame, 0, sizeof d->frame);
        }
    }
    if (pcm_ok) {
        for (i = 0u; i < pcm_frames; i++) {
            const uint8_t *pcm = d->pcm_sink + (size_t)i * (size_t)DUOSPOOL_PCM_FRAME_BYTES;

            d->pcm[2u * i] = lf_direct_pcm_s16(lf_u32(pcm));
            d->pcm[2u * i + 1u] = lf_direct_pcm_s16(lf_u32(pcm + 4u));
        }
    } else {
        pcm_frames = 0u;
    }
    d->pcm_frames = pcm_frames;
    d->frame_index++;
    return 1;
}

static void lf_direct_release(struct lf_direct *d)
{
    free(d->mem);
    free(d->video_sink);
    free(d->pcm_sink);
    memset(d, 0, sizeof *d);
}

/* ---- fixture colour classification (the four-colour table from fixtures/manifest/consumer_io.toml) ---- */

/* Name an observed RGB24 pixel against the fixture's four 9-bit colours. The expansion is a third small copy of the documented
 * integer rule, used only to name a colour; it builds neither compared surface. */
static int lf_colour_code(const uint8_t pixel[3])
{
    static const uint16_t colours[4] = {0x0166u, 0x0038u, 0x0007u, 0x01C0u};
    unsigned i;

    for (i = 0u; i < 4u; i++) {
        uint32_t green = ((uint32_t)colours[i] >> 6u) & 7u;
        uint32_t red = ((uint32_t)colours[i] >> 3u) & 7u;
        uint32_t blue = (uint32_t)colours[i] & 7u;

        if (pixel[0] == (uint8_t)((red * 255u + 3u) / 7u) && pixel[1] == (uint8_t)((green * 255u + 3u) / 7u) &&
            pixel[2] == (uint8_t)((blue * 255u + 3u) / 7u)) {
            return (int)colours[i];
        }
    }
    return -1;
}

/* one capability query, requiring the exact status and supported pair the pinned contract shape demands */
static int lf_capability_pair(lf_capability capability, lf_status want_status, uint32_t want_supported, uint32_t *observed)
{
    uint32_t supported = 0xFFFFFFFFu;
    lf_status status = lf_get_capability(LF_PROFILE_ID, NULL, capability, &supported);

    *observed = supported;
    return status == want_status && supported == want_supported;
}

/* the snapshot capability of one named configuration */
static int lf_snapshot_supported(const char *configuration_id)
{
    uint32_t supported = 0u;

    return lf_get_capability(LF_PROFILE_ID, configuration_id, LF_CAP_SNAPSHOT, &supported) == LF_OK && supported == 1u;
}

/* ---- marker name maps ---- */

static const char *lf_input_sampling_name(lf_input_sampling s)
{
    return s == LF_INPUT_AT_ADVANCE_START ? "advance-start" : "other";
}

static const char *lf_video_format_name(lf_video_format f)
{
    return f == LF_VIDEO_RGB24 ? "rgb24" : "other";
}

static const char *lf_audio_name(lf_audio_encoding e, lf_audio_layout l)
{
    return (e == LF_AUDIO_S16_NATIVE && l == LF_AUDIO_INTERLEAVED) ? "s16-native-interleaved" : "other";
}

static const char *lf_time_unit_name(lf_time_unit u)
{
    return u == LF_TIME_FRAME ? "frame" : "other";
}

static const char *lf_stop_name(lf_stop_reason r)
{
    return r == LF_STOP_BUDGET_REACHED ? "budget-reached" : "other";
}

/* the contract-mode boundary checks (CR-01, IN-02, and the lf_advance preflight): every refusal must leave guest work untouched
 * and must never touch caller output. The huge-stride case is the regression control for the wrapped row-extent product: on a
 * 64-bit host a stride near 2^60 makes stride * height wrap to 0, so a capacity check alone would pass and the row writes would
 * run wild. A wrong struct_size is refused like every other input struct. A valid advance after all the refusals must be the
 * first one (cumulative_units == 1), proving the preflight never advanced the guest. */
static int lf_contract_checks(const uint8_t *rom, size_t rom_size)
{
    lf_instance *inst = NULL;
    lf_profile profile;
    lf_load_request load_request;
    lf_load_result load_result;
    lf_input input;
    lf_run_request run_request;
    lf_run_result run_result;
    uint8_t video_buf[LF_EXTENT];
    int16_t audio_buf[LF_AUDIO_CAP];
    size_t huge_stride = SIZE_MAX / (size_t)LF_HEIGHT + 1u;
    int code = 1;

    /* a caller-declared struct_size that is not this header's lf_profile is refused, not silently overwritten (IN-02) */
    memset(&profile, 0, sizeof profile);
    profile.struct_size = 0u;
    if (lf_get_profile(LF_PROFILE_ID, NULL, &profile) != LF_INVALID_ARGUMENT) {
        printf("LF_CONTRACT FAIL reason=profile_struct_size\n");
        return 1;
    }
    memset(&profile, 0, sizeof profile);
    profile.struct_size = sizeof profile;
    if (lf_get_profile(LF_PROFILE_ID, NULL, &profile) != LF_OK) {
        printf("LF_CONTRACT FAIL reason=profile\n");
        return 1;
    }
    if (lf_create(LF_PROFILE_ID, NULL, &inst) != LF_OK) {
        printf("LF_CONTRACT FAIL reason=create\n");
        return 1;
    }
    memset(&load_request, 0, sizeof load_request);
    load_request.struct_size = sizeof load_request;
    load_request.content_data = rom;
    load_request.content_size_bytes = rom_size;
    memset(&load_result, 0, sizeof load_result);
    if (lf_load(inst, &load_request, &load_result) != LF_OK) {
        printf("LF_CONTRACT FAIL reason=load\n");
        goto done;
    }
    memset(&input, 0, sizeof input);
    input.struct_size = sizeof input;
    input.buttons = 0u;
    if (lf_set_input(inst, &input) != LF_OK) {
        printf("LF_CONTRACT FAIL reason=input\n");
        goto done;
    }
    memset(&run_request, 0, sizeof run_request);
    run_request.struct_size = sizeof run_request;
    run_request.video_data = video_buf;
    run_request.video_capacity_bytes = sizeof video_buf;
    run_request.video_stride_bytes = LF_STRIDE;
    run_request.audio_data = audio_buf;
    run_request.audio_capacity_samples = LF_AUDIO_CAP;
    memset(&run_result, 0, sizeof run_result);
    /* zero work units and more than one work unit are refused before guest work */
    run_request.work_units = 0u;
    if (lf_advance(inst, &run_request, &run_result) != LF_INVALID_ARGUMENT) {
        printf("LF_CONTRACT FAIL reason=zero_work\n");
        goto done;
    }
    run_request.work_units = 2u;
    if (lf_advance(inst, &run_request, &run_result) != LF_LIMIT_EXCEEDED) {
        printf("LF_CONTRACT FAIL reason=oversize_work\n");
        goto done;
    }
    /* the wrapping stride must be refused before the product is used; a small buffer catches a wrong pass under a sanitizer */
    run_request.work_units = 1u;
    run_request.video_stride_bytes = huge_stride;
    run_request.video_capacity_bytes = SIZE_MAX;
    if (lf_advance(inst, &run_request, &run_result) != LF_LIMIT_EXCEEDED) {
        printf("LF_CONTRACT FAIL reason=huge_stride\n");
        goto done;
    }
    /* a representable but too-small video span and a too-small audio span are refused */
    run_request.video_stride_bytes = LF_STRIDE;
    run_request.video_capacity_bytes = (size_t)LF_EXTENT - 1u;
    if (lf_advance(inst, &run_request, &run_result) != LF_BUFFER_TOO_SMALL) {
        printf("LF_CONTRACT FAIL reason=video_small\n");
        goto done;
    }
    run_request.video_capacity_bytes = sizeof video_buf;
    run_request.audio_capacity_samples = 1u;
    if (lf_advance(inst, &run_request, &run_result) != LF_BUFFER_TOO_SMALL) {
        printf("LF_CONTRACT FAIL reason=audio_small\n");
        goto done;
    }
    /* none of the refusals advanced guest work: this is the first completed frame */
    run_request.audio_capacity_samples = LF_AUDIO_CAP;
    if (lf_advance(inst, &run_request, &run_result) != LF_OK) {
        printf("LF_CONTRACT FAIL reason=valid_advance\n");
        goto done;
    }
    if (run_result.cumulative_units != 1u) {
        printf("LF_CONTRACT FAIL reason=guest_advanced\n");
        goto done;
    }
    printf("LF_CONTRACT ok profile_struct_size=refused huge_stride=refused zero_work=refused oversize_work=refused "
           "video_small=refused audio_small=refused valid_advance=1 evidence=E0-repeatability-only\n");
    code = 0;

done:
    if (inst != NULL) {
        lf_destroy(&inst);
    }
    return code;
}

/* one independent size-class run: create, load, a fixed number of advances, destroy. Each run finalises its own frame and audio
 * digests, so a second run is a separate session rather than the same run hashed twice. Returns 1 on success, 0 on any refusal. */
static int lf_size_run(const uint8_t *rom, size_t rom_size, unsigned frames, uint8_t frame_digest[32], uint8_t audio_digest[32])
{
    lf_instance *inst = NULL;
    lf_load_request load_request;
    lf_load_result load_result;
    lf_run_request run_request;
    lf_run_result run_result;
    uint8_t video[LF_EXTENT];
    int16_t audio[LF_AUDIO_CAP];
    struct ds_sha256 frame_hasher;
    struct ds_sha256 audio_hasher;
    unsigned i;

    if (lf_create(LF_PROFILE_ID, NULL, &inst) != LF_OK) {
        return 0;
    }
    memset(&load_request, 0, sizeof load_request);
    load_request.struct_size = sizeof load_request;
    load_request.content_data = rom;
    load_request.content_size_bytes = rom_size;
    memset(&load_result, 0, sizeof load_result);
    if (lf_load(inst, &load_request, &load_result) != LF_OK || load_result.content_size_bytes != rom_size) {
        lf_destroy(&inst);
        return 0;
    }
    ds_sha256_init(&frame_hasher);
    ds_sha256_init(&audio_hasher);
    for (i = 0u; i < frames; i++) {
        memset(&run_request, 0, sizeof run_request);
        run_request.struct_size = sizeof run_request;
        run_request.work_units = 1u;
        run_request.video_data = video;
        run_request.video_capacity_bytes = sizeof video;
        run_request.video_stride_bytes = LF_STRIDE;
        run_request.audio_data = audio;
        run_request.audio_capacity_samples = LF_AUDIO_CAP;
        memset(&run_result, 0, sizeof run_result);
        if (lf_advance(inst, &run_request, &run_result) != LF_OK) {
            lf_destroy(&inst);
            return 0;
        }
        ds_sha256_update(&frame_hasher, video, sizeof video);
        ds_sha256_update(&audio_hasher, (const uint8_t *)audio, (size_t)run_result.audio_produced_samples * sizeof(int16_t));
    }
    ds_sha256_final(&frame_hasher, frame_digest);
    ds_sha256_final(&audio_hasher, audio_digest);
    lf_destroy(&inst);
    return 1;
}

/* the size-class check: each image is read once and run twice through the adapter's own lifecycle; the two independent frame and
 * audio digests must match before one marker per image is printed. */
static int lf_check_sizes(const char *a, const char *b)
{
    const char *paths[2];
    unsigned p;

    paths[0] = a;
    paths[1] = b;
    for (p = 0u; p < 2u; p++) {
        uint8_t *rom = NULL;
        size_t rom_size = 0u;
        uint8_t frame_digest[2][32];
        uint8_t audio_digest[2][32];
        char frame_hex[65];
        char audio_hex[65];
        unsigned run;

        if (!read_rom(paths[p], &rom, &rom_size)) {
            printf("LF_RESULT FAIL reason=size_rom_read\n");
            return 1;
        }
        for (run = 0u; run < 2u; run++) {
            if (!lf_size_run(rom, rom_size, LF_SIZE_FRAMES, frame_digest[run], audio_digest[run])) {
                free(rom);
                printf("LF_RESULT FAIL reason=size_run\n");
                return 1;
            }
        }
        free(rom);
        if (memcmp(frame_digest[0], frame_digest[1], 32u) != 0) {
            printf("LF_RESULT FAIL reason=size_frame_digest\n");
            return 1;
        }
        if (memcmp(audio_digest[0], audio_digest[1], 32u) != 0) {
            printf("LF_RESULT FAIL reason=size_audio_digest\n");
            return 1;
        }
        hex32(frame_digest[0], frame_hex);
        hex32(audio_digest[0], audio_hex);
        printf("LF_SIZE ok size=%zu frames=%u loads=2 frame_digest=%s audio_digest=%s\n", rom_size, LF_SIZE_FRAMES, frame_hex, audio_hex);
    }
    printf("LF_SIZE_RESULT ok sizes=2 frames=%u evidence=E0-repeatability-only\n", LF_SIZE_FRAMES);
    return 0;
}

/* ---- the raw PCM dump: the adapter's own 60-frame audio with no input, for a byte comparison with another build of the adapter ---- */

static int lf_dump_pcm(const uint8_t *rom, size_t rom_size, const char *path)
{
    lf_instance *inst = NULL;
    lf_load_request load_request;
    lf_load_result load_result;
    lf_run_request run_request;
    lf_run_result run_result;
    uint8_t video[LF_EXTENT];
    int16_t audio[LF_AUDIO_CAP];
    unsigned long long written = 0u;
    FILE *file;
    unsigned i;
    int code = 1;

    file = fopen(path, "wb");
    if (file == NULL) {
        fprintf(stderr, "libfuturo_fitcheck: cannot write %s\n", path);
        return 2;
    }
    if (lf_create(LF_PROFILE_ID, NULL, &inst) != LF_OK) {
        printf("LF_DUMP FAIL reason=create\n");
        fclose(file);
        return 1;
    }
    memset(&load_request, 0, sizeof load_request);
    load_request.struct_size = sizeof load_request;
    load_request.content_data = rom;
    load_request.content_size_bytes = rom_size;
    memset(&load_result, 0, sizeof load_result);
    if (lf_load(inst, &load_request, &load_result) != LF_OK) {
        printf("LF_DUMP FAIL reason=load\n");
        goto done;
    }
    for (i = 0u; i < LF_SCHEDULE_FRAMES; i++) {
        memset(&run_request, 0, sizeof run_request);
        run_request.struct_size = sizeof run_request;
        run_request.work_units = 1u;
        run_request.video_data = video;
        run_request.video_capacity_bytes = sizeof video;
        run_request.video_stride_bytes = LF_STRIDE;
        run_request.audio_data = audio;
        run_request.audio_capacity_samples = LF_AUDIO_CAP;
        memset(&run_result, 0, sizeof run_result);
        if (lf_advance(inst, &run_request, &run_result) != LF_OK || run_result.audio_valid != 1u ||
            fwrite(audio, sizeof audio[0], run_result.audio_produced_samples, file) != run_result.audio_produced_samples) {
            printf("LF_DUMP FAIL reason=advance\n");
            goto done;
        }
        written += (unsigned long long)run_result.audio_produced_samples;
    }
    printf("LF_DUMP ok frames=%u samples=%llu\n", LF_SCHEDULE_FRAMES, written);
    code = 0;

done:
    lf_destroy(&inst);
    if (fclose(file) != 0 && code == 0) {
        code = 1;
    }
    return code;
}

/* ---- the converter alone, on synthetic input ---- */

#define LF_RS_COUNT_INPUTS 100000000
#define LF_RS_TONE_INPUTS 111862
/* output frames skipped before measuring, past the filter's transient */
#define LF_RS_SKIP 64u
#define LF_RS_AMPLITUDE 16000.0

/* The mean square of a tone after conversion divided by the mean square of the tone itself. cosine is cos(2 pi f / 111862); the tone
 * comes from the recurrence s[n] = 2 c s[n-1] - s[n-2], so no libm is needed. filtered = 0 is the control: the same output instants,
 * point-picking the newest native sample with no filter. A negative result means the output broke a structural rule. */
static double lf_tone_power(double cosine, int filtered)
{
    struct ds_lf_resampler rs;
    int64_t phase = 0;
    double before = cosine;
    double now = 1.0;
    double sum_in = 0.0;
    double sum_out = 0.0;
    uint32_t produced = 0u;
    uint32_t i;

    memset(&rs, 0, sizeof rs);
    for (i = 0u; i < LF_RS_TONE_INPUTS; i++) {
        int16_t x = (int16_t)(LF_RS_AMPLITUDE * now);
        double next = 2.0 * cosine * now - before;
        int16_t out[2] = {0, 0};
        uint32_t got;

        before = now;
        now = next;
        sum_in += (double)x * (double)x;
        if (filtered) {
            /* the two channels carry opposite tones, so any leak between them breaks the exact negation */
            got = ds_lf_rs_push(&rs, x, (int16_t)-x, out);
            if (got != 0u && out[1] != (int16_t)-out[0]) {
                return -1.0;
            }
        } else {
            got = ds_lf_rs_clock(&phase) ? 1u : 0u;
            out[0] = x;
        }
        if (got != 0u) {
            if (produced >= LF_RS_SKIP) {
                sum_out += (double)out[0] * (double)out[0];
            }
            produced++;
        }
    }
    if (produced != lf_direct_output_frames(LF_RS_TONE_INPUTS)) {
        return -1.0;
    }
    return (sum_out / (double)(produced - LF_RS_SKIP)) / (sum_in / (double)LF_RS_TONE_INPUTS);
}

static int lf_resample_fail(const char *reason)
{
    printf("LF_RESAMPLE FAIL reason=%s\n", reason);
    return 1;
}

static int lf_check_resampler(void)
{
    /* cos(2 pi f / 111862) for 1, 5, 30 and 40 kHz */
    const double c1k = 0.99842293208483279;
    const double c5k = 0.96082146780131383;
    const double c30k = -0.11402742808478536;
    const double c40k = -0.62565177994821508;
    struct ds_lf_resampler rs;
    int64_t phase = 0;
    int64_t count = 0;
    int64_t i;
    double p1k;
    double p5k;
    double p30k;
    double p40k;
    double control;

    /* the output count is exactly floor(N * step / den), over a long run of the clock alone */
    for (i = 0; i < LF_RS_COUNT_INPUTS; i++) {
        count += ds_lf_rs_clock(&phase);
    }
    if (count != (int64_t)lf_direct_output_frames(LF_RS_COUNT_INPUTS) ||
        phase != (int64_t)LF_RS_COUNT_INPUTS * LF_DIRECT_OUT_STEP - count * LF_DIRECT_OUT_DEN) {
        return lf_resample_fail("count");
    }
    /* a constant settles to exactly the same constant, at both ends of the range */
    memset(&rs, 0, sizeof rs);
    for (i = 0; i < 1000; i++) {
        int16_t out[2] = {0, 0};

        if (ds_lf_rs_push(&rs, INT16_MAX, INT16_MIN, out) != 0u && i > 64 && (out[0] != INT16_MAX || out[1] != INT16_MIN)) {
            return lf_resample_fail("constant");
        }
    }
    /* passband power: 1 kHz within 0.5 dB, 5 kHz within 1 dB */
    p1k = lf_tone_power(c1k, 1);
    p5k = lf_tone_power(c5k, 1);
    if (p1k < 0.891251 || p1k > 1.122018) {
        return lf_resample_fail("tone_1k");
    }
    if (p5k < 0.794328 || p5k > 1.258925) {
        return lf_resample_fail("tone_5k");
    }
    /* above the output's Nyquist frequency: at least 40 dB down, and the unfiltered control must not meet that */
    p30k = lf_tone_power(c30k, 1);
    p40k = lf_tone_power(c40k, 1);
    control = lf_tone_power(c30k, 0);
    if (p30k < 0.0 || p30k > 0.0001) {
        return lf_resample_fail("stop_30k");
    }
    if (p40k < 0.0 || p40k > 0.0001) {
        return lf_resample_fail("stop_40k");
    }
    if (control <= 0.0001) {
        return lf_resample_fail("control_30k_unfiltered_passed");
    }
    printf("LF_RESAMPLE ok count_inputs=%d count_outputs=%lld constant=exact power_1k=%.4f power_5k=%.4f power_30k=%.2e "
           "power_40k=%.2e control_30k_unfiltered=%.4f evidence=E0-repeatability-only\n",
           LF_RS_COUNT_INPUTS, (long long)count, p1k, p5k, p30k, p40k, control);
    return 0;
}

/* ---- the continuation proof (phase 74): lf_* calls only ---- */

/* The fit check's own copy of where a saved state keeps what it patches: the host block starts at file offset 24 (decision 0015),
 * the cumulative-unit counter is at block offset 172, and the last 32 bytes are the SHA-256 of every byte before them. */
#define LF_STATE_HOST_AT 24u
#define LF_STATE_UNITS_AT 172u
#define LF_STATE_PENDING_AT 180u
#define LF_STATE_CARRY_LEN_AT 184u
#define LF_STATE_CARRY_AT 188u
#define LF_STATE_PHASE_AT 3232u
/* the fields of the carried video line, from its first byte */
#define LF_CARRY_FRAME_AT 8u
#define LF_CARRY_LINE_AT 12u
#define LF_CARRY_WIDTH_AT 24u
#define LF_CARRY_VERSION_AT 35u
#define LF_CARRY_RESERVED_AT 56u
#define LF_STATE_SEAL_BYTES 32u

/* the timeline by advance index: Button I at 12-23 and 46-53, Button II at 32-35. A state is captured at each point, after that
 * index's lf_set_input, and a session restored from it runs LF_CT_AFTER advances. */
#define LF_CT_FRAMES 68u
#define LF_CT_AFTER 28u
#define LF_CT_POINTS 4u
#define LF_CT_CONFIGS 2u
/* the advances a used target has run before it is restored: more than every point, and fewer than all but the first */
#define LF_CT_AHEAD 75u
#define LF_CT_BEHIND 2u
/* the control frames searched for the Button I colour of the fixture, RGB 0,36,0: one with it held, one before any press */
#define LF_CT_HELD_FRAME 18u
#define LF_CT_FREE_FRAME 4u

static const char *const lf_ct_configs[LF_CT_CONFIGS] = {"duospool-hucard-default", "duospool-hucard-pc-engine"};
static const char *const lf_ct_point_names[LF_CT_POINTS] = {"after-load", "input-pending", "held", "later"};
static const unsigned lf_ct_points[LF_CT_POINTS] = {0u, 12u, 20u, 40u};

/* why a comparison failed, one bit per name, printed in this order */
#define LF_CT_STATUS 0x001u
#define LF_CT_FLAGS 0x002u
#define LF_CT_INPUT 0x004u
#define LF_CT_COUNTER 0x008u
#define LF_CT_SAMPLES 0x010u
#define LF_CT_VIDEO 0x020u
#define LF_CT_AUDIO 0x040u
#define LF_CT_RECAPTURE 0x080u
#define LF_CT_FINAL 0x100u
#define LF_CT_SOURCE 0x200u
#define LF_CT_FIXTURE 0x400u
#define LF_CT_CARRY 0x800u

static const char *const lf_ct_reasons[] = {"status",    "flags", "input",  "counter", "samples", "video", "audio",
                                            "recapture", "final", "source", "fixture", "carry"};

struct lf_ct_frame {
    lf_status status;
    uint32_t video_valid;
    uint32_t audio_valid;
    uint32_t sampled_buttons;
    uint64_t cumulative_units;
    size_t samples;
    uint8_t video[32];
    uint8_t audio[32];
};

/* one configuration: the control, which never captures, and the source, an equal session that captures along the way */
struct lf_ct_run {
    struct lf_ct_frame control[LF_CT_FRAMES];
    struct lf_ct_frame source[LF_CT_FRAMES];
    uint8_t *at_point[LF_CT_POINTS]; /* the source's state at each point */
    uint8_t *at_end[LF_CT_POINTS];   /* ... and LF_CT_AFTER advances after it */
    size_t size;
};

static uint32_t lf_ct_mask(unsigned index)
{
    if ((index >= 12u && index < 24u) || (index >= 46u && index < 54u)) {
        return 0x01u;
    }
    return index >= 32u && index < 36u ? 0x02u : 0u;
}

/* load into an instance that exists, as a host that replaces its session does */
static lf_status lf_ct_load(lf_instance *inst, const uint8_t *rom, size_t rom_size, const char *configuration_id)
{
    lf_load_request request;
    lf_load_result result;

    memset(&request, 0, sizeof request);
    request.struct_size = sizeof request;
    request.content_data = rom;
    request.content_size_bytes = rom_size;
    request.configuration_id = configuration_id;
    memset(&result, 0, sizeof result);
    return lf_load(inst, &request, &result);
}

static lf_instance *lf_ct_open(const uint8_t *rom, size_t rom_size, const char *configuration_id)
{
    lf_instance *inst = NULL;

    if (lf_create(LF_PROFILE_ID, NULL, &inst) != LF_OK) {
        return NULL;
    }
    if (lf_ct_load(inst, rom, rom_size, configuration_id) != LF_OK) {
        lf_destroy(&inst);
    }
    return inst;
}

static int lf_ct_input(lf_instance *inst, uint32_t mask)
{
    lf_input input;

    memset(&input, 0, sizeof input);
    input.struct_size = sizeof input;
    input.buttons = mask;
    return lf_set_input(inst, &input) == LF_OK;
}

/* call lf_set_input only where the timeline changes, as a host would */
static int lf_ct_follow(lf_instance *inst, unsigned index)
{
    uint32_t mask = lf_ct_mask(index);

    return mask == (index == 0u ? 0u : lf_ct_mask(index - 1u)) || lf_ct_input(inst, mask);
}

/* one advance into the caller's buffers, recorded */
static void lf_ct_advance(lf_instance *inst, uint8_t *video, int16_t *audio, struct lf_ct_frame *frame)
{
    lf_run_request request;
    lf_run_result result;

    memset(frame, 0, sizeof *frame);
    memset(&request, 0, sizeof request);
    request.struct_size = sizeof request;
    request.work_units = 1u;
    request.video_data = video;
    request.video_capacity_bytes = LF_EXTENT;
    request.video_stride_bytes = LF_STRIDE;
    request.audio_data = audio;
    request.audio_capacity_samples = LF_AUDIO_CAP;
    memset(&result, 0, sizeof result);
    frame->status = lf_advance(inst, &request, &result);
    if (frame->status != LF_OK) {
        return;
    }
    frame->video_valid = result.video_valid;
    frame->audio_valid = result.audio_valid;
    frame->sampled_buttons = result.sampled_buttons;
    frame->cumulative_units = result.cumulative_units;
    frame->samples = result.audio_produced_samples;
    ds_sha256(video, LF_EXTENT, frame->video);
    ds_sha256((const uint8_t *)audio, frame->samples * sizeof(int16_t), frame->audio);
}

/* set a mask and advance that many times; 1 when every call succeeded */
static int lf_ct_hold(lf_instance *inst, uint32_t mask, unsigned advances, uint8_t *video, int16_t *audio)
{
    struct lf_ct_frame frame;
    unsigned i;
    int ok = lf_ct_input(inst, mask);

    for (i = 0u; i < advances; i++) {
        lf_ct_advance(inst, video, audio, &frame);
        ok = ok && frame.status == LF_OK;
    }
    return ok;
}

static uint32_t lf_ct_differences(const struct lf_ct_frame *got, const struct lf_ct_frame *want, uint64_t want_units)
{
    uint32_t reasons = 0u;

    reasons |= got->status != want->status ? LF_CT_STATUS : 0u;
    reasons |= got->video_valid != want->video_valid || got->audio_valid != want->audio_valid ? LF_CT_FLAGS : 0u;
    reasons |= got->sampled_buttons != want->sampled_buttons ? LF_CT_INPUT : 0u;
    reasons |= got->cumulative_units != want_units ? LF_CT_COUNTER : 0u;
    reasons |= got->samples != want->samples ? LF_CT_SAMPLES : 0u;
    reasons |= memcmp(got->video, want->video, sizeof got->video) != 0 ? LF_CT_VIDEO : 0u;
    reasons |= memcmp(got->audio, want->audio, sizeof got->audio) != 0 ? LF_CT_AUDIO : 0u;
    return reasons;
}

/* a state of the reported size in a heap buffer, or NULL when the capture is not LF_OK */
static uint8_t *lf_ct_capture(lf_instance *inst, size_t size)
{
    uint8_t *state = (uint8_t *)malloc(size);

    if (state != NULL && lf_capture_snapshot(inst, state, size) != LF_OK) {
        free(state);
        return NULL;
    }
    return state;
}

/* 1 when the state holds a video line carried over to the next frame */
static int lf_ct_carries(const uint8_t *state)
{
    return lf_u32(state + LF_STATE_HOST_AT + LF_STATE_CARRY_LEN_AT) != 0u;
}

/* overwrite one field of the host block and recompute the seal, so only that field differs from a state the adapter wrote */
static void lf_state_patch(uint8_t *state, size_t size, size_t block_at, const uint8_t *value, size_t length)
{
    memcpy(state + LF_STATE_HOST_AT + block_at, value, length);
    ds_sha256(state, size - LF_STATE_SEAL_BYTES, state + size - LF_STATE_SEAL_BYTES);
}

/* the same for an integer of length bytes, at most 8, written little-endian */
static void lf_state_put(uint8_t *state, size_t size, size_t block_at, uint64_t value, size_t length)
{
    uint8_t bytes[8];
    size_t i;

    for (i = 0u; i < sizeof bytes; i++) {
        bytes[i] = (uint8_t)(value >> (8u * i));
    }
    lf_state_patch(state, size, block_at, bytes, length);
}

static void lf_state_set_units(uint8_t *state, size_t size, uint64_t units)
{
    lf_state_put(state, size, LF_STATE_UNITS_AT, units, 8u);
}

/* 1 when the instance captures the bytes of want with the saved counter replaced by units */
static int lf_ct_captures(lf_instance *inst, const uint8_t *want, size_t size, uint64_t units)
{
    uint8_t *got = lf_ct_capture(inst, size);
    uint8_t *expected = (uint8_t *)malloc(size);
    int same = 0;

    if (got != NULL && expected != NULL) {
        memcpy(expected, want, size);
        lf_state_set_units(expected, size, units);
        same = memcmp(got, expected, size) == 0;
    }
    free(expected);
    free(got);
    return same;
}

/* 1 when some pixel of the surface has this colour */
static int lf_ct_has_pixel(const uint8_t *video, uint8_t red, uint8_t green, uint8_t blue)
{
    size_t at;

    for (at = 0u; at < LF_EXTENT; at += 3u) {
        if (video[at] == red && video[at + 1u] == green && video[at + 2u] == blue) {
            return 1;
        }
    }
    return 0;
}

/* 1 when the two channels of one block are not identical and neither of them is constant */
static int lf_ct_stereo(const int16_t *audio, size_t samples)
{
    int differ = 0;
    int left = 0;
    int right = 0;
    size_t i;

    for (i = 0u; i + 1u < samples; i += 2u) {
        differ |= audio[i] != audio[i + 1u];
        left |= audio[i] != audio[0];
        right |= audio[i + 1u] != audio[1];
    }
    return differ && left && right;
}

/* The control runs every frame of the timeline and never captures. Its frames also show that the fixture can expose a loss: every
 * picture differs from the one before, the two audio channels differ and move in every block, and a press changes the picture. */
static uint32_t lf_ct_control(const uint8_t *rom, size_t rom_size, const char *configuration_id, uint8_t *video, int16_t *audio,
                              struct lf_ct_run *run)
{
    lf_instance *control = lf_ct_open(rom, rom_size, configuration_id);
    unsigned changed = 0u;
    int lr_differ = 1;
    int held_seen = 0;
    int free_seen = 1;
    int input_seen;
    int ok = control != NULL;
    int good;
    unsigned i;

    for (i = 0u; ok && i < LF_CT_FRAMES; i++) {
        ok = lf_ct_follow(control, i);
        lf_ct_advance(control, video, audio, &run->control[i]);
        ok = ok && run->control[i].status == LF_OK;
        if (!ok) {
            break;
        }
        if (i > 0u && memcmp(run->control[i].video, run->control[i - 1u].video, 32u) != 0) {
            changed++;
        }
        lr_differ &= lf_ct_stereo(audio, run->control[i].samples);
        if (i == LF_CT_HELD_FRAME) {
            held_seen = lf_ct_has_pixel(video, 0x00u, 0x24u, 0x00u);
        } else if (i == LF_CT_FREE_FRAME) {
            free_seen = lf_ct_has_pixel(video, 0x00u, 0x24u, 0x00u);
        }
    }
    lf_destroy(&control);
    if (!ok) {
        return LF_CT_STATUS;
    }
    input_seen = held_seen && !free_seen;
    good = changed == LF_CT_FRAMES - 1u && lr_differ && input_seen;
    printf("LF_CONTINUATION_FIXTURE %s config=%s frames=%u changed=%u lr_differ=%d input_seen=%d\n", good ? "ok" : "FAIL",
           configuration_id, LF_CT_FRAMES, changed, lr_differ, input_seen);
    return good ? 0u : LF_CT_FIXTURE;
}

/* The source runs the same timeline and captures at every point and LF_CT_AFTER advances later. 1 when every call succeeded. */
static int lf_ct_source(const uint8_t *rom, size_t rom_size, const char *configuration_id, uint8_t *video, int16_t *audio,
                        struct lf_ct_run *run)
{
    lf_instance *source = lf_ct_open(rom, rom_size, configuration_id);
    int ok = source != NULL && lf_get_snapshot_size(source, &run->size) == LF_OK;
    unsigned i;
    unsigned p;

    for (i = 0u; ok && i < LF_CT_FRAMES; i++) {
        ok = lf_ct_follow(source, i);
        for (p = 0u; p < LF_CT_POINTS; p++) {
            if (i == lf_ct_points[p]) {
                run->at_point[p] = lf_ct_capture(source, run->size);
                ok = ok && run->at_point[p] != NULL;
            }
        }
        lf_ct_advance(source, video, audio, &run->source[i]);
        ok = ok && run->source[i].status == LF_OK;
        for (p = 0u; p < LF_CT_POINTS; p++) {
            if (i == lf_ct_points[p] + LF_CT_AFTER - 1u) {
                run->at_end[p] = lf_ct_capture(source, run->size);
                ok = ok && run->at_end[p] != NULL;
            }
        }
    }
    lf_destroy(&source);
    return ok;
}

static void lf_ct_run_release(struct lf_ct_run *run)
{
    unsigned p;

    for (p = 0u; p < LF_CT_POINTS; p++) {
        free(run->at_point[p]);
        free(run->at_end[p]);
    }
    memset(run, 0, sizeof *run);
}

/* the names of the bits that are set, in bit order, with a comma between them */
static void lf_print_bits(uint32_t bits, const char *const *names, unsigned count)
{
    const char *separator = "";
    unsigned i;

    for (i = 0u; i < count; i++) {
        if ((bits & (1u << i)) != 0u) {
            printf("%s%s", separator, names[i]);
            separator = ",";
        }
    }
}

static void lf_ct_print_reasons(uint32_t reasons)
{
    lf_print_bits(reasons, lf_ct_reasons, (unsigned)(sizeof lf_ct_reasons / sizeof lf_ct_reasons[0]));
}

/* Restore the state of one point into a target that has counted *units frames, and continue it beside the control. The counter must
 * be the larger of the target's and the saved one (the point), and both re-captures must be the source's bytes with that counter.
 * The capture straight after the restore is the only observation of the carried video record, which is a blank line. A failed
 * comparison never ends the case early: the reasons are collected. */
static uint32_t lf_ct_case(lf_instance *target, uint64_t *units, const struct lf_ct_run *run, unsigned p, uint8_t *video,
                           int16_t *audio)
{
    unsigned point = lf_ct_points[p];
    uint64_t counter = *units > (uint64_t)point ? *units : (uint64_t)point;
    struct lf_ct_frame got;
    uint32_t reasons = 0u;
    unsigned i;

    reasons |= lf_restore_snapshot(target, run->at_point[p], run->size) != LF_OK ? LF_CT_STATUS : 0u;
    reasons |= lf_ct_captures(target, run->at_point[p], run->size, counter) ? 0u : LF_CT_RECAPTURE;
    for (i = point; i < point + LF_CT_AFTER; i++) {
        /* the input of the capture point was saved with the state, so the restored session is not told it again */
        if (i != point) {
            reasons |= lf_ct_follow(target, i) ? 0u : LF_CT_STATUS;
        }
        lf_ct_advance(target, video, audio, &got);
        counter++;
        reasons |= lf_ct_differences(&got, &run->control[i], counter);
    }
    reasons |= lf_ct_captures(target, run->at_end[p], run->size, counter) ? 0u : LF_CT_FINAL;
    *units = counter;
    return reasons;
}

static void lf_ct_report(const char *configuration_id, unsigned p, const char *target, uint32_t reasons)
{
    if (reasons == 0u) {
        printf("LF_CONTINUATION_CASE ok config=%s point=%s target=%s frames=%u\n", configuration_id, lf_ct_point_names[p], target,
               LF_CT_AFTER);
    } else {
        printf("LF_CONTINUATION_CASE FAIL config=%s point=%s target=%s reasons=", configuration_id, lf_ct_point_names[p], target);
        lf_ct_print_reasons(reasons);
        printf("\n");
    }
}

/* Every point of one configuration into three targets: a fresh instance; one instance that has counted more than any point and is
 * restored over and over; and, per point, an instance that has counted less than all but the first. */
static uint32_t lf_ct_configuration(const uint8_t *rom, size_t rom_size, const char *configuration_id, uint8_t *video, int16_t *audio,
                                    struct lf_ct_run *run, unsigned *cases)
{
    lf_instance *target = NULL;
    uint64_t units;
    uint32_t reasons = lf_ct_control(rom, rom_size, configuration_id, video, audio, run);
    uint32_t found;
    unsigned i;
    unsigned p;

    if (!lf_ct_source(rom, rom_size, configuration_id, video, audio, run)) {
        return reasons | LF_CT_STATUS;
    }
    for (i = 0u; i < LF_CT_FRAMES; i++) {
        reasons |= lf_ct_differences(&run->source[i], &run->control[i], run->control[i].cumulative_units) != 0u ? LF_CT_SOURCE : 0u;
    }
    /* every capture of this timeline carries a line. Without one a state restores and re-captures equal, and nothing below sees it */
    for (p = 0u; p < LF_CT_POINTS; p++) {
        reasons |= lf_ct_carries(run->at_point[p]) && lf_ct_carries(run->at_end[p]) ? 0u : LF_CT_CARRY;
    }

    for (p = 0u; p < LF_CT_POINTS; p++) {
        target = lf_ct_open(rom, rom_size, configuration_id);
        if (target == NULL) {
            return reasons | LF_CT_STATUS;
        }
        units = 0u;
        found = lf_ct_case(target, &units, run, p, video, audio);
        lf_ct_report(configuration_id, p, "fresh", found);
        reasons |= found;
        (*cases)++;
        lf_destroy(&target);
    }

    target = lf_ct_open(rom, rom_size, configuration_id);
    if (target == NULL || !lf_ct_hold(target, 0x10u, LF_CT_AHEAD, video, audio)) { /* UP */
        lf_destroy(&target);
        return reasons | LF_CT_STATUS;
    }
    units = LF_CT_AHEAD;
    for (p = 0u; p < LF_CT_POINTS; p++) {
        found = lf_ct_hold(target, 0x40u, 0u, video, audio) ? 0u : LF_CT_STATUS; /* DOWN, not yet advanced */
        found |= lf_ct_case(target, &units, run, p, video, audio);
        lf_ct_report(configuration_id, p, "used-ahead", found);
        reasons |= found;
        (*cases)++;
    }
    lf_destroy(&target);

    for (p = 0u; p < LF_CT_POINTS; p++) {
        target = lf_ct_open(rom, rom_size, configuration_id);
        /* Button I held, so a restore that keeps the target's own last mask never applies a saved press of it; then RUN, not yet advanced */
        if (target == NULL || !lf_ct_hold(target, 0x01u, LF_CT_BEHIND, video, audio) ||
            !lf_ct_hold(target, 0x08u, 0u, video, audio)) {
            lf_destroy(&target);
            return reasons | LF_CT_STATUS;
        }
        units = LF_CT_BEHIND;
        found = lf_ct_case(target, &units, run, p, video, audio);
        lf_ct_report(configuration_id, p, "used-behind", found);
        reasons |= found;
        (*cases)++;
        lf_destroy(&target);
    }
    return reasons;
}

/* configurations is 2 for the whole matrix and 1 for the quick one, which runs the default configuration only */
static int lf_check_continuation(const uint8_t *rom, size_t rom_size, unsigned configurations)
{
    uint8_t *video = (uint8_t *)malloc(LF_EXTENT);
    int16_t *audio = (int16_t *)malloc((size_t)LF_AUDIO_CAP * sizeof *audio);
    struct lf_ct_run *run = (struct lf_ct_run *)calloc(1u, sizeof *run);
    uint32_t reasons = 0u;
    unsigned cases = 0u;
    unsigned c;
    int code = 2;

    if (video == NULL || audio == NULL || run == NULL) {
        fprintf(stderr, "libfuturo_fitcheck: out of memory\n");
        goto done;
    }
    for (c = 0u; c < configurations; c++) {
        reasons |= lf_ct_configuration(rom, rom_size, lf_ct_configs[c], video, audio, run, &cases);
        lf_ct_run_release(run);
    }
    if (reasons == 0u) {
        printf("LF_CONTINUATION ok cases=%u evidence=E0-repeatability-only\n", cases);
        code = 0;
    } else {
        printf("LF_CONTINUATION FAIL reasons=");
        lf_ct_print_reasons(reasons);
        printf("\n");
        code = 1;
    }

done:
    free(run);
    free(audio);
    free(video);
    return code;
}

/* ---- the refusals, the reload and the session counter (phase 74): lf_* calls, and the direct path for the states no adapter writes ---- */

/* the fit check's own copies of the other offsets of the host block, and of its size */
#define LF_STATE_TARGET_AT 12u
#define LF_STATE_BUILD_AT 44u
#define LF_STATE_HOST_BYTES 3240u
#define LF_SESSION_UNITS UINT64_C(1000000)

/* the refused restores, in the order they are tried and printed; from LF_ROW_PENDING on, each changes one field of the host block */
enum { LF_ROW_LONG, LF_ROW_TRUNCATED, LF_ROW_DAMAGED, LF_ROW_BUILD, LF_ROW_TARGET, LF_ROW_CONSOLE, LF_ROW_QUEUED, LF_ROW_MID_FRAME,
       LF_ROW_COUNTER, LF_ROW_PENDING, LF_ROW_PENDING_SIDES, LF_ROW_PENDING_HIGH, LF_ROW_UNITS_SHORT, LF_ROW_CARRY_VERSION,
       LF_ROW_CARRY_SIZE, LF_ROW_CARRY_RESERVED, LF_ROW_CARRY_LENGTH, LF_ROW_CARRY_FRAME, LF_ROW_CARRY_LINE, LF_ROW_CARRY_PADDING,
       LF_ROW_PHASE, LF_ROWS };

static const char *const lf_row_names[LF_ROWS] = {
    "long",          "truncated",          "damaged",          "other_build", "other_target",  "other_console",
    "queued_input",  "mid_frame",          "counter_over",     "pending_mask", "pending_left_right", "pending_high_bit",
    "units_short",   "carry_version",      "carry_size",       "carry_reserved", "carry_length", "carry_frame",
    "carry_line",    "carry_padding",      "phase_over"};

/* The rows that change one field of the host block of base, a capture with a carried line. Every other field stays legal and the
 * seal is recomputed, so one rule of the adapter alone refuses each. rows holds one buffer of size + 1 bytes per row. */
static void lf_state_host_rows(uint8_t *rows, size_t size, const uint8_t *base)
{
    const uint8_t *carry = base + LF_STATE_HOST_AT + LF_STATE_CARRY_AT;
    const uint32_t length = lf_u32(base + LF_STATE_HOST_AT + LF_STATE_CARRY_LEN_AT);
    const uint32_t frame = lf_u32(carry + LF_CARRY_FRAME_AT); /* the frame index of the session base was taken from */
    const uint32_t width = lf_u16(carry + LF_CARRY_WIDTH_AT);
    const struct {
        unsigned row;
        size_t at;
        uint64_t value;
        size_t bytes;
    } patch[] = {
        {LF_ROW_PENDING, LF_STATE_PENDING_AT, 0x50u, 4u},       /* up with down */
        {LF_ROW_PENDING_SIDES, LF_STATE_PENDING_AT, 0xA0u, 4u}, /* left with right */
        {LF_ROW_PENDING_HIGH, LF_STATE_PENDING_AT, 0x100u, 4u}, /* a button the pad does not have */
        {LF_ROW_UNITS_SHORT, LF_STATE_UNITS_AT, (uint64_t)frame - 2u, 8u},
        {LF_ROW_CARRY_VERSION, LF_STATE_CARRY_AT + LF_CARRY_VERSION_AT, 2u, 1u},
        /* wider, not narrower: a blank carried line is 0 wide, and a width that wrapped would be refused by the width bound instead */
        {LF_ROW_CARRY_SIZE, LF_STATE_CARRY_AT + LF_CARRY_WIDTH_AT, (uint64_t)width + 2u, 2u},
        {LF_ROW_CARRY_RESERVED, LF_STATE_CARRY_AT + LF_CARRY_RESERVED_AT, 1u, 8u},
        {LF_ROW_CARRY_LENGTH, LF_STATE_CARRY_LEN_AT, (uint64_t)length + 8u, 4u}, /* a shorter one fails the record's own size */
        {LF_ROW_CARRY_FRAME, LF_STATE_CARRY_AT + LF_CARRY_FRAME_AT, (uint64_t)frame + 1u, 4u},
        {LF_ROW_CARRY_LINE, LF_STATE_CARRY_AT + LF_CARRY_LINE_AT, 1u, 2u},
        {LF_ROW_CARRY_PADDING, LF_STATE_CARRY_AT + (size_t)length, 1u, 1u},
        {LF_ROW_PHASE, LF_STATE_PHASE_AT, (uint64_t)DS_LF_RS_DEN, 8u},
    };
    size_t i;

    for (i = 0u; i < sizeof patch / sizeof patch[0]; i++) {
        uint8_t *row = rows + (size_t)patch[i].row * (size + 1u);

        memcpy(row, base, size);
        lf_state_put(row, size, patch[i].at, patch[i].value, patch[i].bytes);
    }
}

static int lf_state_fail(const char *reason)
{
    printf("LF_STATE FAIL reason=%s\n", reason);
    return 1;
}

/* 1 when the instance captures exactly these bytes */
static int lf_captures_bytes(lf_instance *inst, const uint8_t *want, size_t size)
{
    uint8_t *got = lf_ct_capture(inst, size);
    int same = got != NULL && memcmp(got, want, size) == 0;

    free(got);
    return same;
}

/* flip the lowest bit of one byte of the host block and reseal */
static void lf_state_flip(uint8_t *state, size_t size, size_t block_at)
{
    uint8_t value = (uint8_t)(state[LF_STATE_HOST_AT + block_at] ^ 0x01u);

    lf_state_patch(state, size, block_at, &value, 1u);
}

/* The two states no capture of the adapter holds, each made on a direct machine that starts at the machine time of a fresh load and
 * carries the host bytes of a good state: one with an input event queued, and one whose machine has run a line past the frame
 * boundary, further than any capture stops. The state before that one change must restore in scratch, so the change is the only
 * difference the refusal can come from. */
static int lf_unwritten_state(const uint8_t *rom, size_t rom_size, const uint8_t *good, size_t size, lf_instance *scratch,
                              int mid_frame, uint8_t *out)
{
    struct lf_direct *d = (struct lf_direct *)calloc(1u, sizeof *d);
    duospool_run_request request;
    duospool_run_result result;
    duospool_input_event event;
    int ok = 0;

    if (d == NULL) {
        return 0;
    }
    d->video_sink = (uint8_t *)aligned_alloc(DUOSPOOL_SINK_ALIGN, (size_t)LF_VIDEO_CAP);
    if (d->video_sink != NULL && lf_direct_boot(d, rom, rom_size) && lf_direct_skip_boot_frame(d) &&
        duospool_snapshot(d->machine, good + LF_STATE_HOST_AT, LF_STATE_HOST_BYTES, out, size) == DUOSPOOL_OK &&
        lf_restore_snapshot(scratch, out, size) == LF_OK) {
        if (mid_frame) {
            memset(&request, 0, sizeof request);
            request.struct_size = (uint32_t)sizeof request;
            request.until_mclk = LF_FRAME_MCLK + UINT64_C(1) + LF_LINE_MCLK;
            memset(&result, 0, sizeof result);
            ok = duospool_run(d->machine, &request, &result) == DUOSPOOL_OK && result.reason == DUOSPOOL_RUN_UNTIL;
        } else {
            memset(&event, 0, sizeof event);
            event.at = d->machine_time + UINT64_C(1000000);
            event.port = 1u;
            event.mask = 0x01u;
            ok = duospool_input_push(d->machine, &event, 1u) == DUOSPOOL_OK;
        }
        ok = ok && duospool_snapshot(d->machine, good + LF_STATE_HOST_AT, LF_STATE_HOST_BYTES, out, size) == DUOSPOOL_OK;
    }
    lf_direct_release(d);
    free(d);
    return ok;
}

/* the four statuses a reload is judged by, in the order they are observed and printed */
enum { LF_RELOAD_PREVIOUS, LF_RELOAD_CURRENT, LF_RELOAD_REFUSED, LF_RELOAD_KEPT, LF_RELOADS };

/* A second lf_load replaces the spare a restore lands in as well as the live machine, and a refused one replaces neither. One
 * instance loads the content and then the same content with its last byte changed: the state of the first load is refused, and the
 * state of the second restores, also after a load that is refused. Each restore comes after further frames, so it has something to
 * bring back. Returns NULL, or the name of the step that failed. */
static const char *lf_check_reload(const uint8_t *rom, size_t rom_size, uint8_t *video, int16_t *audio, lf_status *observed)
{
    static const char config[] = "duospool-hucard-default";
    lf_instance *inst = lf_ct_open(rom, rom_size, config);
    uint8_t *other = (uint8_t *)malloc(rom_size);
    uint8_t *first = NULL;
    uint8_t *second = NULL;
    uint8_t *before = NULL;
    const char *failed = "reload_setup";
    size_t size = 0u;

    if (inst == NULL || other == NULL || lf_get_snapshot_size(inst, &size) != LF_OK) {
        goto done;
    }
    memcpy(other, rom, rom_size);
    other[rom_size - 1u] ^= 0x01u;
    first = lf_ct_capture(inst, size);
    if (first == NULL || lf_ct_load(inst, other, rom_size, config) != LF_OK) {
        goto done;
    }
    second = lf_ct_capture(inst, size);
    if (second == NULL || memcmp(first, second, size) == 0 || !lf_ct_hold(inst, 0u, 3u, video, audio)) {
        goto done;
    }
    before = lf_ct_capture(inst, size);
    if (before == NULL) {
        goto done;
    }
    failed = "reload_previous";
    observed[LF_RELOAD_PREVIOUS] = lf_restore_snapshot(inst, first, size);
    if (observed[LF_RELOAD_PREVIOUS] != LF_INVALID_ARGUMENT || !lf_captures_bytes(inst, before, size)) {
        goto done;
    }
    failed = "reload_current";
    observed[LF_RELOAD_CURRENT] = lf_restore_snapshot(inst, second, size);
    if (observed[LF_RELOAD_CURRENT] != LF_OK || !lf_ct_captures(inst, second, size, 3u)) {
        goto done;
    }
    failed = "refused_load"; /* one byte short of a whole number of banks */
    observed[LF_RELOAD_REFUSED] = lf_ct_load(inst, rom, rom_size - 1u, config);
    if (observed[LF_RELOAD_REFUSED] != LF_LIMIT_EXCEEDED || !lf_ct_hold(inst, 0u, 1u, video, audio)) {
        goto done;
    }
    failed = "refused_load_current";
    observed[LF_RELOAD_KEPT] = lf_restore_snapshot(inst, second, size);
    if (observed[LF_RELOAD_KEPT] != LF_OK || !lf_ct_captures(inst, second, size, 4u)) {
        goto done;
    }
    failed = NULL;

done:
    lf_destroy(&inst);
    free(before);
    free(second);
    free(first);
    free(other);
    return failed;
}

/* what a refused restore can leave different in the live session, one bit per name, printed in this order */
#define LF_LS_RESTORE 0x01u /* the capture straight after the attempt */
#define LF_LS_VIDEO 0x02u
#define LF_LS_AUDIO 0x04u
#define LF_LS_COUNTERS 0x08u
#define LF_LS_BYTES 0x10u /* the capture after the frame, which holds the machine time */

static const char *const lf_ls_names[] = {"restore", "video", "audio", "counters", "bytes"};

/* One frame of both sessions, then a capture of each. Returns what differs; a control that cannot advance or capture is a
 * difference too. *want is the control's frame. */
static uint32_t lf_state_step(lf_instance *live, lf_instance *control, size_t size, uint8_t *video, int16_t *audio,
                              struct lf_ct_frame *want)
{
    struct lf_ct_frame got;
    uint8_t *captured;
    uint32_t differs = 0u;

    lf_ct_advance(live, video, audio, &got);
    lf_ct_advance(control, video, audio, want);
    differs |= got.video_valid != want->video_valid || memcmp(got.video, want->video, sizeof got.video) != 0 ? LF_LS_VIDEO : 0u;
    differs |= got.audio_valid != want->audio_valid || got.samples != want->samples ||
                       memcmp(got.audio, want->audio, sizeof got.audio) != 0
                   ? LF_LS_AUDIO
                   : 0u;
    differs |= want->status != LF_OK || got.status != want->status || got.sampled_buttons != want->sampled_buttons ||
                       got.cumulative_units != want->cumulative_units
                   ? LF_LS_COUNTERS
                   : 0u;
    captured = lf_ct_capture(control, size);
    differs |= captured == NULL || !lf_captures_bytes(live, captured, size) ? LF_LS_BYTES : 0u;
    free(captured);
    return differs;
}

/* The refusals run on a live session and a control that never sees any attempt, and no restore is accepted by either before the
 * last refusal, so only the comparison of the two can notice a write into the live machine: a pad level is queued on both before
 * every attempt, and after it both advance one frame. The good state restores into another instance first, and into the live one
 * only after the refusals. */
static int lf_check_state_refusals(const uint8_t *rom, size_t rom_size)
{
    lf_instance *live = NULL;
    lf_instance *control = NULL;
    lf_instance *scratch = NULL;
    lf_instance *console = NULL;
    lf_instance *unloaded = NULL;
    uint8_t *video = (uint8_t *)malloc(LF_EXTENT);
    int16_t *audio = (int16_t *)malloc((size_t)LF_AUDIO_CAP * sizeof *audio);
    uint8_t *good = NULL;
    uint8_t *base = NULL;
    uint8_t *before = NULL;
    uint8_t *rows = NULL;
    uint8_t *canary = NULL;
    struct lf_ct_frame got;
    struct lf_ct_frame want;
    lf_status observed[LF_ROWS];
    lf_status unloaded_status;
    lf_status short_status;
    lf_status next_status;
    lf_status older_status;
    lf_status good_status;
    lf_status reload[LF_RELOADS];
    const char *reload_failed;
    size_t size = 0u;
    size_t other = 0u;
    size_t extent;
    uint64_t reached;
    uint64_t units = 0u;
    uint32_t differs;
    uint8_t *row;
    unsigned i;
    int code = 2;

    if (video == NULL || audio == NULL) {
        fprintf(stderr, "libfuturo_fitcheck: out of memory\n");
        goto done;
    }
    code = 1;
    /* the adapter accepts a state less than one line past a frame boundary, which holds only while every step of the core is shorter */
    if (ds_max_step_mclk() >= LF_LINE_MCLK) {
        code = lf_state_fail("step_bound");
        goto done;
    }
    live = lf_ct_open(rom, rom_size, "duospool-hucard-default");
    control = lf_ct_open(rom, rom_size, "duospool-hucard-default");
    scratch = lf_ct_open(rom, rom_size, "duospool-hucard-default");
    console = lf_ct_open(rom, rom_size, "duospool-hucard-pc-engine");
    if (live == NULL || control == NULL || scratch == NULL || console == NULL || lf_create(LF_PROFILE_ID, NULL, &unloaded) != LF_OK ||
        lf_get_snapshot_size(live, &size) != LF_OK || size < LF_STATE_HOST_AT + LF_STATE_HOST_BYTES + LF_STATE_SEAL_BYTES) {
        code = lf_state_fail("setup");
        goto done;
    }
    good = lf_ct_capture(live, size);
    canary = (uint8_t *)malloc(size);
    rows = (uint8_t *)calloc(LF_ROWS, size + 1u);
    if (good == NULL || canary == NULL || rows == NULL || lf_restore_snapshot(scratch, good, size) != LF_OK) {
        code = lf_state_fail("good_state");
        goto done;
    }
    /* the good state lies in the past of both sessions from here on; the base of the host block rows is taken two frames in, where a
     * line is carried and the frame index is high enough for a counter to fall short of it */
    for (i = 0u; i < 4u; i++) {
        if (i == 2u) {
            base = lf_ct_capture(live, size);
        }
        if (lf_state_step(live, control, size, video, audio, &want) != 0u) {
            code = lf_state_fail("advance");
            goto done;
        }
    }
    if (base == NULL || lf_u32(base + LF_STATE_HOST_AT + LF_STATE_CARRY_LEN_AT) == 0u ||
        lf_u32(base + LF_STATE_HOST_AT + LF_STATE_CARRY_LEN_AT) > LF_CARRY_MAX - 8u ||
        lf_u32(base + LF_STATE_HOST_AT + LF_STATE_CARRY_AT + LF_CARRY_FRAME_AT) < 3u ||
        lf_u16(base + LF_STATE_HOST_AT + LF_STATE_CARRY_AT + LF_CARRY_WIDTH_AT) > 682u - 2u) {
        code = lf_state_fail("base_state");
        goto done;
    }
    before = lf_ct_capture(live, size);
    if (before == NULL || memcmp(before, good, size) == 0) {
        code = lf_state_fail("before_equals_good");
        goto done;
    }

    /* unloaded and NULL calls, then a capture one byte short of room */
    unloaded_status = lf_get_snapshot_size(unloaded, &other);
    if (unloaded_status != LF_INVALID_ARGUMENT || lf_capture_snapshot(unloaded, canary, size) != LF_INVALID_ARGUMENT ||
        lf_restore_snapshot(unloaded, good, size) != LF_INVALID_ARGUMENT ||
        lf_get_snapshot_size(NULL, &other) != LF_INVALID_ARGUMENT || lf_get_snapshot_size(live, NULL) != LF_INVALID_ARGUMENT ||
        lf_capture_snapshot(NULL, canary, size) != LF_INVALID_ARGUMENT ||
        lf_capture_snapshot(live, NULL, size) != LF_INVALID_ARGUMENT ||
        lf_restore_snapshot(NULL, good, size) != LF_INVALID_ARGUMENT ||
        lf_restore_snapshot(live, NULL, size) != LF_INVALID_ARGUMENT ||
        /* the session and the pointer are judged before the length, which is one byte too long here */
        lf_restore_snapshot(unloaded, rows, size + 1u) != LF_INVALID_ARGUMENT ||
        lf_restore_snapshot(live, NULL, size + 1u) != LF_INVALID_ARGUMENT) {
        code = lf_state_fail("unloaded");
        goto done;
    }
    memset(canary, 0xA5, size);
    short_status = lf_capture_snapshot(live, canary, size - 1u);
    for (i = 0u; i < size && canary[i] == 0xA5u; i++) {
    }
    if (short_status != LF_BUFFER_TOO_SMALL || i != size) {
        code = lf_state_fail("short_capture");
        goto done;
    }

    /* one buffer per refused restore, each a state with one thing wrong: the host block rows from base, the others from the good one */
    for (i = 0u; i < LF_ROW_PENDING; i++) {
        memcpy(rows + (size_t)i * (size + 1u), good, size);
    }
    lf_state_host_rows(rows, size, base);
    rows[(size_t)LF_ROW_DAMAGED * (size + 1u) + size / 2u] ^= 0x01u;
    lf_state_flip(rows + (size_t)LF_ROW_BUILD * (size + 1u), size, LF_STATE_BUILD_AT);
    lf_state_flip(rows + (size_t)LF_ROW_TARGET * (size + 1u), size, LF_STATE_TARGET_AT);
    lf_state_set_units(rows + (size_t)LF_ROW_COUNTER * (size + 1u), size, LF_SESSION_UNITS + 1u);
    /* the other console's state restores where it was taken, so only the console can refuse it here */
    row = rows + (size_t)LF_ROW_CONSOLE * (size + 1u);
    if (lf_capture_snapshot(console, row, size) != LF_OK || lf_restore_snapshot(console, row, size) != LF_OK) {
        code = lf_state_fail("console_state");
        goto done;
    }
    if (!lf_unwritten_state(rom, rom_size, good, size, scratch, 0, rows + (size_t)LF_ROW_QUEUED * (size + 1u))) {
        code = lf_state_fail("queued_state");
        goto done;
    }
    if (!lf_unwritten_state(rom, rom_size, good, size, scratch, 1, rows + (size_t)LF_ROW_MID_FRAME * (size + 1u))) {
        code = lf_state_fail("mid_frame_state");
        goto done;
    }
    for (i = 0u; i < LF_ROWS; i++) {
        extent = i == LF_ROW_LONG ? size + 1u : (i == LF_ROW_TRUNCATED ? size - 1u : size);
        /* one button of the pad, another one from row to row, so a refusal that drops the queued level shows */
        if (!lf_ct_input(live, 1u << (i % 8u)) || !lf_ct_input(control, 1u << (i % 8u))) {
            code = lf_state_fail("row_input");
            goto done;
        }
        free(before);
        before = lf_ct_capture(control, size);
        if (before == NULL) {
            code = lf_state_fail("row_capture");
            goto done;
        }
        observed[i] = lf_restore_snapshot(live, rows + (size_t)i * (size + 1u), extent);
        if (observed[i] != (i == LF_ROW_LONG ? LF_LIMIT_EXCEEDED : LF_INVALID_ARGUMENT)) {
            code = lf_state_fail(lf_row_names[i]);
            goto done;
        }
        /* a capture that changed straight away is noted and the frame still runs, so that the report shows what follows from it */
        differs = lf_captures_bytes(live, before, size) ? 0u : LF_LS_RESTORE;
        differs |= lf_state_step(live, control, size, video, audio, &want);
        if (differs != 0u) {
            printf("LF_STATE FAIL reason=live_changed row=%s differs=", lf_row_names[i]);
            lf_print_bits(differs, lf_ls_names, (unsigned)(sizeof lf_ls_names / sizeof lf_ls_names[0]));
            printf("\n");
            code = 1;
            goto done;
        }
        units = want.cumulative_units;
    }

    /* a refusal that reaches the spare machine leaves nothing in it that the next restore keeps */
    if (lf_restore_snapshot(live, rows + (size_t)LF_ROW_MID_FRAME * (size + 1u), size) != LF_INVALID_ARGUMENT) {
        code = lf_state_fail("restore_after_mid_frame");
        goto done;
    }
    good_status = lf_restore_snapshot(live, good, size);
    if (good_status != LF_OK || !lf_ct_captures(live, good, size, units)) {
        code = lf_state_fail("restore_after_mid_frame");
        goto done;
    }
    /* the accepted restore continues as the session the state was taken from, which a new one is */
    lf_destroy(&control);
    control = lf_ct_open(rom, rom_size, "duospool-hucard-default");
    if (control == NULL) {
        code = lf_state_fail("setup");
        goto done;
    }
    for (i = 0u; i < 3u; i++) {
        lf_ct_advance(live, video, audio, &got);
        lf_ct_advance(control, video, audio, &want);
        if (want.status != LF_OK || lf_ct_differences(&got, &want, units + i + 1u) != 0u) {
            code = lf_state_fail("continuation");
            goto done;
        }
    }

    /* the session counter: one advance is left after a state that says 999,999, and an older state does not give it back */
    row = rows;
    memcpy(row, good, size);
    lf_state_set_units(row, size, LF_SESSION_UNITS - 1u);
    if (lf_restore_snapshot(scratch, row, size) != LF_OK) {
        code = lf_state_fail("counter_restore");
        goto done;
    }
    lf_ct_advance(scratch, video, audio, &got);
    reached = got.cumulative_units;
    if (got.status != LF_OK || reached != LF_SESSION_UNITS) {
        code = lf_state_fail("counter_reached");
        goto done;
    }
    lf_ct_advance(scratch, video, audio, &got);
    next_status = got.status;
    if (next_status != LF_LIMIT_EXCEEDED || lf_restore_snapshot(scratch, good, size) != LF_OK) {
        code = lf_state_fail("counter_limit");
        goto done;
    }
    lf_ct_advance(scratch, video, audio, &got);
    older_status = got.status;
    if (older_status != LF_LIMIT_EXCEEDED) {
        code = lf_state_fail("counter_after_older_restore");
        goto done;
    }

    reload_failed = lf_check_reload(rom, rom_size, video, audio, reload);
    if (reload_failed != NULL) {
        code = lf_state_fail(reload_failed);
        goto done;
    }

    printf("LF_STATE_REFUSAL ok unloaded=%s short_capture=%s", lf_status_name(unloaded_status), lf_status_name(short_status));
    for (i = 0u; i < LF_ROWS; i++) {
        printf(" %s=%s", lf_row_names[i], lf_status_name(observed[i]));
    }
    printf(" restore_after_mid_frame=%s", lf_status_name(good_status));
    printf(" previous_load=%s reloaded=%s refused_load=%s after_refused_load=%s", lf_status_name(reload[LF_RELOAD_PREVIOUS]),
           lf_status_name(reload[LF_RELOAD_CURRENT]), lf_status_name(reload[LF_RELOAD_REFUSED]), lf_status_name(reload[LF_RELOAD_KEPT]));
    printf(" live_unchanged=1 evidence=E0-repeatability-only\n");
    printf("LF_STATE_COUNTER ok saved=%llu cumulative=%llu next=%s after_older_restore=%s evidence=E0-repeatability-only\n",
           (unsigned long long)(LF_SESSION_UNITS - 1u), (unsigned long long)reached, lf_status_name(next_status),
           lf_status_name(older_status));
    code = 0;

done:
    lf_destroy(&live);
    lf_destroy(&control);
    lf_destroy(&scratch);
    lf_destroy(&console);
    lf_destroy(&unloaded);
    free(rows);
    free(canary);
    free(before);
    free(base);
    free(good);
    free(audio);
    free(video);
    return code;
}

/* ---- the capture refusals: a session that no state describes ---- */

/* the frame index that the fault builds of the negatives stage spoil: the third advance after a load */
#define LF_CR_FRAME 3u

static int lf_capture_fail(const char *reason)
{
    printf("LF_CAPTURE_REFUSAL FAIL reason=%s\n", reason);
    return 1;
}

/* A capture after a failed run, or after a frame whose video was not taken in, must be refused. The product adapter has no seam
 * for such a fault, so fault names a build made from a mutated adapter. The unmutated build accepts this capture and fails here,
 * which shows that the refusal of the mutated one comes from the fault. */
static int lf_check_capture_refusal(const uint8_t *rom, size_t rom_size, const char *fault)
{
    lf_instance *inst = lf_ct_open(rom, rom_size, "duospool-hucard-default");
    uint8_t *video = (uint8_t *)malloc(LF_EXTENT);
    int16_t *audio = (int16_t *)malloc((size_t)LF_AUDIO_CAP * sizeof *audio);
    uint8_t *state = NULL;
    struct lf_ct_frame frame;
    lf_status status;
    size_t size = 0u;
    size_t i;
    int code = 2;

    if (video == NULL || audio == NULL) {
        fprintf(stderr, "libfuturo_fitcheck: out of memory\n");
        goto done;
    }
    if (inst == NULL || lf_get_snapshot_size(inst, &size) != LF_OK ||
        size < LF_STATE_HOST_AT + LF_STATE_HOST_BYTES + LF_STATE_SEAL_BYTES) {
        code = lf_capture_fail("setup");
        goto done;
    }
    state = (uint8_t *)malloc(size);
    if (state == NULL) {
        fprintf(stderr, "libfuturo_fitcheck: out of memory\n");
        goto done;
    }
    for (i = 1u; i < LF_CR_FRAME; i++) {
        lf_ct_advance(inst, video, audio, &frame);
        if (frame.status != LF_OK || frame.video_valid == 0u) {
            code = lf_capture_fail("advance");
            goto done;
        }
    }
    /* before the spoiled frame the session captures, and carries a line that can go stale */
    if (lf_capture_snapshot(inst, state, size) != LF_OK || !lf_ct_carries(state)) {
        code = lf_capture_fail("before_fault");
        goto done;
    }
    lf_ct_advance(inst, video, audio, &frame); /* the spoiled frame, whatever it reports */
    memset(state, 0xA5, size);
    status = lf_capture_snapshot(inst, state, size);
    if (status == LF_OK) {
        code = lf_capture_fail("capture_accepted");
        goto done;
    }
    for (i = 0u; i < size && state[i] == 0xA5u; i++) {
    }
    if (status != LF_INVALID_ARGUMENT || i != size) {
        code = lf_capture_fail("refusal_status_or_bytes");
        goto done;
    }
    printf("LF_CAPTURE_REFUSAL ok fault=%s\n", fault);
    code = 0;

done:
    lf_destroy(&inst);
    free(state);
    free(audio);
    free(video);
    return code;
}

/* ---- the continuation across two processes and two builds: the states are files ---- */

/* DIR/state-CONFIG-POINT.bin. The directory is the caller's and is never printed. */
static int lf_cf_path(char *out, size_t capacity, const char *dir, unsigned c, unsigned p)
{
    int length = snprintf(out, capacity, "%s/state-%s-%s.bin", dir, lf_ct_configs[c], lf_ct_point_names[p]);

    return length > 0 && (size_t)length < capacity;
}

/* a state file in a heap buffer with room for one byte more than a state, or NULL when it cannot be read */
static uint8_t *lf_cf_load(const char *dir, unsigned c, unsigned p, size_t size, size_t *length)
{
    char path[4096];
    uint8_t *data;
    FILE *file;

    if (!lf_cf_path(path, sizeof path, dir, c, p)) {
        return NULL;
    }
    file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    data = (uint8_t *)malloc(size + 1u);
    if (data != NULL) {
        *length = fread(data, 1u, size + 1u, file);
        if (ferror(file) != 0) {
            free(data);
            data = NULL;
        }
    }
    fclose(file);
    return data;
}

static int lf_cf_save(const char *dir, unsigned c, unsigned p, const uint8_t *state, size_t size)
{
    char path[4096];
    FILE *file;
    int ok;

    if (!lf_cf_path(path, sizeof path, dir, c, p)) {
        return 0;
    }
    file = fopen(path, "wb");
    if (file == NULL) {
        return 0;
    }
    ok = fwrite(state, 1u, size, file) == size;
    return fclose(file) == 0 && ok;
}

/* the writing and the reading process print these two lines alike, so their logs can be compared byte for byte */
static void lf_cf_frame(unsigned c, unsigned p, unsigned index, const struct lf_ct_frame *frame)
{
    char video[65];
    char audio[65];

    hex32(frame->video, video);
    hex32(frame->audio, audio);
    printf("LF_CF config=%s point=%s frame=%u status=%s valid=%u%u sampled=%u units=%llu samples=%zu video=%s audio=%s\n",
           lf_ct_configs[c], lf_ct_point_names[p], index, lf_status_name(frame->status), (unsigned)frame->video_valid,
           (unsigned)frame->audio_valid, (unsigned)frame->sampled_buttons, (unsigned long long)frame->cumulative_units, frame->samples,
           video, audio);
}

static void lf_cf_final(unsigned c, unsigned p, const uint8_t *state, size_t size)
{
    uint8_t digest[32];
    char hex[65];

    ds_sha256(state, size, digest);
    hex32(digest, hex);
    printf("LF_CF_FINAL config=%s point=%s state=%s\n", lf_ct_configs[c], lf_ct_point_names[p], hex);
}

static int lf_cf_fail(unsigned c, unsigned p, const char *reason)
{
    printf("LF_CF FAIL config=%s point=%s reason=%s\n", lf_ct_configs[c], lf_ct_point_names[p], reason);
    return 1;
}

/* one source run per configuration: save the state of every point, then print what the source did after each of them */
static int lf_continuation_write(const uint8_t *rom, size_t rom_size, const char *dir)
{
    uint8_t *video = (uint8_t *)malloc(LF_EXTENT);
    int16_t *audio = (int16_t *)malloc((size_t)LF_AUDIO_CAP * sizeof *audio);
    struct lf_ct_run *run = (struct lf_ct_run *)calloc(1u, sizeof *run);
    unsigned c;
    unsigned p;
    unsigned i;
    int code = 2;

    if (video == NULL || audio == NULL || run == NULL) {
        fprintf(stderr, "libfuturo_fitcheck: out of memory\n");
        goto done;
    }
    for (c = 0u; c < LF_CT_CONFIGS; c++) {
        lf_ct_run_release(run);
        if (!lf_ct_source(rom, rom_size, lf_ct_configs[c], video, audio, run)) {
            printf("LF_CF FAIL config=%s reason=source\n", lf_ct_configs[c]);
            code = 1;
            goto done;
        }
        for (p = 0u; p < LF_CT_POINTS; p++) {
            if (!lf_cf_save(dir, c, p, run->at_point[p], run->size)) {
                fprintf(stderr, "libfuturo_fitcheck: cannot write a state file\n");
                goto done;
            }
            for (i = lf_ct_points[p]; i < lf_ct_points[p] + LF_CT_AFTER; i++) {
                lf_cf_frame(c, p, i, &run->source[i]);
            }
            lf_cf_final(c, p, run->at_end[p], run->size);
        }
    }
    code = 0;

done:
    if (run != NULL) {
        lf_ct_run_release(run);
    }
    free(run);
    free(audio);
    free(video);
    return code;
}

/* each file into a fresh instance of its own configuration: capture it again, then continue it */
static int lf_continuation_read(const uint8_t *rom, size_t rom_size, const char *dir)
{
    uint8_t *video = (uint8_t *)malloc(LF_EXTENT);
    int16_t *audio = (int16_t *)malloc((size_t)LF_AUDIO_CAP * sizeof *audio);
    lf_instance *target = NULL;
    uint8_t *state = NULL;
    uint8_t *last = NULL;
    struct lf_ct_frame got;
    size_t size = 0u;
    size_t length = 0u;
    unsigned c;
    unsigned p;
    unsigned i;
    int code = 2;

    if (video == NULL || audio == NULL) {
        fprintf(stderr, "libfuturo_fitcheck: out of memory\n");
        goto done;
    }
    for (c = 0u; c < LF_CT_CONFIGS; c++) {
        for (p = 0u; p < LF_CT_POINTS; p++) {
            target = lf_ct_open(rom, rom_size, lf_ct_configs[c]);
            if (target == NULL || lf_get_snapshot_size(target, &size) != LF_OK) {
                code = lf_cf_fail(c, p, "load");
                goto done;
            }
            state = lf_cf_load(dir, c, p, size, &length);
            if (state == NULL) {
                fprintf(stderr, "libfuturo_fitcheck: cannot read a state file\n");
                code = 2;
                goto done;
            }
            if (lf_restore_snapshot(target, state, length) != LF_OK) {
                code = lf_cf_fail(c, p, "restore");
                goto done;
            }
            if (!lf_captures_bytes(target, state, size)) {
                code = lf_cf_fail(c, p, "recapture");
                goto done;
            }
            for (i = lf_ct_points[p]; i < lf_ct_points[p] + LF_CT_AFTER; i++) {
                if (i != lf_ct_points[p] && !lf_ct_follow(target, i)) {
                    code = lf_cf_fail(c, p, "input");
                    goto done;
                }
                lf_ct_advance(target, video, audio, &got);
                lf_cf_frame(c, p, i, &got);
            }
            last = lf_ct_capture(target, size);
            if (last == NULL) {
                code = lf_cf_fail(c, p, "final");
                goto done;
            }
            lf_cf_final(c, p, last, size);
            free(last);
            free(state);
            last = NULL;
            state = NULL;
            lf_destroy(&target);
        }
    }
    code = 0;

done:
    lf_destroy(&target);
    free(last);
    free(state);
    free(audio);
    free(video);
    return code;
}

/* Every file must be refused by a running session of its own configuration, so a console mismatch can never be the reason, and the
 * session must capture the same bytes afterwards. All eight are tried before the verdict; accepted counts those that restored. */
static int lf_continuation_refuse(const uint8_t *rom, size_t rom_size, const char *dir)
{
    uint8_t *video = (uint8_t *)malloc(LF_EXTENT);
    int16_t *audio = (int16_t *)malloc((size_t)LF_AUDIO_CAP * sizeof *audio);
    lf_instance *target = NULL;
    uint8_t *state = NULL;
    uint8_t *before = NULL;
    size_t size = 0u;
    size_t length = 0u;
    lf_status status;
    unsigned accepted = 0u;
    unsigned states = 0u;
    int wrong = 0;
    unsigned c;
    unsigned p;
    int code = 2;

    if (video == NULL || audio == NULL) {
        fprintf(stderr, "libfuturo_fitcheck: out of memory\n");
        goto done;
    }
    for (c = 0u; c < LF_CT_CONFIGS; c++) {
        for (p = 0u; p < LF_CT_POINTS; p++) {
            target = lf_ct_open(rom, rom_size, lf_ct_configs[c]);
            if (target == NULL || lf_get_snapshot_size(target, &size) != LF_OK || !lf_ct_hold(target, 0u, 3u, video, audio)) {
                code = lf_cf_fail(c, p, "load");
                goto done;
            }
            state = lf_cf_load(dir, c, p, size, &length);
            if (state == NULL) {
                fprintf(stderr, "libfuturo_fitcheck: cannot read a state file\n");
                goto done;
            }
            before = lf_ct_capture(target, size);
            if (before == NULL) {
                code = lf_cf_fail(c, p, "capture");
                goto done;
            }
            status = lf_restore_snapshot(target, state, length);
            accepted += status == LF_OK ? 1u : 0u;
            wrong |= status != LF_INVALID_ARGUMENT || !lf_captures_bytes(target, before, size);
            states++;
            free(before);
            free(state);
            before = NULL;
            state = NULL;
            lf_destroy(&target);
        }
    }
    printf("LF_CONTINUATION_REFUSED %s states=%u accepted=%u\n", wrong ? "FAIL" : "ok", states, accepted);
    code = wrong ? 1 : 0;

done:
    lf_destroy(&target);
    free(before);
    free(state);
    free(audio);
    free(video);
    return code;
}

static const char lf_usage[] = "usage: libfuturo_fitcheck --rom PATH [--frames 60] [--check-contract] [--continuation] "
                               "[--continuation-quick] [--continuation-write DIR | --continuation-read DIR | --continuation-refuse DIR] "
                               "[--check-state-refusals] [--check-capture-refusal failed-run|stale-carry] [--dump-pcm FILE] "
                               "| --check-sizes ROM_A ROM_B | --check-resampler\n";

int main(int argc, char **argv)
{
    const char *rom_path = NULL;
    const char *size_a = NULL;
    const char *size_b = NULL;
    const char *dump_path = NULL;
    int check_resampler = 0;
    int16_t *native = NULL;
    int16_t *expected = NULL;
    size_t native_frames = 0u;
    size_t expected_frames = 0u;
    unsigned frames = LF_SCHEDULE_FRAMES;
    int check_contract = 0;
    unsigned continuation_configurations = 0u;
    int (*continuation_files)(const uint8_t *, size_t, const char *) = NULL;
    const char *states_dir = NULL;
    int check_state_refusals = 0;
    const char *capture_fault = NULL;
    int check_sizes = 0;
    uint8_t *rom = NULL;
    size_t rom_size = 0u;
    lf_instance *inst = NULL;
    lf_instance *unloaded = NULL;
    lf_profile profile;
    lf_load_request load_request;
    lf_load_result load_result;
    lf_input input;
    lf_run_request run_request;
    lf_run_result run_result;
    uint8_t video_buf[LF_EXTENT];
    int16_t audio_buf[LF_AUDIO_CAP];
    uint8_t media_scratch[16];
    lf_media_info media_info;
    size_t snapshot_size = 0u;
    struct lf_direct direct;
    struct ds_sha256 adapter_audio_hasher;
    struct ds_sha256 direct_audio_hasher;
    uint8_t adapter_frame_digest[32];
    uint8_t direct_frame_digest[32];
    uint8_t adapter_audio_digest[32];
    uint8_t direct_audio_digest[32];
    char adapter_frame_hex[65];
    char direct_frame_hex[65];
    char adapter_audio_hex[65];
    char direct_audio_hex[65];
    unsigned min_frames = 0u;
    unsigned max_frames = 0u;
    unsigned long long total_frames = 0u;
    unsigned i;
    uint32_t scheduled_mask = 0u;
    uint32_t capability[8];
    int neutral_code = -1;
    int held_code = -1;
    int released_code = -1;
    int rgb_ok = 1;
    int audio_nonzero = 0;
    int code = 2;
    int j;

    for (j = 1; j < argc; j++) {
        const char *arg = argv[j];
        const char *next = j + 1 < argc ? argv[j + 1] : NULL;

        if (strcmp(arg, "--rom") == 0 && next != NULL) {
            rom_path = next;
            j++;
        } else if (strcmp(arg, "--frames") == 0 && next != NULL) {
            char *end = NULL;
            unsigned long value;

            /* only the fixed 60-frame contract is supported, so an unsupported count can never exit 0 with a log the gate
             * checker rejects (IN-05): reject a sign, trailing text, an overflow and any other value before running */
            if (next[0] == '-' || next[0] == '\0') {
                fprintf(stderr, "libfuturo_fitcheck: --frames must be exactly %u\n", LF_SCHEDULE_FRAMES);
                return 2;
            }
            value = strtoul(next, &end, 10);
            if (end == next || *end != '\0' || value != (unsigned long)LF_SCHEDULE_FRAMES) {
                fprintf(stderr, "libfuturo_fitcheck: --frames must be exactly %u\n", LF_SCHEDULE_FRAMES);
                return 2;
            }
            frames = (unsigned)value;
            j++;
        } else if (strcmp(arg, "--check-contract") == 0) {
            check_contract = 1;
        } else if (strcmp(arg, "--continuation") == 0) {
            continuation_configurations = LF_CT_CONFIGS;
        } else if (strcmp(arg, "--continuation-quick") == 0) {
            continuation_configurations = 1u;
        } else if (strcmp(arg, "--continuation-write") == 0 && next != NULL) {
            continuation_files = lf_continuation_write;
            states_dir = next;
            j++;
        } else if (strcmp(arg, "--continuation-read") == 0 && next != NULL) {
            continuation_files = lf_continuation_read;
            states_dir = next;
            j++;
        } else if (strcmp(arg, "--continuation-refuse") == 0 && next != NULL) {
            continuation_files = lf_continuation_refuse;
            states_dir = next;
            j++;
        } else if (strcmp(arg, "--check-state-refusals") == 0) {
            check_state_refusals = 1;
        } else if (strcmp(arg, "--check-capture-refusal") == 0 && next != NULL &&
                   (strcmp(next, "failed-run") == 0 || strcmp(next, "stale-carry") == 0)) {
            capture_fault = next;
            j++;
        } else if (strcmp(arg, "--check-sizes") == 0 && j + 2 < argc) {
            size_a = argv[j + 1];
            size_b = argv[j + 2];
            check_sizes = 1;
            j += 2;
        } else if (strcmp(arg, "--dump-pcm") == 0 && next != NULL) {
            dump_path = next;
            j++;
        } else if (strcmp(arg, "--check-resampler") == 0) {
            check_resampler = 1;
        } else {
            fputs(lf_usage, stderr);
            return 2;
        }
    }
    if (check_resampler) {
        return lf_check_resampler();
    }
    if (check_sizes) {
        if (size_a == NULL || size_b == NULL) {
            fputs(lf_usage, stderr);
            return 2;
        }
        return lf_check_sizes(size_a, size_b);
    }
    if (rom_path == NULL) {
        fputs(lf_usage, stderr);
        return 2;
    }
    if (!read_rom(rom_path, &rom, &rom_size)) {
        fprintf(stderr, "libfuturo_fitcheck: cannot read %s\n", rom_path);
        return 2;
    }
    if (rom_size == 0u) {
        fprintf(stderr, "libfuturo_fitcheck: empty ROM %s\n", rom_path);
        free(rom);
        return 2;
    }
    if (check_contract) {
        code = lf_contract_checks(rom, rom_size);
        free(rom);
        return code;
    }
    if (continuation_configurations != 0u) {
        code = lf_check_continuation(rom, rom_size, continuation_configurations);
        free(rom);
        return code;
    }
    if (continuation_files != NULL) {
        code = continuation_files(rom, rom_size, states_dir);
        free(rom);
        return code;
    }
    if (check_state_refusals) {
        code = lf_check_state_refusals(rom, rom_size);
        free(rom);
        return code;
    }
    if (capture_fault != NULL) {
        code = lf_check_capture_refusal(rom, rom_size, capture_fault);
        free(rom);
        return code;
    }
    if (dump_path != NULL) {
        code = lf_dump_pcm(rom, rom_size, dump_path);
        free(rom);
        return code;
    }
    memset(&direct, 0, sizeof direct);
    direct.video_sink = (uint8_t *)aligned_alloc(DUOSPOOL_SINK_ALIGN, (size_t)LF_VIDEO_CAP);
    direct.pcm_sink = (uint8_t *)aligned_alloc(DUOSPOOL_SINK_ALIGN, LF_PCM_BYTES);
    native = (int16_t *)malloc((size_t)LF_SCHEDULE_FRAMES * 2u * LF_PCM_FRAMES * sizeof *native);
    if (direct.video_sink == NULL || direct.pcm_sink == NULL || native == NULL) {
        fprintf(stderr, "libfuturo_fitcheck: out of memory\n");
        free(native);
        lf_direct_release(&direct);
        free(rom);
        return 2;
    }
    memset(media_scratch, 0, sizeof media_scratch);
    memset(&media_info, 0, sizeof media_info);

    /* ---- the static profile and capability queries (no instance involved) ---- */
    memset(&profile, 0, sizeof profile);
    profile.struct_size = sizeof profile;
    if (lf_get_profile(LF_PROFILE_ID, NULL, &profile) != LF_OK) {
        printf("LF_RESULT FAIL reason=profile\n");
        code = 1;
        goto done;
    }
    printf("LF_PROFILE ok profile=%s core=%s build=%s api=%u behavior=%u config=%s geometry=%ux%u format=%s bytes-per-pixel=%u "
           "audio=%s rate=%u/%u channels=%u fps=%u/%u input-mask=%u input-sampling=%s work/call=%u guest/session=%u quantum=%u "
           "overshoot=%u min-stride=%zu max-audio-samples=%zu media-extent=%zu max-content=%zu\n",
           profile.profile_id, profile.core_id, profile.build_id, profile.api_revision, profile.behavior_revision,
           profile.effective_configuration_id, profile.video_width, profile.video_height, lf_video_format_name(profile.video_format),
           profile.video_bytes_per_pixel, lf_audio_name(profile.audio_encoding, profile.audio_layout), profile.audio_rate_numerator,
           profile.audio_rate_denominator, profile.audio_channels, profile.frame_rate_numerator, profile.frame_rate_denominator,
           profile.input_mask, lf_input_sampling_name(profile.input_sampling), profile.max_work_units, profile.max_guest_units,
           profile.atomic_quantum_units, profile.max_overshoot_units, profile.min_video_stride_bytes,
           profile.max_audio_samples_per_call, profile.media_extent_bytes, profile.max_content_bytes);
    if (!lf_capability_pair(LF_CAP_LOGICAL_INPUT, LF_OK, 1u, &capability[0]) ||
        !lf_capability_pair(LF_CAP_BOUNDED_EXECUTION, LF_OK, 1u, &capability[1]) ||
        !lf_capability_pair(LF_CAP_SOFTWARE_VIDEO, LF_OK, 1u, &capability[2]) ||
        !lf_capability_pair(LF_CAP_AUDIO, LF_OK, 1u, &capability[3]) ||
        !lf_capability_pair(LF_CAP_IN_MEMORY_MEDIA_COPY, LF_UNSUPPORTED, 0u, &capability[4]) ||
        !lf_capability_pair(LF_CAP_SNAPSHOT, LF_OK, 1u, &capability[5]) ||
        !lf_capability_pair(LF_CAP_HARDWARE_VIDEO, LF_UNSUPPORTED, 0u, &capability[6]) ||
        !lf_capability_pair(LF_CAP_CONCURRENT_USE, LF_UNSUPPORTED, 0u, &capability[7]) ||
        !lf_snapshot_supported("duospool-hucard-default") || !lf_snapshot_supported("duospool-hucard-pc-engine")) {
        printf("LF_RESULT FAIL reason=capability\n");
        code = 1;
        goto done;
    }
    printf("LF_CAPABILITY ok logical_input=%u bounded_execution=%u software_video=%u audio=%u media=%u snapshot=%u hardware_video=%u "
           "concurrent=%u\n",
           capability[0], capability[1], capability[2], capability[3], capability[4], capability[5], capability[6], capability[7]);

    /* ---- the adapter path: create, load, then one advance per frame ---- */
    if (lf_create(LF_PROFILE_ID, NULL, &inst) != LF_OK) {
        printf("LF_RESULT FAIL reason=create\n");
        code = 1;
        goto done;
    }
    memset(&load_request, 0, sizeof load_request);
    load_request.struct_size = sizeof load_request;
    load_request.content_data = rom;
    load_request.content_size_bytes = rom_size;
    load_request.configuration_id = NULL;
    memset(&load_result, 0, sizeof load_result);
    if (lf_load(inst, &load_request, &load_result) != LF_OK) {
        printf("LF_RESULT FAIL reason=load\n");
        code = 1;
        goto done;
    }
    printf("LF_LOAD ok loaded=%u bytes=%zu config=%s\n", load_result.loaded, load_result.content_size_bytes,
           load_result.effective_configuration_id);

    /* ---- the direct path: boot, skip the boot frame, then one advance per frame ---- */
    if (!lf_direct_boot(&direct, rom, rom_size) || !lf_direct_skip_boot_frame(&direct)) {
        printf("LF_RESULT FAIL reason=direct_boot\n");
        code = 1;
        goto done;
    }

    ds_sha256_init(&adapter_audio_hasher);
    ds_sha256_init(&direct_audio_hasher);
    for (i = 0u; i < frames; i++) {
        size_t adapter_samples;
        size_t audio_index;
        /* --frames is validated to equal LF_SCHEDULE_FRAMES, so the schedule index is always in range (IN-06) */
        uint32_t mask = lf_schedule[i];

        /* one mask per advance, pushed only when the schedule changes; frame 0 (neutral) pushes nothing at load */
        if (mask != scheduled_mask) {
            memset(&input, 0, sizeof input);
            input.struct_size = sizeof input;
            input.buttons = mask;
            if (lf_set_input(inst, &input) != LF_OK) {
                printf("LF_RESULT FAIL reason=input\n");
                code = 1;
                goto done;
            }
            scheduled_mask = mask;
        }
        if (!lf_direct_set_mask(&direct, mask)) {
            printf("LF_RESULT FAIL reason=direct_input\n");
            code = 1;
            goto done;
        }
        memset(&run_request, 0, sizeof run_request);
        run_request.struct_size = sizeof run_request;
        run_request.work_units = 1u;
        run_request.video_data = video_buf;
        run_request.video_capacity_bytes = sizeof video_buf;
        run_request.video_stride_bytes = LF_STRIDE;
        run_request.audio_data = audio_buf;
        run_request.audio_capacity_samples = LF_AUDIO_CAP;
        memset(&run_result, 0, sizeof run_result);
        if (lf_advance(inst, &run_request, &run_result) != LF_OK) {
            printf("LF_RESULT FAIL reason=advance\n");
            code = 1;
            goto done;
        }
        /* the adapter's copy bound and the declared per-call ceiling must agree on every advance (WR-01) */
        if (run_result.audio_produced_samples > profile.max_audio_samples_per_call) {
            printf("LF_RESULT FAIL reason=audio_over_max\n");
            code = 1;
            goto done;
        }
        if (i == 0u) {
            printf("LF_RUN ok requested=%u actual=%u cumulative=%llu overshoot=%u sampled=%u stop=%s time-unit=%s core-ticks-valid=%u "
                   "video=%s %ux%u stride=%zu extent=%zu audio=%s rate=%u/%u channels=%u samples=%zu\n",
                   run_result.requested_units, run_result.actual_units, (unsigned long long)run_result.cumulative_units,
                   run_result.overshoot_units, run_result.sampled_buttons, lf_stop_name(run_result.stop_reason),
                   lf_time_unit_name(run_result.time_unit), run_result.core_ticks_valid,
                   lf_video_format_name(run_result.video_format), run_result.video_width, run_result.video_height,
                   run_result.video_stride_bytes, run_result.video_extent_bytes,
                   lf_audio_name(run_result.audio_encoding, run_result.audio_layout), run_result.audio_rate_numerator,
                   run_result.audio_rate_denominator, run_result.audio_channels, run_result.audio_produced_samples);
            /* the media refusals, observed on the loaded instance, then the unloaded snapshot case */
            {
                lf_status copy_status = lf_copy_media(inst, media_scratch, sizeof media_scratch, &media_info);
                lf_status import_status = lf_import_media(inst, "duospool-none", media_scratch, sizeof media_scratch);

                if (copy_status != LF_UNSUPPORTED || import_status != LF_UNSUPPORTED) {
                    printf("LF_RESULT FAIL reason=refusal\n");
                    code = 1;
                    goto done;
                }
                printf("LF_REFUSAL ok copy_media=%s import_media=%s\n", lf_status_name(copy_status), lf_status_name(import_status));
            }
            if (lf_create(LF_PROFILE_ID, NULL, &unloaded) != LF_OK) {
                printf("LF_RESULT FAIL reason=create_unloaded\n");
                code = 1;
                goto done;
            }
            {
                lf_status size_status = lf_get_snapshot_size(unloaded, &snapshot_size);
                lf_status capture_status = lf_capture_snapshot(unloaded, media_scratch, sizeof media_scratch);
                lf_status restore_status = lf_restore_snapshot(unloaded, media_scratch, sizeof media_scratch);

                if (size_status != LF_INVALID_ARGUMENT || capture_status != LF_INVALID_ARGUMENT ||
                    restore_status != LF_INVALID_ARGUMENT) {
                    printf("LF_RESULT FAIL reason=unloaded\n");
                    code = 1;
                    goto done;
                }
                printf("LF_UNLOADED ok snapshot_size=%s capture=%s restore=%s\n", lf_status_name(size_status),
                       lf_status_name(capture_status), lf_status_name(restore_status));
            }
        }
        if (!lf_direct_advance(&direct)) {
            printf("LF_RESULT FAIL reason=direct_advance\n");
            code = 1;
            goto done;
        }
        ds_sha256(video_buf, sizeof video_buf, adapter_frame_digest);
        ds_sha256(direct.frame, sizeof direct.frame, direct_frame_digest);
        hex32(adapter_frame_digest, adapter_frame_hex);
        hex32(direct_frame_digest, direct_frame_hex);
        printf("LF_FRAME frame=%u digest=%s\n", i, adapter_frame_hex);
        printf("LF_DIRECT_FRAME frame=%u digest=%s\n", i, direct_frame_hex);
        if (memcmp(adapter_frame_digest, direct_frame_digest, 32u) != 0) {
            printf("LF_RESULT FAIL reason=frame_digest\n");
            code = 1;
            goto done;
        }
        if (i == 29u) {
            const uint8_t *sample = video_buf + (size_t)LF_SAMPLE_ROW * LF_STRIDE + (size_t)LF_SAMPLE_COLUMN * 3u;

            neutral_code = lf_colour_code(sample);
            /* the literal RGB24 bytes are hand-written from the GGGRRRBBB mapping, never the adapter's conversion */
            if (sample[0] != 0x92u || sample[1] != 0xB6u || sample[2] != 0xDBu) {
                rgb_ok = 0;
            }
        } else if (i == 39u) {
            const uint8_t *sample = video_buf + (size_t)LF_SAMPLE_ROW * LF_STRIDE + (size_t)LF_SAMPLE_COLUMN * 3u;

            held_code = lf_colour_code(sample);
            if (sample[0] != 0xFFu || sample[1] != 0x00u || sample[2] != 0x00u) {
                rgb_ok = 0;
            }
        } else if (i == 49u) {
            const uint8_t *sample = video_buf + (size_t)LF_SAMPLE_ROW * LF_STRIDE + (size_t)LF_SAMPLE_COLUMN * 3u;

            released_code = lf_colour_code(sample);
            if (sample[0] != 0x00u || sample[1] != 0xFFu || sample[2] != 0x00u) {
                rgb_ok = 0;
            }
        }
        adapter_samples = run_result.audio_produced_samples;
        /* IN-04: a non-zero SHA-256 digest does not prove the stream is not silent; record whether any
         * produced sample is non-zero so the checker can reject an all-zero (silent) run. */
        for (audio_index = 0u; audio_index < adapter_samples; audio_index++) {
            if (audio_buf[audio_index] != 0) {
                audio_nonzero = 1;
                break;
            }
        }
        ds_sha256_update(&adapter_audio_hasher, (const uint8_t *)audio_buf, adapter_samples * sizeof(int16_t));
        /* the direct path keeps the native stream and converts it as a whole after the last frame */
        memcpy(native + 2u * native_frames, direct.pcm, (size_t)direct.pcm_frames * 2u * sizeof(int16_t));
        native_frames += (size_t)direct.pcm_frames;
        if ((adapter_samples & 1u) != 0u) {
            printf("LF_RESULT FAIL reason=audio_samples\n");
            code = 1;
            goto done;
        }
        if ((unsigned)(adapter_samples / 2u) < min_frames || min_frames == 0u) {
            min_frames = (unsigned)(adapter_samples / 2u);
        }
        if ((unsigned)(adapter_samples / 2u) > max_frames) {
            max_frames = (unsigned)(adapter_samples / 2u);
        }
        total_frames += (unsigned long long)(adapter_samples / 2u);
    }
    expected_frames = lf_direct_output_frames(native_frames);
    expected = (int16_t *)malloc(expected_frames * 2u * sizeof *expected);
    if (expected == NULL) {
        fprintf(stderr, "libfuturo_fitcheck: out of memory\n");
        goto done;
    }
    lf_direct_resample(native, native_frames, expected);
    if (total_frames != (unsigned long long)expected_frames) {
        printf("LF_RESULT FAIL reason=audio_samples\n");
        code = 1;
        goto done;
    }
    ds_sha256_update(&direct_audio_hasher, (const uint8_t *)expected, expected_frames * 2u * sizeof *expected);
    ds_sha256_final(&adapter_audio_hasher, adapter_audio_digest);
    ds_sha256_final(&direct_audio_hasher, direct_audio_digest);
    hex32(adapter_audio_digest, adapter_audio_hex);
    hex32(direct_audio_digest, direct_audio_hex);
    if (memcmp(adapter_audio_digest, direct_audio_digest, 32u) != 0) {
        printf("LF_RESULT FAIL reason=audio_digest\n");
        code = 1;
        goto done;
    }
    printf("LF_AUDIO ok frames=%llu min=%u max=%u digest=%s nonzero=%d\n", total_frames, min_frames, max_frames,
           adapter_audio_hex, audio_nonzero);
    if (neutral_code != 0x0166 || held_code != 0x0038 || released_code != 0x01C0) {
        printf("LF_RESULT FAIL reason=input_colour\n");
        code = 1;
        goto done;
    }
    if (!rgb_ok) {
        printf("LF_RESULT FAIL reason=input_rgb\n");
        code = 1;
        goto done;
    }
    printf("LF_INPUT ok neutral_color=%04X held_color=%04X released_color=%04X\n", (unsigned)neutral_code,
           (unsigned)held_code, (unsigned)released_code);
    printf("LF_INPUT_RGB ok neutral=92b6db held=ff0000 released=00ff00\n");
    printf("LF_COMPARE ok frames=%u frame_digest_match=1 audio_digest_match=1\n", frames);

    /* both instances are destroyed before exit; a second destroy of the cleared handle is a no-op LF_OK */
    if (lf_destroy(&inst) != LF_OK) {
        printf("LF_RESULT FAIL reason=destroy\n");
        code = 1;
        goto done;
    }
    if (lf_destroy(&inst) != LF_OK) {
        printf("LF_RESULT FAIL reason=destroy_null\n");
        code = 1;
        goto done;
    }
    if (lf_destroy(&unloaded) != LF_OK) {
        printf("LF_RESULT FAIL reason=destroy_unloaded\n");
        code = 1;
        goto done;
    }
    if (lf_destroy(&unloaded) != LF_OK) {
        printf("LF_RESULT FAIL reason=destroy_unloaded_null\n");
        code = 1;
        goto done;
    }
    printf("LF_RESULT ok frames=%u evidence=E0-repeatability-only\n", frames);
    code = 0;

done:
    if (inst != NULL) {
        lf_destroy(&inst);
    }
    if (unloaded != NULL) {
        lf_destroy(&unloaded);
    }
    lf_direct_release(&direct);
    free(expected);
    free(native);
    free(rom);
    return code;
}
