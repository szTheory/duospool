/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * libretro_harness.c - the project-owned headless libretro harness (phase 14; LR-01, LR-02, LR-04, LR-05, LR-06). It dlopens the built core
 * module, resolves all 25 retro_* entry points by exact name, installs the frontend callbacks, boots the owned fixture from an in-memory copy
 * and prints one typed marker per check. It links only ${CMAKE_DL_LIBS} and the project-owned src/core/sha256.c, never the core or the module,
 * so a green run proves frontend-style loadability. Every line is E0 repeatability/integration evidence, never an accuracy claim.
 *
 * The run has three separate paths. The input check loads, runs 3 neutral frames, holds B for 3 frames, releases for 3 frames, matches the
 * active pixel against the fixture colour table, then holds each declared button alone for one frame and reads the adapter's pushed mask.
 * The reset probe loads, runs one frame, resets, runs one frame and compares the two frame digests. The main cycles then run the bounded
 * frame count as load/run/unload cycles, with an unload, a double deinit and a fresh load between the first and second cycle. The input check
 * and the reset probe are quiet: they emit only their own markers and advance none of the main run/refresh/batch counters.
 *
 * usage: libretro_harness --core PATH --rom PATH [--frames N] [--cycles N] [--dump-audio PATH] [--check-contract] | --core PATH --check-sizes ROM_A ROM_B
 *        | --digest --core PATH --rom PATH [--frames N] [--option K=V] [--option-null K] [--late-option K=V [--late-reset]]
 *        | --time --core PATH --rom PATH --frames N --repeats R
 *        | --state-roundtrip --core PATH --rom PATH
 *        | --state-save --core PATH --rom PATH --state FILE --ref FILE [--option duospool_console=MODE]
 *        | --state-resume --core PATH --rom PATH --state FILE --ref FILE [--no-load] [--option duospool_console=MODE]
 *        | --latency CALL none|I|II --core PATH --rom PATH [--frames N] [--option duospool_console=MODE]
 *   --dump-audio PATH writes the exact adapter-delivered s16 batches to PATH (main path only; refused in the check modes)
 *   --check-contract  runs the save-state/region/load-refusal contract checks instead of the run
 *   --check-sizes     loads each image twice and compares two independent frame and audio digests (size-class check)
 *   --digest          one load, N runs through the public retro_* entry points only: prints one LIBRETRO_DIGEST line with the frame and
 *                     audio digests, the counts of what was actually hashed and whether the module carries the test diagnostic, which
 *                     this mode does not need. scripts/preview-compare judges two such lines
 *                     It also prints one LIBRETRO_CONSOLE line per console log line of the module and one LIBRETRO_CONSOLE_STATE line
 *                     (whether the option was declared and how often it was queried during load, runs and reset); scripts/console-check
 *                     judges seven such runs
 *   --state-roundtrip saves a state, goes on, loads it and requires the same video and audio again; public retro_* entry points and
 *                     the digest-mode hashers only, so it runs on a product module
 *   --state-save      the first half of a save and resume across two processes: 2 frames, I held for 3, released for 3, then the state
 *                     goes to --state FILE and the video and audio digests of two windows (no button, then II held) go to --ref FILE.
 *                     Prints LIBRETRO_STATE_SAVE ok with the bytes and the frame and time of the module's "state saved" log line
 *   --state-resume    the second half, in a new process: 1 frame, load --state FILE (--no-load skips it, as a control), then the same two
 *                     windows must equal --ref FILE. Prints LIBRETRO_STATE_RESUME ok with the frame and time of the module's "state
 *                     restored" log line, or FAIL reason=read, unserialize (detail= the module's refusal reason), continuation or input
 *   --option K=V      (digest mode, at most 4 with --option-null) answers the frontend option query for key K with value V
 *   --option-null K   (digest mode) answers the query for key K as handled with a NULL value, like a frontend that refuses text
 *   --late-option K=V (digest mode, frames of at least 2) from frame N/2 on answers K with V instead; --late-reset also resets the
 *                     machine once at that frame. A module that reads the choice only at boot shows no change from --late-option alone
 *   --time            R loads, timing only the N retro_run calls of each with timespec_get, and prints the median and its ratio to the
 *                     real time of N frames at the module's own fps (above 1 is faster than real time). No speed passes or fails
 * exit : 0 pass | 1 a check failed | 2 usage or a missing artifact
 */
#include "libretro.h"
#include "ds_core.h"
#include "ds_libretro_limits.h"
#include "ds_sha256.h"

#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "ds_dl.h"

/* IN-04: the adapter's cap (shared header) and the harness's cap must equal the core's structural limit, so a core change cannot
 * silently make the adapter accept content the core refuses or refuse content it accepts. */
_Static_assert(DS_LIBRETRO_MAX_CONTENT == DS_ROM_CAP, "the libretro content cap must equal the core DS_ROM_CAP");

#define DS_HARNESS_WIDTH 256u
#define DS_HARNESS_HEIGHT 240u
#define DS_HARNESS_PITCH 1024u
#define DS_HARNESS_ROW 120u
#define DS_HARNESS_DESCRIPTORS 8u
#define DS_HARNESS_KEYS 16u
#define DS_SIZE_FRAMES 8u
#define DS_TIME_REPEATS_MAX 99u
#define DS_LATENCY_FRAMES_MAX 600u
/* --audio-batch: the run-count cap (the most --frames the mode accepts, which also sizes the call arrays), a separate per-call
 * delivered-frames bound equal to the adapter's DS_LIBRETRO_PCM_FRAMES cap (2048; a real batch is ~1870 frames), and the per-pass
 * record-array bound. A batch above the per-call bound is fail-closed, never recorded past the array. */
#define DS_BATCH_FRAMES_MAX 600u
#define DS_BATCH_CALL_FRAMES_MAX 2048u
#define DS_BATCH_CALLS_MAX (2u * DS_BATCH_FRAMES_MAX)
#define DS_FIXTURE_I_PIXEL 0x00FF0000u
#define DS_FIXTURE_OTHER_PIXEL 0x000000FFu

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

/* --audio-batch: the adapter's two log marks for one pass. The frame-60 mark only exists at exactly 60 runs in one load. */
struct batch_mark {
    int have_first;
    int have_60;
    int duplicate;
    int malformed;
    unsigned long long first_frame;
    unsigned long long first_time;
    unsigned long long frame60;
    unsigned long long time60;
};

/* --audio-batch: one pass's observed calls, delivered total, single-sample count, cap state, digest and marks */
struct batch_pass {
    unsigned calls;
    unsigned long long frames;
    unsigned singles;
    int cap_hit;
    int overflow;
    unsigned char digest[32];
    struct batch_mark mark;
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

    /* the owner-local dump of the exact adapter-delivered s16 batches; opened only in the main path and never logged */
    FILE *audio_dump;

    /* the size-class check: hashes frames and audio into the cycle hashers and emits no marker or main counter */
    int size_check;

    /* the digest mode: hashes into the cycle hashers and counts what was actually hashed; emits no per-frame line */
    int digest;
    unsigned long long digest_frames;
    unsigned long long digest_nonblack;
    unsigned long long digest_audio_frames;
    unsigned long long digest_nonzero;

    /* the timing mode: the callbacks only count delivered frames, so the measured time is the module's */
    int timing;
    unsigned timed_frames;

    /* the quiet input and reset probes: their frames and audio never touch the main counters */
    int quiet;
    unsigned quiet_polls;
    unsigned quiet_runs;
    int first_frame_logged;
    int first_record_logged;
    int first_display_logged;
    unsigned build_lines; /* load log lines naming the build stamp */
    int capture_hash;
    uint32_t capture_pixel;
    struct ds_sha256 capture_hasher;
    int key[DS_HARNESS_KEYS];

    /* the partial-audio-batch mode: two single-load passes in one process, the delivered call recorded before the return value
     * is applied, and the adapter's own first-frame and frame-60 marks parsed per pass */
    int batch;
    unsigned batch_pass_index;
    unsigned batch_call;
    unsigned long long batch_frames_total;
    unsigned batch_singles;
    int batch_overflow;
    int batch_cap_hit;
    struct ds_sha256 batch_hasher;
    struct batch_mark batch_mark;
    struct batch_pass batch_pass[2];
    unsigned long long batch_frames[2][DS_BATCH_CALLS_MAX];
    unsigned long long batch_bytes[2][DS_BATCH_CALLS_MAX];
};

static struct harness h;

/* Active only during --latency. Store the neutral row digests, then compare the
 * stimulus against them at the same call. The module owns callback buffers. */
static struct {
    uint8_t (*baseline)[32];
    struct ds_sha256 timeline;
    unsigned call;
    unsigned callbacks;
    unsigned valid;
    unsigned first_call;
    unsigned first_row;
    unsigned first_lower_call;
    unsigned first_lower_row;
    unsigned first_i;
    unsigned first_other;
    int comparing;
} latency;

/* the option answers and the option probes of the digest mode (kept apart from h, which main clears before the arguments are read) */
#define DS_OPT_MAX 4u
#define DS_OPT_TEXT_MAX 48u
#define DS_CONSOLE_KEY "duospool_console"
#define DS_CONSOLE_DECL "TurboGrafx-16|PC Engine"
#define DS_CONSOLE_LINES_MAX 4u
struct opt_pair {
    char key[DS_OPT_TEXT_MAX + 1u];
    char value[DS_OPT_TEXT_MAX + 1u];
    int is_null;
};
struct console_line {
    char console[16];
    char value[2];
    char source[16];
};
static struct {
    struct opt_pair pairs[DS_OPT_MAX];
    unsigned count;
    struct opt_pair late;
    int have_late;
    int late_reset;
    int late_active;
    int phase; /* 0 other, 1 load_game, 2 run, 3 reset */
    int update_pending; /* the late change is announced once through GET_VARIABLE_UPDATE */
    int declared;
    unsigned load_queries;
    unsigned run_queries;
    unsigned reset_queries;
    unsigned other_queries; /* a read in any other phase: init, set_environment, av info, unload */
    struct console_line lines[DS_CONSOLE_LINES_MAX];
    unsigned line_count;
    unsigned line_total;
    int line_malformed;
} opt;

/* a key is 1 to 48 characters of a-z0-9_ and a value is 1 to 48 printable ASCII characters; anything else is a usage error */
static int opt_parse(const char *text, int need_value, struct opt_pair *out)
{
    const char *eq = need_value ? strchr(text, '=') : NULL;
    size_t key_len = need_value ? (eq != NULL ? (size_t)(eq - text) : 0u) : strlen(text);
    size_t value_len = need_value && eq != NULL ? strlen(eq + 1) : 0u;
    size_t k;

    if (key_len == 0u || key_len > DS_OPT_TEXT_MAX || (need_value && (eq == NULL || value_len == 0u || value_len > DS_OPT_TEXT_MAX))) {
        return 0;
    }
    for (k = 0u; k < key_len; k++) {
        char c = text[k];

        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) {
            return 0;
        }
    }
    for (k = 0u; k < value_len; k++) {
        unsigned char c = (unsigned char)eq[1u + k];

        if (c < 0x20u || c > 0x7eu) {
            return 0;
        }
    }
    memset(out, 0, sizeof *out);
    memcpy(out->key, text, key_len);
    if (need_value) {
        memcpy(out->value, eq + 1, value_len);
    } else {
        out->is_null = 1;
    }
    return 1;
}

/* record one module console log line: a closed-set parse, so a line that starts this way but has another shape is remembered as malformed */
static void opt_console_line(const char *text)
{
    struct console_line line;
    int used = 0;

    memset(&line, 0, sizeof line);
    opt.line_total++;
    if (sscanf(text, "duospool: console=%15[a-z0-9_] io_1000_d6_value=%1[01] source=%15[a-z]%n", line.console, line.value, line.source,
               &used) != 3 ||
        text[used] != '\0' || (strcmp(line.console, "turbografx16") != 0 && strcmp(line.console, "pc_engine") != 0) ||
        (strcmp(line.source, "default") != 0 && strcmp(line.source, "frontend") != 0) ||
        (strcmp(line.console, "turbografx16") == 0) != (line.value[0] == '0')) {
        opt.line_malformed = 1;
        return;
    }
    if (opt.line_count < DS_CONSOLE_LINES_MAX) {
        opt.lines[opt.line_count++] = line;
    }
}

/* the module's SET_VARIABLES array is untrusted too: bound the entry count and every string read */
static void opt_record_variables(const struct retro_variable *vars)
{
    unsigned n;

    if (vars == NULL) {
        return;
    }
    for (n = 0u; n < 64u && vars[n].key != NULL; n++) {
        if (strncmp(vars[n].key, DS_CONSOLE_KEY, sizeof DS_CONSOLE_KEY) == 0) {
            const char *value = vars[n].value;
            const char *sep;

            opt.declared = 2;
            if (value != NULL && memchr(value, '\0', 256u) != NULL && (sep = strstr(value, "; ")) != NULL &&
                strcmp(sep + 2, DS_CONSOLE_DECL) == 0) {
                opt.declared = 1;
            }
            return;
        }
    }
}

/* answer the option query: the late answer wins from the late frame on; a key with no answer is refused */
static bool opt_answer(struct retro_variable *var)
{
    const struct opt_pair *hit = NULL;
    unsigned n;

    if (var == NULL || var->key == NULL) {
        return false;
    }
    if (strncmp(var->key, DS_CONSOLE_KEY, sizeof DS_CONSOLE_KEY) == 0) {
        if (opt.phase == 1) {
            opt.load_queries++;
        } else if (opt.phase == 2) {
            opt.run_queries++;
        } else if (opt.phase == 3) {
            opt.reset_queries++;
        } else {
            opt.other_queries++;
        }
    }
    if (opt.late_active && opt.have_late && strcmp(var->key, opt.late.key) == 0) {
        hit = &opt.late;
    }
    for (n = 0u; hit == NULL && n < opt.count; n++) {
        if (strcmp(var->key, opt.pairs[n].key) == 0) {
            hit = &opt.pairs[n];
        }
    }
    if (hit == NULL) {
        return false;
    }
    var->value = hit->is_null ? NULL : hit->value;
    return true;
}

/* the harness-only adapter diagnostic resolved by dlsym; it is not a retro_* entry point */
static uint32_t (*ds_last_input_mask)(void);

/* the last line the adapter sent through the frontend log callback, kept for the contract check */
#define DS_HARNESS_LOG_MAX 512u
static char h_last_log[DS_HARNESS_LOG_MAX];

/* the frame and time the module names when it saves or restores a state, and the reason token of a refused load */
struct state_mark {
    int seen;
    unsigned long long frame;
    unsigned long long time;
};
static struct state_mark h_saved;
static struct state_mark h_restored;
static char h_refusal[24];

static void state_log_line(const char *text)
{
    struct state_mark mark = {1, 0u, 0u};
    size_t bytes;

    if (sscanf(text, "duospool: state saved bytes=%zu frame=%llu time=%llu", &bytes, &mark.frame, &mark.time) == 3) {
        h_saved = mark;
    } else if (sscanf(text, "duospool: state restored bytes=%zu frame=%llu time=%llu", &bytes, &mark.frame, &mark.time) == 3) {
        h_restored = mark;
    } else {
        (void)sscanf(text, "duospool: state load refused reason=%23[a-z_]", h_refusal);
    }
}

/* --audio-batch: parse the adapter's own "duospool: first frame" and "duospool: frame 60" marks for the current pass. The line is
 * long and many-fielded, so match the exact prefix, then find " frame=" and " time=" with strstr and parse each with strtoull. A
 * missing, duplicated or unparsable mark is remembered and fails the mode; it is never silently skipped. */
static void batch_log_mark(const char *text)
{
    int is_first = strncmp(text, "duospool: first frame ", 22u) == 0;
    int is_60 = strncmp(text, "duospool: frame 60 ", 19u) == 0;
    const char *frame_field;
    const char *time_field;
    unsigned long long frame;
    unsigned long long time;
    char *frame_end;
    char *time_end;

    if (!is_first && !is_60) {
        return;
    }
    frame_field = strstr(text, " frame=");
    time_field = strstr(text, " time=");
    if (frame_field == NULL || time_field == NULL) {
        h.batch_mark.malformed = 1;
        return;
    }
    frame_field += 7u;
    time_field += 6u;
    if (*frame_field < '0' || *frame_field > '9' || *time_field < '0' || *time_field > '9') {
        h.batch_mark.malformed = 1;
        return;
    }
    frame = strtoull(frame_field, &frame_end, 10);
    time = strtoull(time_field, &time_end, 10);
    if (frame_end == frame_field || time_end == time_field ||
        (*frame_end >= '0' && *frame_end <= '9') || (*time_end >= '0' && *time_end <= '9')) {
        h.batch_mark.malformed = 1;
        return;
    }
    if (is_first) {
        if (h.batch_mark.have_first) {
            h.batch_mark.duplicate = 1;
            return;
        }
        h.batch_mark.have_first = 1;
        h.batch_mark.first_frame = frame;
        h.batch_mark.first_time = time;
    } else {
        if (h.batch_mark.have_60) {
            h.batch_mark.duplicate = 1;
            return;
        }
        h.batch_mark.have_60 = 1;
        h.batch_mark.frame60 = frame;
        h.batch_mark.time60 = time;
    }
}

static void RETRO_CALLCONV harness_log(enum retro_log_level level, const char *fmt, ...)
{
    char buffer[DS_HARNESS_LOG_MAX];
    va_list args;

    (void)level;
    if (fmt == NULL) {
        return;
    }
    va_start(args, fmt);
    (void)vsnprintf(buffer, sizeof buffer, fmt, args);
    va_end(args);
    buffer[sizeof buffer - 1u] = '\0';
    (void)snprintf(h_last_log, sizeof h_last_log, "%s", buffer);
    if (h.batch) {
        batch_log_mark(buffer);
    }
    if (strstr(buffer, "duospool: first frame") != NULL) {
        h.first_frame_logged = 1;
    }
    if (strstr(buffer, "duospool: first record") != NULL) {
        h.first_record_logged = 1;
    }
    if (strstr(buffer, "duospool: first display record") != NULL) {
        h.first_display_logged = 1;
    }
    if (strstr(buffer, "duospool: duospool-build ") != NULL) {
        h.build_lines++;
    }
    if (strncmp(buffer, "duospool: console=", 18u) == 0) {
        opt_console_line(buffer);
    }
    state_log_line(buffer);
    fprintf(stderr, "%s\n", buffer);
}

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
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: {
        struct retro_log_callback *log_callback = (struct retro_log_callback *)data;

        if (log_callback == NULL) {
            return false;
        }
        log_callback->log = harness_log;
        return true;
    }
    case RETRO_ENVIRONMENT_GET_CAN_DUPE: {
        bool *can_dupe = (bool *)data;

        if (can_dupe != NULL) {
            *can_dupe = true;
        }
        return true;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE:
        return opt_answer((struct retro_variable *)data);
    case RETRO_ENVIRONMENT_SET_VARIABLES:
        opt_record_variables((const struct retro_variable *)data);
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        /* a frontend tells the core when an option changed; the late change is announced once so a core that re-reads on an update shows
         * the read in the run or reset count */
        if (data == NULL) {
            return false;
        }
        *(bool *)data = opt.update_pending != 0;
        opt.update_pending = 0;
        return true;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:
        return false;
    default:
        return false;
    }
}

static unsigned count_nonblack(const uint8_t *bytes, unsigned width, unsigned height, size_t pitch)
{
    unsigned nonblack = 0u;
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
    return nonblack;
}

static void latency_video(const void *data, unsigned width, unsigned height, size_t pitch)
{
    const uint8_t *bytes = data;
    unsigned row;

    if (latency.call == 0u) {
        return;
    }
    latency.callbacks++;
    if (latency.callbacks != 1u || data == NULL || width != DS_HARNESS_WIDTH ||
        height != DS_HARNESS_HEIGHT || pitch != DS_HARNESS_PITCH) {
        return;
    }
    latency.valid++;
    for (row = 0u; row < height; row++) {
        size_t index = (size_t)(latency.call - 1u) * DS_HARNESS_HEIGHT + row;
        const uint8_t *line = bytes + (size_t)row * pitch;
        struct ds_sha256 hasher;
        uint8_t digest[32];
        uint32_t first_pixel;

        ds_sha256_init(&hasher);
        ds_sha256_update(&hasher, line, pitch);
        ds_sha256_final(&hasher, digest);
        ds_sha256_update(&latency.timeline, digest, sizeof digest);
        if (!latency.comparing) {
            memcpy(latency.baseline[index], digest, sizeof digest);
            continue;
        }
        if (memcmp(latency.baseline[index], digest, sizeof digest) == 0) {
            continue;
        }
        if (latency.first_call == 0u) {
            latency.first_call = latency.call;
            latency.first_row = row;
        }
        if (row == 0u) {
            continue;
        }
        if (latency.first_lower_call == 0u) {
            latency.first_lower_call = latency.call;
            latency.first_lower_row = row;
        }
        /* The fixture fills every active row with palette entry 15. The port
         * also reports raw divergence for content without this color signal. */
        memcpy(&first_pixel, line, sizeof first_pixel);
        if (first_pixel == DS_FIXTURE_I_PIXEL && latency.first_i == 0u) {
            latency.first_i = latency.call;
        }
        if (first_pixel == DS_FIXTURE_OTHER_PIXEL && latency.first_other == 0u) {
            latency.first_other = latency.call;
        }
    }
}

static void video_cb(const void *data, unsigned width, unsigned height, size_t pitch)
{
    unsigned index = h.video_count;
    unsigned nonblack = 0u;

    if (latency.baseline != NULL) {
        latency_video(data, width, height, pitch);
        return;
    }
    if (h.batch) {
        /* the batch mode observes audio only: no LIBRETRO_FRAME line and no main counter */
        return;
    }
    if (h.timing) {
        if (data != NULL && width == DS_HARNESS_WIDTH && height == DS_HARNESS_HEIGHT && pitch == DS_HARNESS_PITCH) {
            h.timed_frames++;
        }
        return;
    }
    if (h.digest) {
        if (data != NULL && width == DS_HARNESS_WIDTH && height == DS_HARNESS_HEIGHT && pitch == DS_HARNESS_PITCH) {
            ds_sha256_update(&h.cycle_frame_hasher, data, (size_t)pitch * (size_t)height);
            h.digest_frames++;
            h.digest_nonblack += count_nonblack((const uint8_t *)data, width, height, pitch);
        }
        return;
    }
    if (h.size_check) {
        /* the size-class check hashes each load's concatenated frames and emits no marker or main counter */
        if (data != NULL && width == DS_HARNESS_WIDTH && height == DS_HARNESS_HEIGHT && pitch == DS_HARNESS_PITCH) {
            ds_sha256_update(&h.cycle_frame_hasher, data, (size_t)pitch * (size_t)height);
        }
        return;
    }
    if (h.quiet) {
        /* the probes capture one pixel and, for the reset probe, one frame digest; they emit no marker and touch no main counter */
        if (data != NULL && width == DS_HARNESS_WIDTH && height == DS_HARNESS_HEIGHT && pitch == DS_HARNESS_PITCH) {
            const uint8_t *bytes = (const uint8_t *)data;
            const uint32_t *row = (const uint32_t *)(const void *)(bytes + (size_t)DS_HARNESS_ROW * pitch);

            h.capture_pixel = row[0];
            if (h.capture_hash) {
                ds_sha256_update(&h.capture_hasher, bytes, (size_t)pitch * (size_t)height);
            }
        }
        return;
    }
    h.video_count++;
    if (!h.have_geometry) {
        h.video_width = width;
        h.video_height = height;
        h.video_pitch = pitch;
        h.have_geometry = 1;
    }
    if (data != NULL && width == DS_HARNESS_WIDTH && height == DS_HARNESS_HEIGHT && pitch == DS_HARNESS_PITCH) {
        const uint8_t *bytes = (const uint8_t *)data;

        nonblack = count_nonblack(bytes, width, height, pitch);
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
    if (h.batch) {
        h.batch_singles++;
    }
}

static size_t audio_batch_cb(const int16_t *data, size_t frames)
{
    if (h.batch) {
        size_t bytes = frames * 2u * sizeof(int16_t);

        h.batch_call++;
        if ((data == NULL && frames > 0u) || frames > (size_t)DS_BATCH_CALL_FRAMES_MAX) {
            /* the module is untrusted input: a NULL buffer with frames or a batch above the adapter's own cap is fail-closed */
            h.batch_cap_hit = 1;
        } else if (h.batch_call > DS_BATCH_CALLS_MAX) {
            /* never write past the per-pass record arrays; the overflow is a typed FAIL */
            h.batch_overflow = 1;
        } else {
            unsigned index = h.batch_call - 1u;

            /* record and hash what the adapter delivered, before the return value is applied */
            h.batch_frames[h.batch_pass_index][index] = (unsigned long long)frames;
            h.batch_bytes[h.batch_pass_index][index] = (unsigned long long)bytes;
            h.batch_frames_total += (unsigned long long)frames;
            if (bytes > 0u) {
                ds_sha256_update(&h.batch_hasher, (const uint8_t *)data, bytes);
            }
        }
        if (h.batch_pass_index == 0u) {
            return frames;
        }
        /* the short-return schedule: 0, then half the frames, then the full count, fixed and deterministic */
        if (h.batch_call == 1u) {
            return 0u;
        }
        if (h.batch_call == 2u) {
            return frames / 2u;
        }
        return frames;
    }
    if (latency.baseline != NULL) {
        return frames;
    }
    if (h.timing) {
        return frames;
    }
    if (h.digest) {
        if (data != NULL && frames > 0u) {
            size_t i;

            ds_sha256_update(&h.cycle_audio_hasher, (const uint8_t *)data, frames * 2u * sizeof(int16_t));
            h.digest_audio_frames += (unsigned long long)frames;
            for (i = 0u; i < frames * 2u; i++) {
                if (data[i] != 0) {
                    h.digest_nonzero++;
                }
            }
        }
        return frames;
    }
    if (h.size_check) {
        if (data != NULL && frames > 0u) {
            ds_sha256_update(&h.cycle_audio_hasher, (const uint8_t *)data, frames * 2u * sizeof(int16_t));
        }
        return frames;
    }
    if (h.quiet) {
        /* the reset probe hashes the delivered audio, including the frame count, so a stale filter state changes the digest */
        if (h.capture_hash && data != NULL && frames > 0u) {
            uint8_t count[8];
            size_t i;

            for (i = 0u; i < 8u; i++) {
                count[i] = (uint8_t)((uint64_t)frames >> (8u * i));
            }
            ds_sha256_update(&h.capture_hasher, count, sizeof count);
            ds_sha256_update(&h.capture_hasher, (const uint8_t *)data, frames * 2u * sizeof(int16_t));
        }
        return frames;
    }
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

        /* the owner-local dump receives the exact bytes the hashers below see, before any frontend resampling */
        if (h.audio_dump != NULL) {
            (void)fwrite(data, 1u, bytes, h.audio_dump);
        }
        /* the per-cycle digest and the whole-run digest both hash the raw s16 interleaved stream */
        ds_sha256_update(&h.cycle_audio_hasher, (const uint8_t *)data, bytes);
        ds_sha256_update(&h.audio_hasher, (const uint8_t *)data, bytes);
    }
    return frames;
}

static void input_poll_cb(void)
{
    if (h.quiet) {
        h.quiet_polls++;
        return;
    }
    h.poll_count++;
}

static int16_t input_state_cb(unsigned port, unsigned device, unsigned index, unsigned id)
{
    (void)port;
    (void)device;
    (void)index;
    if (id >= DS_HARNESS_KEYS) {
        return 0;
    }
    return (int16_t)(h.key[id] != 0 ? 1 : 0);
}

/* one retro_run on a quiet probe path; the poll callback counts the frame's single poll */
static void harness_run(struct retro_api *api)
{
    api->run();
    if (h.quiet) {
        h.quiet_runs++;
    }
}

static void install_callbacks(struct retro_api *api)
{
    api->set_environment(env_cb);
    api->set_video_refresh(video_cb);
    api->set_audio_sample(audio_cb);
    api->set_audio_sample_batch(audio_batch_cb);
    api->set_input_poll(input_poll_cb);
    api->set_input_state(input_state_cb);
}

/* the 9-bit VCE colour GGGRRRBBB (green bits 8-6, red bits 5-3, blue bits 2-0) expanded exactly as the adapter does, so a
 * captured XRGB8888 pixel maps back to a fixture colour */
static uint32_t fixture_xrgb(uint16_t colour)
{
    uint32_t green = ((uint32_t)colour >> 6u) & 7u;
    uint32_t red = ((uint32_t)colour >> 3u) & 7u;
    uint32_t blue = (uint32_t)colour & 7u;
    uint32_t r = (red * 255u + 3u) / 7u;
    uint32_t g = (green * 255u + 3u) / 7u;
    uint32_t b = (blue * 255u + 3u) / 7u;

    return (r << 16u) | (g << 8u) | b;
}

/* the fixture colour table: neutral 0166, I-only 0038, any other nonzero mask 0007, released-after-held 01C0 */
static int colour_code(uint32_t pixel)
{
    static const uint16_t colours[4] = {0x0166u, 0x0038u, 0x0007u, 0x01C0u};
    unsigned i;

    for (i = 0u; i < 4u; i++) {
        if (pixel == fixture_xrgb(colours[i])) {
            return (int)colours[i];
        }
    }
    return -1;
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
    buffer = (uint8_t *)malloc((size_t)DS_LIBRETRO_MAX_CONTENT + 1u);
    if (buffer == NULL) {
        fclose(file);
        return 0;
    }
    got = fread(buffer, 1u, (size_t)DS_LIBRETRO_MAX_CONTENT + 1u, file);
    if (ferror(file) != 0) {
        fclose(file);
        free(buffer);
        return 0;
    }
    fclose(file);
    if (got > (size_t)DS_LIBRETRO_MAX_CONTENT) {
        free(buffer);
        return 0;
    }
    *data = buffer;
    *size = got;
    return 1;
}

/* the input check: a separate load/run/unload path that proves the pad mapping through the fixture's palette and the adapter's pushed mask */
static int check_input(struct retro_api *api, const struct retro_game_info *game)
{
    static const struct {
        const char *name;
        unsigned id;
        uint32_t mask;
    } buttons[8] = {
        {"UP", RETRO_DEVICE_ID_JOYPAD_UP, 0x10u},
        {"DOWN", RETRO_DEVICE_ID_JOYPAD_DOWN, 0x40u},
        {"LEFT", RETRO_DEVICE_ID_JOYPAD_LEFT, 0x80u},
        {"RIGHT", RETRO_DEVICE_ID_JOYPAD_RIGHT, 0x20u},
        {"II", RETRO_DEVICE_ID_JOYPAD_A, 0x02u},
        {"I", RETRO_DEVICE_ID_JOYPAD_B, 0x01u},
        {"RUN", RETRO_DEVICE_ID_JOYPAD_START, 0x08u},
        {"SELECT", RETRO_DEVICE_ID_JOYPAD_SELECT, 0x04u},
    };
    uint32_t observed[8];
    uint32_t contradictory_mask;
    uint32_t neutral_pixel;
    uint32_t held_pixel;
    uint32_t other_pixel;
    uint32_t released_pixel;
    unsigned p0;
    unsigned r0;
    unsigned p;
    unsigned r;
    unsigned i;
    int neutral;
    int held;
    int released;
    int contradictory_colour;

    h.quiet = 1;
    h.capture_hash = 0;
    h.first_frame_logged = 0;
    h.first_record_logged = 0;
    h.first_display_logged = 0;
    memset(h.key, 0, sizeof h.key);
    h.build_lines = 0u;
    if (api->load_game(game) != true) {
        printf("LIBRETRO_RESULT FAIL reason=input_load\n");
        h.quiet = 0;
        return 1;
    }
    /* one load names its build exactly once, so a frontend log says which module ran */
    if (h.build_lines != 1u) {
        printf("LIBRETRO_RESULT FAIL reason=build_stamp_log\n");
        api->unload_game();
        h.quiet = 0;
        return 1;
    }
    p0 = h.quiet_polls;
    r0 = h.quiet_runs;
    for (i = 0u; i < 3u; i++) {
        harness_run(api);
    }
    /* the adapter must name the first frame through the frontend log callback, so a black frame at the Error log level leaves a line */
    if (h.first_frame_logged) {
        printf("LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1\n");
    } else {
        printf("LIBRETRO_RESULT FAIL reason=first_frame_log\n");
        api->unload_game();
        h.quiet = 0;
        return 1;
    }
    /* the first completed run must also name the first valid DSVR record (or none) at the same level, so a black frame can be
     * classified from the log alone: no record, only non-display lines, black display lines, or a stuck CPU (an unchanged digest) */
    if (h.first_record_logged) {
        printf("LIBRETRO_DIAGNOSTIC_RECORD ok first_record=1\n");
    } else {
        printf("LIBRETRO_RESULT FAIL reason=first_record_log\n");
        api->unload_game();
        h.quiet = 0;
        return 1;
    }
    /* the same run must also name the first display record (or none), so "only non-display lines" is distinguishable from
     * "display lines programmed but black" even when the first record is the 0xFFFF sentinel */
    if (h.first_display_logged) {
        printf("LIBRETRO_DIAGNOSTIC_DISPLAY ok first_display=1\n");
    } else {
        printf("LIBRETRO_RESULT FAIL reason=first_display_log\n");
        api->unload_game();
        h.quiet = 0;
        return 1;
    }
    neutral = colour_code(h.capture_pixel);
    neutral_pixel = h.capture_pixel;
    h.key[RETRO_DEVICE_ID_JOYPAD_B] = 1;
    for (i = 0u; i < 3u; i++) {
        harness_run(api);
    }
    held = colour_code(h.capture_pixel);
    held_pixel = h.capture_pixel;
    h.key[RETRO_DEVICE_ID_JOYPAD_B] = 0;
    for (i = 0u; i < 3u; i++) {
        harness_run(api);
    }
    released = colour_code(h.capture_pixel);
    released_pixel = h.capture_pixel;
    if (neutral != 0x0166 || held != 0x0038 || released != 0x01C0) {
        printf("LIBRETRO_RESULT FAIL reason=input_colour\n");
        api->unload_game();
        h.quiet = 0;
        return 1;
    }
    /* a non-I button (II, mask 0x02) renders the fixture's 0x0007 word; three held frames then a release paint it */
    memset(h.key, 0, sizeof h.key);
    h.key[RETRO_DEVICE_ID_JOYPAD_A] = 1;
    for (i = 0u; i < 3u; i++) {
        harness_run(api);
    }
    other_pixel = h.capture_pixel;
    h.key[RETRO_DEVICE_ID_JOYPAD_A] = 0;
    for (i = 0u; i < 3u; i++) {
        harness_run(api);
    }
    /* the literal XRGB8888 values below are hand-written from the GGGRRRBBB mapping, never the adapter's conversion, so a
     * consistent red/green channel swap in both the adapter and fixture_xrgb still fails here */
    if (neutral_pixel != 0x0092B6DBu || held_pixel != 0x00FF0000u || other_pixel != 0x000000FFu ||
        released_pixel != 0x0000FF00u) {
        printf("LIBRETRO_RESULT FAIL reason=input_rgb\n");
        api->unload_game();
        h.quiet = 0;
        return 1;
    }
    printf("LIBRETRO_COLOUR ok neutral=92b6db held=ff0000 other=0000ff released=00ff00\n");
    /* each declared button alone for one frame, then a release frame; the observed mask is the adapter's pushed absolute level */
    for (i = 0u; i < 8u; i++) {
        memset(h.key, 0, sizeof h.key);
        h.key[buttons[i].id] = 1;
        harness_run(api);
        observed[i] = ds_last_input_mask();
        h.key[buttons[i].id] = 0;
        harness_run(api);
        if (observed[i] != buttons[i].mask) {
            printf("LIBRETRO_RESULT FAIL reason=input_mask_%s\n", buttons[i].name);
            api->unload_game();
            h.quiet = 0;
            return 1;
        }
    }
    /* the contradictory D-pad case: UP+DOWN together with I must be sanitized to I alone, so the core accepts the push (the raw 0x51
     * would be refused with input.bits and every button in it dropped) and the guest still sees the held button. Three frames match the
     * B-held probe above, which is enough for the fixture to paint the I-only colour. */
    memset(h.key, 0, sizeof h.key);
    h.key[RETRO_DEVICE_ID_JOYPAD_UP] = 1;
    h.key[RETRO_DEVICE_ID_JOYPAD_DOWN] = 1;
    h.key[RETRO_DEVICE_ID_JOYPAD_B] = 1;
    for (i = 0u; i < 3u; i++) {
        harness_run(api);
    }
    contradictory_mask = ds_last_input_mask();
    contradictory_colour = colour_code(h.capture_pixel);
    memset(h.key, 0, sizeof h.key);
    for (i = 0u; i < 3u; i++) {
        harness_run(api);
    }
    if (contradictory_mask != 0x01u || contradictory_colour != 0x0038) {
        printf("LIBRETRO_RESULT FAIL reason=input_contradictory\n");
        api->unload_game();
        h.quiet = 0;
        return 1;
    }
    p = h.quiet_polls - p0;
    r = h.quiet_runs - r0;
    if (p == 0u || p != r) {
        printf("LIBRETRO_RESULT FAIL reason=input_polls\n");
        api->unload_game();
        h.quiet = 0;
        return 1;
    }
    api->unload_game();
    h.quiet = 0;
    printf("LIBRETRO_INPUT ok polls=%u runs=%u outcome_color=0038 released_color=01C0\n", p, r);
    printf("LIBRETRO_INPUT_CONTRADICTORY ok mask=%02x color=%04x\n", (unsigned)contradictory_mask, (unsigned)contradictory_colour);
    for (i = 0u; i < 8u; i++) {
        printf("LIBRETRO_INPUT button=%s mask=%02x\n", buttons[i].name, (unsigned)observed[i]);
    }
    return 0;
}

/* the reset probe: a fresh-load reference and two different pre-reset play lengths. Each post-reset stream hashes video and audio
 * for two frames; a filter state that leaks across retro_reset changes the audio and breaks the equality. */
static int check_reset(struct retro_api *api, const struct retro_game_info *game)
{
    static const unsigned pre_reset[2] = {3u, 10u};
    uint8_t reference[32];
    uint8_t got[2][32];
    unsigned k;

    h.quiet = 1;
    memset(h.key, 0, sizeof h.key);
    /* the fresh-load reference: two frames from a cold start, filter state zero */
    if (api->load_game(game) != true) {
        printf("LIBRETRO_RESULT FAIL reason=reset_load\n");
        h.quiet = 0;
        return 1;
    }
    h.capture_hash = 1;
    ds_sha256_init(&h.capture_hasher);
    harness_run(api);
    harness_run(api);
    ds_sha256_final(&h.capture_hasher, reference);
    h.capture_hash = 0;
    api->unload_game();
    for (k = 0u; k < 2u; k++) {
        unsigned i;

        if (api->load_game(game) != true) {
            printf("LIBRETRO_RESULT FAIL reason=reset_load\n");
            h.quiet = 0;
            return 1;
        }
        for (i = 0u; i < pre_reset[k]; i++) {
            harness_run(api);
        }
        api->reset();
        h.capture_hash = 1;
        ds_sha256_init(&h.capture_hasher);
        harness_run(api);
        harness_run(api);
        ds_sha256_final(&h.capture_hasher, got[k]);
        h.capture_hash = 0;
        api->unload_game();
    }
    h.quiet = 0;
    for (k = 0u; k < 2u; k++) {
        if (memcmp(reference, got[k], 32u) != 0) {
            printf("LIBRETRO_RESULT FAIL reason=reset_digest\n");
            return 1;
        }
    }
    printf("LIBRETRO_RESET ok digest_match=1\n");
    return 0;
}

/* the size-class check: one image is loaded twice through the real load path, a fixed frame count is run per load, and the two
 * independent frame and audio digests are compared. The second load is a fresh frontend session (callbacks re-installed, then
 * retro_init) after the first is unloaded and deinit'd, so the comparison is not one run hashed twice. */
static int check_one_size(struct retro_api *api, const char *path, unsigned frames)
{
    uint8_t *rom = NULL;
    size_t rom_size = 0u;
    struct retro_game_info game;
    uint8_t frame_digest[2][32];
    uint8_t audio_digest[2][32];
    char frame_hex[65];
    char audio_hex[65];
    unsigned pass;
    unsigned i;
    int code = 0;

    if (!read_rom(path, &rom, &rom_size)) {
        printf("LIBRETRO_RESULT FAIL reason=size_rom_read\n");
        return 1;
    }
    memset(&game, 0, sizeof game);
    game.path = path;
    game.data = rom;
    game.size = rom_size;
    h.size_check = 1;
    for (pass = 0u; pass < 2u; pass++) {
        if (pass > 0u) {
            /* a fresh frontend session after deinit: re-install the callbacks, then init */
            install_callbacks(api);
            api->init();
        }
        ds_sha256_init(&h.cycle_frame_hasher);
        ds_sha256_init(&h.cycle_audio_hasher);
        if (api->load_game(&game) != true) {
            printf("LIBRETRO_RESULT FAIL reason=size_load\n");
            code = 1;
            break;
        }
        for (i = 0u; i < frames; i++) {
            api->run();
        }
        ds_sha256_final(&h.cycle_frame_hasher, frame_digest[pass]);
        ds_sha256_final(&h.cycle_audio_hasher, audio_digest[pass]);
        api->unload_game();
        if (pass == 0u) {
            api->deinit();
        }
    }
    h.size_check = 0;
    free(rom);
    if (code != 0) {
        return code;
    }
    if (memcmp(frame_digest[0], frame_digest[1], 32u) != 0) {
        printf("LIBRETRO_RESULT FAIL reason=size_frame_digest\n");
        return 1;
    }
    if (memcmp(audio_digest[0], audio_digest[1], 32u) != 0) {
        printf("LIBRETRO_RESULT FAIL reason=size_audio_digest\n");
        return 1;
    }
    hex32(frame_digest[0], frame_hex);
    hex32(audio_digest[0], audio_hex);
    printf("LIBRETRO_SIZE ok size=%zu frames=%u loads=2 frame_digest=%s audio_digest=%s\n", rom_size, frames, frame_hex, audio_hex);
    return 0;
}

static int check_sizes_run(struct retro_api *api, const char *a, const char *b)
{
    int code;

    code = check_one_size(api, a, DS_SIZE_FRAMES);
    if (code != 0) {
        return code;
    }
    code = check_one_size(api, b, DS_SIZE_FRAMES);
    if (code != 0) {
        return code;
    }
    printf("LIBRETRO_SIZE_RESULT ok sizes=2 frames=%u evidence=E0-repeatability-only\n", DS_SIZE_FRAMES);
    return 0;
}

/* the digest mode: one load, a fixed frame count, one line. A frame or batch that was not hashed shows up in the counts, so an empty
 * run can never look like an equal one. The line says whether the diagnostic symbol resolved, so a module compared with itself is seen. */
static int run_digest(struct retro_api *api, const struct retro_game_info *game, unsigned frames)
{
    uint8_t digest[32];
    char frame_hex[65];
    char audio_hex[65];
    unsigned i;

    h.digest = 1;
    ds_sha256_init(&h.cycle_frame_hasher);
    ds_sha256_init(&h.cycle_audio_hasher);
    h.build_lines = 0u;
    opt.phase = 1;
    if (api->load_game(game) != true) {
        opt.phase = 0;
        printf("LIBRETRO_DIGEST FAIL reason=load_game\n");
        return 1;
    }
    opt.phase = 0;
    if (h.build_lines != 1u) {
        printf("LIBRETRO_DIGEST FAIL reason=build_stamp_log\n");
        api->unload_game();
        return 1;
    }
    for (i = 0u; i < frames; i++) {
        if (opt.have_late && i == frames / 2u) {
            opt.late_active = 1;
            opt.update_pending = 1;
            if (opt.late_reset) {
                opt.phase = 3;
                api->reset();
                opt.phase = 0;
            }
        }
        opt.phase = 2;
        api->run();
        opt.phase = 0;
    }
    api->unload_game();
    if (opt.line_malformed) {
        printf("LIBRETRO_DIGEST FAIL reason=console_log_shape\n");
        return 1;
    }
    for (i = 0u; i < opt.line_count; i++) {
        printf("LIBRETRO_CONSOLE ok seq=%u console=%s io_1000_d6_value=%s source=%s\n", i + 1u, opt.lines[i].console, opt.lines[i].value,
               opt.lines[i].source);
    }
    printf("LIBRETRO_CONSOLE_STATE ok declared=%d load_queries=%u run_queries=%u reset_queries=%u other_queries=%u lines=%u\n",
           opt.declared, opt.load_queries, opt.run_queries, opt.reset_queries, opt.other_queries, opt.line_total);
    ds_sha256_final(&h.cycle_frame_hasher, digest);
    hex32(digest, frame_hex);
    ds_sha256_final(&h.cycle_audio_hasher, digest);
    hex32(digest, audio_hex);
    printf("LIBRETRO_DIGEST ok frames=%u video_frames=%llu nonblack=%llu audio_frames=%llu nonzero_samples=%llu diagnostic=%s "
           "frame_digest=%s audio_digest=%s\n",
           frames, h.digest_frames, h.digest_nonblack, h.digest_audio_frames, h.digest_nonzero,
           ds_last_input_mask != NULL ? "present" : "absent", frame_hex, audio_hex);
    return 0;
}

/* --audio-batch: two single-load passes in one process. Pass 0 returns the full frame count; pass 1 returns 0, then frames / 2,
 * then frames. Each call is recorded and hashed as the adapter delivered it, before the return value is applied, so a buffering
 * or retrying adapter changes the mapping instead of hiding behind the accepted total. The adapter is never deinit'd between
 * passes: retro_deinit clears the registered callbacks, so the second pass would run with no audio and pass vacuously. */
static int run_audio_batch(struct retro_api *api, const struct retro_game_info *game, unsigned frames)
{
    char short_hex[65];
    char full_hex[65];
    unsigned marks = 0u;
    unsigned pass;
    unsigned i;
    int calls_match;
    int map_match;
    int frame_match;
    int time_match;
    int digest_match;

    for (pass = 0u; pass < 2u; pass++) {
        h.batch = 1;
        h.batch_pass_index = pass;
        h.batch_call = 0u;
        h.batch_frames_total = 0u;
        h.batch_singles = 0u;
        h.batch_overflow = 0;
        h.batch_cap_hit = 0;
        memset(&h.batch_mark, 0, sizeof h.batch_mark);
        ds_sha256_init(&h.batch_hasher);
        if (api->load_game(game) != true) {
            h.batch = 0;
            printf("LIBRETRO_AUDIO_BATCH FAIL reason=load\n");
            return 1;
        }
        for (i = 0u; i < frames; i++) {
            api->run();
        }
        api->unload_game();
        ds_sha256_final(&h.batch_hasher, h.batch_pass[pass].digest);
        h.batch_pass[pass].calls = h.batch_call;
        h.batch_pass[pass].frames = h.batch_frames_total;
        h.batch_pass[pass].singles = h.batch_singles;
        h.batch_pass[pass].cap_hit = h.batch_cap_hit;
        h.batch_pass[pass].overflow = h.batch_overflow;
        h.batch_pass[pass].mark = h.batch_mark;
    }
    h.batch = 0;
    /* the two mappings, pass 1 (full) then pass 2 (short), in call order */
    for (pass = 0u; pass < 2u; pass++) {
        unsigned n;

        for (n = 0u; n < h.batch_pass[pass].calls && n < DS_BATCH_CALLS_MAX; n++) {
            printf("LIBRETRO_AUDIO_BATCH_CALL pass=%u call=%u frames=%llu bytes=%llu\n", pass + 1u, n + 1u,
                   h.batch_frames[pass][n], h.batch_bytes[pass][n]);
        }
    }
    /* the cap reason is checked first, so an oversized or over-counted batch reports its own cause, not a downstream mismatch */
    if (h.batch_pass[0].cap_hit || h.batch_pass[0].overflow || h.batch_pass[1].cap_hit || h.batch_pass[1].overflow) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=cap\n");
        return 1;
    }
    calls_match = h.batch_pass[0].calls == frames && h.batch_pass[1].calls == frames;
    if (!calls_match) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=calls\n");
        return 1;
    }
    /* a run of zero-frame batches satisfies calls == runs but proves nothing about the delivered stream: fail closed */
    if (h.batch_pass[0].frames == 0u) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=empty\n");
        return 1;
    }
    if (h.batch_pass[0].frames != h.batch_pass[1].frames) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=frames\n");
        return 1;
    }
    map_match = 1;
    for (i = 0u; i < frames; i++) {
        if (h.batch_frames[0][i] != h.batch_frames[1][i] || h.batch_bytes[0][i] != h.batch_bytes[1][i]) {
            map_match = 0;
        }
    }
    if (!map_match) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=map\n");
        return 1;
    }
    digest_match = memcmp(h.batch_pass[0].digest, h.batch_pass[1].digest, 32u) == 0;
    if (!digest_match) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=digest\n");
        return 1;
    }
    frame_match = h.batch_pass[0].mark.first_frame == h.batch_pass[1].mark.first_frame &&
                  h.batch_pass[0].mark.frame60 == h.batch_pass[1].mark.frame60;
    if (!frame_match) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=frame_index\n");
        return 1;
    }
    time_match = h.batch_pass[0].mark.first_time == h.batch_pass[1].mark.first_time &&
                 h.batch_pass[0].mark.time60 == h.batch_pass[1].mark.time60;
    if (!time_match) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=machine_time\n");
        return 1;
    }
    if (h.batch_pass[0].mark.malformed || h.batch_pass[1].mark.malformed) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=mark_malformed\n");
        return 1;
    }
    if (h.batch_pass[0].mark.duplicate || h.batch_pass[1].mark.duplicate) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=mark_duplicate\n");
        return 1;
    }
    if (!h.batch_pass[0].mark.have_first || !h.batch_pass[0].mark.have_60 ||
        !h.batch_pass[1].mark.have_first || !h.batch_pass[1].mark.have_60) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=mark_missing note=frame60_mark_requires_exactly_60_runs_in_one_load\n");
        return 1;
    }
    if (h.batch_pass[0].singles != 0u || h.batch_pass[1].singles != 0u) {
        printf("LIBRETRO_AUDIO_BATCH FAIL reason=singles\n");
        return 1;
    }
    if (h.batch_pass[0].mark.have_first && h.batch_pass[1].mark.have_first) {
        marks++;
    }
    if (h.batch_pass[0].mark.have_60 && h.batch_pass[1].mark.have_60) {
        marks++;
    }
    hex32(h.batch_pass[1].digest, short_hex);
    hex32(h.batch_pass[0].digest, full_hex);
    printf("LIBRETRO_AUDIO_BATCH ok calls=%u runs=%u frames=%llu baseline_calls=%u baseline_frames=%llu calls_match=%d map_match=%d "
           "frame_match=%d time_match=%d digest_match=%d singles=%u marks=%u first_frame=%llu first_time=%llu frame60=%llu "
           "time60=%llu audio_digest=%s baseline_audio_digest=%s evidence=E0-repeatability-only\n",
           h.batch_pass[1].calls, frames, h.batch_pass[1].frames, h.batch_pass[0].calls, h.batch_pass[0].frames,
           calls_match ? 1 : 0, map_match ? 1 : 0, frame_match ? 1 : 0, time_match ? 1 : 0, digest_match ? 1 : 0,
           h.batch_pass[0].singles + h.batch_pass[1].singles, marks, h.batch_pass[1].mark.first_frame,
           h.batch_pass[1].mark.first_time, h.batch_pass[1].mark.frame60, h.batch_pass[1].mark.time60, short_hex, full_hex);
    return 0;
}

#define DS_STATE_FRAMES 4u
/* hash the video and audio of exactly DS_STATE_FRAMES frames with only the button held (DS_HARNESS_KEYS: none); 0 when a frame was not
 * hashed */
static int state_window(struct retro_api *api, unsigned held, uint8_t video[32], uint8_t audio[32])
{
    unsigned i;

    memset(h.key, 0, sizeof h.key);
    if (held < DS_HARNESS_KEYS) {
        h.key[held] = 1;
    }
    ds_sha256_init(&h.cycle_frame_hasher);
    ds_sha256_init(&h.cycle_audio_hasher);
    h.digest_frames = 0u;
    h.digest_audio_frames = 0u;
    for (i = 0u; i < DS_STATE_FRAMES; i++) {
        api->run();
    }
    ds_sha256_final(&h.cycle_frame_hasher, video);
    ds_sha256_final(&h.cycle_audio_hasher, audio);
    return h.digest_frames == DS_STATE_FRAMES && h.digest_audio_frames != 0u;
}

/* the save-state round trip through the public entry points: save, play the reference window, play something else, load, and require
 * the reference window again. The changed window must differ in picture, or the comparison would pass with a load that did nothing. */
static int run_state_roundtrip(struct retro_api *api, const struct retro_game_info *game)
{
    uint8_t video[3][32];
    uint8_t audio[3][32];
    const char *fail = NULL;
    void *state = NULL;
    size_t size;
    unsigned i;

    h.digest = 1;
    ds_sha256_init(&h.cycle_frame_hasher);
    ds_sha256_init(&h.cycle_audio_hasher);
    if (api->load_game(game) != true) {
        printf("LIBRETRO_STATE FAIL reason=load\n");
        return 1;
    }
    size = api->serialize_size();
    if (size == 0u) {
        fail = "size";
    } else if ((state = malloc(size)) == NULL) {
        fail = "serialize";
    }
    if (fail == NULL) {
        for (i = 0u; i < 5u; i++) {
            api->run();
        }
        if (!api->serialize(state, size)) {
            fail = "serialize";
        }
    }
    if (fail == NULL && !state_window(api, DS_HARNESS_KEYS, video[0], audio[0])) {
        fail = "continuation";
    }
    if (fail == NULL) {
        h.key[RETRO_DEVICE_ID_JOYPAD_B] = 1;
        for (i = 0u; i < 3u; i++) {
            api->run();
        }
        if (!state_window(api, DS_HARNESS_KEYS, video[1], audio[1]) || memcmp(video[1], video[0], 32u) == 0) {
            fail = "vacuous";
        }
    }
    if (fail == NULL && !api->unserialize(state, size)) {
        fail = "unserialize";
    }
    if (fail == NULL && (!state_window(api, DS_HARNESS_KEYS, video[2], audio[2]) || memcmp(video[2], video[0], 32u) != 0 ||
                         memcmp(audio[2], audio[0], 32u) != 0)) {
        fail = "continuation";
    }
    api->unload_game();
    if (fail == NULL && api->serialize_size() != 0u) {
        fail = "size_after_unload";
    }
    free(state);
    if (fail != NULL) {
        printf("LIBRETRO_STATE FAIL reason=%s\n", fail);
        return 1;
    }
    printf("LIBRETRO_STATE ok bytes=%zu frames=%u\n", size, DS_STATE_FRAMES);
    return 0;
}

#define DS_STATE_FILE_MAX (16u * 1024u * 1024u)

/* the two windows of a save or a resume as four hex digests: video and audio with no button, then with II held */
static int state_two_windows(struct retro_api *api, char hex[4][65])
{
    uint8_t video[32];
    uint8_t audio[32];
    unsigned w;

    for (w = 0u; w < 2u; w++) {
        if (!state_window(api, w == 0u ? DS_HARNESS_KEYS : RETRO_DEVICE_ID_JOYPAD_A, video, audio)) {
            return 0;
        }
        hex32(video, hex[2u * w]);
        hex32(audio, hex[2u * w + 1u]);
    }
    memset(h.key, 0, sizeof h.key);
    return 1;
}

static int write_file(const char *path, const void *data, size_t size)
{
    FILE *file = fopen(path, "wb");
    int ok;

    if (file == NULL) {
        return 0;
    }
    ok = fwrite(data, 1u, size, file) == size;
    return fclose(file) == 0 && ok;
}

/* the saving process: play to a picture a fresh boot does not show, save, and record what follows the save */
static int run_state_save(struct retro_api *api, const struct retro_game_info *game, const char *state_path, const char *ref_path)
{
    char hex[4][65];
    char ref[4u * 65u + 1u];
    const char *fail = NULL;
    void *state = NULL;
    size_t size = 0u;
    unsigned i;
    int code = 1;

    h.digest = 1;
    if (api->load_game(game) != true) {
        printf("LIBRETRO_STATE_SAVE FAIL reason=load\n");
        return 1;
    }
    for (i = 0u; i < 8u; i++) {
        h.key[RETRO_DEVICE_ID_JOYPAD_B] = i >= 2u && i < 5u;
        api->run();
    }
    size = api->serialize_size();
    if (size == 0u || size > DS_STATE_FILE_MAX) {
        fail = "size";
    } else if ((state = malloc(size)) == NULL || !api->serialize(state, size) || !h_saved.seen) {
        fail = "serialize";
    } else if (!state_two_windows(api, hex)) {
        fail = "continuation";
    } else if (strcmp(hex[2], hex[0]) == 0) {
        fail = "vacuous";
    } else {
        (void)snprintf(ref, sizeof ref, "%s\n%s\n%s\n%s\n", hex[0], hex[1], hex[2], hex[3]);
        if (!write_file(state_path, state, size) || !write_file(ref_path, ref, strlen(ref))) {
            fprintf(stderr, "cannot write the state or the ref file\n");
            code = 2;
            fail = "write";
        }
    }
    api->unload_game();
    free(state);
    if (fail != NULL) {
        printf("LIBRETRO_STATE_SAVE FAIL reason=%s\n", fail);
        return code;
    }
    printf("LIBRETRO_STATE_SAVE ok bytes=%zu frame=%llu time=%llu\n", size, h_saved.frame, h_saved.time);
    return 0;
}

/* the resuming process: boot, load the file (unless the control says not to) and require what the saving process recorded */
static int run_state_resume(struct retro_api *api, const struct retro_game_info *game, const char *state_path, const char *ref_path,
                            int no_load)
{
    char want[4][65];
    char hex[4][65];
    const char *fail = NULL;
    FILE *state_file;
    FILE *ref_file;
    unsigned char *state = NULL;
    size_t size = 0u;
    unsigned i;
    int ref_ok = 1;

    state_file = fopen(state_path, "rb");
    ref_file = fopen(ref_path, "rb");
    if (state_file == NULL || ref_file == NULL) {
        fprintf(stderr, "cannot open the state or the ref file\n");
        if (state_file != NULL) {
            fclose(state_file);
        }
        if (ref_file != NULL) {
            fclose(ref_file);
        }
        return 2;
    }
    for (i = 0u; i < 4u; i++) {
        ref_ok = ref_ok && fscanf(ref_file, "%64[0-9a-f]\n", want[i]) == 1 && strlen(want[i]) == 64u;
    }
    fclose(ref_file);
    state = malloc((size_t)DS_STATE_FILE_MAX + 1u);
    if (state != NULL) {
        size = fread(state, 1u, (size_t)DS_STATE_FILE_MAX + 1u, state_file);
    }
    if (!ref_ok || state == NULL || ferror(state_file) != 0 || size == 0u || size > DS_STATE_FILE_MAX) {
        fail = "read";
    }
    fclose(state_file);
    h.digest = 1;
    if (fail == NULL && api->load_game(game) != true) {
        fail = "load";
    } else if (fail == NULL) {
        api->run();
        if (!no_load && (!api->unserialize(state, size) || !h_restored.seen)) {
            fail = "unserialize";
        } else if (!state_two_windows(api, hex) || strcmp(hex[0], want[0]) != 0 || strcmp(hex[1], want[1]) != 0) {
            fail = "continuation";
        } else if (strcmp(hex[2], want[2]) != 0 || strcmp(hex[3], want[3]) != 0) {
            fail = "input";
        }
        api->unload_game();
    }
    free(state);
    if (fail != NULL) {
        if (strcmp(fail, "unserialize") == 0) {
            printf("LIBRETRO_STATE_RESUME FAIL reason=unserialize detail=%s\n", h_refusal[0] != '\0' ? h_refusal : "none");
        } else {
            printf("LIBRETRO_STATE_RESUME FAIL reason=%s\n", fail);
        }
        return 1;
    }
    printf("LIBRETRO_STATE_RESUME ok bytes=%zu frame=%llu time=%llu\n", size, h_restored.frame, h_restored.time);
    return 0;
}

static int latency_timeline(struct retro_api *api, const struct retro_game_info *game, unsigned frames, unsigned push,
                            unsigned button, char digest_hex[65])
{
    uint8_t digest[32];
    unsigned call;
    int valid = 1;

    memset(h.key, 0, sizeof h.key);
    opt.phase = 1;
    valid = api->load_game(game);
    opt.phase = 0;
    if (!valid) {
        return 0;
    }
    ds_sha256_init(&latency.timeline);
    latency.valid = 0u;
    for (call = 1u; call <= frames; call++) {
        unsigned polls = h.poll_count;

        if (call == push && button < DS_HARNESS_KEYS) {
            h.key[button] = 1;
        }
        latency.call = call;
        latency.callbacks = 0u;
        opt.phase = 2;
        api->run();
        opt.phase = 0;
        latency.call = 0u;
        if (latency.callbacks != 1u || latency.valid != call || h.poll_count - polls != 1u) {
            valid = 0;
            break;
        }
    }
    api->unload_game();
    ds_sha256_final(&latency.timeline, digest);
    hex32(digest, digest_hex);
    return valid;
}

static int run_latency(struct retro_api *api, const struct retro_game_info *game, unsigned frames, unsigned push, unsigned button)
{
    char neutral[65];
    char stimulus[65];
    int valid;

    latency.baseline = calloc((size_t)frames * DS_HARNESS_HEIGHT, sizeof *latency.baseline);
    if (latency.baseline == NULL) {
        printf("LIBRETRO_LATENCY FAIL reason=allocation\n");
        return 1;
    }
    valid = latency_timeline(api, game, frames, 0u, DS_HARNESS_KEYS, neutral);
    latency.comparing = 1;
    if (valid) {
        valid = latency_timeline(api, game, frames, push, button, stimulus);
    }
    free(latency.baseline);
    latency.baseline = NULL;
    if (!valid || opt.line_malformed || opt.line_count != 2u || opt.line_total != 2u ||
        strcmp(opt.lines[0].console, opt.lines[1].console) != 0 ||
        strcmp(opt.lines[0].source, opt.lines[1].source) != 0) {
        printf("LIBRETRO_LATENCY FAIL reason=timeline_or_console\n");
        return 1;
    }
    printf("LIBRETRO_LATENCY ok console=%s d6=%s source=%s frames=%u push=%u first_call=%u first_row=%u "
           "first_lower_call=%u first_lower_row=%u first_i=%u first_other=%u neutral_digest=%s stimulus_digest=%s\n",
           opt.lines[0].console, opt.lines[0].value, opt.lines[0].source, frames, push, latency.first_call, latency.first_row,
           latency.first_lower_call, latency.first_lower_row, latency.first_i, latency.first_other, neutral, stimulus);
    return 0;
}

static int compare_ms(const void *a, const void *b)
{
    double x = *(const double *)a;
    double y = *(const double *)b;

    return (x > y) - (x < y);
}

/* the timing mode: each repeat is a load, N timed runs and an unload. A repeat that did not deliver N frames fails, so a module that
 * did no work cannot look fast. The figure is an observation; nothing here judges it. */
static int run_time(struct retro_api *api, const struct retro_game_info *game, unsigned frames, unsigned repeats)
{
    double ms[DS_TIME_REPEATS_MAX];
    struct retro_system_av_info av;
    double median;
    unsigned n;
    unsigned i;

    h.timing = 1;
    memset(&av, 0, sizeof av);
    for (n = 0u; n < repeats; n++) {
        struct timespec start;
        struct timespec stop;

        if (api->load_game(game) != true) {
            printf("LIBRETRO_TIME FAIL reason=load_game\n");
            return 1;
        }
        api->get_system_av_info(&av);
        h.timed_frames = 0u;
        if (timespec_get(&start, TIME_UTC) != TIME_UTC) {
            printf("LIBRETRO_TIME FAIL reason=clock\n");
            api->unload_game();
            return 1;
        }
        for (i = 0u; i < frames; i++) {
            api->run();
        }
        if (timespec_get(&stop, TIME_UTC) != TIME_UTC) {
            printf("LIBRETRO_TIME FAIL reason=clock\n");
            api->unload_game();
            return 1;
        }
        api->unload_game();
        if (h.timed_frames != frames) {
            printf("LIBRETRO_TIME FAIL reason=frame_count\n");
            return 1;
        }
        ms[n] = (double)(stop.tv_sec - start.tv_sec) * 1000.0 + (double)(stop.tv_nsec - start.tv_nsec) / 1000000.0;
    }
    qsort(ms, repeats, sizeof ms[0], compare_ms);
    median = (ms[(repeats - 1u) / 2u] + ms[repeats / 2u]) / 2.0;
    if (median <= 0.0 || av.timing.fps <= 0.0) {
        printf("LIBRETRO_TIME FAIL reason=measurement\n");
        return 1;
    }
    printf("LIBRETRO_TIME ok frames=%u repeats=%u median_ms=%.1f realtime_ratio=%.2f\n", frames, repeats, median,
           (double)frames / av.timing.fps * 1000.0 / median);
    return 0;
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

        if (c > 0u) {
            /* a fresh frontend session after deinit: re-install the callbacks, then init */
            install_callbacks(api);
            api->init();
        }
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
        if (c == 0u) {
            /* the lifecycle proof: a second unload and a second deinit are no-ops, and the next cycle loads after a full teardown */
            api->unload_game();
            api->deinit();
            api->deinit();
            printf("LIBRETRO_UNLOAD ok\n");
        }
    }
    /* the adapter polls input exactly once per retro_run (ds_poll_input at the top of retro_run); a mismatch means a run skipped the
     * poll or polled twice, so the pad level would lag or advance incorrectly. */
    if (h.poll_count != frames) {
        printf("LIBRETRO_RESULT FAIL reason=poll_count\n");
        return 1;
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
    struct retro_game_info null_data;
    struct retro_game_info zero_size;
    struct retro_game_info oversize;
    uint8_t byte = 0u;
    int null_game_refused;
    int null_data_refused;
    int zero_size_refused;
    int oversize_refused;

    memset(&null_data, 0, sizeof null_data);
    memset(&zero_size, 0, sizeof zero_size);
    memset(&oversize, 0, sizeof oversize);
    null_data.data = NULL;
    null_data.size = 1u;
    zero_size.data = &byte;
    zero_size.size = 0u;
    oversize.data = &byte;
    oversize.size = (size_t)DS_LIBRETRO_MAX_CONTENT + 1u;

    null_game_refused = api->load_game(NULL) == false;
    null_data_refused = api->load_game(&null_data) == false;
    zero_size_refused = api->load_game(&zero_size) == false;
    oversize_refused = api->load_game(&oversize) == false;
    if (!null_game_refused || !null_data_refused || !zero_size_refused || !oversize_refused) {
        printf("LIBRETRO_RESULT FAIL reason=load_refusal\n");
        return 1;
    }
    printf("LIBRETRO_REFUSAL ok null_game=refused null_data=refused zero_size=refused oversize=refused\n");
    /* a 192 KiB image passes the adapter cap and is refused by the core's size classifier (it is not in the size enum, LED-LOAD-0004);
     * the adapter must log the boot refusal with the core status name and the content size, and the harness must see it through the
     * frontend log callback. (The probe moved to 192 KiB when 768 KiB began to be accepted.) */
    {
        uint8_t *big = (uint8_t *)calloc(1u, 196608u);
        struct retro_game_info big_game;
        int big_refused;
        int big_named;

        if (big == NULL) {
            printf("LIBRETRO_RESULT FAIL reason=alloc\n");
            return 1;
        }
        memset(&big_game, 0, sizeof big_game);
        big_game.data = big;
        big_game.size = 196608u;
        big_refused = api->load_game(&big_game) == false;
        big_named = strstr(h_last_log, "load.size_unsupported") != NULL && strstr(h_last_log, "196608") != NULL;
        free(big);
        if (!big_refused || !big_named) {
            printf("LIBRETRO_RESULT FAIL reason=diagnostic\n");
            return 1;
        }
        printf("LIBRETRO_DIAGNOSTIC ok boot_refusal=load.size_unsupported size=196608\n");
    }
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

static void usage(void)
{
    fprintf(stderr, "usage: libretro_harness --core PATH --rom PATH [--frames N] [--cycles N] [--dump-audio PATH] [--check-contract] | "
                    "--core PATH --check-sizes ROM_A ROM_B | --state-roundtrip --core PATH --rom PATH | "
                    "--state-save|--state-resume --core PATH --rom PATH --state FILE --ref FILE [--no-load] [--option K=V] | --digest --core PATH --rom PATH [--frames N] [--option K=V] [--option-null K] "
                    "[--late-option K=V [--late-reset]] | "
                    "--time --core PATH --rom PATH --frames N --repeats R | "
                    "--latency CALL none|I|II --core PATH --rom PATH [--frames N] [--option K=V] | "
                    "--audio-batch --core PATH --rom PATH [--frames N]\n");
    fprintf(stderr, "   --audio-batch    runs a full-return pass and a short-return pass in one process and compares the per-call "
                    "mapping, the delivered total, the frame index, the machine time and the audio digest; requires 60 <= --frames "
                    "<= 600: the duospool frame-60 log mark only exists at exactly 60 runs in one load\n");
}

static unsigned parse_positive_count(const char *text, unsigned max)
{
    char *end;
    unsigned long value;

    if (*text < '0' || *text > '9') {
        return 0u;
    }
    value = strtoul(text, &end, 10);
    return *end == '\0' && value != 0u && value <= max ? (unsigned)value : 0u;
}

int main(int argc, char **argv)
{
    struct retro_api api;
    struct retro_system_info info;
    struct retro_system_av_info av;
    struct retro_game_info game;
    const char *core_path = NULL;
    const char *rom_path = NULL;
    const char *size_a = NULL;
    const char *size_b = NULL;
    const char *dump_path = NULL;
    unsigned frames = 60u;
    unsigned cycles = 2u;
    int check = 0;
    int check_sizes = 0;
    int digest_mode = 0;
    int time_mode = 0;
    int batch_mode = 0;
    int cycles_set = 0;
    int state_mode = 0;
    int save_mode = 0;
    int resume_mode = 0;
    int no_load = 0;
    const char *state_path = NULL;
    const char *ref_path = NULL;
    unsigned latency_call = 0u;
    unsigned latency_button = DS_HARNESS_KEYS;
    unsigned repeats = 0u;
    uint8_t *rom = NULL;
    size_t rom_size = 0u;
    void *handle;
    int code = 2;
    int i;

#ifdef _WIN32
    /* lines end in LF on every platform: the scripts that read them compare bytes */
    (void)_setmode(_fileno(stdout), _O_BINARY);
#endif
    memset(&api, 0, sizeof api);
    memset(&h, 0, sizeof h);
    memset(&opt, 0, sizeof opt);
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
            frames = parse_positive_count(next, UINT_MAX);
            if (frames == 0u) {
                usage();
                return 2;
            }
            i++;
        } else if (strcmp(arg, "--cycles") == 0 && next != NULL) {
            unsigned long value = strtoul(next, NULL, 10);

            cycles = (unsigned)value;
            cycles_set = 1;
            i++;
        } else if (strcmp(arg, "--dump-audio") == 0 && next != NULL) {
            dump_path = next;
            i++;
        } else if (strcmp(arg, "--option") == 0 && next != NULL) {
            if (opt.count >= DS_OPT_MAX || !opt_parse(next, 1, &opt.pairs[opt.count])) {
                usage();
                return 2;
            }
            opt.count++;
            i++;
        } else if (strcmp(arg, "--option-null") == 0 && next != NULL) {
            if (opt.count >= DS_OPT_MAX || !opt_parse(next, 0, &opt.pairs[opt.count])) {
                usage();
                return 2;
            }
            opt.count++;
            i++;
        } else if (strcmp(arg, "--late-option") == 0 && next != NULL) {
            if (opt.have_late || !opt_parse(next, 1, &opt.late)) {
                usage();
                return 2;
            }
            opt.have_late = 1;
            i++;
        } else if (strcmp(arg, "--late-reset") == 0) {
            opt.late_reset = 1;
        } else if (strcmp(arg, "--digest") == 0) {
            digest_mode = 1;
        } else if (strcmp(arg, "--time") == 0) {
            time_mode = 1;
        } else if (strcmp(arg, "--audio-batch") == 0) {
            batch_mode = 1;
        } else if (strcmp(arg, "--state-roundtrip") == 0) {
            state_mode = 1;
        } else if (strcmp(arg, "--state-save") == 0) {
            save_mode = 1;
        } else if (strcmp(arg, "--state-resume") == 0) {
            resume_mode = 1;
        } else if (strcmp(arg, "--no-load") == 0) {
            no_load = 1;
        } else if (strcmp(arg, "--state") == 0 && next != NULL) {
            state_path = next;
            i++;
        } else if (strcmp(arg, "--ref") == 0 && next != NULL) {
            ref_path = next;
            i++;
        } else if (strcmp(arg, "--latency") == 0 && i + 2 < argc) {
            unsigned call = parse_positive_count(next, DS_LATENCY_FRAMES_MAX);
            const char *button = argv[i + 2];

            if (latency_call != 0u || call == 0u) {
                usage();
                return 2;
            }
            latency_call = call;
            if (strcmp(button, "I") == 0) {
                latency_button = RETRO_DEVICE_ID_JOYPAD_B;
            } else if (strcmp(button, "II") == 0) {
                latency_button = RETRO_DEVICE_ID_JOYPAD_A;
            } else if (strcmp(button, "none") != 0) {
                usage();
                return 2;
            }
            i += 2;
        } else if (strcmp(arg, "--repeats") == 0 && next != NULL) {
            unsigned long value = strtoul(next, NULL, 10);

            repeats = value > DS_TIME_REPEATS_MAX ? 0u : (unsigned)value;
            i++;
        } else if (strcmp(arg, "--check-contract") == 0) {
            check = 1;
        } else if (strcmp(arg, "--check-sizes") == 0 && i + 2 < argc) {
            size_a = argv[i + 1];
            size_b = argv[i + 2];
            check_sizes = 1;
            i += 2;
        } else {
            usage();
            return 2;
        }
    }
    if (check_sizes) {
        if (core_path == NULL || size_a == NULL || size_b == NULL) {
            usage();
            return 2;
        }
    } else if (core_path == NULL || rom_path == NULL || frames == 0u || cycles == 0u) {
        usage();
        return 2;
    }
    if (batch_mode) {
        /* the two passes are one load of 60+ runs each so both adapter log marks exist; every other mode and the cycle split
         * are refused, because they change the pass shape or the dump path */
        if (frames < 60u || frames > DS_BATCH_FRAMES_MAX) {
            fprintf(stderr, "--audio-batch requires 60 <= --frames <= 600: the duospool frame-60 log mark only exists at exactly 60 runs in one load\n");
            usage();
            return 2;
        }
        if (check || check_sizes || digest_mode || time_mode || state_mode || save_mode || resume_mode ||
            latency_call != 0u || dump_path != NULL || cycles_set || repeats != 0u) {
            usage();
            return 2;
        }
    }
    if ((digest_mode && (check || check_sizes)) || (time_mode && (check || check_sizes || digest_mode || repeats == 0u))) {
        usage();
        return 2;
    }
    if (state_mode && (check || check_sizes || digest_mode || time_mode || latency_call != 0u || dump_path != NULL)) {
        usage();
        return 2;
    }
    if ((save_mode && resume_mode) || (no_load && !resume_mode) ||
        ((save_mode || resume_mode) != (state_path != NULL && ref_path != NULL)) ||
        (!(save_mode || resume_mode) && (state_path != NULL || ref_path != NULL)) ||
        ((save_mode || resume_mode) && (check || check_sizes || digest_mode || time_mode || state_mode || latency_call != 0u || dump_path != NULL))) {
        usage();
        return 2;
    }
    if (latency_call != 0u && (check || check_sizes || digest_mode || time_mode || frames < latency_call ||
                               frames > DS_LATENCY_FRAMES_MAX || opt.have_late || opt.late_reset)) {
        usage();
        return 2;
    }
    if ((opt.count > 0u && !digest_mode && latency_call == 0u && !save_mode && !resume_mode) ||
        ((opt.have_late || opt.late_reset) && (!digest_mode || !opt.have_late || frames < 2u))) {
        /* Late options belong to the digest mode and require two frames. */
        usage();
        return 2;
    }
    if (dump_path != NULL && (check || check_sizes || digest_mode || time_mode || latency_call != 0u)) {
        /* the quiet, digest, timing and size-check paths never write a dump: refuse the combination before dlopen */
        usage();
        return 2;
    }
    if (dump_path != NULL) {
        h.audio_dump = fopen(dump_path, "wb");
        if (h.audio_dump == NULL) {
            usage();
            return 2;
        }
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
    *(void **)(&ds_last_input_mask) = dlsym(handle, "duospool_libretro_last_input_mask");
    /* The input check needs the diagnostic. The measurement modes run on a product module. */
    if (ds_last_input_mask == NULL && !digest_mode && !time_mode && !state_mode && !save_mode && !resume_mode && !batch_mode &&
        latency_call == 0u) {
        fprintf(stderr, "missing symbol duospool_libretro_last_input_mask\n");
        dlclose(handle);
        return 2;
    }
    install_callbacks(&api);
    api.init();
    if (api.api_version() != RETRO_API_VERSION) {
        printf("LIBRETRO_RESULT FAIL reason=api_version\n");
        code = 1;
        goto done;
    }
    if (check_sizes) {
        code = check_sizes_run(&api, size_a, size_b);
        goto done;
    }
    if (digest_mode || time_mode || state_mode || save_mode || resume_mode || batch_mode || latency_call != 0u) {
        if (!read_rom(rom_path, &rom, &rom_size)) {
            const char *mode = batch_mode ? "LIBRETRO_AUDIO_BATCH" :
                               latency_call != 0u ? "LIBRETRO_LATENCY" :
                               state_mode ? "LIBRETRO_STATE" : time_mode ? "LIBRETRO_TIME" : "LIBRETRO_DIGEST";

            if (save_mode || resume_mode) {
                fprintf(stderr, "cannot read the ROM\n");
                code = 2;
                goto done;
            }
            printf("%s FAIL reason=rom_read\n", mode);
            code = 1;
            goto done;
        }
        memset(&game, 0, sizeof game);
        game.path = rom_path;
        game.data = rom;
        game.size = rom_size;
        if (save_mode) {
            code = run_state_save(&api, &game, state_path, ref_path);
        } else if (resume_mode) {
            code = run_state_resume(&api, &game, state_path, ref_path, no_load);
        } else if (state_mode) {
            code = run_state_roundtrip(&api, &game);
        } else if (latency_call != 0u) {
            code = run_latency(&api, &game, frames, latency_call, latency_button);
        } else if (batch_mode) {
            code = run_audio_batch(&api, &game, frames);
        } else {
            code = time_mode ? run_time(&api, &game, frames, repeats) : run_digest(&api, &game, frames);
        }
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
        printf("LIBRETRO_AV_INFO ok width=%u height=%u aspect=%.3f fps=%.3f sample_rate=%.0f\n", av.geometry.base_width, av.geometry.base_height,
               av.geometry.aspect_ratio, av.timing.fps, av.timing.sample_rate);
        memset(&game, 0, sizeof game);
        game.path = rom_path;
        game.data = rom;
        game.size = rom_size;
        code = check_input(&api, &game);
        if (code == 0) {
            code = check_reset(&api, &game);
        }
        if (code == 0) {
            code = run_frames(&api, &game, frames, cycles);
        }
    } else {
        code = check_contract(&api);
    }
done:
    api.deinit();
    dlclose(handle);
    free(rom);
    if (h.audio_dump != NULL) {
        fclose(h.audio_dump);
    }
    return code;
}
