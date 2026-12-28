/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * libretro.c - the libretro host adapter of DuoSpool (phase 14; LR-01, LR-02). One process-wide core: a libretro frontend dlopens the
 * module, resolves the 25 retro_* entry points by name, and drives it with one retro_run per video frame. The adapter is a host layer
 * over the public C API (include/duospool/duospool.h), except for save states: state.inc and ds_state.c reach private src/core headers.
 * It does no file or network I/O, never blocks, and keeps machine behaviour integer-only. All evidence is E0 repeatability/integration, never an accuracy or support claim.
 *
 * The frame contract: one retro_run advances to the next complete video-frame boundary with a carry-over of the next frame's line-0
 * record. The core binds the pce-hucard-2btn r1 profile with lines_per_frame 263 (59.826 fps) and presents a fixed 256x240 XRGB8888
 * surface; a DSVR display-line record fills the row named by its active_k field, left-aligned at column 0, with the rest black.
 */
#include "libretro.h"
#include "ds_libretro_limits.h"
#include "ds_aligned.h"
#include "dc_block.h"

#include <duospool/duospool.h>

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The module hides every symbol except its public surface: the 25 retro_* entry points (RETRO_API sets default visibility) and the
 * nine duospool_* public API functions (DUOSPOOL_API sets default visibility). The harness-only input diagnostic below is compiled
 * only in the test build (DS_LIBRETRO_TEST, set by the gate and sanitize presets), so a product module exports no diagnostic. */
#if defined(_WIN32)
#define DS_LIBRETRO_EXPORT extern __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
#define DS_LIBRETRO_EXPORT extern __attribute__((visibility("default")))
#else
#define DS_LIBRETRO_EXPORT extern
#endif

/* the fixed libretro surface (a frontend-visible contract) */
#define DS_LIBRETRO_WIDTH 256u
#define DS_LIBRETRO_HEIGHT 240u
/* 263 lines * 1365 master clocks per line, the 59.826 fps binding */
#define DS_LIBRETRO_FRAME_MCLK UINT64_C(358995)
/* one frame of DSVR records: (frame_lines + 1) * max record (2792) is 737088; 1 MiB is the stated sink size */
#define DS_LIBRETRO_VIDEO_CAP (1024u * 1024u)
/* the longest DSVR v1 line record, 64-byte header + 2728-byte payload; one next-frame line-0 record is carried */
#define DS_LIBRETRO_CARRY_MAX 2792u
#define DS_LIBRETRO_VIDEO_HEADER 64u
/* the PCM sink: one 8-byte frame (u32 left, then u32 right) per 192 master clocks; 2048 frames covers one 263-line frame plus overshoot */
#define DS_LIBRETRO_PCM_FRAMES 2048u
#define DS_LIBRETRO_PCM_BYTES ((size_t)DS_LIBRETRO_PCM_FRAMES * (size_t)DUOSPOOL_PCM_FRAME_BYTES)
/* the plain unsigned sum of the six PSG channels (src/core/ds_psg.h): the top of the s16 map */
#define DS_LIBRETRO_PCM_MAX_AMPLITUDE UINT64_C(6094848)

/* the console option: one v0 core option, the first value is the default. The two labels bind bit 6 of an input-port read ($1000) to
 * 0 (TurboGrafx-16) or 1 (PC Engine). The labels name behaviour only and carry no region or support claim. */
#define DS_CONSOLE_KEY "duospool_console"
#define DS_CONSOLE_LABEL_TG16 "TurboGrafx-16"
#define DS_CONSOLE_LABEL_PCE "PC Engine"
#define DS_CONSOLE_D6_TG16 "0"
#define DS_CONSOLE_D6_PCE "1"
static const struct retro_variable ds_core_options[2] = {
    {DS_CONSOLE_KEY, "Console (applies after a restart); " DS_CONSOLE_LABEL_TG16 "|" DS_CONSOLE_LABEL_PCE},
    {NULL, NULL},
};

/* the pce-hucard-2btn r1 bindings; lines_per_frame is 263 for the libretro 59.826 fps contract. The first entry is the
 * TurboGrafx-16 value; ds_boot_machine overrides it from the console choice on every boot. */
static const duospool_binding ds_bindings[7] = {
    {"io_1000_d6_value", DS_CONSOLE_D6_TG16}, {"io_1000_d7_value", "1"}, {"lines_per_frame", "263"}, {"psg_tick_divisor", "6"},
    {"content_byte_order", "pce"}, {"content_copier_header", "refuse"}, {"powerup_policy", "zero"},
};

/* the 2-button pad descriptors: B = I, A = II, SELECT, START = RUN, then the D-pad; a NULL description terminates the array */
static struct retro_input_descriptor ds_input_descriptors[9] = {
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_B, "I"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_A, "II"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_SELECT, "Select"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_START, "Run"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_UP, "Up"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_RIGHT, "Right"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_DOWN, "Down"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_LEFT, "Left"},
    {0u, 0u, 0u, 0u, NULL},
};

struct ds_libretro_state {
    int loaded;
    void *machine_mem;
    size_t machine_mem_size;
    duospool_machine *machine;
    void *scratch_mem; /* a second instance block, made at content load: a state load is judged in it and allocates nothing */
    uint8_t *content;
    size_t content_len;
    uint8_t *video_sink;
    uint8_t *pcm_sink;
    uint32_t frame[DS_LIBRETRO_WIDTH * DS_LIBRETRO_HEIGHT];
    int16_t pcm_buf[2u * DS_LIBRETRO_PCM_FRAMES];
    struct ds_dc_state dc_l; /* the delivered stream's per-channel DC blocker, saved and restored with the state */
    struct ds_dc_state dc_r;
    uint8_t carry[DS_LIBRETRO_CARRY_MAX];
    size_t carry_len;
    uint64_t frame_index;
    uint64_t machine_time;
    uint32_t last_mask;
    int have_last_mask;
    uint64_t frames_run;    /* completed retro_run calls since load/reset */
    uint32_t max_nonblack;  /* the maximum non-black pixels of a presented frame since load/reset */
    int black_warned;       /* one-shot: the black-screen ERROR has been emitted */
    int black_notice_warned; /* one-shot: the black-screen player message has been shown */
    int run_fail_warned;    /* one-shot: the failed-run ERROR has been emitted */
    int first_frame_logged;       /* one-shot: the first-frame status line has been emitted */
    int frame60_logged;           /* one-shot: the frame-60 status line has been emitted */
    int skip_active_k_logged;     /* one-shot: the active_k record-skip line has been emitted */
    int skip_bounds_logged;       /* one-shot: the payload-bounds record-skip line has been emitted */
    int malformed_record_logged;  /* one-shot: the malformed-record line has been emitted */
};

static struct ds_libretro_state g;

static retro_environment_t ds_environ;
static retro_log_printf_t ds_log;
static retro_video_refresh_t ds_video;
static retro_audio_sample_batch_t ds_audio_batch;
static retro_input_poll_t ds_input_poll;
static retro_input_state_t ds_input_state;

/* the build stamp scripts/preview-guard reads out of the module file: the build id, whether the compiler optimised, and whether the
 * harness diagnostic is compiled in. retro_load_game logs it, and that reference keeps the string in an optimised module. */
#ifndef DS_BUILD_ID
#define DS_BUILD_ID "unset"
#endif
/* DS_STAMP_OPTIMIZED is the CMake-computed value the benchmark check also uses (the last optimisation flag is -O1 or higher, -Og and
 * no flag are not optimised). __OPTIMIZE__ is not used because -Og and -O1 set it too. A build without the definition stamps 0. */
#if defined(DS_STAMP_OPTIMIZED) && DS_STAMP_OPTIMIZED == 1
#define DS_STAMP_OPT "1"
#else
#define DS_STAMP_OPT "0"
#endif
#ifdef DS_LIBRETRO_TEST
#define DS_STAMP_TEST "1"
#else
#define DS_STAMP_TEST "0"
#endif
static const char ds_build_stamp[] = "duospool-build id=" DS_BUILD_ID " opt=" DS_STAMP_OPT " test=" DS_STAMP_TEST;

/* scripts/release-preview passes DS_RELEASE_ID (tag and short commit) so that a frontend log names the build. It is text only:
 * no save state holds it, and a build without it is unchanged. */
#define DS_CORE_VERSION "0.3.0"
#ifdef DS_RELEASE_ID
#define DS_LIBRARY_VERSION DS_CORE_VERSION " " DS_RELEASE_ID
static const char ds_release_line[] = "duospool-release id=" DS_RELEASE_ID ";";
#else
#define DS_LIBRARY_VERSION DS_CORE_VERSION
#endif

/* format one diagnostic into a fixed buffer and forward it to the frontend log callback when one was provided; the text never
 * carries a file path, the repository root, HOME or TMPDIR (T-261210-01), and a NULL callback is a no-op at every call site */
static void ds_logf(enum retro_log_level level, const char *fmt, ...)
{
    char buffer[256];
    va_list args;

    if (ds_log == NULL) {
        return;
    }
    va_start(args, fmt);
    (void)vsnprintf(buffer, sizeof buffer, fmt, args);
    va_end(args);
    buffer[sizeof buffer - 1u] = '\0';
    ds_log(level, "%s", buffer);
}

static uint16_t ds_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}

static uint32_t ds_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) | ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

static uint64_t ds_u64(const uint8_t *p)
{
    return (uint64_t)ds_u32(p) | ((uint64_t)ds_u32(p + 4u) << 32u);
}

/* the first 8 bytes of a 32-byte state digest as 16 lowercase hex characters; a short prefix keeps the log line compact while still
 * showing whether the CPU advances between the first frame and frame 60. It writes at most 17 bytes (16 characters and a NUL). */
static void ds_hex16(const uint8_t digest[DUOSPOOL_DIGEST_BYTES], char out[17])
{
    static const char digits[] = "0123456789abcdef";
    size_t i;

    for (i = 0u; i < 8u; i++) {
        out[2u * i] = digits[digest[i] >> 4u];
        out[2u * i + 1u] = digits[digest[i] & 0x0Fu];
    }
    out[16] = '\0';
}

/* the 9-bit VCE colour GGGRRRBBB (green bits 8-6, red bits 5-3, blue bits 2-0), expanded by the native host's integer
 * rule (v * 255 + 3) / 7, into XRGB8888 */
static uint32_t ds_xrgb8888(uint16_t colour)
{
    uint32_t green = ((uint32_t)colour >> 6u) & 7u;
    uint32_t red = ((uint32_t)colour >> 3u) & 7u;
    uint32_t blue = (uint32_t)colour & 7u;
    uint32_t r = (red * 255u + 3u) / 7u;
    uint32_t gr = (green * 255u + 3u) / 7u;
    uint32_t b = (blue * 255u + 3u) / 7u;

    return (r << 16u) | (gr << 8u) | b;
}

/* the unipolar integer map 0 -> 0, 6,094,848 -> 32767; the adapter then removes the DC offset with ds_dc_apply (integer-only here) */
static int16_t ds_pcm_s16(uint32_t sample)
{
    return (int16_t)(((uint64_t)sample * 32767u) / DS_LIBRETRO_PCM_MAX_AMPLITUDE);
}

/* release every buffer the singleton owns and clear it; idempotent, used by unload, deinit and every load refusal */
static void ds_release(void)
{
    ds_aligned_free(g.scratch_mem);
    ds_aligned_free(g.machine_mem);
    free(g.content);
    ds_aligned_free(g.video_sink);
    ds_aligned_free(g.pcm_sink);
    memset(&g, 0, sizeof g);
}

/* resolve the console choice once per boot. The frontend text is compared against the two labels with a bounded exact match and is
 * never copied, printed or used as a format argument (T-29-01, T-29-02). A missing callback, a refused query, a NULL value, an
 * empty string or any other text fails closed to TurboGrafx-16 with source "default". */
static const char *ds_console_resolve(const char **source)
{
    struct retro_variable var;

    *source = "default";
    if (ds_environ == NULL) {
        return DS_CONSOLE_D6_TG16;
    }
    var.key = DS_CONSOLE_KEY;
    var.value = NULL;
    if (!ds_environ(RETRO_ENVIRONMENT_GET_VARIABLE, &var) || var.value == NULL) {
        return DS_CONSOLE_D6_TG16;
    }
    if (strncmp(var.value, DS_CONSOLE_LABEL_PCE, sizeof DS_CONSOLE_LABEL_PCE) == 0) {
        *source = "frontend";
        return DS_CONSOLE_D6_PCE;
    }
    if (strncmp(var.value, DS_CONSOLE_LABEL_TG16, sizeof DS_CONSOLE_LABEL_TG16) == 0) {
        *source = "frontend";
        return DS_CONSOLE_D6_TG16;
    }
    return DS_CONSOLE_D6_TG16;
}

/* boot the saved content into the allocated machine block; the content copy is the adapter's, never the frontend pointer */
static int ds_boot_machine(void)
{
    duospool_boot_request request;
    duospool_boot_result boot;
    duospool_binding bindings[7];
    const char *source;
    const char *d6;
    uint32_t status;

    d6 = ds_console_resolve(&source);
    memcpy(bindings, ds_bindings, sizeof bindings);
    bindings[0].value = d6;

    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.profile_id = "pce-hucard-2btn";
    request.profile_rev = 1u;
    request.binding_count = (uint32_t)(sizeof ds_bindings / sizeof ds_bindings[0]);
    request.bindings = bindings;
    request.mapper = "plain";
    request.byte_order = DUOSPOOL_BYTE_ORDER_PCE;
    request.header = DUOSPOOL_HEADER_NONE;
    request.content = g.content;
    request.length = g.content_len;
    memset(&boot, 0, sizeof boot);
    status = duospool_boot(g.machine_mem, g.machine_mem_size, &request, &boot);
    if (status != DUOSPOOL_OK || boot.machine == NULL) {
        const char *name = duospool_refusal_name(status);

        ds_logf(RETRO_LOG_ERROR, "duospool: boot refused status=%u (%s) field=%u size=%zu", (unsigned)status,
                name != NULL ? name : "unknown", (unsigned)boot.field_index, g.content_len);
        return 0;
    }
    g.machine = boot.machine;
    ds_logf(RETRO_LOG_INFO, "duospool: console=%s io_1000_d6_value=%s source=%s",
            d6[0] == '1' ? "pc_engine" : "turbografx16", d6, source);
    return 1;
}

/* the machine block is host memory: size and alignment come from the API, and aligned_alloc needs a multiple of the alignment.
 * A zeroed block, or NULL; *block_size receives its size */
static void *ds_alloc_instance(size_t *block_size)
{
    size_t size = duospool_machine_size();
    size_t align = duospool_machine_align();
    size_t rounded;
    void *block;

    if (size == 0u || align == 0u || (align & (align - 1u)) != 0u || size > SIZE_MAX - (align - 1u)) {
        return NULL;
    }
    rounded = ((size + align - 1u) / align) * align;
    block = ds_aligned_alloc(align, rounded);
    if (block != NULL) {
        memset(block, 0, rounded);
        *block_size = rounded;
    }
    return block;
}

static int ds_alloc_machine(void)
{
    g.machine_mem = ds_alloc_instance(&g.machine_mem_size);
    return g.machine_mem != NULL;
}

/* validate one DSVR v1 line record before any field of it is used (T-14-04): version 1, the u16 size equal to 64 plus the 8-byte-rounded
 * payload of 4 * active_w, reserved zero, the whole record inside the sink bytes, and active_w at most 682. A malformed record never
 * reaches the payload: the caller presents a black frame instead of reading past the sink. */
static int ds_record_valid(const uint8_t *record, uint64_t remaining)
{
    uint32_t active_w;
    uint32_t record_bytes;
    uint64_t payload;

    if (remaining < (uint64_t)DS_LIBRETRO_VIDEO_HEADER || record[35] != 1u) {
        return 0;
    }
    active_w = (uint32_t)ds_u16(record + 24u);
    if (active_w > 682u) {
        return 0;
    }
    payload = (((uint64_t)4u * (uint64_t)active_w) + 7u) & ~(uint64_t)7u;
    record_bytes = (uint32_t)ds_u16(record + 16u);
    if ((uint64_t)record_bytes != (uint64_t)DS_LIBRETRO_VIDEO_HEADER + payload) {
        return 0;
    }
    if ((uint64_t)record_bytes > remaining) {
        return 0;
    }
    return ds_u64(record + 56u) == 0u;
}

/* one validated DSVR v1 line record into the fixed surface: row = active_k clipped to 0..239, colours at columns 0..min(active_w,256)-1,
 * the rest black. The colour array starts at 64 + 2 * active_w of the record (the raw width, before the column clip). */
static void ds_present_record(const uint8_t *record, size_t length)
{
    uint32_t raw_w = (uint32_t)ds_u16(record + 24u);
    uint32_t active_k = (uint32_t)ds_u16(record + 28u);
    uint32_t draw_w = raw_w > DS_LIBRETRO_WIDTH ? DS_LIBRETRO_WIDTH : raw_w;
    const uint8_t *colours;
    uint32_t j;

    if (active_k == 0xFFFFu || active_k >= DS_LIBRETRO_HEIGHT) {
        /* 0xFFFF is the documented non-display line of every DSVR frame (src/core/vid.c), so it is skipped silently; a display index
         * past the surface is a record the adapter rejects, and naming it once at ERROR is what makes a black frame diagnosable. */
        if (active_k != 0xFFFFu && !g.skip_active_k_logged) {
            ds_logf(RETRO_LOG_ERROR, "duospool: video record skipped reason=active_k active_k=%u active_w=%u record_bytes=%u",
                    (unsigned)active_k, (unsigned)raw_w, (unsigned)ds_u16(record + 16u));
            g.skip_active_k_logged = 1;
        }
        return;
    }
    if (raw_w == 0u || (size_t)DS_LIBRETRO_VIDEO_HEADER + (size_t)raw_w * 4u > length) {
        if (!g.skip_bounds_logged) {
            ds_logf(RETRO_LOG_ERROR, "duospool: video record skipped reason=bounds active_k=%u active_w=%u record_bytes=%u",
                    (unsigned)active_k, (unsigned)raw_w, (unsigned)ds_u16(record + 16u));
            g.skip_bounds_logged = 1;
        }
        return;
    }
    colours = record + DS_LIBRETRO_VIDEO_HEADER + (size_t)raw_w * 2u;
    for (j = 0u; j < draw_w; j++) {
        g.frame[active_k * DS_LIBRETRO_WIDTH + j] = ds_xrgb8888(ds_u16(colours + (size_t)j * 2u));
    }
}

/* DSVR frame 0 is the boot frame: the fixture enables its background during it and its 240-line display window spans the frame
 * boundary, so frame 0 has only 225 display rows and is black. Advance past it once with no PCM sink and keep its frame 1 line-0
 * record as the first carry, so every retro_run afterwards advances exactly one complete frame and emits exactly one frame of audio. */
static int ds_skip_boot_frame(void)
{
    duospool_run_request request;
    duospool_run_result result;
    duospool_sink sink;
    uint64_t offset;
    uint32_t status;

    memset(&sink, 0, sizeof sink);
    sink.struct_size = (uint32_t)sizeof sink;
    sink.kind = DUOSPOOL_SINK_VIDEO;
    sink.capacity = DS_LIBRETRO_VIDEO_CAP;
    sink.data = g.video_sink;
    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.until_mclk = DS_LIBRETRO_FRAME_MCLK + UINT64_C(1);
    request.sink_count = 1u;
    request.sinks = &sink;
    memset(&result, 0, sizeof result);
    status = duospool_run(g.machine, &request, &result);
    if (status != DUOSPOOL_OK || result.reason != DUOSPOOL_RUN_UNTIL || sink.lost != 0u || sink.bytes > (uint64_t)DS_LIBRETRO_VIDEO_CAP) {
        const char *name = duospool_refusal_name(status);

        ds_logf(RETRO_LOG_ERROR, "duospool: boot-frame run refused status=%u (%s) reason=%u lost=%u", (unsigned)status,
                name != NULL ? name : "unknown", (unsigned)result.reason, (unsigned)sink.lost);
        return 0;
    }
    g.machine_time = result.machine_time;
    g.carry_len = 0u;
    offset = 0u;
    while (offset + (uint64_t)DS_LIBRETRO_VIDEO_HEADER <= sink.bytes) {
        const uint8_t *record = g.video_sink + (size_t)offset;
        uint32_t record_bytes;
        uint32_t frame_field;
        uint32_t line;

        if (!ds_record_valid(record, sink.bytes - offset)) {
            return 0;
        }
        record_bytes = (uint32_t)ds_u16(record + 16u);
        frame_field = ds_u32(record + 8u);
        line = (uint32_t)ds_u16(record + 12u);
        if (frame_field == 1u && line == 0u && (size_t)record_bytes <= sizeof g.carry) {
            memcpy(g.carry, record, (size_t)record_bytes);
            g.carry_len = (size_t)record_bytes;
        }
        offset += (uint64_t)record_bytes;
    }
    return 1;
}

/* one input poll per retro_run; an absolute pad level is pushed only when it changes, at the last returned machine time */
static void ds_poll_input(void)
{
    uint32_t mask = 0u;

    if (ds_input_poll != NULL) {
        ds_input_poll();
    }
    if (ds_input_state != NULL) {
        if (ds_input_state(0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_B) != 0) {
            mask |= 1u << 0;
        }
        if (ds_input_state(0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_A) != 0) {
            mask |= 1u << 1;
        }
        if (ds_input_state(0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_SELECT) != 0) {
            mask |= 1u << 2;
        }
        if (ds_input_state(0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_START) != 0) {
            mask |= 1u << 3;
        }
        if (ds_input_state(0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_UP) != 0) {
            mask |= 1u << 4;
        }
        if (ds_input_state(0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_RIGHT) != 0) {
            mask |= 1u << 5;
        }
        if (ds_input_state(0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_DOWN) != 0) {
            mask |= 1u << 6;
        }
        if (ds_input_state(0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_LEFT) != 0) {
            mask |= 1u << 7;
        }
    }
    /* libretro reports the four directions independently, but the core refuses a mask that holds UP+DOWN (0x50) or LEFT+RIGHT (0xA0)
     * with input.bits. Resolve each contradictory pair to neither direction before the push, so the rest of the pad is never dropped
     * and the core cannot keep a stale button held while the refused mask is retried. */
    if ((mask & 0x50u) == 0x50u) {
        mask &= ~0x50u;
    }
    if ((mask & 0xA0u) == 0xA0u) {
        mask &= ~0xA0u;
    }
    /* a push is needed only when the pad level changes: from an unknown (released) state to a held mask, or between two levels. The last
     * mask and the have-mask flag advance only after duospool_input_push accepts the event, so a refusal leaves the next poll to retry. */
    if ((!g.have_last_mask && mask != 0u) || (g.have_last_mask && mask != g.last_mask)) {
        duospool_input_event event;

        memset(&event, 0, sizeof event);
        event.at = g.machine_time;
        event.port = 1u;
        event.mask = mask;
        if (duospool_input_push(g.machine, &event, 1u) == DUOSPOOL_OK) {
            g.last_mask = mask;
            g.have_last_mask = 1;
        }
    }
}

/* harness-only diagnostic: the last absolute pad mask the adapter pushed, or 0 before any accepted push. Not part of the public core API;
 * the harness resolves it by dlsym to prove the host-side mapping without reading core internals. */
#ifdef DS_LIBRETRO_TEST
DS_LIBRETRO_EXPORT uint32_t duospool_libretro_last_input_mask(void)
{
    return g.have_last_mask ? g.last_mask : 0u;
}
#endif

/* ---- setters ---- */

void retro_set_environment(retro_environment_t cb)
{
    struct retro_log_callback log_callback;

    ds_environ = cb;
    /* a logger already obtained is kept: RetroArch calls this again with every query refused, and the refusal of a state load
     * comes after that call */
    if (cb == NULL) {
        ds_log = NULL;
    } else {
        memset(&log_callback, 0, sizeof log_callback);
        if (cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &log_callback) && log_callback.log != NULL) {
            ds_log = log_callback.log;
        }
        (void)cb(RETRO_ENVIRONMENT_SET_VARIABLES, (void *)ds_core_options);
    }
}

void retro_set_video_refresh(retro_video_refresh_t cb)
{
    ds_video = cb;
}

void retro_set_audio_sample(retro_audio_sample_t cb)
{
    /* the adapter emits one interleaved batch per run; the single-sample callback is accepted for API completeness and unused */
    (void)cb;
}

void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb)
{
    ds_audio_batch = cb;
}

void retro_set_input_poll(retro_input_poll_t cb)
{
    ds_input_poll = cb;
}

void retro_set_input_state(retro_input_state_t cb)
{
    ds_input_state = cb;
}

/* the one player-facing message path: a state refusal and the two failure one-shots all come through here, so the two-call order
 * lives once. Fixed literals only, nothing from a state file or a path enters a message. The extended message is preferred; a
 * frontend without it, or one that refuses it, gets the basic one */
static void ds_player_message(const char *text)
{
    struct retro_message_ext extended;
    struct retro_message basic;
    unsigned version = 0u;

    if (ds_environ == NULL || text == NULL) {
        return;
    }
    if (ds_environ(RETRO_ENVIRONMENT_GET_MESSAGE_INTERFACE_VERSION, &version) && version >= 1u) {
        memset(&extended, 0, sizeof extended);
        extended.msg = text;
        extended.duration = 4000u;
        extended.priority = 2u;
        extended.level = RETRO_LOG_WARN;
        extended.target = RETRO_MESSAGE_TARGET_ALL;
        extended.type = RETRO_MESSAGE_TYPE_NOTIFICATION;
        extended.progress = -1;
        if (ds_environ(RETRO_ENVIRONMENT_SET_MESSAGE_EXT, &extended)) {
            return;
        }
    }
    basic.msg = text;
    basic.frames = 240u;
    (void)ds_environ(RETRO_ENVIRONMENT_SET_MESSAGE, &basic);
}

#include "state.inc"

/* ---- lifecycle ---- */

void retro_init(void)
{
    /* idempotent reset: free any singleton left by a frontend that called init twice (or loaded without unloading) instead of
     * memsetting over live allocations, then clear the state. The libretro contract calls init once, so this is a robustness path. */
    ds_release();
}

/* release every buffer and clear the stored callbacks; idempotent, safe after retro_unload_game and safe to call twice */
void retro_deinit(void)
{
    ds_release();
    ds_environ = NULL;
    ds_log = NULL;
    ds_video = NULL;
    ds_audio_batch = NULL;
    ds_input_poll = NULL;
    ds_input_state = NULL;
}

unsigned retro_api_version(void)
{
    return RETRO_API_VERSION;
}

void retro_get_system_info(struct retro_system_info *info)
{
    if (info == NULL) {
        return;
    }
    memset(info, 0, sizeof *info);
    info->library_name = "duospool";
    info->library_version = DS_LIBRARY_VERSION;
    info->valid_extensions = "pce";
    info->need_fullpath = false;
}

void retro_get_system_av_info(struct retro_system_av_info *info)
{
    if (info == NULL) {
        return;
    }
    memset(info, 0, sizeof *info);
    info->geometry.base_width = DS_LIBRETRO_WIDTH;
    info->geometry.base_height = DS_LIBRETRO_HEIGHT;
    info->geometry.max_width = DS_LIBRETRO_WIDTH;
    info->geometry.max_height = DS_LIBRETRO_HEIGHT;
    /* the claim inventory withholds aspect (LED-VID-0018), so the core states no preference and the frontend applies its own
     * presentation default; a 4:3 value here would be an evidence-free presentation claim. */
    info->geometry.aspect_ratio = 0.0f;
    info->timing.fps = 59.826;
    info->timing.sample_rate = 111862.0;
}

void retro_set_controller_port_device(unsigned port, unsigned device)
{
    (void)port;
    (void)device;
}

void retro_reset(void)
{
    if (!g.loaded) {
        return;
    }
    if (!ds_boot_machine() || !ds_skip_boot_frame()) {
        /* fail closed, exactly like the load path: the re-boot left the machine in an unknown state, so release every buffer and mark
         * the core unloaded. The next retro_run is a no-op, and a stale frame index can never drive a huge catch-up run; the frontend
         * must unload and reload to continue. */
        ds_release();
        return;
    }
    /* the boot frame (DSVR frame 0) was skipped and its frame 1 line 0 is the first carry; the frontend frame counter starts at 0 */
    g.frame_index = 1u;
    g.last_mask = 0u;
    g.have_last_mask = 0;
    g.dc_l.acc = 0;
    g.dc_l.prev = 0;
    g.dc_r.acc = 0;
    g.dc_r.prev = 0;
    g.frames_run = 0u;
    g.max_nonblack = 0u;
    g.black_warned = 0;
    g.black_notice_warned = 0;
    g.run_fail_warned = 0;
    g.first_frame_logged = 0;
    g.frame60_logged = 0;
    g.skip_active_k_logged = 0;
    g.skip_bounds_logged = 0;
    g.malformed_record_logged = 0;
}

void retro_run(void)
{
    duospool_run_request request;
    duospool_run_result result;
    duospool_sink sinks[2];
    uint64_t boundary;
    uint64_t offset;
    uint32_t status;
    uint32_t pcm_frames;
    uint32_t nonblack;
    uint32_t i;
    int video_ok;
    int pcm_ok;
    uint8_t digest[DUOSPOOL_DIGEST_BYTES];
    char digest_hex[17];
    const char *digest_text;
    int have_first_record;
    uint32_t first_record_frame, first_record_line, first_record_bytes, first_record_active_w, first_record_active_k;
    int have_first_display;
    uint32_t first_display_frame, first_display_line, first_display_bytes, first_display_active_w, first_display_active_k;

    if (!g.loaded) {
        return;
    }
    have_first_record = 0;
    have_first_display = 0;
    ds_poll_input();
    /* the run boundary is the end of the frame being presented, plus one master clock to force the next line-0 fold into this call */
    boundary = (g.frame_index + UINT64_C(1)) * DS_LIBRETRO_FRAME_MCLK;
    memset(sinks, 0, sizeof sinks);
    sinks[0].struct_size = (uint32_t)sizeof sinks[0];
    sinks[0].kind = DUOSPOOL_SINK_VIDEO;
    sinks[0].capacity = DS_LIBRETRO_VIDEO_CAP;
    sinks[0].data = g.video_sink;
    sinks[1].struct_size = (uint32_t)sizeof sinks[1];
    sinks[1].kind = DUOSPOOL_SINK_PCM;
    sinks[1].capacity = DS_LIBRETRO_PCM_FRAMES;
    sinks[1].data = g.pcm_sink;
    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.until_mclk = boundary + UINT64_C(1);
    request.sink_count = 2u;
    request.sinks = sinks;
    memset(&result, 0, sizeof result);
    status = duospool_run(g.machine, &request, &result);
    /* a black surface is the fallback: a failed run, a lost record or a malformed record never reads past the sink */
    memset(g.frame, 0, sizeof g.frame);
    video_ok = status == DUOSPOOL_OK && result.reason == DUOSPOOL_RUN_UNTIL && sinks[0].lost == 0u && sinks[0].bytes <= (uint64_t)DS_LIBRETRO_VIDEO_CAP;
    pcm_ok = status == DUOSPOOL_OK && result.reason == DUOSPOOL_RUN_UNTIL && sinks[1].lost == 0u &&
             sinks[1].bytes == (uint64_t)sinks[1].count * (uint64_t)DUOSPOOL_PCM_FRAME_BYTES && sinks[1].count <= DS_LIBRETRO_PCM_FRAMES &&
             sinks[1].seq == (uint64_t)sinks[1].count + (uint64_t)sinks[1].lost;
    if (status == DUOSPOOL_OK && result.reason == DUOSPOOL_RUN_UNTIL) {
        g.machine_time = result.machine_time;
    } else if (!g.run_fail_warned) {
        const char *name = duospool_refusal_name(status);

        ds_logf(RETRO_LOG_ERROR, "duospool: run failed status=%u (%s) reason=%u frame=%llu time=%llu", (unsigned)status,
                name != NULL ? name : "unknown", (unsigned)result.reason, (unsigned long long)g.frame_index,
                (unsigned long long)g.machine_time);
        ds_player_message("DuoSpool: the emulator stopped this run. See the log.");
        g.run_fail_warned = 1;
    }
    if (video_ok) {
        if (g.carry_len > 0u) {
            ds_present_record(g.carry, g.carry_len);
            g.carry_len = 0u;
        }
        offset = 0u;
        while (offset + (uint64_t)DS_LIBRETRO_VIDEO_HEADER <= sinks[0].bytes) {
            const uint8_t *record = g.video_sink + (size_t)offset;
            uint32_t record_bytes;
            uint32_t frame_field;
            uint32_t line;

            if (!ds_record_valid(record, sinks[0].bytes - offset)) {
                if (!g.malformed_record_logged) {
                    ds_logf(RETRO_LOG_ERROR, "duospool: video record malformed offset=%llu record_bytes=%u sink_bytes=%llu",
                            (unsigned long long)offset, (unsigned)ds_u16(record + 16u), (unsigned long long)sinks[0].bytes);
                    g.malformed_record_logged = 1;
                }
                video_ok = 0;
                break;
            }
            record_bytes = (uint32_t)ds_u16(record + 16u);
            frame_field = ds_u32(record + 8u);
            line = (uint32_t)ds_u16(record + 12u);
            /* the first valid record the adapter saw in this run, captured even when it is a non-display line (active_k 0xFFFF) or
             * belongs to the next frame, so the log can say whether the guest programmed display lines at all */
            if (!have_first_record) {
                first_record_frame = frame_field;
                first_record_line = line;
                first_record_bytes = record_bytes;
                first_record_active_w = (uint32_t)ds_u16(record + 24u);
                first_record_active_k = (uint32_t)ds_u16(record + 28u);
                have_first_record = 1;
            }
            /* the first display record (active_k not the 0xFFFF non-display sentinel) tells "only non-display lines" apart from
             * "display lines programmed but black", which the first-record line alone cannot show when the first record is 0xFFFF */
            if (!have_first_display && (uint32_t)ds_u16(record + 28u) != 0xFFFFu) {
                first_display_frame = frame_field;
                first_display_line = line;
                first_display_bytes = record_bytes;
                first_display_active_w = (uint32_t)ds_u16(record + 24u);
                first_display_active_k = (uint32_t)ds_u16(record + 28u);
                have_first_display = 1;
            }
            if (frame_field == (uint32_t)g.frame_index) {
                ds_present_record(record, (size_t)record_bytes);
            } else if (frame_field == (uint32_t)(g.frame_index + UINT64_C(1)) && line == 0u && (size_t)record_bytes <= sizeof g.carry) {
                memcpy(g.carry, record, (size_t)record_bytes);
                g.carry_len = (size_t)record_bytes;
            }
            offset += (uint64_t)record_bytes;
        }
        if (!video_ok) {
            memset(g.frame, 0, sizeof g.frame);
        }
    }
    /* count the presented frame's non-black pixels once so a guest that never paints is diagnosable */
    nonblack = 0u;
    for (i = 0u; i < DS_LIBRETRO_WIDTH * DS_LIBRETRO_HEIGHT; i++) {
        if ((g.frame[i] & 0x00FFFFFFu) != 0u) {
            nonblack++;
        }
    }
    if (nonblack > g.max_nonblack) {
        g.max_nonblack = nonblack;
    }
    if (ds_video != NULL) {
        ds_video(g.frame, DS_LIBRETRO_WIDTH, DS_LIBRETRO_HEIGHT, (size_t)DS_LIBRETRO_WIDTH * 4u);
    }
    /* one s16 interleaved stereo batch per run; a short return is ignored, never retried in a loop (T-14-05). The DC blocker advances
     * for every delivered frame whenever the PCM sink was read, even with no audio callback, so a frontend without one sees the same
     * filter state as one with it. */
    if (pcm_ok) {
        pcm_frames = sinks[1].count;
        for (i = 0u; i < pcm_frames; i++) {
            const uint8_t *frame = g.pcm_sink + (size_t)i * (size_t)DUOSPOOL_PCM_FRAME_BYTES;

            g.pcm_buf[2u * i] = ds_dc_apply(&g.dc_l, ds_pcm_s16(ds_u32(frame)));
            g.pcm_buf[2u * i + 1u] = ds_dc_apply(&g.dc_r, ds_pcm_s16(ds_u32(frame + 4u)));
        }
        if (ds_audio_batch != NULL) {
            (void)ds_audio_batch(g.pcm_buf, (size_t)pcm_frames);
        }
    }
    if (status == DUOSPOOL_OK && result.reason == DUOSPOOL_RUN_UNTIL) {
        g.frame_index++;
    }
    /* after 60 completed runs a guest that never painted a pixel is named once, so a silent black screen leaves a log line */
    g.frames_run++;
    /* the first completed run names the real video state once, at ERROR when nothing painted, so a black frame is diagnosable */
    if (!g.first_frame_logged && g.frames_run == 1u) {
        if (duospool_digest(g.machine, digest) == DUOSPOOL_OK) {
            ds_hex16(digest, digest_hex);
            digest_text = digest_hex;
        } else {
            digest_text = "unavailable";
        }
        ds_logf(nonblack == 0u ? RETRO_LOG_ERROR : RETRO_LOG_INFO,
                "duospool: first frame frame=%llu nonblack=%u records=%u bytes=%llu time=%llu status=%u reason=%u video=%s digest=%s",
                (unsigned long long)g.frame_index, (unsigned)nonblack, (unsigned)sinks[0].count, (unsigned long long)sinks[0].bytes,
                (unsigned long long)g.machine_time, (unsigned)status, (unsigned)result.reason, ds_video != NULL ? "present" : "absent",
                digest_text);
        /* the first valid DSVR record, or none, at the same level: no record means the guest emitted no video, 0xFFFF means only
         * non-display lines, and an in-range active_k with active_w > 0 means display lines were programmed but stayed black */
        if (have_first_record) {
            ds_logf(nonblack == 0u ? RETRO_LOG_ERROR : RETRO_LOG_INFO,
                    "duospool: first record frame=%u line=%u active_w=%u active_k=%u record_bytes=%u",
                    (unsigned)first_record_frame, (unsigned)first_record_line, (unsigned)first_record_active_w,
                    (unsigned)first_record_active_k, (unsigned)first_record_bytes);
        } else {
            ds_logf(nonblack == 0u ? RETRO_LOG_ERROR : RETRO_LOG_INFO, "duospool: first record none");
        }
        /* the first display record, or none: with the first-record line this separates no video records, only non-display lines,
         * and display lines that were programmed but stayed black */
        if (have_first_display) {
            ds_logf(nonblack == 0u ? RETRO_LOG_ERROR : RETRO_LOG_INFO,
                    "duospool: first display record frame=%u line=%u active_w=%u active_k=%u record_bytes=%u",
                    (unsigned)first_display_frame, (unsigned)first_display_line, (unsigned)first_display_active_w,
                    (unsigned)first_display_active_k, (unsigned)first_display_bytes);
        } else {
            ds_logf(nonblack == 0u ? RETRO_LOG_ERROR : RETRO_LOG_INFO, "duospool: first display record none");
        }
        g.first_frame_logged = 1;
    }
    /* the 60th completed run names the same video state plus the running maximum, at ERROR when the current or best frame is black */
    if (!g.frame60_logged && g.frames_run == 60u) {
        if (duospool_digest(g.machine, digest) == DUOSPOOL_OK) {
            ds_hex16(digest, digest_hex);
            digest_text = digest_hex;
        } else {
            digest_text = "unavailable";
        }
        ds_logf((nonblack == 0u || g.max_nonblack == 0u) ? RETRO_LOG_ERROR : RETRO_LOG_INFO,
                "duospool: frame 60 frame=%llu nonblack=%u max_nonblack=%u records=%u bytes=%llu time=%llu status=%u reason=%u video=%s digest=%s",
                (unsigned long long)g.frame_index, (unsigned)nonblack, (unsigned)g.max_nonblack, (unsigned)sinks[0].count,
                (unsigned long long)sinks[0].bytes, (unsigned long long)g.machine_time, (unsigned)status, (unsigned)result.reason,
                ds_video != NULL ? "present" : "absent", digest_text);
        g.frame60_logged = 1;
    }
    if (!g.black_warned && g.frames_run >= 60u && g.max_nonblack == 0u) {
        ds_logf(RETRO_LOG_ERROR, "duospool: black screen frame=%llu time=%llu nonblack=0 status=%u reason=%u video=%s",
                (unsigned long long)g.frame_index, (unsigned long long)g.machine_time, (unsigned)status, (unsigned)result.reason,
                ds_video != NULL ? "present" : "absent");
        g.black_warned = 1;
    }
    /* the same fact reaches the player where they can see it, later than the 60-frame log line so a slow boot is not called a
     * failure; the flag makes it one message per load, reset only by a load or a reset */
    if (!g.black_notice_warned && !g.run_fail_warned && g.frames_run >= 300u && g.max_nonblack == 0u) {
        ds_player_message("DuoSpool: no picture after five seconds. The game may not be starting. See the log.");
        g.black_notice_warned = 1;
    }
}

void retro_cheat_reset(void)
{
}

void retro_cheat_set(unsigned index, bool enabled, const char *code)
{
    (void)index;
    (void)enabled;
    (void)code;
}

bool retro_load_game(const struct retro_game_info *game)
{
    enum retro_pixel_format fmt = RETRO_PIXEL_FORMAT_XRGB8888;

    ds_logf(RETRO_LOG_INFO, "duospool: %s", ds_build_stamp);
#ifdef DS_RELEASE_ID
    ds_logf(RETRO_LOG_INFO, "duospool: %s", ds_release_line);
#endif

    /* every refusal that can be decided before the first allocation is: a NULL game or data pointer, a zero length and content above
     * the loader cap all return false here and leave no allocated state behind; each carries its own reason token */
    if (game == NULL) {
        ds_logf(RETRO_LOG_ERROR, "duospool: load refused reason=null_game");
        return false;
    }
    if (game->data == NULL) {
        ds_logf(RETRO_LOG_ERROR, "duospool: load refused reason=null_data");
        return false;
    }
    if (game->size == 0u) {
        ds_logf(RETRO_LOG_ERROR, "duospool: load refused reason=zero_size");
        return false;
    }
    if (game->size > (size_t)DS_LIBRETRO_MAX_CONTENT) {
        ds_logf(RETRO_LOG_ERROR, "duospool: load refused reason=oversize size=%zu", (size_t)game->size);
        return false;
    }
    if (g.loaded) {
        ds_logf(RETRO_LOG_ERROR, "duospool: load refused reason=already_loaded");
        return false;
    }
    g.content = (uint8_t *)malloc((size_t)game->size);
    if (g.content == NULL) {
        ds_logf(RETRO_LOG_ERROR, "duospool: load refused reason=content_alloc size=%zu", (size_t)game->size);
        ds_release();
        return false;
    }
    memcpy(g.content, game->data, (size_t)game->size);
    g.content_len = (size_t)game->size;
    if (!ds_alloc_machine()) {
        ds_logf(RETRO_LOG_ERROR, "duospool: load refused reason=machine_alloc");
        ds_release();
        return false;
    }
    g.video_sink = (uint8_t *)ds_aligned_alloc(DUOSPOOL_SINK_ALIGN, (size_t)DS_LIBRETRO_VIDEO_CAP);
    if (g.video_sink == NULL) {
        ds_logf(RETRO_LOG_ERROR, "duospool: load refused reason=video_alloc");
        ds_release();
        return false;
    }
    g.pcm_sink = (uint8_t *)ds_aligned_alloc(DUOSPOOL_SINK_ALIGN, DS_LIBRETRO_PCM_BYTES);
    if (g.pcm_sink == NULL) {
        ds_logf(RETRO_LOG_ERROR, "duospool: load refused reason=pcm_alloc");
        ds_release();
        return false;
    }
    {
        size_t scratch_size = 0u;

        g.scratch_mem = ds_alloc_instance(&scratch_size);
    }
    if (g.scratch_mem == NULL) {
        ds_logf(RETRO_LOG_ERROR, "duospool: load refused reason=scratch_alloc");
        ds_release();
        return false;
    }
    if (!ds_boot_machine() || !ds_skip_boot_frame()) {
        ds_release();
        return false;
    }
    if (ds_environ == NULL || !ds_environ(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &fmt)) {
        ds_logf(RETRO_LOG_ERROR, "duospool: load refused reason=pixel_format");
        ds_release();
        return false;
    }
    (void)ds_environ(RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS, (void *)ds_input_descriptors);
    /* the boot frame (DSVR frame 0) was skipped and its frame 1 line 0 is the first carry; the frontend frame counter starts at 0 */
    g.frame_index = 1u;
    g.last_mask = 0u;
    g.have_last_mask = 0;
    g.dc_l.acc = 0;
    g.dc_l.prev = 0;
    g.dc_r.acc = 0;
    g.dc_r.prev = 0;
    g.frames_run = 0u;
    g.max_nonblack = 0u;
    g.black_warned = 0;
    g.black_notice_warned = 0;
    g.run_fail_warned = 0;
    g.first_frame_logged = 0;
    g.frame60_logged = 0;
    g.skip_active_k_logged = 0;
    g.skip_bounds_logged = 0;
    g.malformed_record_logged = 0;
    g.loaded = 1;
    return true;
}

bool retro_load_game_special(unsigned type, const struct retro_game_info *info, size_t num_info)
{
    (void)type;
    (void)info;
    (void)num_info;
    return false;
}

void retro_unload_game(void)
{
    ds_release();
}

unsigned retro_get_region(void)
{
    return RETRO_REGION_NTSC;
}

void *retro_get_memory_data(unsigned id)
{
    (void)id;
    return NULL;
}

size_t retro_get_memory_size(unsigned id)
{
    (void)id;
    return 0u;
}
