/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * libfuturo_adapter.c - the LibFuturo host adapter of DuoSpool (phase 15; LF-01, LF-03). It implements the pinned LibFuturo basic
 * profile (lf_get_profile, lf_get_capability, lf_create, lf_destroy, lf_load, lf_set_input, lf_advance, and the five media and
 * snapshot operations that report LF_UNSUPPORTED) over the public C API only (include/duospool/duospool.h). It includes no private
 * src/core header, does no file or network I/O, never blocks, and keeps every byte of mutable state in the lf_instance that
 * lf_create allocates, so there is no writable global. All evidence is E0 repeatability/integration, never an accuracy,
 * compatibility or adoption claim.
 *
 * The frame contract mirrors hosts/libretro/libretro.c: one lf_advance(work_units = 1) advances to the next complete frame boundary
 * with a carry-over of the next frame's line-0 record; the core binds the pce-hucard-2btn r1 profile with lines_per_frame 263
 * (59.826 fps) and the adapter presents a fixed 256x240 RGB24 surface with the active DSVR window left-aligned at column 0 and the
 * rest black. Audio leaves the adapter as 48000 Hz s16 stereo (ds_lf_resample.h); the native rate stays internal. The DSVR field
 * offsets and the integer colour/PCM rules are duplicated here on purpose (see the comment on the validator) so a bug in one host
 * conversion cannot hide behind a shared helper.
 */
#if defined(DUOSPOOL_LIBFUTURO_NAMESPACED)
#define lf_get_profile ds_lf_adapter_get_profile
#define lf_get_capability ds_lf_adapter_get_capability
#define lf_create ds_lf_adapter_create
#define lf_destroy ds_lf_adapter_destroy
#define lf_set_input ds_lf_adapter_set_input
#define lf_load ds_lf_adapter_load
#define lf_advance ds_lf_adapter_advance
#define lf_get_snapshot_size ds_lf_adapter_get_snapshot_size
#define lf_capture_snapshot ds_lf_adapter_capture_snapshot
#define lf_restore_snapshot ds_lf_adapter_restore_snapshot
#define lf_copy_media ds_lf_adapter_copy_media
#define lf_import_media ds_lf_adapter_import_media
#endif

#include "libfuturo.h"
#include "ds_libfuturo_limits.h"
#include "ds_lf_resample.h"

#include <duospool/duospool.h>

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* the build identifier a host records with its data. A provider build stamps the version and source revision with -DLF_BUILD_ID (the
 * same definition stamps LibFuturo's bridge.c) and cannot be built without it; a native build says it is unstamped. */
#if !defined(LF_BUILD_ID)
#if defined(__EMSCRIPTEN__)
#error "LF_BUILD_ID must be defined for a provider build"
#endif
#define LF_BUILD_ID "duospool-libfuturo-unstamped"
#endif

/* the fixed presented surface (a profile contract) */
#define DS_LF_WIDTH 256u
#define DS_LF_HEIGHT 240u
/* 263 lines * 1365 master clocks per line, the 59.826 fps binding */
#define DS_LF_FRAME_MCLK UINT64_C(358995)
/* one frame of DSVR records: (frame_lines + 1) * max record (2792) is 737088; 1 MiB is the stated sink size */
#define DS_LF_VIDEO_CAP (1024u * 1024u)
/* the longest DSVR v1 line record, 64-byte header + 2728-byte payload; one next-frame line-0 record is carried */
#define DS_LF_CARRY_MAX 2792u
#define DS_LF_VIDEO_HEADER 64u
/* the PCM sink: one 8-byte frame (u32 left, then u32 right) per 192 master clocks; 2048 frames covers one 263-line frame plus overshoot */
#define DS_LF_PCM_FRAMES 2048u
#define DS_LF_PCM_BYTES ((size_t)DS_LF_PCM_FRAMES * (size_t)DUOSPOOL_PCM_FRAME_BYTES)
/* the plain unsigned sum of the six PSG channels (src/core/ds_psg.h): the top of the s16 map */
#define DS_LF_PCM_MAX_AMPLITUDE UINT64_C(6094848)

/* the RGB24 surface the adapter fills: DS_LF_WIDTH * 3 bytes per row, DS_LF_HEIGHT rows */
#define DS_LF_FRAME_BYTES ((size_t)DS_LF_WIDTH * 3u * (size_t)DS_LF_HEIGHT)
/* the room of the scalar int16_t scratch buffer (stereo frames = samples / 2) */
#define DS_LF_AUDIO_SAMPLES (2u * DS_LF_PCM_FRAMES)
/* the native PCM frames one advance accepts: 1871, the safe top of one 263-line frame (1869 or 1870) */
#define DS_LF_PCM_NATIVE_MAX 1871u
/* the profile's declared per-call ceiling in scalar values: 2 * 803, the most 1871 native frames can give at 48000 Hz */
#define DS_LF_AUDIO_MAX_SAMPLES 1606u
/* the declared session bound (one guest unit per advance): ds_lf_fill_profile states it and lf_advance enforces it (WR-01) */
#define DS_LF_MAX_GUEST_UNITS 1000000u
/* the per-call audio ceiling must fit the scratch buffer, so the preflight bound and the copy bound agree (WR-01) */
_Static_assert(DS_LF_AUDIO_MAX_SAMPLES <= DS_LF_AUDIO_SAMPLES, "the declared per-call audio max must fit the scratch buffer");
_Static_assert((DS_LF_RS_DEN - 1 + (int64_t)DS_LF_PCM_NATIVE_MAX * DS_LF_RS_STEP) / DS_LF_RS_DEN <= DS_LF_AUDIO_MAX_SAMPLES / 2u,
               "the native frames one advance accepts cannot exceed the declared per-call audio max after resampling");

/* the profile and capability identifiers (static, read-only; the API is string-keyed) */
static const char LF_PROFILE_ID[] = "duospool-pce-hucard-2btn-v1";
static const char LF_CORE_ID[] = "duospool";
static const char LF_CONFIG_TG16_ID[] = "duospool-hucard-default";
static const char LF_CONFIG_PCE_ID[] = "duospool-hucard-pc-engine";

/* the pce-hucard-2btn r1 bindings; lines_per_frame is 263 for the 59.826 fps contract. The default console is
 * TurboGrafx-16, so io_1000_d6_value binds 0; PC Engine binds the same bit to 1. */
static const duospool_binding ds_lf_bindings[7] = {
    {"io_1000_d6_value", "0"}, {"io_1000_d7_value", "1"}, {"lines_per_frame", "263"}, {"psg_tick_divisor", "6"},
    {"content_byte_order", "pce"}, {"content_copier_header", "refuse"}, {"powerup_policy", "zero"},
};

/* every mutable byte of one machine lives here; lf_create allocates it and lf_destroy frees it */
struct ds_lf_instance {
    int loaded;
    void *machine_alloc; /* the caller-allocator base of the machine block (the live pointer is st->machine) */
    duospool_machine *machine;
    uint8_t *content;
    void *video_alloc; /* the caller-allocator base of video_sink */
    void *pcm_alloc;   /* the caller-allocator base of pcm_sink */
    uint8_t *video_sink;
    uint8_t *pcm_sink;
    uint8_t *frame;
    int16_t *pcm_buf;
    uint8_t carry[DS_LF_CARRY_MAX];
    size_t carry_len;
    struct ds_lf_resampler resampler; /* carries filter history and output phase across advances of one loaded session */
    uint64_t frame_index;
    uint64_t machine_time;
    uint64_t cumulative_units;
    uint32_t pending_mask;
    uint32_t last_mask;
    int have_pending;
    lf_allocate_fn allocate;
    lf_deallocate_fn deallocate;
    void *allocator_context;
};

/* the caller handle is an opaque lf_instance; the adapter's state is the ds_lf_instance it points at */
static struct ds_lf_instance *ds_lf_state(lf_instance *handle)
{
    return (struct ds_lf_instance *)(void *)handle;
}

/* the caller allocator when one was supplied, else malloc/free; used for the instance and the plain scratch buffers */
static void *ds_lf_alloc(const struct ds_lf_instance *st, size_t bytes)
{
    if (st->allocate != NULL) {
        return st->allocate(st->allocator_context, bytes);
    }
    return malloc(bytes);
}

static void ds_lf_free(const struct ds_lf_instance *st, void *allocation)
{
    if (allocation == NULL) {
        return;
    }
    if (st->deallocate != NULL) {
        st->deallocate(st->allocator_context, allocation);
    } else {
        free(allocation);
    }
}

static uint16_t ds_lf_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}

static uint32_t ds_lf_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) | ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

static uint64_t ds_lf_u64(const uint8_t *p)
{
    return (uint64_t)ds_lf_u32(p) | ((uint64_t)ds_lf_u32(p + 4u) << 32u);
}

/* the 9-bit VCE colour GGGRRRBBB (green bits 8-6, red bits 5-3, blue bits 2-0), expanded by the native host's integer
 * rule (v * 255 + 3) / 7, into 3 RGB bytes */
static void ds_lf_rgb24(uint16_t colour, uint8_t out[3])
{
    uint32_t green = ((uint32_t)colour >> 6u) & 7u;
    uint32_t red = ((uint32_t)colour >> 3u) & 7u;
    uint32_t blue = (uint32_t)colour & 7u;

    out[0] = (uint8_t)((red * 255u + 3u) / 7u);
    out[1] = (uint8_t)((green * 255u + 3u) / 7u);
    out[2] = (uint8_t)((blue * 255u + 3u) / 7u);
}

/* the unipolar integer map 0 -> 0, 6,094,848 -> 32767 (integer-only here) */
static int16_t ds_lf_pcm_s16(uint32_t sample)
{
    return (int16_t)(((uint64_t)sample * 32767u) / DS_LF_PCM_MAX_AMPLITUDE);
}

/* validate one DSVR v1 line record before any field of it is used (T-15-04): version 1, the u16 size equal to 64 plus the
 * 8-byte-rounded payload of 4 * active_w, reserved zero, the whole record inside the sink bytes, and active_w at most 682. A
 * malformed record never reaches the payload: the caller presents a black frame instead of reading past the sink. The field
 * offsets (frame at 8, line at 12, size at 16, active_w at 24, active_k at 28, version at 35, reserved at 56) are duplicated
 * from hosts/libretro/libretro.c on purpose, so the two conversion copies stay independent. */
static int ds_lf_record_valid(const uint8_t *record, uint64_t remaining)
{
    uint32_t active_w;
    uint32_t record_bytes;
    uint64_t payload;

    if (remaining < (uint64_t)DS_LF_VIDEO_HEADER || record[35] != 1u) {
        return 0;
    }
    active_w = (uint32_t)ds_lf_u16(record + 24u);
    if (active_w > 682u) {
        return 0;
    }
    payload = (((uint64_t)4u * (uint64_t)active_w) + 7u) & ~(uint64_t)7u;
    record_bytes = (uint32_t)ds_lf_u16(record + 16u);
    if ((uint64_t)record_bytes != (uint64_t)DS_LF_VIDEO_HEADER + payload) {
        return 0;
    }
    if ((uint64_t)record_bytes > remaining) {
        return 0;
    }
    return ds_lf_u64(record + 56u) == 0u;
}

/* one validated DSVR v1 line record into the adapter's RGB24 surface: row = active_k clipped to 0..239, colours at columns
 * 0..min(active_w,256)-1, the rest black. The colour array starts at 64 + 2 * active_w of the record (the raw width). */
static void ds_lf_present_record(uint8_t *surface, size_t stride, const uint8_t *record, size_t length)
{
    uint32_t raw_w = (uint32_t)ds_lf_u16(record + 24u);
    uint32_t active_k = (uint32_t)ds_lf_u16(record + 28u);
    uint32_t draw_w = raw_w > DS_LF_WIDTH ? DS_LF_WIDTH : raw_w;
    const uint8_t *colours;
    uint32_t j;

    if (active_k == 0xFFFFu || active_k >= DS_LF_HEIGHT) {
        return;
    }
    if ((size_t)DS_LF_VIDEO_HEADER + (size_t)raw_w * 4u > length) {
        return;
    }
    colours = record + DS_LF_VIDEO_HEADER + (size_t)raw_w * 2u;
    for (j = 0u; j < draw_w; j++) {
        uint8_t rgb[3];
        uint8_t *pixel = surface + (size_t)active_k * stride + (size_t)j * 3u;

        ds_lf_rgb24(ds_lf_u16(colours + (size_t)j * 2u), rgb);
        pixel[0] = rgb[0];
        pixel[1] = rgb[1];
        pixel[2] = rgb[2];
    }
}

/* allocate `bytes` through the caller allocator and return a pointer aligned to `align`, storing the allocation base in *base so
 * the matching deallocation frees the exact block the allocator returned. The caller allocator is not required to honour the
 * core's declared alignment, so over-allocate by align - 1 and align within the block (WR-02). */
static void *ds_lf_alloc_aligned(const struct ds_lf_instance *st, size_t bytes, size_t align, void **base)
{
    uintptr_t raw;
    uintptr_t aligned;
    void *mem;

    *base = NULL;
    if (align == 0u || (align & (align - 1u)) != 0u || bytes > SIZE_MAX - (align - 1u)) {
        return NULL;
    }
    mem = ds_lf_alloc(st, bytes + align - 1u);
    if (mem == NULL) {
        return NULL;
    }
    raw = (uintptr_t)mem;
    aligned = (raw + (uintptr_t)align - 1u) & ~((uintptr_t)align - 1u);
    *base = mem;
    return (void *)aligned;
}

/* the machine block is host memory: size and alignment come from the API. It is taken through the caller allocator and aligned
 * inside the over-allocated block, so a host that bounds, pools or accounts its memory sees the largest allocation too (WR-02). */
static void *ds_lf_alloc_machine(const struct ds_lf_instance *st, size_t *out_size, void **out_base)
{
    size_t size = duospool_machine_size();
    size_t align = duospool_machine_align();
    size_t rounded;
    void *mem;

    if (size == 0u || align == 0u || (align & (align - 1u)) != 0u || size > SIZE_MAX - (align - 1u)) {
        return NULL;
    }
    rounded = ((size + align - 1u) / align) * align;
    mem = ds_lf_alloc_aligned(st, rounded, align, out_base);
    if (mem == NULL) {
        return NULL;
    }
    memset(mem, 0, rounded);
    *out_size = rounded;
    return mem;
}

/* DSVR frame 0 is the boot frame: the fixture enables its background during it and its 240-line display window spans the frame
 * boundary, so frame 0 has only 225 display rows and is black. Advance past it once with no PCM sink and keep its frame 1 line-0
 * record as the first carry, so every lf_advance afterwards advances exactly one complete frame and emits one frame of audio.
 * Runs on a candidate machine without touching the committed instance state, so a rejected load leaves the previous session. */
static int ds_lf_skip_boot_frame(const struct ds_lf_instance *st, duospool_machine *machine, uint64_t *out_time, uint8_t *out_carry,
                                 size_t *out_carry_len)
{
    duospool_run_request request;
    duospool_run_result result;
    duospool_sink sink;
    uint64_t offset;
    uint32_t status;

    memset(&sink, 0, sizeof sink);
    sink.struct_size = (uint32_t)sizeof sink;
    sink.kind = DUOSPOOL_SINK_VIDEO;
    sink.capacity = DS_LF_VIDEO_CAP;
    sink.data = st->video_sink;
    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.until_mclk = DS_LF_FRAME_MCLK + UINT64_C(1);
    request.sink_count = 1u;
    request.sinks = &sink;
    memset(&result, 0, sizeof result);
    status = duospool_run(machine, &request, &result);
    if (status != DUOSPOOL_OK || result.reason != DUOSPOOL_RUN_UNTIL || sink.lost != 0u || sink.bytes > (uint64_t)DS_LF_VIDEO_CAP) {
        return 0;
    }
    *out_time = result.machine_time;
    *out_carry_len = 0u;
    offset = 0u;
    while (offset + (uint64_t)DS_LF_VIDEO_HEADER <= sink.bytes) {
        const uint8_t *record = st->video_sink + (size_t)offset;
        uint32_t record_bytes;
        uint32_t frame_field;
        uint32_t line;

        if (!ds_lf_record_valid(record, sink.bytes - offset)) {
            return 0;
        }
        record_bytes = (uint32_t)ds_lf_u16(record + 16u);
        frame_field = ds_lf_u32(record + 8u);
        line = (uint32_t)ds_lf_u16(record + 12u);
        if (frame_field == 1u && line == 0u && (size_t)record_bytes <= (size_t)DS_LF_CARRY_MAX) {
            memcpy(out_carry, record, (size_t)record_bytes);
            *out_carry_len = (size_t)record_bytes;
        }
        offset += (uint64_t)record_bytes;
    }
    return 1;
}

/* free every owned buffer but not the instance struct itself; idempotent */
static void ds_lf_release(struct ds_lf_instance *st)
{
    ds_lf_free(st, st->content);
    st->content = NULL;
    ds_lf_free(st, st->frame);
    st->frame = NULL;
    ds_lf_free(st, st->pcm_buf);
    st->pcm_buf = NULL;
    ds_lf_free(st, st->video_alloc);
    st->video_alloc = NULL;
    st->video_sink = NULL;
    ds_lf_free(st, st->pcm_alloc);
    st->pcm_alloc = NULL;
    st->pcm_sink = NULL;
    ds_lf_free(st, st->machine_alloc);
    st->machine_alloc = NULL;
    st->machine = NULL;
    st->loaded = 0;
}

/* an unknown profile or configuration is unsupported; NULL selects TurboGrafx-16 */
static int ds_lf_known(const char *profile_id, const char *configuration_id)
{
    if (profile_id == NULL || strcmp(profile_id, LF_PROFILE_ID) != 0) {
        return 0;
    }
    if (configuration_id != NULL && strcmp(configuration_id, LF_CONFIG_TG16_ID) != 0 &&
        strcmp(configuration_id, LF_CONFIG_PCE_ID) != 0) {
        return 0;
    }
    return 1;
}

static void ds_lf_fill_profile(lf_profile *p, const char *configuration_id)
{
    memset(p, 0, sizeof *p);
    p->struct_size = sizeof(lf_profile);
    p->profile_id = LF_PROFILE_ID;
    p->core_id = LF_CORE_ID;
    p->build_id = LF_BUILD_ID;
    p->api_revision = 1u;
    p->behavior_revision = 1u;
    p->input_mask = 0xFFu;
    p->max_work_units = 1u;
    p->max_guest_units = DS_LF_MAX_GUEST_UNITS;
    p->atomic_quantum_units = 1u;
    p->max_overshoot_units = 0u;
    p->time_unit = LF_TIME_FRAME;
    p->input_sampling = LF_INPUT_AT_ADVANCE_START;
    p->video_format = LF_VIDEO_RGB24;
    p->audio_encoding = LF_AUDIO_S16_NATIVE;
    p->audio_layout = LF_AUDIO_INTERLEAVED;
    p->video_width = DS_LF_WIDTH;
    p->video_height = DS_LF_HEIGHT;
    p->video_bytes_per_pixel = 3u;
    p->audio_rate_numerator = DS_LF_RS_RATE;
    p->audio_rate_denominator = 1u;
    p->audio_channels = 2u;
    p->min_video_stride_bytes = (size_t)DS_LF_WIDTH * 3u;
    p->max_audio_samples_per_call = (size_t)DS_LF_AUDIO_MAX_SAMPLES;
    p->media_extent_bytes = 0u;
    p->max_content_bytes = (size_t)DS_LIBFUTURO_MAX_CONTENT;
    p->effective_configuration_id = configuration_id;
    p->frame_rate_numerator = 59826u;
    p->frame_rate_denominator = 1000u;
}

/* ---- the static profile and capability queries ---- */

lf_status lf_get_profile(const char *profile_id, const char *configuration_id, lf_profile *out)
{
    if (out == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    /* like every other input struct, the caller declares the output size it was compiled against (IN-02); a host built against a
     * different header revision gets a refusal instead of a silent overwrite */
    if (out->struct_size != sizeof(lf_profile)) {
        return LF_INVALID_ARGUMENT;
    }
    if (!ds_lf_known(profile_id, configuration_id)) {
        return LF_UNSUPPORTED;
    }
    ds_lf_fill_profile(out, configuration_id == NULL || strcmp(configuration_id, LF_CONFIG_TG16_ID) == 0
                                ? LF_CONFIG_TG16_ID
                                : LF_CONFIG_PCE_ID);
    return LF_OK;
}

lf_status lf_get_capability(const char *profile_id, const char *configuration_id, lf_capability capability, uint32_t *supported)
{
    if (supported == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    *supported = 0u;
    if (!ds_lf_known(profile_id, configuration_id)) {
        return LF_UNSUPPORTED;
    }
    switch (capability) {
    case LF_CAP_LOGICAL_INPUT:
    case LF_CAP_BOUNDED_EXECUTION:
    case LF_CAP_SOFTWARE_VIDEO:
    case LF_CAP_AUDIO:
        *supported = 1u;
        return LF_OK;
    case LF_CAP_IN_MEMORY_MEDIA_COPY:
    case LF_CAP_SNAPSHOT:
    case LF_CAP_HARDWARE_VIDEO:
    case LF_CAP_CONCURRENT_USE:
        return LF_UNSUPPORTED;
    default:
        return LF_INVALID_ARGUMENT;
    }
}

/* ---- lifecycle ---- */

lf_status lf_create(const char *profile_id, const lf_create_options *options, lf_instance **out)
{
    struct ds_lf_instance *st;
    size_t machine_size = 0u;

    if (out == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    *out = NULL;
    if (!ds_lf_known(profile_id, NULL)) {
        return LF_UNSUPPORTED;
    }
    if (options != NULL && options->struct_size != sizeof(lf_create_options)) {
        return LF_INVALID_ARGUMENT;
    }
    if (options != NULL && ((options->allocate == NULL) != (options->deallocate == NULL))) {
        return LF_INVALID_ARGUMENT;
    }
    if (options != NULL && options->allocate != NULL) {
        st = (struct ds_lf_instance *)options->allocate(options->allocator_context, sizeof *st);
    } else {
        st = (struct ds_lf_instance *)malloc(sizeof *st);
    }
    if (st == NULL) {
        return LF_RESOURCE_EXHAUSTED;
    }
    memset(st, 0, sizeof *st);
    if (options != NULL) {
        st->allocate = options->allocate;
        st->deallocate = options->deallocate;
        st->allocator_context = options->allocator_context;
    }
    if (ds_lf_alloc_machine(st, &machine_size, &st->machine_alloc) == NULL) {
        ds_lf_free(st, st);
        return LF_RESOURCE_EXHAUSTED;
    }
    st->content = (uint8_t *)ds_lf_alloc(st, (size_t)DS_LIBFUTURO_MAX_CONTENT);
    st->frame = (uint8_t *)ds_lf_alloc(st, DS_LF_FRAME_BYTES);
    st->pcm_buf = (int16_t *)ds_lf_alloc(st, (size_t)DS_LF_AUDIO_SAMPLES * sizeof(int16_t));
    /* the core requires the sink data pointer to be 8-byte aligned; the caller allocator does not promise that, so align inside
     * the over-allocated block and keep the base for the matching deallocation (WR-02) */
    st->video_sink = (uint8_t *)ds_lf_alloc_aligned(st, (size_t)DS_LF_VIDEO_CAP, DUOSPOOL_SINK_ALIGN, &st->video_alloc);
    st->pcm_sink = (uint8_t *)ds_lf_alloc_aligned(st, DS_LF_PCM_BYTES, DUOSPOOL_SINK_ALIGN, &st->pcm_alloc);
    if (st->content == NULL || st->frame == NULL || st->pcm_buf == NULL || st->video_sink == NULL || st->pcm_sink == NULL) {
        lf_deallocate_fn dealloc = st->deallocate;
        void *actx = st->allocator_context;

        ds_lf_release(st);
        if (dealloc != NULL) {
            dealloc(actx, st);
        } else {
            free(st);
        }
        return LF_RESOURCE_EXHAUSTED;
    }
    *out = (lf_instance *)(void *)st;
    return LF_OK;
}

lf_status lf_destroy(lf_instance **owned)
{
    struct ds_lf_instance *st;
    lf_deallocate_fn dealloc;
    void *actx;

    if (owned == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    if (*owned == NULL) {
        return LF_OK;
    }
    st = ds_lf_state(*owned);
    dealloc = st->deallocate;
    actx = st->allocator_context;
    ds_lf_release(st);
    if (dealloc != NULL) {
        dealloc(actx, st);
    } else {
        free(st);
    }
    *owned = NULL;
    return LF_OK;
}

/* ---- load and input ---- */

lf_status lf_set_input(lf_instance *instance, const lf_input *input)
{
    struct ds_lf_instance *st;

    if (instance == NULL || input == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    st = ds_lf_state(instance);
    if (input->struct_size != sizeof(lf_input)) {
        return LF_INVALID_ARGUMENT;
    }
    /* the profile's input_mask is 0xFF (I, II, SELECT, RUN, UP, RIGHT, DOWN, LEFT); the core refuses contradictory pairs */
    if ((input->buttons & ~0xFFu) != 0u) {
        return LF_INVALID_ARGUMENT;
    }
    if ((input->buttons & 0x50u) == 0x50u || (input->buttons & 0xA0u) == 0xA0u) {
        return LF_INVALID_ARGUMENT;
    }
    st->pending_mask = input->buttons;
    st->have_pending = 1;
    return LF_OK;
}

lf_status lf_load(lf_instance *instance, const lf_load_request *request, lf_load_result *out)
{
    struct ds_lf_instance *st;
    duospool_boot_request boot_request;
    duospool_boot_result boot_result;
    uint8_t *new_content;
    void *new_mem;
    void *new_mem_base = NULL;
    size_t new_mem_size = 0u;
    uint8_t carry[DS_LF_CARRY_MAX];
    duospool_binding bindings[sizeof ds_lf_bindings / sizeof ds_lf_bindings[0]];
    const char *effective_configuration_id;
    size_t carry_len = 0u;
    uint64_t machine_time = 0u;
    uint32_t status;

    if (instance == NULL || request == NULL || out == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    st = ds_lf_state(instance);
    memset(out, 0, sizeof *out);
    out->struct_size = sizeof(lf_load_result);
    if (request->struct_size != sizeof(lf_load_request)) {
        return LF_INVALID_ARGUMENT;
    }
    if (request->content_data == NULL || request->content_size_bytes == 0u) {
        return LF_INVALID_ARGUMENT;
    }
    if (request->content_size_bytes > (size_t)DS_LIBFUTURO_MAX_CONTENT) {
        return LF_LIMIT_EXCEEDED;
    }
    if (!ds_lf_known(LF_PROFILE_ID, request->configuration_id)) {
        return LF_UNSUPPORTED;
    }
    effective_configuration_id = request->configuration_id == NULL || strcmp(request->configuration_id, LF_CONFIG_TG16_ID) == 0
                                     ? LF_CONFIG_TG16_ID
                                     : LF_CONFIG_PCE_ID;
    /* own a copy of the content (LC-OWN-01); the caller may release its bytes after this call */
    new_content = (uint8_t *)ds_lf_alloc(st, request->content_size_bytes);
    if (new_content == NULL) {
        return LF_RESOURCE_EXHAUSTED;
    }
    memcpy(new_content, request->content_data, request->content_size_bytes);
    new_mem = ds_lf_alloc_machine(st, &new_mem_size, &new_mem_base);
    if (new_mem == NULL) {
        ds_lf_free(st, new_content);
        return LF_RESOURCE_EXHAUSTED;
    }
    memset(&boot_request, 0, sizeof boot_request);
    boot_request.struct_size = (uint32_t)sizeof boot_request;
    boot_request.profile_id = "pce-hucard-2btn";
    boot_request.profile_rev = 1u;
    memcpy(bindings, ds_lf_bindings, sizeof bindings);
    bindings[0].value = strcmp(effective_configuration_id, LF_CONFIG_PCE_ID) == 0 ? "1" : "0";
    boot_request.binding_count = (uint32_t)(sizeof bindings / sizeof bindings[0]);
    boot_request.bindings = bindings;
    boot_request.mapper = "plain";
    boot_request.byte_order = DUOSPOOL_BYTE_ORDER_PCE;
    boot_request.header = DUOSPOOL_HEADER_NONE;
    boot_request.content = new_content;
    boot_request.length = request->content_size_bytes;
    memset(&boot_result, 0, sizeof boot_result);
    status = duospool_boot(new_mem, new_mem_size, &boot_request, &boot_result);
    if (status != DUOSPOOL_OK || boot_result.machine == NULL) {
        const char *refusal = duospool_refusal_name(status);

        ds_lf_free(st, new_content);
        ds_lf_free(st, new_mem_base);
        /* size faults are limits; every other refusal is an argument or request fault (research: lf_load mapping) */
        if (refusal != NULL && (strcmp(refusal, "load.too_large") == 0 || strcmp(refusal, "load.size_unsupported") == 0 ||
                                strcmp(refusal, "load.size_not_bank_multiple") == 0)) {
            return LF_LIMIT_EXCEEDED;
        }
        return LF_INVALID_ARGUMENT;
    }
    /* skip the boot frame on the candidate machine before committing, so a refused load keeps the previous session (LC-LOAD-01) */
    if (!ds_lf_skip_boot_frame(st, boot_result.machine, &machine_time, carry, &carry_len)) {
        ds_lf_free(st, new_content);
        ds_lf_free(st, new_mem_base);
        return LF_INVALID_ARGUMENT;
    }
    ds_lf_free(st, st->content);
    st->content = new_content;
    ds_lf_free(st, st->machine_alloc);
    st->machine_alloc = new_mem_base;
    st->machine = boot_result.machine;
    memcpy(st->carry, carry, carry_len);
    st->carry_len = carry_len;
    memset(&st->resampler, 0, sizeof st->resampler);
    st->machine_time = machine_time;
    st->frame_index = 1u;
    st->cumulative_units = 0u;
    st->pending_mask = 0u;
    st->last_mask = 0u;
    st->have_pending = 0;
    st->loaded = 1;
    out->loaded = 1u;
    out->content_size_bytes = request->content_size_bytes;
    out->effective_configuration_id = effective_configuration_id;
    return LF_OK;
}

/* ---- one frame advance ---- */

lf_status lf_advance(lf_instance *instance, const lf_run_request *request, lf_run_result *out)
{
    struct ds_lf_instance *st;
    duospool_run_request run_request;
    duospool_run_result run_result;
    duospool_sink sinks[2];
    uint64_t boundary;
    uint64_t offset;
    uint32_t status;
    uint32_t pcm_frames;
    uint32_t produced;
    uint32_t i;
    size_t row;
    size_t video_extent;
    int video_ok;
    int pcm_ok;

    if (instance == NULL || request == NULL || out == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    st = ds_lf_state(instance);
    memset(out, 0, sizeof *out);
    out->struct_size = sizeof(lf_run_result);
    if (!st->loaded) {
        return LF_INVALID_ARGUMENT;
    }
    if (request->struct_size != sizeof(lf_run_request)) {
        return LF_INVALID_ARGUMENT;
    }
    if (request->work_units == 0u) {
        return LF_INVALID_ARGUMENT;
    }
    if (request->work_units > 1u) {
        return LF_LIMIT_EXCEEDED;
    }
    /* the declared session bound is enforced before guest work (WR-01); the profile states the same value */
    if (st->cumulative_units >= (uint64_t)DS_LF_MAX_GUEST_UNITS) {
        return LF_LIMIT_EXCEEDED;
    }
    /* preflight every output span before any guest work (T-15-03, LC-LIMIT-01) */
    if (request->video_data == NULL || request->audio_data == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    if (request->video_stride_bytes < (size_t)DS_LF_WIDTH * 3u) {
        return LF_INVALID_ARGUMENT;
    }
    /* a host-supplied stride whose row extent cannot be represented must be refused before it is multiplied: on a 64-bit host a
     * stride near 2^60 wraps the product to 0, which would pass a capacity check and drive wild row writes (CR-01) */
    if (request->video_stride_bytes > SIZE_MAX / (size_t)DS_LF_HEIGHT) {
        return LF_LIMIT_EXCEEDED;
    }
    video_extent = request->video_stride_bytes * (size_t)DS_LF_HEIGHT;
    if (request->video_capacity_bytes < video_extent) {
        return LF_BUFFER_TOO_SMALL;
    }
    if (request->audio_capacity_samples < (size_t)DS_LF_AUDIO_MAX_SAMPLES) {
        return LF_BUFFER_TOO_SMALL;
    }
    /* one logical mask per advance, pushed at the last returned machine time only when it changes (LC-INPUT-01) */
    if (st->have_pending && st->pending_mask != st->last_mask) {
        duospool_input_event event;

        memset(&event, 0, sizeof event);
        event.at = st->machine_time;
        event.port = 1u;
        event.mask = st->pending_mask;
        status = duospool_input_push(st->machine, &event, 1u);
        if (status != DUOSPOOL_OK) {
            return LF_INVALID_ARGUMENT;
        }
        st->last_mask = st->pending_mask;
    }
    /* the run boundary is the end of the frame being presented, plus one master clock to force the next line-0 fold into this call */
    boundary = (st->frame_index + UINT64_C(1)) * DS_LF_FRAME_MCLK;
    memset(sinks, 0, sizeof sinks);
    sinks[0].struct_size = (uint32_t)sizeof sinks[0];
    sinks[0].kind = DUOSPOOL_SINK_VIDEO;
    sinks[0].capacity = DS_LF_VIDEO_CAP;
    sinks[0].data = st->video_sink;
    sinks[1].struct_size = (uint32_t)sizeof sinks[1];
    sinks[1].kind = DUOSPOOL_SINK_PCM;
    sinks[1].capacity = DS_LF_PCM_FRAMES;
    sinks[1].data = st->pcm_sink;
    memset(&run_request, 0, sizeof run_request);
    run_request.struct_size = (uint32_t)sizeof run_request;
    run_request.until_mclk = boundary + UINT64_C(1);
    run_request.sink_count = 2u;
    run_request.sinks = sinks;
    memset(&run_result, 0, sizeof run_result);
    status = duospool_run(st->machine, &run_request, &run_result);
    if (status != DUOSPOOL_OK || run_result.reason != DUOSPOOL_RUN_UNTIL) {
        return LF_INVALID_ARGUMENT;
    }
    st->machine_time = run_result.machine_time;
    /* a black surface is the fallback: a lost record or a malformed record never reads past the sink */
    memset(st->frame, 0, DS_LF_FRAME_BYTES);
    video_ok = sinks[0].lost == 0u && sinks[0].bytes <= (uint64_t)DS_LF_VIDEO_CAP;
    pcm_frames = (uint32_t)sinks[1].count;
    /* the native cap bounds the resampled count, so the copy cannot exceed the preflight bound: the caller guarantees
     * DS_LF_AUDIO_MAX_SAMPLES scalar values (WR-01) */
    pcm_ok = sinks[1].lost == 0u && sinks[1].bytes == (uint64_t)pcm_frames * (uint64_t)DUOSPOOL_PCM_FRAME_BYTES &&
             pcm_frames <= DS_LF_PCM_NATIVE_MAX && sinks[1].seq == (uint64_t)pcm_frames + (uint64_t)sinks[1].lost;
    if (video_ok) {
        if (st->carry_len > 0u) {
            ds_lf_present_record(st->frame, (size_t)DS_LF_WIDTH * 3u, st->carry, st->carry_len);
            st->carry_len = 0u;
        }
        offset = 0u;
        while (offset + (uint64_t)DS_LF_VIDEO_HEADER <= sinks[0].bytes) {
            const uint8_t *record = st->video_sink + (size_t)offset;
            uint32_t record_bytes;
            uint32_t frame_field;
            uint32_t line;

            if (!ds_lf_record_valid(record, sinks[0].bytes - offset)) {
                video_ok = 0;
                break;
            }
            record_bytes = (uint32_t)ds_lf_u16(record + 16u);
            frame_field = ds_lf_u32(record + 8u);
            line = (uint32_t)ds_lf_u16(record + 12u);
            if (frame_field == (uint32_t)st->frame_index) {
                ds_lf_present_record(st->frame, (size_t)DS_LF_WIDTH * 3u, record, (size_t)record_bytes);
            } else if (frame_field == (uint32_t)(st->frame_index + UINT64_C(1)) && line == 0u && (size_t)record_bytes <= (size_t)DS_LF_CARRY_MAX) {
                memcpy(st->carry, record, (size_t)record_bytes);
                st->carry_len = (size_t)record_bytes;
            }
            offset += (uint64_t)record_bytes;
        }
        if (!video_ok) {
            memset(st->frame, 0, DS_LF_FRAME_BYTES);
        }
    }
    /* copy the internal surface into the caller's span at the host stride; padding beyond 768 bytes per row stays black */
    memset(request->video_data, 0, video_extent);
    for (row = 0u; row < (size_t)DS_LF_HEIGHT; row++) {
        memcpy(request->video_data + row * request->video_stride_bytes, st->frame + row * ((size_t)DS_LF_WIDTH * 3u),
               (size_t)DS_LF_WIDTH * 3u);
    }
    /* one 48000 Hz s16 interleaved stereo batch per run; an invalid PCM batch never reaches the resampler */
    produced = 0u;
    if (pcm_ok) {
        for (i = 0u; i < pcm_frames; i++) {
            const uint8_t *pcm = st->pcm_sink + (size_t)i * (size_t)DUOSPOOL_PCM_FRAME_BYTES;

            produced += ds_lf_rs_push(&st->resampler, ds_lf_pcm_s16(ds_lf_u32(pcm)), ds_lf_pcm_s16(ds_lf_u32(pcm + 4u)),
                                      st->pcm_buf + 2u * produced);
        }
    }
    if (produced > 0u) {
        memcpy(request->audio_data, st->pcm_buf, (size_t)produced * 2u * sizeof(int16_t));
    }
    st->cumulative_units++;
    st->frame_index++;
    out->requested_units = request->work_units;
    out->actual_units = 1u;
    out->overshoot_units = 0u;
    out->sampled_buttons = st->pending_mask;
    out->video_valid = video_ok ? 1u : 0u;
    out->audio_valid = pcm_ok ? 1u : 0u;
    out->cumulative_units = st->cumulative_units;
    out->core_ticks_valid = 0u;
    out->cumulative_core_ticks = 0u;
    out->time_unit = LF_TIME_FRAME;
    out->stop_reason = LF_STOP_BUDGET_REACHED;
    out->video_format = LF_VIDEO_RGB24;
    out->audio_encoding = LF_AUDIO_S16_NATIVE;
    out->audio_layout = LF_AUDIO_INTERLEAVED;
    out->video_width = DS_LF_WIDTH;
    out->video_height = DS_LF_HEIGHT;
    out->audio_rate_numerator = DS_LF_RS_RATE;
    out->audio_rate_denominator = 1u;
    out->audio_channels = 2u;
    out->video_stride_bytes = request->video_stride_bytes;
    out->video_extent_bytes = video_extent;
    out->audio_produced_samples = (size_t)produced * 2u;
    return LF_OK;
}

/* ---- media and snapshot: unsupported (LF-02) ---- */

lf_status lf_get_snapshot_size(lf_instance *instance, size_t *required_bytes)
{
    if (instance == NULL || required_bytes == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    if (!ds_lf_state(instance)->loaded) {
        return LF_INVALID_ARGUMENT;
    }
    return LF_UNSUPPORTED;
}

lf_status lf_capture_snapshot(lf_instance *instance, uint8_t *destination, size_t capacity_bytes)
{
    (void)destination;
    (void)capacity_bytes;
    if (instance == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    if (!ds_lf_state(instance)->loaded) {
        return LF_INVALID_ARGUMENT;
    }
    return LF_UNSUPPORTED;
}

lf_status lf_restore_snapshot(lf_instance *instance, const uint8_t *source, size_t extent_bytes)
{
    (void)source;
    (void)extent_bytes;
    if (instance == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    if (!ds_lf_state(instance)->loaded) {
        return LF_INVALID_ARGUMENT;
    }
    return LF_UNSUPPORTED;
}

lf_status lf_copy_media(lf_instance *instance, uint8_t *destination, size_t capacity_bytes, lf_media_info *out)
{
    (void)destination;
    (void)capacity_bytes;
    (void)out;
    if (instance == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    return LF_UNSUPPORTED;
}

lf_status lf_import_media(lf_instance *instance, const char *identity, const uint8_t *source, size_t extent_bytes)
{
    (void)identity;
    (void)source;
    (void)extent_bytes;
    if (instance == NULL) {
        return LF_INVALID_ARGUMENT;
    }
    return LF_UNSUPPORTED;
}
