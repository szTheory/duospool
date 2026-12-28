/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */

#include "libretro.h"
#include "ds_libretro_limits.h"
#include "ds_sha256.h"
#include "ds_state.h"

#include <dlfcn.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VIDEO_WIDTH 256u
#define VIDEO_HEIGHT 240u
#define FRAME_BYTES (VIDEO_WIDTH * VIDEO_HEIGHT * 4u)
#define AUDIO_CAP_BYTES 32768u
#define CARRY_CAP 4096u
#define TRAJECTORY_FRAMES 4u

struct retro_api {
    void (*set_environment)(retro_environment_t);
    void (*set_video_refresh)(retro_video_refresh_t);
    void (*set_audio_sample)(retro_audio_sample_t);
    void (*set_audio_sample_batch)(retro_audio_sample_batch_t);
    void (*set_input_poll)(retro_input_poll_t);
    void (*set_input_state)(retro_input_state_t);
    void (*init)(void);
    void (*deinit)(void);
    bool (*load_game)(const struct retro_game_info *);
    void (*unload_game)(void);
    void (*run)(void);
    size_t (*serialize_size)(void);
    bool (*serialize)(void *, size_t);
    bool (*unserialize)(const void *, size_t);
};

struct sample {
    uint8_t video[FRAME_BYTES];
    size_t video_len;
    uint8_t audio[AUDIO_CAP_BYTES];
    size_t audio_len;
    uint64_t machine_time;
    uint8_t guest;
};

struct api_diagnostics {
    uint64_t (*time)(void);
    uint8_t (*guest)(void);
    size_t (*carry)(void *, size_t);
};

static struct retro_api api;
static struct api_diagnostics diagnostics;
static struct sample current;
static char last_log[512];
static char build_id[64];
static const char *console_option = "TurboGrafx-16";
static bool input_b;

static void log_callback(enum retro_log_level level, const char *format, ...)
{
    va_list args;

    (void)level;
    va_start(args, format);
    (void)vsnprintf(last_log, sizeof last_log, format, args);
    va_end(args);
    /* echoed so the gate can look for a path in any module line */
    printf("MODULE_LOG %s\n", last_log);
    {
        const char *stamp = strstr(last_log, "duospool-build id=");

        if (stamp != NULL) {
            size_t n = strcspn(stamp + 18, " ");

            if (n < sizeof build_id) {
                memcpy(build_id, stamp + 18, n);
                build_id[n] = '\0';
            }
        }
    }
}

static bool environment_callback(unsigned command, void *data)
{
    switch (command) {
        case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: {
            struct retro_log_callback *callback = data;

            if (callback == NULL) {
                return false;
            }
            callback->log = log_callback;
            return true;
        }
        case RETRO_ENVIRONMENT_GET_VARIABLE: {
            struct retro_variable *variable = data;

            if (variable == NULL || variable->key == NULL ||
                strcmp(variable->key, "duospool_console") != 0) {
                return false;
            }
            variable->value = console_option;
            return true;
        }
        case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
            if (data != NULL) {
                *(bool *)data = false;
            }
            return true;
        case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
        case RETRO_ENVIRONMENT_SET_VARIABLES:
            return true;
        default:
            return false;
    }
}

static void video_callback(const void *data, unsigned width, unsigned height, size_t pitch)
{
    unsigned row;

    if (data == NULL || width != VIDEO_WIDTH || height != VIDEO_HEIGHT || pitch < VIDEO_WIDTH * 4u) {
        current.video_len = 0u;
        return;
    }
    for (row = 0u; row < VIDEO_HEIGHT; row++) {
        memcpy(current.video + (size_t)row * VIDEO_WIDTH * 4u,
               (const uint8_t *)data + (size_t)row * pitch, VIDEO_WIDTH * 4u);
    }
    current.video_len = FRAME_BYTES;
}

static size_t audio_batch_callback(const int16_t *data, size_t frames)
{
    size_t bytes;

    if (frames > sizeof current.audio / (2u * sizeof *data)) {
        current.audio_len = 0u;
        return 0u;
    }
    bytes = frames * 2u * sizeof *data;
    if (data == NULL && frames != 0u) {
        current.audio_len = 0u;
        return 0u;
    }
    if (bytes != 0u) {
        memcpy(current.audio, data, bytes);
    }
    current.audio_len = bytes;
    return frames;
}

static void input_poll_callback(void)
{
}

static int16_t input_state_callback(unsigned port, unsigned device, unsigned index, unsigned id)
{
    if (port != 0u || device != RETRO_DEVICE_JOYPAD || index != 0u) {
        return 0;
    }
    if (id == RETRO_DEVICE_ID_JOYPAD_B) {
        return input_b ? 1 : 0;
    }
    return 0;
}

static int fail(const char *message)
{
    fprintf(stderr, "STATE_PROOF_FAIL %s\n", message);
    return 0;
}

static int load_symbols(void *handle)
{
#define LOAD(field, symbol)                                                                                 \
    do {                                                                                                    \
        *(void **)(&api.field) = dlsym(handle, symbol);                                                       \
        if (api.field == NULL) {                                                                            \
            fprintf(stderr, "missing symbol %s\n", symbol);                                                \
            return 0;                                                                                       \
        }                                                                                                   \
    } while (0)
#define LOAD_DIAGNOSTIC(field, symbol)                                                                      \
    do {                                                                                                    \
        *(void **)(&diagnostics.field) = dlsym(handle, symbol);                                              \
        if (diagnostics.field == NULL) {                                                                    \
            fprintf(stderr, "missing symbol %s\n", symbol);                                                \
            return 0;                                                                                       \
        }                                                                                                   \
    } while (0)

    LOAD(set_environment, "retro_set_environment");
    LOAD(set_video_refresh, "retro_set_video_refresh");
    LOAD(set_audio_sample, "retro_set_audio_sample");
    LOAD(set_audio_sample_batch, "retro_set_audio_sample_batch");
    LOAD(set_input_poll, "retro_set_input_poll");
    LOAD(set_input_state, "retro_set_input_state");
    LOAD(init, "retro_init");
    LOAD(deinit, "retro_deinit");
    LOAD(load_game, "retro_load_game");
    LOAD(unload_game, "retro_unload_game");
    LOAD(run, "retro_run");
    LOAD(serialize_size, "retro_serialize_size");
    LOAD(serialize, "retro_serialize");
    LOAD(unserialize, "retro_unserialize");
    LOAD_DIAGNOSTIC(time, "duospool_state_proof_time");
    LOAD_DIAGNOSTIC(guest, "duospool_state_proof_guest");
    LOAD_DIAGNOSTIC(carry, "duospool_state_proof_carry");
#undef LOAD_DIAGNOSTIC
#undef LOAD
    return 1;
}

static int load_content(const uint8_t *data, size_t size)
{
    struct retro_game_info game;

    memset(&game, 0, sizeof game);
    game.data = data;
    game.size = size;
    if (!api.load_game(&game)) {
        return fail("authored fixture did not load");
    }
    return 1;
}

static int run_frame(bool button_b, struct sample *out)
{
    input_b = button_b;
    memset(&current, 0, sizeof current);
    api.run();
    current.machine_time = diagnostics.time();
    current.guest = diagnostics.guest();
    if (current.video_len != FRAME_BYTES || current.audio_len == 0u || current.machine_time == 0u) {
        return fail("frame did not produce complete video, PCM, and machine time");
    }
    *out = current;
    return 1;
}

static int sample_equal(const struct sample *left, const struct sample *right)
{
    return left->video_len == right->video_len && left->audio_len == right->audio_len &&
           left->machine_time == right->machine_time && left->guest == right->guest &&
           memcmp(left->video, right->video, left->video_len) == 0 &&
           memcmp(left->audio, right->audio, left->audio_len) == 0;
}

static int pcm_meaningful(const struct sample *sample)
{
    int16_t minimum[2] = {INT16_MAX, INT16_MAX};
    int16_t maximum[2] = {INT16_MIN, INT16_MIN};
    bool nonzero[2] = {false, false};
    size_t offset;

    if (sample->audio_len < 8u || sample->audio_len % (2u * sizeof(int16_t)) != 0u) {
        return 0;
    }
    for (offset = 0u; offset < sample->audio_len; offset += 2u * sizeof(int16_t)) {
        int16_t channels[2];
        unsigned channel;

        memcpy(channels, sample->audio + offset, sizeof channels);
        for (channel = 0u; channel < 2u; channel++) {
            if (channels[channel] != 0) {
                nonzero[channel] = true;
            }
            if (channels[channel] < minimum[channel]) {
                minimum[channel] = channels[channel];
            }
            if (channels[channel] > maximum[channel]) {
                maximum[channel] = channels[channel];
            }
        }
    }
    return nonzero[0] && nonzero[1] && minimum[0] < maximum[0] && minimum[1] < maximum[1];
}

static size_t copy_carry(uint8_t out[CARRY_CAP])
{
    size_t len = diagnostics.carry(out, CARRY_CAP);

    return len <= CARRY_CAP ? len : 0u;
}

static int case_fail(const char *name, const char *message)
{
    fprintf(stderr, "STATE_PROOF_FAIL case %s: %s\n", name, message);
    return 0;
}

static int check_refusal_preserves_run(const char *name, const uint8_t *saved, size_t size,
                                       const uint8_t *candidate, size_t candidate_len,
                                       const char *expected_reason, const struct sample *control)
{
    struct sample after;
    uint64_t saved_time;
    uint8_t saved_guest;
    uint8_t saved_carry[CARRY_CAP];
    size_t carry_len;

    if (!api.unserialize(saved, size)) {
        return case_fail(name, "control state could not be restored before refusal check");
    }
    saved_time = diagnostics.time();
    saved_guest = diagnostics.guest();
    carry_len = copy_carry(saved_carry);
    memset(last_log, 0, sizeof last_log);
    if (api.unserialize(candidate, candidate_len)) {
        return case_fail(name, "invalid state was accepted");
    }
    if (strstr(last_log, expected_reason) == NULL) {
        fprintf(stderr, "expected refusal %s, got %s\n", expected_reason, last_log);
        return case_fail(name, "state refusal reason did not match");
    }
    if (diagnostics.time() != saved_time || diagnostics.guest() != saved_guest) {
        return case_fail(name, "refusal changed observable machine state");
    }
    {
        uint8_t after_carry[CARRY_CAP];
        size_t after_len = copy_carry(after_carry);

        if (after_len != carry_len || memcmp(after_carry, saved_carry, carry_len) != 0) {
            return case_fail(name, "refusal changed pending video state");
        }
    }
    if (!run_frame(false, &after) || !sample_equal(&after, control)) {
        return case_fail(name, "refusal continuation did not match its no-load control");
    }
    return 1;
}

static void put_u32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
    p[2] = (uint8_t)(value >> 16u);
    p[3] = (uint8_t)(value >> 24u);
}

/* recompute the trailing hash, so an edited file is judged by admission and not merely by the hash */
static void reseal(uint8_t *state, size_t len)
{
    ds_sha256(state, len - DS_STATE_HASH_BYTES, state + len - DS_STATE_HASH_BYTES);
}

enum edit_kind { EDIT_NONE, EDIT_ADD, EDIT_SET, EDIT_FLIP };

struct refusal_case {
    const char *name;
    enum edit_kind kind;
    size_t offset;    /* the edited field */
    uint32_t value;   /* added to or stored in the u32 there, or XORed into the byte there */
    int delta;        /* bytes appended to or removed from the file */
    size_t length;    /* an absolute candidate length, 0 = size + delta */
    int set_total;    /* store the candidate length in the header */
    int sealed;       /* recompute the hash */
    const char *expected;
};

static const struct refusal_case refusal_cases[] = {
    {"envelope", EDIT_ADD, DS_STATE_OFF_ENVELOPE, 1u, 0, 0u, 0, 1, "reason=format detail=newer"},
    {"envelope-older", EDIT_SET, DS_STATE_OFF_ENVELOPE, 1u, 0, 0u, 0, 1, "reason=format detail=older"},
    {"serial", EDIT_ADD, DS_STATE_OFF_SERIAL, 1u, 0, 0u, 0, 1, "reason=emulator detail=serial"},
    {"epoch", EDIT_ADD, DS_STATE_OFF_EPOCH, 1u, 0, 0u, 0, 1, "reason=emulator detail=epoch"},
    {"serial-other-size", EDIT_ADD, DS_STATE_OFF_SERIAL, 1u, 1, 0u, 1, 1, "reason=emulator detail=serial"},
    {"same-version-other-size", EDIT_NONE, 0u, 0u, 1, 0u, 1, 1, "reason=length detail=-"},
    {"profile", EDIT_FLIP, DS_STATE_OFF_PROFILE, 0x01u, 0, 0u, 0, 1, "reason=profile detail=-"},
    {"content", EDIT_FLIP, DS_STATE_OFF_CONTENT, 0x01u, 0, 0u, 0, 1, "reason=content detail=-"},
    {"reserved", EDIT_SET, DS_STATE_OFF_RESERVED, 1u, 0, 0u, 0, 1, "reason=invalid detail=reserved"},
    {"damaged", EDIT_FLIP, DS_STATE_OFF_CARRY, 0x01u, 0, 0u, 0, 0, "reason=damaged detail=-"},
    {"magic", EDIT_FLIP, DS_STATE_OFF_MAGIC, 0xFFu, 0, 0u, 0, 1, "reason=not_state detail=-"},
    {"length-7", EDIT_NONE, 0u, 0u, 0, 7u, 0, 0, "reason=not_state detail=-"},
    {"length-12", EDIT_NONE, 0u, 0u, 0, 12u, 0, 0, "reason=length detail=-"},
    {"truncated", EDIT_NONE, 0u, 0u, -1, 0u, 0, 0, "reason=length detail=-"},
    {"trailing", EDIT_NONE, 0u, 0u, 1, 0u, 0, 0, "reason=length detail=-"},
};

#define REFUSAL_CASES (sizeof refusal_cases / sizeof refusal_cases[0])

static int check_refusal_cases(const uint8_t *saved, size_t size, const struct sample *control)
{
    uint8_t *candidate = malloc(size + 1u);
    struct sample after;
    size_t i;

    if (candidate == NULL) {
        return fail("could not allocate refusal candidates");
    }
    /* the unmodified state, resealed, is accepted: no case below passes merely because of the hash */
    memcpy(candidate, saved, size);
    reseal(candidate, size);
    if (memcmp(candidate, saved, size) != 0 || !api.unserialize(candidate, size) || !run_frame(false, &after) ||
        !sample_equal(&after, control)) {
        free(candidate);
        return fail("the resealed unmodified state was not accepted");
    }
    for (i = 0u; i < REFUSAL_CASES; i++) {
        const struct refusal_case *c = &refusal_cases[i];
        size_t len = c->length != 0u ? c->length : (size_t)((long)size + c->delta);

        memcpy(candidate, saved, size);
        candidate[size] = 0xA5u;
        if (c->kind == EDIT_ADD) {
            uint8_t *p = candidate + c->offset;

            put_u32(p, ((uint32_t)p[0] | ((uint32_t)p[1] << 8u) | ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u)) + c->value);
        } else if (c->kind == EDIT_SET) {
            put_u32(candidate + c->offset, c->value);
        } else if (c->kind == EDIT_FLIP) {
            candidate[c->offset] = (uint8_t)(candidate[c->offset] ^ c->value);
        }
        if (c->set_total) {
            put_u32(candidate + DS_STATE_OFF_TOTAL, (uint32_t)len);
        }
        if (c->sealed) {
            reseal(candidate, len);
        }
        if (!check_refusal_preserves_run(c->name, saved, size, candidate, len, c->expected, control)) {
            free(candidate);
            return 0;
        }
    }
    free(candidate);
    return 1;
}

static int read_file(const char *path, uint8_t **data, size_t *size)
{
    FILE *file = fopen(path, "rb");
    long length;

    if (file == NULL || fseek(file, 0, SEEK_END) != 0 || (length = ftell(file)) <= 0 ||
        length > (long)DS_LIBRETRO_MAX_CONTENT ||
        fseek(file, 0, SEEK_SET) != 0) {
        if (file != NULL) {
            (void)fclose(file);
        }
        return 0;
    }
    *data = malloc((size_t)length);
    if (*data == NULL || fread(*data, 1u, (size_t)length, file) != (size_t)length) {
        free(*data);
        *data = NULL;
        (void)fclose(file);
        return 0;
    }
    *size = (size_t)length;
    (void)fclose(file);
    return 1;
}

static int check_identity_refusal(const uint8_t *issued_state, size_t size,
                                  const char *expected_reason, const uint8_t *control_content,
                                  size_t control_size, const char *console, struct sample *receipt)
{
    uint8_t *control_state;
    size_t control_state_size;
    struct sample after;

    api.unload_game();
    console_option = console;
    if (!load_content(control_content, control_size)) {
        return 0;
    }
    control_state_size = api.serialize_size();
    if (control_state_size == 0u || control_state_size != size) {
        return fail("identity control state size changed");
    }
    control_state = malloc(control_state_size);
    if (control_state == NULL || !api.serialize(control_state, control_state_size) ||
        !run_frame(false, receipt)) {
        free(control_state);
        return fail("could not prepare loaded identity control");
    }
    if (!api.unserialize(control_state, control_state_size)) {
        free(control_state);
        return fail("loaded identity control could not be restored");
    }
    memset(last_log, 0, sizeof last_log);
    if (api.unserialize(issued_state, size)) {
        free(control_state);
        return fail("state with mismatched identity was accepted");
    }
    if (strstr(last_log, expected_reason) == NULL) {
        fprintf(stderr, "expected refusal %s, got %s\n", expected_reason, last_log);
        free(control_state);
        return fail("identity refusal reason did not match");
    }
    if (!run_frame(false, &after) || !sample_equal(&after, receipt)) {
        free(control_state);
        return fail("identity refusal changed the live trajectory");
    }
    if (!api.unserialize(control_state, control_state_size)) {
        free(control_state);
        return fail("control state could not be restored after identity check");
    }
    free(control_state);
    return 1;
}

static int full_proof(int argc, char **argv)
{
    void *handle = NULL;
    uint8_t *consumer = NULL;
    uint8_t *probe = NULL;
    size_t consumer_size = 0u;
    size_t probe_size = 0u;
    size_t state_size;
    uint8_t *saved = NULL;
    uint8_t *oversized = NULL;
    struct sample before_save;
    struct sample baseline[TRAJECTORY_FRAMES];
    struct sample resumed[TRAJECTORY_FRAMES];
    struct sample wrong_continuation;
    uint8_t carry_before[CARRY_CAP];
    size_t carry_len;
    size_t i;
    int result = 1;

    if (argc != 4) {
        fprintf(stderr,
                "usage: %s MODULE consumer-io.pce io-probe.pce | --save MODULE ROM CONSOLE STATE REF | "
                "--resume MODULE ROM CONSOLE STATE REF [--no-load]\n",
                argv[0]);
        return 2;
    }
    if (!read_file(argv[2], &consumer, &consumer_size) || !read_file(argv[3], &probe, &probe_size)) {
        (void)fail("could not read authored fixture arguments");
        return 2;
    }
    handle = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (handle == NULL || !load_symbols(handle)) {
        if (handle != NULL) {
            fprintf(stderr, "%s\n", dlerror());
        }
        goto done;
    }

    api.set_environment(environment_callback);
    api.set_video_refresh(video_callback);
    api.set_audio_sample(NULL);
    api.set_audio_sample_batch(audio_batch_callback);
    api.set_input_poll(input_poll_callback);
    api.set_input_state(input_state_callback);
    api.init();
    if (!load_content(consumer, consumer_size)) {
        goto done;
    }
    state_size = api.serialize_size();
    if (state_size == 0u || state_size != api.serialize_size()) {
        (void)fail("loaded proof module did not advertise a stable nonzero size");
        goto done;
    }
    saved = malloc(state_size);
    oversized = malloc(state_size + 64u);
    if (saved == NULL || oversized == NULL) {
        (void)fail("could not allocate bounded state buffers");
        goto done;
    }
    if (!run_frame(false, &before_save) || !run_frame(false, &before_save)) {
        goto done;
    }
    if (!run_frame(true, &before_save) || !run_frame(true, &before_save) ||
        !run_frame(true, &before_save)) {
        goto done;
    }
    if (before_save.guest != 0x11u) {
        fprintf(stderr, "held-button guest cue was 0x%02x\n", before_save.guest);
        (void)fail("authored guest did not reach Button I cue before save");
        goto done;
    }
    carry_len = copy_carry(carry_before);
    if (carry_len == 0u) {
        (void)fail("save checkpoint has no pending video carry");
        goto done;
    }
    memset(oversized, 0xA5, state_size + 64u);
    if (!api.serialize(oversized, state_size + 64u)) {
        (void)fail("proof module refused an oversized output buffer");
        goto done;
    }
    for (i = state_size; i < state_size + 64u; i++) {
        if (oversized[i] != 0xA5u) {
            (void)fail("serialize wrote beyond its advertised state size");
            goto done;
        }
    }
    memcpy(saved, oversized, state_size);
    if (!api.serialize(saved, state_size)) {
        (void)fail("exact state buffer was refused");
        goto done;
    }

    for (i = 0u; i < TRAJECTORY_FRAMES; i++) {
        if (!run_frame(false, &baseline[i])) {
            goto done;
        }
    }
    if (baseline[0].guest != 0x13u) {
        fprintf(stderr, "release guest cue was 0x%02x\n", baseline[0].guest);
        (void)fail("held-input release did not reach the authored release cue");
        goto done;
    }
    if (!api.unserialize(saved, state_size) || diagnostics.time() != before_save.machine_time) {
        (void)fail("valid state did not restore guest time");
        goto done;
    }
    {
        uint8_t carry_after[CARRY_CAP];
        size_t carry_after_len = copy_carry(carry_after);

        if (carry_after_len != carry_len || memcmp(carry_after, carry_before, carry_len) != 0) {
            (void)fail("restore did not recover pending video carry");
            goto done;
        }
    }
    for (i = 0u; i < TRAJECTORY_FRAMES; i++) {
        if (!run_frame(false, &resumed[i]) || !sample_equal(&baseline[i], &resumed[i])) {
            (void)fail("restored continuation differs from the uninterrupted callback trajectory");
            goto done;
        }
    }
    if (!pcm_meaningful(&resumed[0])) {
        (void)fail("first resumed PCM batch was not nonzero and varying on both stereo channels");
        goto done;
    }
    if (!api.unserialize(saved, state_size) || !run_frame(true, &wrong_continuation) ||
        sample_equal(&baseline[0], &wrong_continuation)) {
        (void)fail("comparator did not detect a deliberately different held-input continuation");
        goto done;
    }

    if (!check_refusal_cases(saved, state_size, &baseline[0])) {
        goto done;
    }
    /* profile and content are also refused by a real other instance, not only by an edited header */
    if (!check_identity_refusal(saved, state_size, "reason=content",
                                probe, probe_size, "TurboGrafx-16", &before_save)) {
        goto done;
    }
    if (!check_identity_refusal(saved, state_size, "reason=profile",
                                consumer, consumer_size, "PC Engine", &before_save)) {
        goto done;
    }
    api.unload_game();
    memset(last_log, 0, sizeof last_log);
    if (api.unserialize(saved, state_size) || strstr(last_log, "reason=not_ready detail=-") == NULL) {
        (void)case_fail("unloaded", "state was not refused as not_ready");
        goto done;
    }

    printf("STATE_PROOF_PASS bytes=%zu carry=%zu frames=%u guest=held-release refusals=%zu "
           "cases=resealed-accept,envelope,envelope-older,serial,epoch,serial-other-size,same-version-other-size,profile,content,reserved,"
           "damaged,magic,length-7,length-12,truncated,trailing,other-content,other-console,unloaded "
           "continuation=video-pcm-time-input mismatch_control=detected oversized_buffer=bounded\n",
           state_size, carry_len, TRAJECTORY_FRAMES, REFUSAL_CASES + 3u);
    result = 0;

done:
    if (handle != NULL) {
        if (api.deinit != NULL) {
            api.deinit();
        }
        (void)dlclose(handle);
    }
    free(oversized);
    free(saved);
    free(consumer);
    free(probe);
    return result;
}

/* open a module, register the callbacks and load one ROM file; the save and resume halves each run in their own process */
static int open_session(const char *module, const char *rom_path, const char *console, void **handle, uint8_t **rom)
{
    size_t rom_size = 0u;

    if (!read_file(rom_path, rom, &rom_size)) {
        return fail("could not read the content argument");
    }
    *handle = dlopen(module, RTLD_NOW | RTLD_LOCAL);
    if (*handle == NULL || !load_symbols(*handle)) {
        return fail("could not open the module");
    }
    console_option = console;
    api.set_environment(environment_callback);
    api.set_video_refresh(video_callback);
    api.set_audio_sample(NULL);
    api.set_audio_sample_batch(audio_batch_callback);
    api.set_input_poll(input_poll_callback);
    api.set_input_state(input_state_callback);
    api.init();
    if (!load_content(*rom, rom_size)) {
        return 0;
    }
    if (build_id[0] == '\0') {
        return fail("the module never logged its build id");
    }
    printf("STATE_BUILD id=%s\n", build_id);
    return 1;
}

static int write_file(const char *path, const void *data, size_t size)
{
    FILE *file = fopen(path, "wb");

    if (file == NULL) {
        return 0;
    }
    if (fwrite(data, 1u, size, file) != size) {
        (void)fclose(file);
        return 0;
    }
    return fclose(file) == 0;
}

/* --save MODULE ROM CONSOLE STATE REF: play, save, then record the saver's own uninterrupted continuation */
static int save_proof(char **argv)
{
    static struct sample reference[TRAJECTORY_FRAMES];
    static struct sample warm;
    void *handle = NULL;
    uint8_t *rom = NULL;
    uint8_t *state = NULL;
    size_t size;
    size_t i;

    if (!open_session(argv[2], argv[3], argv[4], &handle, &rom)) {
        return 1;
    }
    for (i = 0u; i < 5u; i++) {
        if (!run_frame(i >= 2u, &warm)) {
            return 1;
        }
    }
    size = api.serialize_size();
    state = size != 0u ? malloc(size) : NULL;
    if (state == NULL || !api.serialize(state, size) || !write_file(argv[5], state, size)) {
        (void)fail("could not save the state file");
        return 1;
    }
    for (i = 0u; i < TRAJECTORY_FRAMES; i++) {
        if (!run_frame(false, &reference[i])) {
            return 1;
        }
    }
    if (!write_file(argv[6], reference, sizeof reference)) {
        (void)fail("could not write the reference continuation");
        return 1;
    }
    printf("STATE_SAVE bytes=%zu\n", size);
    api.deinit();
    free(state);
    free(rom);
    (void)dlclose(handle);
    return 0;
}

/* --resume MODULE ROM CONSOLE STATE REF [--no-load]: diverge first, so a load that does nothing cannot pass */
static int resume_proof(char **argv, bool load)
{
    static struct sample reference[TRAJECTORY_FRAMES];
    static struct sample resumed;
    void *handle = NULL;
    uint8_t *rom = NULL;
    uint8_t *state = NULL;
    FILE *file;
    size_t size;
    size_t len;
    size_t i;

    if (!open_session(argv[2], argv[3], argv[4], &handle, &rom)) {
        return 1;
    }
    if (!run_frame(true, &resumed)) {
        return 1;
    }
    size = api.serialize_size();
    state = size != 0u ? malloc(size + 1u) : NULL;
    file = fopen(argv[5], "rb");
    if (state == NULL || file == NULL) {
        (void)fail("could not open the state file");
        return 1;
    }
    len = fread(state, 1u, size + 1u, file);
    (void)fclose(file);
    file = fopen(argv[6], "rb");
    if (file == NULL || fread(reference, 1u, sizeof reference, file) != sizeof reference) {
        (void)fail("could not read the reference continuation");
        return 1;
    }
    (void)fclose(file);
    if (load && !api.unserialize(state, len)) {
        (void)fail("the state file was refused");
        return 1;
    }
    for (i = 0u; i < TRAJECTORY_FRAMES; i++) {
        if (!run_frame(false, &resumed) || !sample_equal(&resumed, &reference[i])) {
            (void)fail("resumed continuation differs from the saver's uninterrupted run");
            return 1;
        }
    }
    printf("STATE_RESUME ok frames=%u\n", TRAJECTORY_FRAMES);
    api.deinit();
    free(state);
    free(rom);
    (void)dlclose(handle);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 7 && strcmp(argv[1], "--save") == 0) {
        return save_proof(argv);
    }
    if ((argc == 7 || (argc == 8 && strcmp(argv[7], "--no-load") == 0)) && strcmp(argv[1], "--resume") == 0) {
        return resume_proof(argv, argc == 7);
    }
    return full_proof(argc, argv);
}
