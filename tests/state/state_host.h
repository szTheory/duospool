/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * state_host.h - a minimal in-process libretro frontend for the state tests (SLOT-04). It includes the adapter source itself, so a
 * test drives the real retro_unserialize path and can read the adapter's own instance: no constant or binding is written twice.
 * One translation unit per binary. TEST CODE.
 */
#ifndef DS_STATE_HOST_H
#define DS_STATE_HOST_H

#include "libretro.c"

#include "ds_core.h"
#include "ds_sha256.h"

#define HOST_PIXELS ((size_t)DS_LIBRETRO_WIDTH * DS_LIBRETRO_HEIGHT)

static uint32_t host_video[HOST_PIXELS];
static int16_t host_audio[2u * DS_LIBRETRO_PCM_FRAMES];
static size_t host_audio_frames;
static int host_video_frames;
static int host_button_b;
static const char *host_console = DS_CONSOLE_LABEL_TG16;
static char host_last_log[256];
/* what the adapter asked the player to be told, and how this frontend answers */
static int host_ignored; /* every environment call is refused, as RetroArch does on its second retro_set_environment */
static unsigned host_message_version = 1u;
static int host_message_ext_refused;
static unsigned host_ext_messages;
static unsigned host_basic_messages;
static struct retro_message_ext host_message; /* msg points at host_message_text; a basic message sets msg and duration only */
static unsigned host_message_frames;
static char host_message_text[256];

static inline void host_log(enum retro_log_level level, const char *format, ...)
{
    va_list args;

    (void)level;
    va_start(args, format);
    (void)vsnprintf(host_last_log, sizeof host_last_log, format, args);
    va_end(args);
}

static inline bool host_environment(unsigned command, void *data)
{
    if (host_ignored) {
        return false;
    }
    switch (command) {
        case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
            ((struct retro_log_callback *)data)->log = host_log;
            return true;
        case RETRO_ENVIRONMENT_GET_VARIABLE:
            ((struct retro_variable *)data)->value = host_console;
            return true;
        case RETRO_ENVIRONMENT_SET_VARIABLES:
        case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
            return true;
        case RETRO_ENVIRONMENT_GET_MESSAGE_INTERFACE_VERSION:
            *(unsigned *)data = host_message_version;
            return true;
        case RETRO_ENVIRONMENT_SET_MESSAGE_EXT:
            if (host_message_ext_refused) {
                return false;
            }
            host_ext_messages++;
            host_message = *(const struct retro_message_ext *)data;
            (void)snprintf(host_message_text, sizeof host_message_text, "%s", host_message.msg);
            return true;
        case RETRO_ENVIRONMENT_SET_MESSAGE:
            host_basic_messages++;
            host_message_frames = ((const struct retro_message *)data)->frames;
            (void)snprintf(host_message_text, sizeof host_message_text, "%s", ((const struct retro_message *)data)->msg);
            return true;
        default:
            return false;
    }
}

static inline void host_video_refresh(const void *data, unsigned width, unsigned height, size_t pitch)
{
    if (data != NULL && width == DS_LIBRETRO_WIDTH && height == DS_LIBRETRO_HEIGHT && pitch == (size_t)DS_LIBRETRO_WIDTH * 4u) {
        memcpy(host_video, data, sizeof host_video);
        host_video_frames++;
    }
}

static inline size_t host_audio_batch(const int16_t *data, size_t frames)
{
    if (frames <= DS_LIBRETRO_PCM_FRAMES) {
        memcpy(host_audio, data, frames * 2u * sizeof *data);
        host_audio_frames = frames;
    }
    return frames;
}

static inline void host_input_poll(void)
{
}

static inline int16_t host_input_state(unsigned port, unsigned device, unsigned index, unsigned id)
{
    (void)index;
    return (int16_t)(host_button_b && port == 0u && device == RETRO_DEVICE_JOYPAD && id == RETRO_DEVICE_ID_JOYPAD_B);
}

/* boot a ROM image in one console mode; 1 on success */
static inline int host_boot(const uint8_t *rom, size_t size, const char *console)
{
    struct retro_game_info game;

    host_console = console;
    retro_set_environment(host_environment);
    retro_set_video_refresh(host_video_refresh);
    retro_set_audio_sample_batch(host_audio_batch);
    retro_set_input_poll(host_input_poll);
    retro_set_input_state(host_input_state);
    retro_init();
    memset(&game, 0, sizeof game);
    game.data = rom;
    game.size = size;
    return retro_load_game(&game) ? 1 : 0;
}

/* one retro_run; 1 when it delivered a video frame and machine time advanced */
static inline int host_frame(int button_b)
{
    uint64_t before = g.machine_time;
    int frames = host_video_frames;

    host_button_b = button_b;
    host_audio_frames = 0u;
    retro_run();
    return host_video_frames == frames + 1 && g.machine_time > before;
}

/* the five scripted frames of the state proof: two released, then Button I held */
static inline int host_warm_up(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (!host_frame(i >= 2)) {
            return 0;
        }
    }
    return 1;
}

/* a whole file in a malloc block, or NULL */
static inline uint8_t *host_read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    uint8_t *data = malloc((size_t)DS_LIBRETRO_MAX_CONTENT);

    if (file == NULL || data == NULL) {
        if (file != NULL) {
            (void)fclose(file);
        }
        free(data);
        return NULL;
    }
    *size = fread(data, 1u, (size_t)DS_LIBRETRO_MAX_CONTENT, file);
    (void)fclose(file);
    return data;
}

static inline void host_reseal(uint8_t *state, size_t len)
{
    ds_sha256(state, len - DS_STATE_HASH_BYTES, state + len - DS_STATE_HASH_BYTES);
}

#endif
