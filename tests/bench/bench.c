/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * bench.c - ds_bench, the named-workload benchmark (plan 06-08; D-271 to D-274, T-06-27 to T-06-30). See bench.h for the contract. A workload is one authored fixture, one run bound and a sink set; every iteration boots fresh outside the timer,
 * times ONE ds_run call and then asserts what came out, so a fast run that produced the wrong thing is red and not a good number. The pins (machine_time, steps, final-state digest, one sink digest) are repeatability change detectors:
 * they say the machine still does what it did when the pin was taken, nothing about hardware speed or accuracy. The workload table is hand-edited TOML read through the repository's one TOML parser (scripts/conformance-flatten), so this file
 * reads the flattened TSV and has no TOML parser of its own (D-51). Host and build facts are written by scripts/bench as sanitised text and are untrusted here too: a value outside the safe character set is refused, so it cannot inject a key.
 * Exit codes: 0 every workload passed, 1 an assertion failed (the record is still written, with no rates), 2 refused or harness error (no record). Modes: check (one iteration per workload, no timing), measure (3 warm-up and 15 timed iterations,
 * optimised builds only) and test-clock (a canned clock and a 50,000 clock bound, so the statistics and the record are exercised in milliseconds). Evidence tier E0 throughout.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bench.h"
#include "ds_core.h"
#include "ds_obs.h"
#include "ds_serial.h"
#include "ds_sha256.h"
#include "duospool_run.h"

#define EVIDENCE "evidence=E0-repeatability-only"
#define CLAIM "repeatability change detector; no hardware speed or accuracy claim"
#define JUDGE "the DSV1 reading of src/runner/dsv1.c, a repeatability check and not an independent judge"

/* the build state of this binary: set by CMakeLists.txt from the flags, and read again from the compiler macros */
#ifndef DS_BENCH_FLAGS_OPTIMIZED
#define DS_BENCH_FLAGS_OPTIMIZED 0
#endif
#ifndef DS_BENCH_FLAGS_SANITIZED
#define DS_BENCH_FLAGS_SANITIZED 0
#endif
#ifndef DS_BENCH_ALLOC_SHIM
#define DS_BENCH_ALLOC_SHIM 0
#endif
#ifndef DS_BUILD_ID
#define DS_BUILD_ID "unset"
#endif
#define STR_(x) #x
#define STR(x) STR_(x)
#if defined(__clang__)
#define COMPILER_TEXT "clang " STR(__clang_major__) "." STR(__clang_minor__) "." STR(__clang_patchlevel__)
#elif defined(__GNUC__)
#define COMPILER_TEXT "gcc " STR(__GNUC__) "." STR(__GNUC_MINOR__) "." STR(__GNUC_PATCHLEVEL__)
#else
#define COMPILER_TEXT "unknown"
#endif

static int build_optimized(void)
{
#if defined(__OPTIMIZE__)
    return DS_BENCH_FLAGS_OPTIMIZED != 0;
#else
    return 0;
#endif
}

static int build_sanitized(void)
{
    int on = DS_BENCH_FLAGS_SANITIZED != 0;

#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
    on = 1;
#endif
#ifdef __has_feature
#if __has_feature(address_sanitizer) || __has_feature(undefined_behavior_sanitizer) || __has_feature(thread_sanitizer) || __has_feature(memory_sanitizer)
    on = 1;
#endif
#endif
    return on;
}

/* ---- limits and the codes of a failed assertion (the order of the assertions in D-273) ---- */

#define MAX_WORKLOADS 8u
#define NAME_MAX_CHARS 47u
#define TSV_MAX_BYTES 262144u
#define FACT_VALUE_MAX 80u
#define FACT_LINE_MAX 128u
#define TEST_CLOCK_BOUND 50000u
#define VIDEO_SINK_BYTES 16777216u /* 16 MiB: the whole run of video-spr-limit in one call, so no record is lost */
#define PSG_SINK_RECORDS 65536u    /* 1.5 MiB */
#define PCM_SINK_FRAMES 131072u    /* 1 MiB: 12,000,036 clocks make 62,501 frames */
#define SINK_TOUCH_BYTES 4096u

enum fail_code { F_UNTIL, F_PIN, F_VERDICT, F_LOST, F_OUTPUT, F_INPUT, F_COUNT };

static const char *const fail_name[F_COUNT] = {"BENCH_UNTIL", "BENCH_PIN_MISMATCH", "BENCH_VERDICT", "BENCH_LOST", "BENCH_OUTPUT_MISMATCH", "BENCH_INPUT_MISMATCH"};

enum run_mode { MODE_NONE, MODE_CHECK, MODE_MEASURE, MODE_TEST_CLOCK, MODE_PINS };

struct options {
    enum run_mode mode;
    const char *workloads;
    const char *manifests;
    const char *rom_dir;
    const char *out;
    const char *build_info;
    const char *host_info;
    const char *only;
    const char *pins;
    const char *test_clock;
    int selftest_stats;
};

struct workload {
    char table[NAME_MAX_CHARS + 1u];
    char id[NAME_MAX_CHARS + 1u];
    char rom[NAME_MAX_CHARS + 1u];
    char sinks[32];
    uint64_t until_mclk;
    uint64_t dsv1_id;
    uint64_t dsv1_checks;
    uint64_t machine_time;
    uint64_t steps;
    char digest[2u * DS_SHA256_BYTES + 1u];
    char sink_digest[2u * DS_SHA256_BYTES + 1u];
    int sink_video;
    int sink_psg;
    int sink_pcm;
    unsigned seen; /* one bit per key, see key_names */
};

enum { K_ID, K_ROM, K_UNTIL, K_SINKS, K_DSV1_ID, K_DSV1_CHECKS, K_MACHINE_TIME, K_STEPS, K_DIGEST, K_SINK_DIGEST, K_COUNT };
static const char *const key_names[K_COUNT] = {"id", "rom", "until_mclk", "sinks", "dsv1_id", "dsv1_checks", "machine_time", "steps", "digest", "sink_digest"};

struct wl_result {
    int failed;
    unsigned codes; /* bit per enum fail_code */
    int snap_failed;
    unsigned iterations;
    uint32_t reason;
    uint64_t machine_time;
    uint64_t steps;
    unsigned dsv1_outcome;
    const char *dsv1_reason;
    uint64_t lost;
    char sink_hex[2u * DS_SHA256_BYTES + 1u];
    char digest_hex[2u * DS_SHA256_BYTES + 1u];
    char rom_hex[2u * DS_SHA256_BYTES + 1u];
    uint64_t rom_bytes;
    int ran;
    uint64_t samples[BENCH_ITERATIONS];
    unsigned nsamples;
};

struct facts {
    char commit[FACT_VALUE_MAX + 1u];
    char preset[FACT_VALUE_MAX + 1u];
    char flags[FACT_VALUE_MAX + 1u];
    char system[FACT_VALUE_MAX + 1u];
    char machine[FACT_VALUE_MAX + 1u];
    char cpu_model[FACT_VALUE_MAX + 1u];
    uint64_t cpu_count;
};

static int die(const char *code, const char *what, const char *detail)
{
    printf("%s %s%s%s\n", code, what, detail != NULL ? " " : "", detail != NULL ? detail : "");
    return 2;
}

static void hex_of(const uint8_t *d, char out[2u * DS_SHA256_BYTES + 1u])
{
    static const char digits[] = "0123456789abcdef";
    unsigned i;

    for (i = 0u; i < DS_SHA256_BYTES; i++) {
        out[2u * i] = digits[d[i] >> 4];
        out[2u * i + 1u] = digits[d[i] & 15u];
    }
    out[2u * DS_SHA256_BYTES] = '\0';
}

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t le64(const uint8_t *p)
{
    return (uint64_t)le32(p) | ((uint64_t)le32(p + 4) << 32);
}

/* strict decimal: digits only, no sign, no leading zero except 0 itself, at most 20 digits, no u64 overflow */
static int parse_u64(const char *s, uint64_t *out)
{
    uint64_t v = 0u;
    size_t i;
    size_t n = strlen(s);

    if (n < 1u || n > 20u || (n > 1u && s[0] == '0')) {
        return 1;
    }
    for (i = 0u; i < n; i++) {
        uint64_t digit;

        if (s[i] < '0' || s[i] > '9') {
            return 1;
        }
        digit = (uint64_t)(s[i] - '0');
        if (v > (UINT64_MAX - digit) / 10u) {
            return 1;
        }
        v = v * 10u + digit;
    }
    *out = v;
    return 0;
}

/* a name of the safe set for a table, an id or a rom: lower case letters, digits, underscore and hyphen, first a letter */
static int safe_name(const char *s, int hyphen)
{
    size_t i;
    size_t n = strlen(s);

    if (n < 1u || n > NAME_MAX_CHARS || s[0] < 'a' || s[0] > 'z') {
        return 0;
    }
    for (i = 0u; i < n; i++) {
        char c = s[i];

        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (hyphen ? c == '-' : c == '_'))) {
            return 0;
        }
    }
    return 1;
}

static int is_hex64(const char *s)
{
    size_t i;

    if (strlen(s) != 2u * DS_SHA256_BYTES) {
        return 0;
    }
    for (i = 0u; i < 2u * DS_SHA256_BYTES; i++) {
        if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f'))) {
            return 0;
        }
    }
    return 1;
}

/* a fact value of the safe set: letters, digits, space and . _ , : + ( ) / - ; nothing that can end a string, a line or a table */
static int safe_fact_char(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '.' || c == '_' || c == ',' || c == ':' || c == '+' || c == '(' || c == ')' || c == '/' || c == '-';
}

static int safe_fact(const char *s)
{
    size_t i;
    size_t n = strlen(s);

    if (n < 1u || n > FACT_VALUE_MAX) {
        return 0;
    }
    for (i = 0u; i < n; i++) {
        if (!safe_fact_char(s[i])) {
            return 0;
        }
    }
    return 1;
}

/* the whole of a small file into a malloc'd, NUL-terminated buffer; NULL when it is missing, unreadable or over the cap */
static char *slurp(const char *path, size_t cap, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *b;
    size_t n;

    if (f == NULL) {
        return NULL;
    }
    b = (char *)malloc(cap + 1u);
    if (b == NULL) {
        fclose(f);
        return NULL;
    }
    n = fread(b, 1u, cap + 1u, f);
    if (ferror(f) || n > cap) {
        fclose(f);
        free(b);
        return NULL;
    }
    fclose(f);
    b[n] = '\0';
    *len = n;
    return b;
}

/* split a line at its tabs in place; empty fields are kept; returns the number of fields (at most max) */
static unsigned split_tabs(char *line, char **f, unsigned max)
{
    unsigned n = 0u;

    f[n++] = line;
    while (*line != '\0' && n < max) {
        if (*line == '\t') {
            *line = '\0';
            f[n++] = line + 1;
        }
        line++;
    }
    return n;
}

/* ---- the fact files of scripts/bench (key=value lines, safe characters only) ---- */

static int read_facts(const char *path, const char *const *keys, unsigned nkeys, char (*vals)[FACT_VALUE_MAX + 1u])
{
    size_t len = 0u;
    char *buf = slurp(path, 4096u, &len);
    char *line;
    unsigned seen = 0u;

    if (buf == NULL) {
        return die("BENCH_FACTS", "cannot read the facts file", path);
    }
    for (line = buf; *line != '\0';) {
        char *nl = strchr(line, '\n');
        char *eq;
        unsigned k;

        if (nl != NULL) {
            *nl = '\0';
        }
        if (strlen(line) > (size_t)FACT_LINE_MAX || (eq = strchr(line, '=')) == NULL) {
            free(buf);
            return die("BENCH_FACTS", "a line of the facts file is not key=value or is too long", path);
        }
        *eq = '\0';
        for (k = 0u; k < nkeys && strcmp(line, keys[k]) != 0; k++) {
        }
        if (k == nkeys || (seen & (1u << k)) != 0u || !safe_fact(eq + 1)) {
            free(buf);
            return die("BENCH_FACTS", "a key is unknown or repeated, or a value is empty, too long or outside letters, digits, space and . _ , : + ( ) / -", path);
        }
        memcpy(vals[k], eq + 1, strlen(eq + 1) + 1u);
        seen |= 1u << k;
        line = nl != NULL ? nl + 1 : line + strlen(line);
    }
    free(buf);
    if (seen != (1u << nkeys) - 1u) {
        return die("BENCH_FACTS", "a key is missing from the facts file", path);
    }
    return 0;
}

static int load_facts(const struct options *o, struct facts *fa)
{
    static const char *const bkeys[3] = {"commit", "preset", "flags"};
    static const char *const hkeys[4] = {"system", "machine", "cpu_model", "cpu_count"};
    char bv[3][FACT_VALUE_MAX + 1u];
    char hv[4][FACT_VALUE_MAX + 1u];
    uint64_t n = 0u;

    if (read_facts(o->build_info, bkeys, 3u, bv) != 0 || read_facts(o->host_info, hkeys, 4u, hv) != 0) {
        return 2;
    }
    if (parse_u64(hv[3], &n) != 0 || n < 1u || n > 4096u) {
        return die("BENCH_FACTS", "cpu_count is not a decimal of 1 to 4096", o->host_info);
    }
    memcpy(fa->commit, bv[0], sizeof fa->commit);
    memcpy(fa->preset, bv[1], sizeof fa->preset);
    memcpy(fa->flags, bv[2], sizeof fa->flags);
    memcpy(fa->system, hv[0], sizeof fa->system);
    memcpy(fa->machine, hv[1], sizeof fa->machine);
    memcpy(fa->cpu_model, hv[2], sizeof fa->cpu_model);
    fa->cpu_count = n;
    return 0;
}

/* ---- the workload table (the flattened workloads.toml) ---- */

static struct workload *find_table(struct workload *w, unsigned *n, const char *table)
{
    unsigned i;

    for (i = 0u; i < *n; i++) {
        if (strcmp(w[i].table, table) == 0) {
            return &w[i];
        }
    }
    if (*n >= MAX_WORKLOADS || !safe_name(table, 0)) {
        return NULL;
    }
    memset(&w[*n], 0, sizeof w[*n]);
    memcpy(w[*n].table, table, strlen(table) + 1u);
    (*n)++;
    return &w[*n - 1u];
}

static int set_key(struct workload *w, const char *key, const char *type, const char *val)
{
    unsigned k;
    uint64_t n = 0u;

    for (k = 0u; k < (unsigned)K_COUNT && strcmp(key, key_names[k]) != 0; k++) {
    }
    if (k == (unsigned)K_COUNT || (w->seen & (1u << k)) != 0u) {
        return 1;
    }
    w->seen |= 1u << k;
    switch (k) {
    case K_ID:
        if (strcmp(type, "s") != 0 || !safe_name(val, 1)) {
            return 1;
        }
        memcpy(w->id, val, strlen(val) + 1u);
        return 0;
    case K_ROM:
        if (strcmp(type, "s") != 0 || !safe_name(val, 1)) {
            return 1;
        }
        memcpy(w->rom, val, strlen(val) + 1u);
        return 0;
    case K_SINKS:
        if (strcmp(type, "s") != 0 || strlen(val) >= sizeof w->sinks) {
            return 1;
        }
        memcpy(w->sinks, val, strlen(val) + 1u);
        return 0;
    case K_DIGEST:
        if (strcmp(type, "s") != 0 || !is_hex64(val)) {
            return 1;
        }
        memcpy(w->digest, val, sizeof w->digest);
        return 0;
    case K_SINK_DIGEST:
        if (strcmp(type, "s") != 0 || !is_hex64(val)) {
            return 1;
        }
        memcpy(w->sink_digest, val, sizeof w->sink_digest);
        return 0;
    default:
        break;
    }
    if (strcmp(type, "i") != 0 || parse_u64(val, &n) != 0) {
        return 1;
    }
    switch (k) {
    case K_UNTIL:
        w->until_mclk = n;
        break;
    case K_DSV1_ID:
        w->dsv1_id = n;
        break;
    case K_DSV1_CHECKS:
        w->dsv1_checks = n;
        break;
    case K_MACHINE_TIME:
        w->machine_time = n;
        break;
    default:
        w->steps = n;
        break;
    }
    return 0;
}

/* sinks is none or a comma list of video, psg and pcm, each at most once, in any order */
static int parse_sinks(struct workload *w)
{
    char buf[sizeof w->sinks];
    char *p = buf;

    memcpy(buf, w->sinks, sizeof buf);
    if (strcmp(buf, "none") == 0) {
        return 0;
    }
    for (;;) {
        char *c = strchr(p, ',');
        int *flag = NULL;

        if (c != NULL) {
            *c = '\0';
        }
        if (strcmp(p, "video") == 0) {
            flag = &w->sink_video;
        } else if (strcmp(p, "psg") == 0) {
            flag = &w->sink_psg;
        } else if (strcmp(p, "pcm") == 0) {
            flag = &w->sink_pcm;
        }
        if (flag == NULL || *flag != 0) {
            return 1;
        }
        *flag = 1;
        if (c == NULL) {
            return 0;
        }
        p = c + 1;
    }
}

static int load_workloads(const char *path, int need_pins, struct workload *w, unsigned *n)
{
    size_t len = 0u;
    char *buf = slurp(path, TSV_MAX_BYTES, &len);
    char *line;
    int have_end = 0;
    unsigned i;

    *n = 0u;
    if (buf == NULL) {
        return die("BENCH_WORKLOADS", "cannot read the workloads TSV", path);
    }
    for (line = buf; *line != '\0';) {
        char *nl = strchr(line, '\n');
        char *f[8];
        unsigned nf;

        if (nl != NULL) {
            *nl = '\0';
        }
        nf = split_tabs(line, f, 8u);
        if (nf == 2u && strcmp(f[0], "END") == 0) {
            have_end = 1;
        } else if (nf == 6u && strcmp(f[0], "K") == 0 && strcmp(f[1], "workloads") == 0 && f[2][0] != '\0') {
            struct workload *cur = find_table(w, n, f[2]);

            if (cur == NULL || set_key(cur, f[3], f[4], f[5]) != 0) {
                free(buf);
                return die("BENCH_WORKLOADS", "a row of the workloads TSV is refused (an unknown or repeated key, a bad value, a bad table name or more than 8 workloads):", f[3]);
            }
        } else {
            free(buf);
            return die("BENCH_WORKLOADS", "a row of the workloads TSV has an unexpected shape", NULL);
        }
        line = nl != NULL ? nl + 1 : line + strlen(line);
    }
    free(buf);
    if (!have_end || *n == 0u) {
        return die("BENCH_WORKLOADS", "the workloads TSV has no END row or no workload", path);
    }
    for (i = 0u; i < *n; i++) {
        unsigned need = (1u << K_ID) | (1u << K_ROM) | (1u << K_UNTIL) | (1u << K_SINKS) | (1u << K_DSV1_ID) | (1u << K_DSV1_CHECKS);

        if (parse_sinks(&w[i]) != 0) {
            return die("BENCH_WORKLOADS", "the sinks of a workload are not none or a comma list of video, psg and pcm", w[i].table);
        }
        if (need_pins) {
            need |= (1u << K_MACHINE_TIME) | (1u << K_STEPS) | (1u << K_DIGEST);
            if (w[i].sink_video || w[i].sink_psg || w[i].sink_pcm) {
                need |= 1u << K_SINK_DIGEST;
            }
        }
        if ((w[i].seen & need) != need || w[i].until_mclk < 1u || w[i].dsv1_checks > DSR_DSV1_MAX_CHECKS || w[i].dsv1_id > 255u) {
            return die("BENCH_WORKLOADS", "a workload lacks a required key or has a value out of range:", w[i].table);
        }
    }
    return 0;
}

/* ---- the manifest rows of the fixtures (the flattened manifest files of the fixtures): the sha256 and size of a ROM ---- */

static int manifest_lookup(const char *path, const char *rom, char sha[2u * DS_SHA256_BYTES + 1u], uint64_t *size)
{
    size_t len = 0u;
    char *buf = slurp(path, TSV_MAX_BYTES, &len);
    char *line;
    char stem[NAME_MAX_CHARS + 1u];
    size_t i;
    int have_sha = 0;
    int have_size = 0;

    if (buf == NULL) {
        return die("BENCH_INPUT_MISSING", "cannot read the manifests TSV", path);
    }
    for (i = 0u; rom[i] != '\0'; i++) {
        stem[i] = rom[i] == '-' ? '_' : rom[i];
    }
    stem[i] = '\0';
    for (line = buf; *line != '\0';) {
        char *nl = strchr(line, '\n');
        char *f[8];
        unsigned nf;

        if (nl != NULL) {
            *nl = '\0';
        }
        nf = split_tabs(line, f, 8u);
        if (nf == 6u && strcmp(f[0], "K") == 0 && strcmp(f[1], stem) == 0 && f[2][0] == '\0') {
            if (strcmp(f[3], "sha256") == 0 && strcmp(f[4], "s") == 0 && is_hex64(f[5])) {
                memcpy(sha, f[5], 2u * DS_SHA256_BYTES + 1u);
                have_sha = 1;
            } else if (strcmp(f[3], "size") == 0 && strcmp(f[4], "i") == 0 && parse_u64(f[5], size) == 0) {
                have_size = 1;
            }
        }
        line = nl != NULL ? nl + 1 : line + strlen(line);
    }
    free(buf);
    if (!have_sha || !have_size) {
        return die("BENCH_INPUT_MISSING", "the manifests TSV has no sha256 and size row for the fixture", rom);
    }
    return 0;
}

/* ---- the machine: one boot, one run, the assertions ---- */

struct machine {
    uint8_t *raw;
    size_t isz;
    size_t ial;
    uint8_t *vbuf;
    uint8_t *pbuf;
    uint8_t *cbuf;
    struct ds_vid_sink vsk;
    struct ds_psg_sink psk;
    struct ds_pcm_sink csk;
};

static const struct {
    const char *name;
    const char *value;
} default_binding[7] = {
    {"io_1000_d6_value", "1"}, {"io_1000_d7_value", "1"}, {"lines_per_frame", "262"}, {"psg_tick_divisor", "6"}, {"content_byte_order", "pce"}, {"content_copier_header", "refuse"}, {"powerup_policy", "zero"},
};

/* the request every run boots with: profile pce-hucard-2btn revision 1, mapper plain, byte order pce, no header, the default bindings, the zero power-up policy, no seed (the request of the conformance runner and of duospool-run) */
static uint32_t boot_fresh(struct machine *m, const uint8_t *rom, size_t rom_len, struct ds_instance **inst)
{
    struct ds_boot_request rq;
    struct ds_boot_result res;
    unsigned b;
    uint32_t f;

    memset(&rq, 0, sizeof rq);
    memset(&res, 0, sizeof res);
    rq.struct_size = (uint32_t)sizeof rq;
    rq.profile_id = "pce-hucard-2btn";
    rq.profile_rev = 1u;
    for (b = 0u; b < 7u; b++) {
        for (f = 0u; f < (uint32_t)DS_FIELD_COUNT; f++) {
            if (strcmp(ds_field_name(f), default_binding[b].name) == 0) {
                rq.bindings.value[f] = default_binding[b].value;
            }
        }
    }
    rq.mapper = "plain";
    rq.byte_order = 1u;
    rq.header = 1u;
    rq.content = rom;
    rq.len = rom_len;
    {
        uint32_t code = ds_boot((void *)(((uintptr_t)m->raw + m->ial - 1u) / m->ial * m->ial), m->isz, &rq, &res);

        *inst = res.instance;
        return code;
    }
}

static int machine_alloc(struct machine *m, const struct workload *w)
{
    size_t k;

    memset(m, 0, sizeof *m);
    m->isz = ds_instance_size();
    m->ial = ds_instance_align();
    m->raw = (uint8_t *)malloc(m->isz + m->ial);
    if (m->raw == NULL) {
        return 1;
    }
    if (w->sink_video) {
        m->vbuf = (uint8_t *)malloc(VIDEO_SINK_BYTES);
        m->vsk.bytes = m->vbuf;
        m->vsk.capacity = VIDEO_SINK_BYTES;
    }
    if (w->sink_psg) {
        m->pbuf = (uint8_t *)malloc((size_t)PSG_SINK_RECORDS * DS_PSG_RECORD_BYTES);
        m->psk.records = m->pbuf;
        m->psk.capacity = PSG_SINK_RECORDS;
    }
    if (w->sink_pcm) {
        m->cbuf = (uint8_t *)malloc((size_t)PCM_SINK_FRAMES * DS_PCM_FRAME_BYTES);
        m->csk.frames = m->cbuf;
        m->csk.capacity = PCM_SINK_FRAMES;
    }
    if ((w->sink_video && m->vbuf == NULL) || (w->sink_psg && m->pbuf == NULL) || (w->sink_pcm && m->cbuf == NULL)) {
        return 1;
    }
    /* pre-touch: every page of the sinks and the instance block is written once, so the first timed iteration does not pay for page faults */
    for (k = 0u; k < m->isz + m->ial; k += SINK_TOUCH_BYTES) {
        m->raw[k] = 0u;
    }
    if (m->vbuf != NULL) {
        memset(m->vbuf, 0, VIDEO_SINK_BYTES);
    }
    if (m->pbuf != NULL) {
        memset(m->pbuf, 0, (size_t)PSG_SINK_RECORDS * DS_PSG_RECORD_BYTES);
    }
    if (m->cbuf != NULL) {
        memset(m->cbuf, 0, (size_t)PCM_SINK_FRAMES * DS_PCM_FRAME_BYTES);
    }
    return 0;
}

static void machine_free(struct machine *m)
{
    free(m->raw);
    free(m->vbuf);
    free(m->pbuf);
    free(m->cbuf);
}

/* the SHA-256 of the bytes the sinks of this workload stored, video then psg then pcm; lost counts are summed. A count above the capacity is counted as lost so that it fails the assertion and never reads past the buffer */
static void sink_digest(const struct machine *m, const struct workload *w, char hex[2u * DS_SHA256_BYTES + 1u], uint64_t *lost)
{
    struct ds_sha256 sha;
    uint8_t out[DS_SHA256_BYTES];

    *lost = 0u;
    if (!w->sink_video && !w->sink_psg && !w->sink_pcm) {
        memcpy(hex, "none", 5u);
        return;
    }
    ds_sha256_init(&sha);
    if (w->sink_video) {
        uint64_t bytes = le64(m->vsk.header + 16);

        *lost += le32(m->vsk.header + 4);
        if (bytes > (uint64_t)VIDEO_SINK_BYTES) {
            *lost += 1u;
            bytes = 0u;
        }
        ds_sha256_update(&sha, m->vbuf, (size_t)bytes);
    }
    if (w->sink_psg) {
        uint32_t count = le32(m->psk.header);

        *lost += le32(m->psk.header + 4);
        if (count > PSG_SINK_RECORDS) {
            *lost += 1u;
            count = 0u;
        }
        ds_sha256_update(&sha, m->pbuf, (size_t)count * DS_PSG_RECORD_BYTES);
    }
    if (w->sink_pcm) {
        uint32_t count = le32(m->csk.header);

        *lost += le32(m->csk.header + 4);
        if (count > PCM_SINK_FRAMES) {
            *lost += 1u;
            count = 0u;
        }
        ds_sha256_update(&sha, m->cbuf, (size_t)count * DS_PCM_FRAME_BYTES);
    }
    ds_sha256_final(&sha, out);
    hex_of(out, hex);
}

static void note_failure(struct wl_result *r, const struct workload *w, enum fail_code c, unsigned it, const char *detail)
{
    r->failed = 1;
    if ((r->codes & (1u << (unsigned)c)) == 0u) {
        printf("%s workload=%s iteration=%u %s\n", fail_name[c], w->id, it, detail);
    }
    r->codes |= 1u << (unsigned)c;
}

/*
 * One workload: BOOTS iterations, each a fresh boot (outside the timer), the one ds_run call (inside it, when a clock is given) and, when pins is nonzero, every assertion of D-273: the run reason is UNTIL, machine_time and steps equal their pins, the
 * DSV1 block is done with every check passing, no sink lost a record, and the sink bytes and the final-state digest equal their pins. A failed assertion marks the workload and the loop still completes. Returns 0, or 2 for a harness error
 * (a refused boot or run, a clock that fails or gives a zero, negative or out-of-range sample), which prints its own code.
 */
static int run_workload(const struct workload *w, const uint8_t *rom, size_t rom_len, struct bench_clock *clk, unsigned boots, int pins, struct wl_result *r)
{
    struct machine m;
    unsigned it;
    int rc = 0;

    if (machine_alloc(&m, w) != 0) {
        machine_free(&m);
        return die("BENCH_HARNESS", "out of memory", w->id);
    }
    r->ran = 1;
    for (it = 0u; it < boots && rc == 0; it++) {
        struct ds_instance *inst = NULL;
        struct ds_run_request rq;
        struct ds_run_result res;
        uint8_t digest[DS_SHA256_BYTES];
        uint64_t t0 = 0u;
        uint64_t t1 = 0u;
        uint64_t lost = 0u;
        char sink_hex[2u * DS_SHA256_BYTES + 1u];
        char digest_hex[2u * DS_SHA256_BYTES + 1u];
        struct dsr_dsv1_verdict verdict;
        uint8_t blk[DSR_DSV1_SIZE];
        int this_failed = 0;

        if (boot_fresh(&m, rom, rom_len, &inst) != 0u || inst == NULL) {
            rc = die("BENCH_HARNESS", "the boot of the workload was refused", w->id);
            break;
        }
        memset(&rq, 0, sizeof rq);
        memset(&res, 0, sizeof res);
        rq.struct_size = (uint32_t)sizeof rq;
        rq.until_mclk = w->until_mclk;
        rq.vid = w->sink_video ? &m.vsk : NULL;
        rq.psg = w->sink_psg ? &m.psk : NULL;
        rq.pcm = w->sink_pcm ? &m.csk : NULL;
        if (clk != NULL && clk->read(clk, &t0) != 0) {
            rc = die("BENCH_CLOCK", clk->why, w->id);
            break;
        }
        (void)ds_run(inst, &rq, &res);
        if (clk != NULL) {
            if (clk->read(clk, &t1) != 0) {
                rc = die("BENCH_CLOCK", clk->why, w->id);
                break;
            }
            if (t1 < t0) {
                rc = die("BENCH_CLOCK", "the clock went backwards across a run", w->id);
                break;
            }
            if (t1 == t0) {
                rc = die("BENCH_CLOCK", "a zero-length sample: the clock did not move across a run", w->id);
                break;
            }
            if (t1 - t0 > (uint64_t)BENCH_NS_MAX) {
                rc = die("BENCH_CLOCK", "a sample is outside the checked range of 1 ns to 10^15 ns", w->id);
                break;
            }
            if (it >= BENCH_WARMUP) {
                r->samples[r->nsamples++] = t1 - t0;
            }
        }
        /* what came out, read after the timer */
        sink_digest(&m, w, sink_hex, &lost);
        if (ds_digest(inst, digest) != 0u) {
            rc = die("BENCH_HARNESS", "ds_digest refused the instance", w->id);
            break;
        }
        hex_of(digest, digest_hex);
        memcpy(blk, inst->ram8k + DSR_DSV1_OFF, sizeof blk);
        dsr_dsv1_judge(blk, (unsigned)w->dsv1_id, (unsigned)w->dsv1_checks, &verdict);

        if (res.reason != (uint32_t)DS_RUN_REASON_UNTIL) {
            note_failure(r, w, F_UNTIL, it, "the run did not end at its bound (reason is not UNTIL)");
            this_failed = 1;
        }
        if (lost != 0u) {
            note_failure(r, w, F_LOST, it, "a sink lost a record or reported more than its capacity");
            this_failed = 1;
        }
        if (pins) {
            if (res.machine_time != w->machine_time) {
                note_failure(r, w, F_PIN, it, "machine_time differs from its pin");
                this_failed = 1;
            }
            if (res.steps != w->steps) {
                note_failure(r, w, F_PIN, it, "steps differ from their pin");
                this_failed = 1;
            }
            if (verdict.outcome != (unsigned)DSR_pass) {
                note_failure(r, w, F_VERDICT, it, verdict.reason);
                this_failed = 1;
            }
            if (strcmp(digest_hex, w->digest) != 0) {
                note_failure(r, w, F_OUTPUT, it, "the final-state digest differs from its pin");
                this_failed = 1;
            }
            if ((w->sink_video || w->sink_psg || w->sink_pcm) && strcmp(sink_hex, w->sink_digest) != 0) {
                note_failure(r, w, F_OUTPUT, it, "the sink digest differs from its pin");
                this_failed = 1;
            }
        }
        /* the values the record shows: those of the first failing iteration when there is one, else those of the latest */
        if (!r->snap_failed) {
            r->reason = res.reason;
            r->machine_time = res.machine_time;
            r->steps = res.steps;
            r->dsv1_outcome = verdict.outcome;
            r->dsv1_reason = verdict.reason;
            r->lost = lost;
            memcpy(r->sink_hex, sink_hex, sizeof r->sink_hex);
            memcpy(r->digest_hex, digest_hex, sizeof r->digest_hex);
        }
        if (this_failed) {
            r->snap_failed = 1;
        }
        r->iterations++;
    }
    machine_free(&m);
    return rc;
}

/* ---- the record ---- */

struct rec {
    FILE *fp;
    int err;
};

static void put_text(struct rec *r, const char *key, const char *val)
{
    r->err |= fprintf(r->fp, "%s = \"%s\"\n", key, val) < 0;
}

static void put_num(struct rec *r, const char *key, uint64_t val)
{
    r->err |= fprintf(r->fp, "%s = %llu\n", key, (unsigned long long)val) < 0;
}

static void put_bool(struct rec *r, const char *key, int val)
{
    r->err |= fprintf(r->fp, "%s = %s\n", key, val ? "true" : "false") < 0;
}

static void put_table(struct rec *r, const char *name, const char *suffix)
{
    r->err |= fprintf(r->fp, "\n[%s%s]\n", name, suffix) < 0;
}

static const char *mode_name(enum run_mode m)
{
    return m == MODE_CHECK ? "check" : m == MODE_MEASURE ? "measure" : "test-clock";
}

static void failed_codes(const struct wl_result *r, char *buf, size_t cap)
{
    unsigned c;
    size_t len = 0u;

    buf[0] = '\0';
    for (c = 0u; c < (unsigned)F_COUNT; c++) {
        if ((r->codes & (1u << c)) != 0u) {
            int n = snprintf(buf + len, cap - len, "%s%s", len > 0u ? "," : "", fail_name[c]);

            if (n < 0 || (size_t)n >= cap - len) {
                return;
            }
            len += (size_t)n;
        }
    }
}

/* a result is timed when it carries samples: a measure or test-clock run whose workload passed */
static int timed(const struct options *o, const struct wl_result *r)
{
    return (o->mode == MODE_MEASURE || o->mode == MODE_TEST_CLOCK) && !r->failed && r->nsamples == BENCH_SAMPLES;
}

struct rates {
    struct bench_stats st;
    int noisy;
    int too_short;
    uint64_t mclk_per_s;
    uint64_t steps_per_s;
    int ok;
};

/* the statistics and the two rates of a timed workload; ok is 0 when a number is outside the checked range (a harness error) */
static void compute_rates(const struct wl_result *r, struct rates *x)
{
    uint64_t a = 0u;
    uint64_t b = 0u;

    memset(x, 0, sizeof *x);
    x->ok = bench_stats_compute(r->samples, r->nsamples, &x->st) == 0 && bench_rate(r->machine_time, x->st.median, &a) == 0 && bench_rate(r->steps, x->st.median, &b) == 0 && bench_round3(a, &x->mclk_per_s) == 0 &&
            bench_round3(b, &x->steps_per_s) == 0;
    x->too_short = bench_stats_too_short(r->samples, r->nsamples);
    x->noisy = bench_stats_noisy(&x->st);
}

static const char *quality_of(const struct rates *x)
{
    return x->too_short ? "too_short" : x->noisy ? "noisy" : "ok";
}

static int write_record(const struct options *o, const struct workload *w, unsigned nw, const struct wl_result *res, const char *clock_name, const struct facts *fa)
{
    struct rec r;
    unsigned i;
    unsigned s;
    int failed = 0;

    r.fp = fopen(o->out, "wb");
    r.err = 0;
    if (r.fp == NULL) {
        return die("BENCH_HARNESS", "cannot write the record", o->out);
    }
    for (i = 0u; i < nw; i++) {
        failed |= res[i].failed;
    }
    put_table(&r, "identity", "");
    put_num(&r, "format_version", 1u);
    put_text(&r, "tool", "ds_bench");
    put_text(&r, "mode", mode_name(o->mode));
    put_text(&r, "evidence_tier", "E0");
    put_text(&r, "claim", CLAIM);
    put_text(&r, "judge", JUDGE);
    put_text(&r, "pins", o->mode == MODE_TEST_CLOCK ? "not applied" : "applied");
    put_text(&r, "verdict", failed ? "fail" : "pass");
    put_num(&r, "workloads", nw);
    if (fa != NULL) {
        put_table(&r, "build", "");
        put_text(&r, "commit", fa->commit);
        put_text(&r, "build_id", safe_fact(DS_BUILD_ID) ? DS_BUILD_ID : "unknown");
        put_text(&r, "preset", fa->preset);
        put_text(&r, "compiler", COMPILER_TEXT);
        put_text(&r, "flags", fa->flags);
        put_bool(&r, "optimized", build_optimized());
        put_table(&r, "host", "");
        put_text(&r, "system", fa->system);
        put_text(&r, "machine", fa->machine);
        put_text(&r, "cpu_model", fa->cpu_model);
        put_num(&r, "cpu_count", fa->cpu_count);
    }
    put_table(&r, "protocol", "");
    put_num(&r, "warmup_iterations", o->mode == MODE_CHECK ? 0u : BENCH_WARMUP);
    put_num(&r, "sample_iterations", o->mode == MODE_CHECK ? 1u : BENCH_SAMPLES);
    put_text(&r, "clock", clock_name);
    put_num(&r, "too_short_ns", BENCH_TOO_SHORT_NS);
    put_text(&r, "noise_rule", "noisy when MAD x 100 exceeds median x 5");
    put_text(&r, "timer", "one ds_run call per iteration, a fresh boot outside the timer");
    put_text(&r, "statistics", "min, median, raw MAD, max and the raw samples; no mean, deviation, high percentile or interval");
    put_text(&r, "metric", "mclk_per_s from the median sample, then guest_steps_per_s; 3 significant figures");
    for (i = 0u; i < nw; i++) {
        const struct workload *x = &w[i];
        const struct wl_result *y = &res[i];
        char codes[160];
        struct rates rt;
        int is_timed = timed(o, y);

        failed_codes(y, codes, sizeof codes);
        compute_rates(y, &rt);
        put_table(&r, x->table, "_input");
        put_text(&r, "id", x->id);
        put_text(&r, "rom", x->rom);
        put_text(&r, "rom_sha256", y->rom_hex);
        put_num(&r, "rom_bytes", y->rom_bytes);
        put_text(&r, "profile", "pce-hucard-2btn");
        put_num(&r, "profile_rev", 1u);
        put_text(&r, "power_up", "zero");
        put_text(&r, "input_script", "none");
        put_num(&r, "until_mclk", x->until_mclk);
        put_text(&r, "sinks", x->sinks);
        put_num(&r, "video_capacity_bytes", x->sink_video ? VIDEO_SINK_BYTES : 0u);
        put_num(&r, "psg_capacity_records", x->sink_psg ? PSG_SINK_RECORDS : 0u);
        put_num(&r, "pcm_capacity_frames", x->sink_pcm ? PCM_SINK_FRAMES : 0u);
        put_table(&r, x->table, "_assert");
        put_text(&r, "verdict", y->failed ? "fail" : "pass");
        put_text(&r, "failed", codes);
        put_num(&r, "iterations_checked", y->iterations);
        put_text(&r, "run_reason", !y->ran ? "not run" : y->reason == (uint32_t)DS_RUN_REASON_UNTIL ? "UNTIL" : "other");
        put_num(&r, "machine_time", y->machine_time);
        put_num(&r, "steps", y->steps);
        put_text(&r, "dsv1_outcome", !y->ran ? "not run" : o->mode == MODE_TEST_CLOCK ? "not applied" : ds_outcome_name(y->dsv1_outcome));
        put_text(&r, "dsv1_reason", !y->ran ? "not run" : o->mode == MODE_TEST_CLOCK || y->dsv1_reason == NULL ? "not applied" : y->dsv1_reason);
        put_num(&r, "sink_lost", y->lost);
        put_text(&r, "sink_sha256", !y->ran ? "none" : y->sink_hex);
        put_text(&r, "final_digest", !y->ran ? "none" : y->digest_hex);
        put_table(&r, x->table, "_result");
        put_bool(&r, "timed", is_timed);
        if (is_timed) {
            put_text(&r, "quality", quality_of(&rt));
            put_num(&r, "sample_count", y->nsamples);
            put_num(&r, "min_ns", rt.st.min);
            put_num(&r, "median_ns", rt.st.median);
            put_num(&r, "mad_ns", rt.st.mad);
            put_num(&r, "max_ns", rt.st.max);
            r.err |= fprintf(r.fp, "samples_ns = [") < 0;
            for (s = 0u; s < y->nsamples; s++) {
                r.err |= fprintf(r.fp, "%s\"%llu\"", s > 0u ? ", " : "", (unsigned long long)y->samples[s]) < 0;
            }
            r.err |= fprintf(r.fp, "]\n") < 0;
            put_num(&r, "mclk_per_s", rt.mclk_per_s);
            put_num(&r, "guest_steps_per_s", rt.steps_per_s);
        }
    }
    r.err |= fclose(r.fp) != 0;
    return r.err ? die("BENCH_HARNESS", "writing the record failed", o->out) : 0;
}

/* ---- main ---- */

static int usage(void)
{
    printf("BENCH_USAGE ds_bench --selftest-stats | --print-pins ID | --mode check|measure | --test-clock SPEC --only ID, with --workloads TSV --manifests TSV --rom-dir DIR --out FILE --build-info FILE --host-info FILE [--only ID]\n");
    return 2;
}

static int parse_args(int argc, char **argv, struct options *o)
{
    int i;
    const char *mode = NULL;

    memset(o, 0, sizeof *o);
    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char **slot = NULL;

        if (strcmp(a, "--selftest-stats") == 0) {
            if (o->selftest_stats) {
                return 1;
            }
            o->selftest_stats = 1;
            continue;
        }
        if (strcmp(a, "--mode") == 0) {
            slot = &mode;
        } else if (strcmp(a, "--workloads") == 0) {
            slot = &o->workloads;
        } else if (strcmp(a, "--manifests") == 0) {
            slot = &o->manifests;
        } else if (strcmp(a, "--rom-dir") == 0) {
            slot = &o->rom_dir;
        } else if (strcmp(a, "--out") == 0) {
            slot = &o->out;
        } else if (strcmp(a, "--build-info") == 0) {
            slot = &o->build_info;
        } else if (strcmp(a, "--host-info") == 0) {
            slot = &o->host_info;
        } else if (strcmp(a, "--only") == 0) {
            slot = &o->only;
        } else if (strcmp(a, "--print-pins") == 0) {
            slot = &o->pins;
        } else if (strcmp(a, "--test-clock") == 0) {
            slot = &o->test_clock;
        }
        if (slot == NULL || *slot != NULL || i + 1 >= argc) {
            return 1;
        }
        *slot = argv[++i];
    }
    if (o->selftest_stats) {
        return argc == 2 ? 0 : 1;
    }
    if (o->pins != NULL) {
        o->mode = MODE_PINS;
        return mode != NULL || o->test_clock != NULL || o->only != NULL || o->out != NULL || o->workloads == NULL || o->manifests == NULL || o->rom_dir == NULL;
    }
    if (o->test_clock != NULL) {
        o->mode = MODE_TEST_CLOCK;
        return mode != NULL || o->only == NULL || o->out == NULL || o->workloads == NULL || o->manifests == NULL || o->rom_dir == NULL || o->build_info != NULL || o->host_info != NULL;
    }
    if (mode != NULL && strcmp(mode, "check") == 0) {
        o->mode = MODE_CHECK;
    } else if (mode != NULL && strcmp(mode, "measure") == 0) {
        o->mode = MODE_MEASURE;
    } else {
        return 1;
    }
    return o->out == NULL || o->workloads == NULL || o->manifests == NULL || o->rom_dir == NULL || o->build_info == NULL || o->host_info == NULL;
}

/* the refusals of a measure run, before anything is read or run: an unoptimised, a sanitized or an allocation-shim build gives a number that means nothing */
static int refuse_measure(void)
{
    int refused = 0;

    if (!build_optimized()) {
        printf("BENCH_UNOPTIMIZED this build is not optimised (no -O1 or higher in its flags): a timing taken with it means nothing\n");
        refused = 1;
    }
    if (build_sanitized()) {
        printf("BENCH_SANITIZER this build has a sanitizer: a timing taken with it means nothing\n");
        refused = 1;
    }
    if (DS_BENCH_ALLOC_SHIM != 0) {
        printf("BENCH_ALLOC_SHIM this build is configured with the allocation-counting shim (the gate presets): a timing taken with it means nothing\n");
        refused = 1;
    }
    return refused;
}

static int load_rom(const struct options *o, const struct workload *w, uint8_t *buf, size_t *len, struct wl_result *r, int *mismatch)
{
    char path[400];
    char want_sha[2u * DS_SHA256_BYTES + 1u];
    uint64_t want_size = 0u;
    uint8_t digest[DS_SHA256_BYTES];
    FILE *f;
    int n;

    n = snprintf(path, sizeof path, "%.300s/%.60s.pce", o->rom_dir, w->rom);
    if (n < 0 || (size_t)n >= sizeof path) {
        return die("BENCH_INPUT_MISSING", "the ROM path is too long", w->rom);
    }
    f = fopen(path, "rb");
    if (f == NULL) {
        return die("BENCH_INPUT_MISSING", "cannot open the ROM of the workload", w->rom);
    }
    *len = fread(buf, 1u, (size_t)DS_ROM_CAP + 1u, f);
    if (ferror(f) || *len > (size_t)DS_ROM_CAP) {
        fclose(f);
        return die("BENCH_INPUT_SIZE", "the ROM is unreadable or larger than the 1 MiB cap", w->rom);
    }
    fclose(f);
    ds_sha256(buf, *len, digest);
    hex_of(digest, r->rom_hex);
    r->rom_bytes = (uint64_t)*len;
    if (manifest_lookup(o->manifests, w->rom, want_sha, &want_size) != 0) {
        return 2;
    }
    *mismatch = strcmp(want_sha, r->rom_hex) != 0 || want_size != (uint64_t)*len;
    return 0;
}

int main(int argc, char **argv)
{
    static struct workload wl[MAX_WORKLOADS];
    static struct wl_result res[MAX_WORKLOADS];
    static uint8_t rom[(size_t)DS_ROM_CAP + 1u];
    struct options o;
    struct facts fa;
    struct bench_clock clk;
    struct bench_clock *clock_ptr = NULL;
    unsigned nw = 0u;
    unsigned i;
    unsigned kept = 0u;
    unsigned boots;
    int rc;
    int failed = 0;
    int pass_count = 0;

    rc = parse_args(argc, argv, &o);
    /* the build is judged first: a measure run on a build that cannot be trusted is refused whatever else is missing from the command line */
    if (o.mode == MODE_MEASURE && refuse_measure()) {
        return 2;
    }
    if (rc != 0) {
        return usage();
    }
    if (o.selftest_stats) {
        return bench_stats_selftest() == 0 ? 0 : 1;
    }
    rc = load_workloads(o.workloads, o.mode != MODE_TEST_CLOCK && o.mode != MODE_PINS, wl, &nw);
    if (rc != 0) {
        return rc;
    }
    if (o.mode == MODE_PINS || o.only != NULL) {
        const char *want = o.mode == MODE_PINS ? o.pins : o.only;

        for (i = 0u; i < nw; i++) {
            if (strcmp(wl[i].id, want) == 0) {
                wl[0] = wl[i];
                kept = 1u;
                break;
            }
        }
        if (kept == 0u) {
            return die("BENCH_WORKLOADS", "no workload has the id", want);
        }
        nw = 1u;
    }
    if (o.mode == MODE_CHECK || o.mode == MODE_MEASURE) {
        if (load_facts(&o, &fa) != 0) {
            return 2;
        }
    }
    if (o.mode == MODE_MEASURE) {
        if (bench_clock_real(&clk) != 0) {
            return die("BENCH_CLOCK", clk.why, NULL);
        }
        clock_ptr = &clk;
    } else if (o.mode == MODE_TEST_CLOCK) {
        if (bench_clock_canned(&clk, o.test_clock) != 0) {
            return die("BENCH_CLOCK", clk.why, NULL);
        }
        if (clk.iterations != BENCH_ITERATIONS) {
            return die("BENCH_CLOCK", "the canned clock spec must describe exactly 18 iterations (3 warm-up and 15 samples)", NULL);
        }
        clock_ptr = &clk;
        wl[0].until_mclk = TEST_CLOCK_BOUND;
    }
    boots = o.mode == MODE_CHECK || o.mode == MODE_PINS ? 1u : BENCH_ITERATIONS;
    if (o.out != NULL) {
        (void)remove(o.out);
    }

    for (i = 0u; i < nw; i++) {
        int mismatch = 0;
        size_t rom_len = 0u;

        memset(&res[i], 0, sizeof res[i]);
        rc = load_rom(&o, &wl[i], rom, &rom_len, &res[i], &mismatch);
        if (rc != 0) {
            return rc;
        }
        if (mismatch) {
            res[i].failed = 1;
            res[i].codes |= 1u << (unsigned)F_INPUT;
            printf("%s workload=%s the ROM bytes differ from the sha256 or size of the fixture manifest\n", fail_name[F_INPUT], wl[i].id);
            continue;
        }
        rc = run_workload(&wl[i], rom, rom_len, clock_ptr, boots, o.mode != MODE_TEST_CLOCK && o.mode != MODE_PINS, &res[i]);
        if (rc != 0) {
            return rc;
        }
    }
    for (i = 0u; i < nw; i++) {
        failed |= res[i].failed;
    }
    if (o.mode == MODE_PINS) {
        /* the observed values as workload keys, never asserted and never written to a file */
        printf("BENCH_PINS %s " EVIDENCE "\n", wl[0].id);
        if (res[0].ran) {
            printf("machine_time = %llu\nsteps = %llu\ndigest = \"%s\"\n", (unsigned long long)res[0].machine_time, (unsigned long long)res[0].steps, res[0].digest_hex);
            if (wl[0].sink_video || wl[0].sink_psg || wl[0].sink_pcm) {
                printf("sink_digest = \"%s\"\n", res[0].sink_hex);
            }
        }
        return failed ? 1 : 0;
    }
    /* a statistic outside the checked range is a harness error, found before the record is written */
    for (i = 0u; i < nw; i++) {
        struct rates rt;

        if (timed(&o, &res[i])) {
            compute_rates(&res[i], &rt);
            if (!rt.ok) {
                return die("BENCH_CLOCK", "a statistic or a rate is outside the checked range", wl[i].id);
            }
        }
    }
    rc = write_record(&o, wl, nw, res, clock_ptr != NULL ? clock_ptr->name : "none", o.mode == MODE_TEST_CLOCK ? NULL : &fa);
    if (rc != 0) {
        return rc;
    }
    for (i = 0u; i < nw; i++) {
        printf("BENCH_RUN %s mode=%s iterations=%u verdict=%s " EVIDENCE "\n", wl[i].id, mode_name(o.mode), res[i].iterations, res[i].failed ? "fail" : "pass");
        if (timed(&o, &res[i])) {
            struct rates rt;

            compute_rates(&res[i], &rt);
            printf("BENCH_MEASURE %s quality=%s mclk_per_s=%llu guest_steps_per_s=%llu median_ns=%llu mad_ns=%llu " EVIDENCE "\n", wl[i].id, quality_of(&rt), (unsigned long long)rt.mclk_per_s,
                   (unsigned long long)rt.steps_per_s, (unsigned long long)rt.st.median, (unsigned long long)rt.st.mad);
        }
        pass_count += res[i].failed ? 0 : 1;
    }
    printf("BENCH_SUMMARY mode=%s workloads=%u pass=%d fail=%d " EVIDENCE " claim=repeatability-change-detector\n", mode_name(o.mode), nw, pass_count, (int)nw - pass_count);
    return failed ? 1 : 0;
}
