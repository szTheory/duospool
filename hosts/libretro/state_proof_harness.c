/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */

#include "libretro.h"
#include "ds_libretro_limits.h"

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
static const char *console_option = "TurboGrafx-16";
static bool input_b;

static void log_callback(enum retro_log_level level, const char *format, ...)
{
    va_list args;

    (void)level;
    va_start(args, format);
    (void)vsnprintf(last_log, sizeof last_log, format, args);
    va_end(args);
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

static int check_refusal_preserves_run(const uint8_t *saved, size_t size,
                                       const uint8_t *candidate, size_t candidate_len,
                                       const char *expected_reason, const struct sample *control)
{
    struct sample after;
    uint64_t saved_time;
    uint8_t saved_guest;
    uint8_t saved_carry[CARRY_CAP];
    size_t carry_len;

    if (!api.unserialize(saved, size)) {
        return fail("control state could not be restored before refusal check");
    }
    saved_time = diagnostics.time();
    saved_guest = diagnostics.guest();
    carry_len = copy_carry(saved_carry);
    memset(last_log, 0, sizeof last_log);
    if (api.unserialize(candidate, candidate_len)) {
        return fail("invalid state was accepted");
    }
    if (strstr(last_log, expected_reason) == NULL) {
        fprintf(stderr, "expected refusal %s, got %s\n", expected_reason, last_log);
        return fail("state refusal reason did not match");
    }
    if (diagnostics.time() != saved_time || diagnostics.guest() != saved_guest) {
        return fail("refusal changed observable machine state");
    }
    {
        uint8_t after_carry[CARRY_CAP];
        size_t after_len = copy_carry(after_carry);

        if (after_len != carry_len || memcmp(after_carry, saved_carry, carry_len) != 0) {
            return fail("refusal changed pending video state");
        }
    }
    if (!run_frame(false, &after) || !sample_equal(&after, control)) {
        return fail("refusal continuation did not match its no-load control");
    }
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

int main(int argc, char **argv)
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
        fprintf(stderr, "usage: %s MODULE consumer-io.pce io-probe.pce\n", argv[0]);
        return 2;
    }
    if (!read_file(argv[2], &consumer, &consumer_size) || !read_file(argv[3], &probe, &probe_size)) {
        return fail("could not read authored fixture arguments");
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

    if (!check_refusal_preserves_run(saved, state_size, saved, state_size - 1u,
                                     "reason=length", &baseline[0])) {
        goto done;
    }
    {
        uint8_t *long_state = malloc(state_size + 1u);

        if (long_state == NULL) {
            (void)fail("could not allocate long-state negative control");
            goto done;
        }
        memcpy(long_state, saved, state_size);
        long_state[state_size] = 0xA5u;
        if (!check_refusal_preserves_run(saved, state_size, long_state, state_size + 1u,
                                         "reason=length", &baseline[0])) {
            free(long_state);
            goto done;
        }
        free(long_state);
    }
    {
        uint8_t *candidate = malloc(state_size);

        if (candidate == NULL) {
            (void)fail("could not allocate structure negative control");
            goto done;
        }
        memcpy(candidate, saved, state_size);
        candidate[0] ^= 0xFFu;
        if (!check_refusal_preserves_run(saved, state_size, candidate, state_size,
                                         "reason=structure", &baseline[0])) {
            free(candidate);
            goto done;
        }
        memcpy(candidate, saved, state_size);
        candidate[8] = 2u;
        if (!check_refusal_preserves_run(saved, state_size, candidate, state_size,
                                         "reason=version", &baseline[0])) {
            free(candidate);
            goto done;
        }
        /* Alter only the wrapper's last-input field with a normal button
         * value. The issued-state check must refuse the resulting envelope. */
        memcpy(candidate, saved, state_size);
        candidate[12] ^= 0x02u;
        if (!check_refusal_preserves_run(saved, state_size, candidate, state_size,
                                         "reason=unissued", &baseline[0])) {
            free(candidate);
            goto done;
        }
        free(candidate);
    }

    if (!check_identity_refusal(saved, state_size, "reason=snapshot.content",
                                probe, probe_size, "TurboGrafx-16", &before_save)) {
        goto done;
    }
    if (!check_identity_refusal(saved, state_size, "reason=snapshot.profile",
                                consumer, consumer_size, "PC Engine", &before_save)) {
        goto done;
    }

    printf("STATE_PROOF_PASS bytes=%zu carry=%zu frames=%u guest=held-release "
           "refusals=length,length,structure,version,unissued,snapshot.content,snapshot.profile "
           "continuation=video-pcm-time-input mismatch_control=detected oversized_buffer=bounded\n",
           state_size, carry_len, TRAJECTORY_FRAMES);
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
