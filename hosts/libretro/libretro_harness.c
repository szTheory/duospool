/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * libretro_harness.c - the project-owned headless libretro harness (phase 14; LR-01, LR-02, LR-06). It dlopens the built core module,
 * resolves all 25 retro_* entry points by exact name, installs the frontend callbacks, boots the owned fixture from an in-memory copy
 * and prints one typed marker per check. It links only ${CMAKE_DL_LIBS} and the project-owned src/core/sha256.c, never the core or the
 * module, so a green run proves frontend-style loadability. Every line is E0 repeatability/integration evidence, never an accuracy claim.
 *
 * usage: libretro_harness --core PATH --rom PATH [--frames N] [--check-contract]
 *   --check-contract  runs the save-state/region/load-refusal contract checks instead of the frame run
 * exit : 0 pass | 1 a check failed | 2 usage or a missing artifact
 */
#include "libretro.h"
#include "ds_sha256.h"

#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DS_HARNESS_WIDTH 256u
#define DS_HARNESS_HEIGHT 240u
#define DS_HARNESS_PITCH 1024u
#define DS_HARNESS_ROM_CAP 1048576u
#define DS_HARNESS_DESCRIPTORS 8u

struct retro_api {
    void (*set_environment)(retro_environment_t);
    void (*set_video_refresh)(retro_video_refresh_t);
    void (*set_audio_sample)(retro_audio_sample_t);
    void (*set_audio_sample_batch)(retro_audio_sample_batch_t);
    void (*set_input_poll)(retro_input_poll_t);
    void (*set_input_state)(retro_input_state_t);
    void (*init)(void);
    void (*deinit)(void);
    unsigned (*api_version)(void);
    void (*get_system_info)(struct retro_system_info *);
    void (*get_system_av_info)(struct retro_system_av_info *);
    void (*set_controller_port_device)(unsigned, unsigned);
    void (*reset)(void);
    void (*run)(void);
    size_t (*serialize_size)(void);
    bool (*serialize)(void *, size_t);
    bool (*unserialize)(const void *, size_t);
    void (*cheat_reset)(void);
    void (*cheat_set)(unsigned, bool, const char *);
    bool (*load_game)(const struct retro_game_info *);
    bool (*load_game_special)(unsigned, const struct retro_game_info *, size_t);
    void (*unload_game)(void);
    unsigned (*get_region)(void);
    void *(*get_memory_data)(unsigned);
    size_t (*get_memory_size)(unsigned);
};

struct harness {
    unsigned video_count;
    int have_geometry;
    unsigned video_width;
    unsigned video_height;
    size_t video_pitch;
    unsigned descriptors;
    unsigned poll_count;

    struct ds_sha256 cycle_frame_hasher;
    struct ds_sha256 cycle_audio_hasher;
    struct ds_sha256 audio_hasher;
    unsigned long long frame_min;
    int have_frame_min;
    unsigned cycle_min_nonblack;
    int have_cycle_min;
    unsigned audio_batches;
    unsigned long long audio_frames;
    unsigned audio_min;
    unsigned audio_max;
    int have_audio_min;
};

static struct harness h;

static bool env_cb(unsigned cmd, void *data)
{
    switch (cmd) {
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
        enum retro_pixel_format *format = (enum retro_pixel_format *)data;

        return format != NULL && *format == RETRO_PIXEL_FORMAT_XRGB8888;
    }
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS: {
        const struct retro_input_descriptor *descriptor = (const struct retro_input_descriptor *)data;
        unsigned count = 0u;

        if (descriptor != NULL) {
            while (descriptor[count].description != NULL) {
                count++;
            }
        }
        h.descriptors = count;
        return true;
    }
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE: {
        bool *can_dupe = (bool *)data;

        if (can_dupe != NULL) {
            *can_dupe = true;
        }
        return true;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE:
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:
        return false;
    default:
        return false;
    }
}

static void video_cb(const void *data, unsigned width, unsigned height, size_t pitch)
{
    unsigned index = h.video_count;
    unsigned nonblack = 0u;

    h.video_count++;
    if (!h.have_geometry) {
        h.video_width = width;
        h.video_height = height;
        h.video_pitch = pitch;
        h.have_geometry = 1;
    }
    if (data != NULL && width == DS_HARNESS_WIDTH && height == DS_HARNESS_HEIGHT && pitch == DS_HARNESS_PITCH) {
        const uint8_t *bytes = (const uint8_t *)data;
        unsigned y;

        for (y = 0u; y < height; y++) {
            const uint32_t *pixels = (const uint32_t *)(const void *)(bytes + (size_t)y * pitch);
            unsigned x;

            for (x = 0u; x < width; x++) {
                if ((pixels[x] & 0x00FFFFFFu) != 0u) {
                    nonblack++;
                }
            }
        }
        /* the cycle digest is the SHA-256 of the concatenated frames of one load/run/unload cycle */
        ds_sha256_update(&h.cycle_frame_hasher, bytes, (size_t)pitch * (size_t)height);
    }
    if (!h.have_frame_min || (unsigned long long)nonblack < h.frame_min) {
        h.frame_min = nonblack;
        h.have_frame_min = 1;
    }
    if (!h.have_cycle_min || nonblack < h.cycle_min_nonblack) {
        h.cycle_min_nonblack = nonblack;
        h.have_cycle_min = 1;
    }
    printf("LIBRETRO_FRAME frame=%u nonblack=%u\n", index, nonblack);
}

static void audio_cb(int16_t left, int16_t right)
{
    (void)left;
    (void)right;
}

static size_t audio_batch_cb(const int16_t *data, size_t frames)
{
    h.audio_batches++;
    h.audio_frames += (unsigned long long)frames;
    if (!h.have_audio_min || frames < (size_t)h.audio_min) {
        h.audio_min = (unsigned)frames;
        h.have_audio_min = 1;
    }
    if (frames > (size_t)h.audio_max) {
        h.audio_max = (unsigned)frames;
    }
    if (data != NULL && frames > 0u) {
        size_t bytes = frames * 2u * sizeof(int16_t);

        /* the per-cycle digest and the whole-run digest both hash the raw s16 interleaved stream */
        ds_sha256_update(&h.cycle_audio_hasher, (const uint8_t *)data, bytes);
        ds_sha256_update(&h.audio_hasher, (const uint8_t *)data, bytes);
    }
    return frames;
}

static void input_poll_cb(void)
{
    h.poll_count++;
}

static int16_t input_state_cb(unsigned port, unsigned device, unsigned index, unsigned id)
{
    (void)port;
    (void)device;
    (void)index;
    (void)id;
    return 0;
}

static int load_symbols(void *handle, struct retro_api *api)
{
#define DS_SYM(field)                                                                                      \
    do {                                                                                                   \
        *(void **)(&(api)->field) = dlsym(handle, "retro_" #field);                                         \
        if ((api)->field == NULL) {                                                                        \
            fprintf(stderr, "missing symbol retro_%s\n", #field);                                          \
            return 0;                                                                                      \
        }                                                                                                  \
    } while (0)

    DS_SYM(set_environment);
    DS_SYM(set_video_refresh);
    DS_SYM(set_audio_sample);
    DS_SYM(set_audio_sample_batch);
    DS_SYM(set_input_poll);
    DS_SYM(set_input_state);
    DS_SYM(init);
    DS_SYM(deinit);
    DS_SYM(api_version);
    DS_SYM(get_system_info);
    DS_SYM(get_system_av_info);
    DS_SYM(set_controller_port_device);
    DS_SYM(reset);
    DS_SYM(run);
    DS_SYM(serialize_size);
    DS_SYM(serialize);
    DS_SYM(unserialize);
    DS_SYM(cheat_reset);
    DS_SYM(cheat_set);
    DS_SYM(load_game);
    DS_SYM(load_game_special);
    DS_SYM(unload_game);
    DS_SYM(get_region);
    DS_SYM(get_memory_data);
    DS_SYM(get_memory_size);
#undef DS_SYM
    return 1;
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

static int read_rom(const char *path, uint8_t **data, size_t *size)
{
    FILE *file;
    uint8_t *buffer;
    size_t got;

    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    buffer = (uint8_t *)malloc((size_t)DS_HARNESS_ROM_CAP + 1u);
    if (buffer == NULL) {
        fclose(file);
        return 0;
    }
    got = fread(buffer, 1u, (size_t)DS_HARNESS_ROM_CAP + 1u, file);
    if (ferror(file) != 0) {
        fclose(file);
        free(buffer);
        return 0;
    }
    fclose(file);
    if (got > (size_t)DS_HARNESS_ROM_CAP) {
        free(buffer);
        return 0;
    }
    *data = buffer;
    *size = got;
    return 1;
}

static int run_frames(struct retro_api *api, const struct retro_game_info *game, unsigned frames, unsigned cycles)
{
    unsigned per_cycle;
    unsigned c;
    unsigned refreshes_total = 0u;

    if (cycles == 0u || frames % cycles != 0u) {
        printf("LIBRETRO_RESULT FAIL reason=cycle_split\n");
        return 1;
    }
    per_cycle = frames / cycles;
    ds_sha256_init(&h.audio_hasher);
    for (c = 0u; c < cycles; c++) {
        unsigned before;
        unsigned i;
        char frame_hex[65];
        char audio_hex[65];
        uint8_t digest[32];

        if (api->load_game(game) != true) {
            printf("LIBRETRO_RESULT FAIL reason=load_game\n");
            return 1;
        }
        ds_sha256_init(&h.cycle_frame_hasher);
        ds_sha256_init(&h.cycle_audio_hasher);
        h.cycle_min_nonblack = 0u;
        h.have_cycle_min = 0;
        before = h.video_count;
        for (i = 0u; i < per_cycle; i++) {
            api->run();
        }
        if (h.video_count - before != per_cycle) {
            printf("LIBRETRO_RESULT FAIL reason=frame_count\n");
            api->unload_game();
            return 1;
        }
        ds_sha256_final(&h.cycle_frame_hasher, digest);
        hex32(digest, frame_hex);
        ds_sha256_final(&h.cycle_audio_hasher, digest);
        hex32(digest, audio_hex);
        printf("LIBRETRO_CYCLE ok index=%u frames=%u nonblack=%u frame_digest=%s audio_digest=%s\n", c + 1u, per_cycle, h.cycle_min_nonblack,
               frame_hex, audio_hex);
        api->unload_game();
        refreshes_total += per_cycle;
    }
    {
        char audio_hex[65];
        uint8_t digest[32];

        ds_sha256_final(&h.audio_hasher, digest);
        hex32(digest, audio_hex);
        printf("LIBRETRO_AUDIO ok batches=%u frames=%llu min=%u max=%u digest=%s\n", h.audio_batches, h.audio_frames, h.audio_min, h.audio_max,
               audio_hex);
    }
    printf("LIBRETRO_GEOMETRY ok width=%u height=%u\n", h.video_width, h.video_height);
    printf("LIBRETRO_INPUT_DESCRIPTORS ok count=%u\n", h.descriptors);
    printf("LIBRETRO_FRAMES ok runs=%u refreshes=%u width=%u height=%u pitch=%zu\n", frames, refreshes_total, h.video_width, h.video_height,
           h.video_pitch);
    printf("LIBRETRO_FRAME_MIN nonblack=%llu\n", h.frame_min);
    printf("LIBRETRO_SERIALIZE ok size=%zu\n", api->serialize_size());
    printf("LIBRETRO_RESULT ok frames=%u cycles=%u evidence=E0-repeatability-only\n", frames, cycles);
    return 0;
}

static int check_contract(struct retro_api *api)
{
    struct retro_game_info null_game;
    struct retro_game_info null_data;
    struct retro_game_info zero_size;
    struct retro_game_info oversize;
    uint8_t byte = 0u;
    int null_game_refused;
    int null_data_refused;
    int zero_size_refused;
    int oversize_refused;

    memset(&null_game, 0, sizeof null_game);
    memset(&null_data, 0, sizeof null_data);
    memset(&zero_size, 0, sizeof zero_size);
    memset(&oversize, 0, sizeof oversize);
    null_data.data = NULL;
    null_data.size = 1u;
    zero_size.data = &byte;
    zero_size.size = 0u;
    oversize.data = &byte;
    oversize.size = (size_t)DS_HARNESS_ROM_CAP + 1u;

    null_game_refused = api->load_game(NULL) == false;
    null_data_refused = api->load_game(&null_data) == false;
    zero_size_refused = api->load_game(&zero_size) == false;
    oversize_refused = api->load_game(&oversize) == false;
    if (!null_game_refused || !null_data_refused || !zero_size_refused || !oversize_refused) {
        printf("LIBRETRO_RESULT FAIL reason=load_refusal\n");
        return 1;
    }
    printf("LIBRETRO_REFUSAL ok null_game=refused null_data=refused zero_size=refused oversize=refused\n");
    if (api->serialize_size() != 0u || api->serialize(&byte, 0u) != false || api->unserialize(&byte, 0u) != false) {
        printf("LIBRETRO_RESULT FAIL reason=serialize\n");
        return 1;
    }
    if (api->get_region() != RETRO_REGION_NTSC) {
        printf("LIBRETRO_RESULT FAIL reason=region\n");
        return 1;
    }
    /* the remaining entry points: the no-ops must not crash and the stubs must return their fixed values */
    api->set_controller_port_device(0u, RETRO_DEVICE_JOYPAD);
    api->cheat_reset();
    api->cheat_set(0u, false, NULL);
    if (api->load_game_special(0u, NULL, 0u) != false || api->get_memory_data(0u) != NULL || api->get_memory_size(0u) != 0u) {
        printf("LIBRETRO_RESULT FAIL reason=entrypoints\n");
        return 1;
    }
    printf("LIBRETRO_REGION ok region=ntsc\n");
    return 0;
}

int main(int argc, char **argv)
{
    struct retro_api api;
    struct retro_system_info info;
    struct retro_system_av_info av;
    struct retro_game_info game;
    const char *core_path = NULL;
    const char *rom_path = NULL;
    unsigned frames = 60u;
    unsigned cycles = 2u;
    int check = 0;
    uint8_t *rom = NULL;
    size_t rom_size = 0u;
    void *handle;
    int code = 2;
    int i;

    memset(&api, 0, sizeof api);
    memset(&h, 0, sizeof h);
    for (i = 1; i < argc; i++) {
        const char *arg = argv[i];
        const char *next = i + 1 < argc ? argv[i + 1] : NULL;

        if (strcmp(arg, "--core") == 0 && next != NULL) {
            core_path = next;
            i++;
        } else if (strcmp(arg, "--rom") == 0 && next != NULL) {
            rom_path = next;
            i++;
        } else if (strcmp(arg, "--frames") == 0 && next != NULL) {
            unsigned long value = strtoul(next, NULL, 10);

            frames = (unsigned)value;
            i++;
        } else if (strcmp(arg, "--cycles") == 0 && next != NULL) {
            unsigned long value = strtoul(next, NULL, 10);

            cycles = (unsigned)value;
            i++;
        } else if (strcmp(arg, "--check-contract") == 0) {
            check = 1;
        } else {
            fprintf(stderr, "usage: libretro_harness --core PATH --rom PATH [--frames N] [--cycles N] [--check-contract]\n");
            return 2;
        }
    }
    if (core_path == NULL || rom_path == NULL || frames == 0u || cycles == 0u) {
        fprintf(stderr, "usage: libretro_harness --core PATH --rom PATH [--frames N] [--cycles N] [--check-contract]\n");
        return 2;
    }
    handle = dlopen(core_path, RTLD_NOW | RTLD_LOCAL);
    if (handle == NULL) {
        fprintf(stderr, "dlopen failed: %s\n", dlerror());
        return 2;
    }
    if (!load_symbols(handle, &api)) {
        dlclose(handle);
        return 2;
    }
    api.set_environment(env_cb);
    api.set_video_refresh(video_cb);
    api.set_audio_sample(audio_cb);
    api.set_audio_sample_batch(audio_batch_cb);
    api.set_input_poll(input_poll_cb);
    api.set_input_state(input_state_cb);
    api.init();
    if (api.api_version() != RETRO_API_VERSION) {
        printf("LIBRETRO_RESULT FAIL reason=api_version\n");
        code = 1;
        goto done;
    }
    if (!check) {
        if (!read_rom(rom_path, &rom, &rom_size)) {
            printf("LIBRETRO_RESULT FAIL reason=rom_read\n");
            code = 1;
            goto done;
        }
        memset(&info, 0, sizeof info);
        api.get_system_info(&info);
        memset(&av, 0, sizeof av);
        api.get_system_av_info(&av);
        printf("LIBRETRO_API ok version=%u\n", api.api_version());
        printf("LIBRETRO_SYSTEM_INFO ok need_fullpath=%s\n", info.need_fullpath ? "true" : "false");
        printf("LIBRETRO_AV_INFO ok width=%u height=%u fps=%.3f sample_rate=%.0f\n", av.geometry.base_width, av.geometry.base_height, av.timing.fps,
               av.timing.sample_rate);
        memset(&game, 0, sizeof game);
        game.path = rom_path;
        game.data = rom;
        game.size = rom_size;
        code = run_frames(&api, &game, frames, cycles);
    } else {
        code = check_contract(&api);
    }
done:
    api.deinit();
    dlclose(handle);
    free(rom);
    return code;
}
