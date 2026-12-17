/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * main.c - duospool-run, the headless runner (plan 06-03; D-250 to D-257, D-277). Content, a profile, an input script and a machine-time bound go in; guest-progress markers, machine time with its stop reason, raw video, the PSG register log, raw audio and (opt in) the instruction and device
 * trace come out as separate artifacts in one new directory, with a manifest written last. No manifest means the run is incomplete, never a pass. Every verdict line carries evidence=E0-repeatability-only: this is repeatability evidence and no claim about accuracy or hardware.
 *
 * This is a user binary and an in-tree consumer of the private core (it reads work RAM through the core header in dsv1.c); it is NOT the independent installed-package consumer. It links ds_core and ds_text only, reads no clock and no environment variable, and has no config file.
 * The exit code is the ordinal of the outcome in outcomes.def (0 pass, 1 guest_failure, 2 timeout, 3 harness_failure, 4 skip (never produced here), 5 cancelled, 6 missing_artifact). A usage error exits 3 and creates nothing. Every failure that can be found before the run starts
 * (a usage error, an unreadable or oversize ROM or script, a refused boot, model or script, a budget estimate over the limit, an OUT directory that is not new or empty) happens before OUT is touched.
 * The three options --chunk-mclk, --test-raise-after-chunks and --test-sink-records are test hooks, unsupported in 0.x, and are documented nowhere but in the usage text below.
 *
 * `duospool-run --verify DIR` (plan 06-04; verify.c) re-reads DIR/run.manifest and every expected artifact by its fixed name and prints VERIFY outcome=NAME; an absent file, a short or long file or a digest mismatch is missing_artifact (6). A run takes its own final outcome and exit code from the same
 * code after it has written its manifest (D-255): the manifest keeps the outcome as judged, and the printed outcome is the higher precedence of that and what the directory shows.
 */
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ds_core.h"
#include "ds_obs.h"
#include "ds_sha256.h"
#include "ds_text.h"
#include "duospool/duospool.h"
#include "duospool_run.h"
#include "script.h"

#define EVIDENCE "evidence=E0-repeatability-only"
#define MAX_BOUND (UINT64_C(1) << 40)
#define DEFAULT_MAX_BYTES (UINT64_C(256) * 1024u * 1024u)
#define VID_CHUNK_BYTES 4194304u
#define TEXT_CAP 32768u

static volatile sig_atomic_t g_cancel;

static void on_signal(int sig)
{
    (void)sig;
    g_cancel = 1;
}

static void usage(void)
{
    fputs("usage: duospool-run --rom FILE --profile ID:REV [--bind FIELD=VAL]... [--model NAME=VAL]... [--mapper M] [--byte-order pce|tg16] [--header none|copier_512]\n"
          "                    [--seed N] [--input FILE.dsin] --until-mclk N --verdict dsv1:ID:CHECKS|none [--expect LIST] --out DIR [--stop-on-verdict] [--max-bytes N] [--count-unmodelled]\n"
          "       duospool-run --version\n"
          "       duospool-run --verify DIR   (re-read DIR/run.manifest and every expected artifact; exit code as below, missing_artifact when one is absent, short, long or altered)\n"
          "       duospool-run --summary DIR  (re-read DIR/video.dsvr after the same verify gate and print TAG key=value observations; missing_artifact when the directory is incomplete or video.dsvr is absent, harness_failure when the stream is malformed)\n"
          "  --expect is a comma list of progress,time,video,psg,pcm,trace (default: all but trace). The bound is an absolute count of master clocks, at most 2^40.\n"
          "  OUT must not exist or must be an empty directory. Exit code: the ordinal of the outcome (0 pass, 1 guest_failure, 2 timeout, 3 harness_failure, 5 cancelled, 6 missing_artifact).\n"
          "  Unsupported test hooks in 0.x: --chunk-mclk N (divides 2^20), --test-raise-after-chunks N, --test-sink-records N. Every result is E0 repeatability evidence.\n",
          stderr);
}

/* the one verdict line of a run that ends before or without a manifest, and its exit code */
static int fail_early(const char *reason, const char *detail)
{
    fprintf(stderr, "duospool-run: %.60s%s%.200s\n", reason, detail != NULL ? ": " : "", detail != NULL ? detail : "");
    printf("outcome=harness_failure reason=%.60s stop=none " EVIDENCE "\n", reason);
    return (int)DSR_harness_failure;
}

/* ---- the command line: flags only, a small overflow-checked number reader ---- */

static int parse_u64(const char *s, uint64_t *out)
{
    uint64_t v = 0u;

    if (s == NULL || *s == '\0') {
        return -1;
    }
    for (; *s != '\0'; s++) {
        unsigned d;

        if (*s < '0' || *s > '9') {
            return -1;
        }
        d = (unsigned)(*s - '0');
        if (v > (UINT64_MAX - d) / 10u) {
            return -1;
        }
        v = v * 10u + d;
    }
    *out = v;
    return 0;
}

enum { F_ROM = 1u, F_PROFILE = 2u, F_MAPPER = 4u, F_ORDER = 8u, F_HEADER = 16u, F_SEED = 32u, F_INPUT = 64u, F_UNTIL = 128u, F_VERDICT = 256u, F_EXPECT = 512u, F_OUT = 1024u, F_STOPV = 2048u, F_CHUNK = 4096u, F_MAXB = 8192u, F_RAISE = 16384u, F_SINK = 32768u, F_UNMOD = 65536u };

/* the value of a flag: the next argument, which must exist and must not itself be a flag */
static const char *take(int argc, char **argv, int *i)
{
    if (*i + 1 >= argc || strncmp(argv[*i + 1], "--", 2u) == 0) {
        return NULL;
    }
    *i += 1;
    return argv[*i];
}

static int field_index(const char *name, size_t len)
{
    uint32_t f;

    for (f = 0u; f < (uint32_t)DS_FIELD_COUNT; f++) {
        const char *n = ds_field_name(f);

        if (strlen(n) == len && strncmp(n, name, len) == 0) {
            return (int)f;
        }
    }
    return -1;
}

static const char *parse_expect(const char *s, unsigned *out)
{
    static const struct {
        const char *name;
        unsigned bit;
    } names[] = {{"progress", DSR_EXP_PROGRESS}, {"time", DSR_EXP_TIME}, {"video", DSR_EXP_VIDEO}, {"psg", DSR_EXP_PSG}, {"pcm", DSR_EXP_PCM}, {"trace", DSR_EXP_TRACE}};
    unsigned bits = 0u;

    if (*s == '\0') {
        return "usage_expect_empty";
    }
    while (*s != '\0') {
        const char *end = strchr(s, ',');
        size_t n = end != NULL ? (size_t)(end - s) : strlen(s);
        size_t k;
        int found = 0;

        for (k = 0u; k < sizeof names / sizeof names[0]; k++) {
            if (strlen(names[k].name) == n && strncmp(names[k].name, s, n) == 0) {
                if ((bits & names[k].bit) != 0u) {
                    return "usage_expect_repeated";
                }
                bits |= names[k].bit;
                found = 1;
            }
        }
        if (!found) {
            return "usage_expect_unknown_name";
        }
        if (end == NULL) {
            break;
        }
        s = end + 1;
        if (*s == '\0') {
            return "usage_expect_empty";
        }
    }
    *out = bits;
    return NULL;
}

static const char *parse_verdict(const char *s, struct dsr_opts *o)
{
    uint64_t id;
    uint64_t checks;
    const char *colon;
    char tmp[24];
    size_t n;

    if (strcmp(s, "none") == 0) {
        o->verdict_dsv1 = 0;
        return NULL;
    }
    if (strncmp(s, "dsv1:", 5u) != 0) {
        return "usage_verdict";
    }
    s += 5;
    colon = strchr(s, ':');
    if (colon == NULL || (size_t)(colon - s) >= sizeof tmp) {
        return "usage_verdict";
    }
    n = (size_t)(colon - s);
    memcpy(tmp, s, n);
    tmp[n] = '\0';
    if (parse_u64(tmp, &id) != 0 || parse_u64(colon + 1, &checks) != 0 || id > 255u || checks < 1u || checks > DSR_DSV1_MAX_CHECKS) {
        return "usage_verdict";
    }
    o->verdict_dsv1 = 1;
    o->verdict_id = (unsigned)id;
    o->verdict_checks = (unsigned)checks;
    return NULL;
}

static const char *parse_profile(const char *s, struct dsr_opts *o)
{
    const char *colon = strchr(s, ':');
    uint64_t rev;

    if (colon == NULL || colon == s || (size_t)(colon - s) >= sizeof o->profile_buf || parse_u64(colon + 1, &rev) != 0 || rev > UINT32_MAX) {
        return "usage_profile";
    }
    memcpy(o->profile_buf, s, (size_t)(colon - s));
    o->profile_buf[colon - s] = '\0';
    o->profile_id = o->profile_buf;
    o->rev = (uint32_t)rev;
    return NULL;
}

/* NULL on success, otherwise the reason token of the first usage error; flag_val is set for the detail line */
static const char *parse_args(int argc, char **argv, struct dsr_opts *o, const char **detail)
{
    unsigned seen = 0u;
    int i;

    memset(o, 0, sizeof *o);
    o->chunk = DSR_PROGRESS_GRID;
    o->max_bytes = DEFAULT_MAX_BYTES;
    o->expect = DSR_EXP_DEFAULT;
    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char *v;
        const char *err;
        unsigned bit = 0u;
        uint64_t n = 0u;

        *detail = a;
        if (strcmp(a, "--bind") == 0 || strcmp(a, "--model") == 0) {
            const char *eq;
            int is_bind = a[2] == 'b';

            v = take(argc, argv, &i);
            if (v == NULL) {
                return "usage_missing_value";
            }
            eq = strchr(v, '=');
            if (eq == NULL || eq == v) {
                return "usage_bad_pair";
            }
            if (is_bind) {
                int f = field_index(v, (size_t)(eq - v));

                if (f < 0) {
                    return "usage_unknown_field";
                }
                if (o->bind[f] != NULL) {
                    return "usage_repeated_binding";
                }
                o->bind[f] = eq + 1;
            } else {
                unsigned k;
                size_t nl = (size_t)(eq - v);

                if (o->nmodel >= 4u) {
                    return "usage_too_many_models";
                }
                if (nl >= sizeof o->model_buf[0]) {
                    return "usage_bad_pair";
                }
                for (k = 0u; k < o->nmodel; k++) {
                    if (strlen(o->model_name[k]) == nl && strncmp(o->model_name[k], v, nl) == 0) {
                        return "usage_repeated_model";
                    }
                }
                memcpy(o->model_buf[o->nmodel], v, nl);
                o->model_buf[o->nmodel][nl] = '\0';
                o->model_name[o->nmodel] = o->model_buf[o->nmodel];
                o->model_value[o->nmodel] = eq + 1;
                o->nmodel++;
            }
            continue;
        }
        if (strcmp(a, "--stop-on-verdict") == 0) {
            if ((seen & F_STOPV) != 0u) {
                return "usage_repeated_flag";
            }
            seen |= F_STOPV;
            o->stop_on_verdict = 1;
            continue;
        }
        if (strcmp(a, "--count-unmodelled") == 0) {
            if ((seen & F_UNMOD) != 0u) {
                return "usage_repeated_flag";
            }
            seen |= F_UNMOD;
            o->count_unmod = 1;
            continue;
        }
        if (strcmp(a, "--rom") == 0) {
            bit = F_ROM;
        } else if (strcmp(a, "--profile") == 0) {
            bit = F_PROFILE;
        } else if (strcmp(a, "--mapper") == 0) {
            bit = F_MAPPER;
        } else if (strcmp(a, "--byte-order") == 0) {
            bit = F_ORDER;
        } else if (strcmp(a, "--header") == 0) {
            bit = F_HEADER;
        } else if (strcmp(a, "--seed") == 0) {
            bit = F_SEED;
        } else if (strcmp(a, "--input") == 0) {
            bit = F_INPUT;
        } else if (strcmp(a, "--until-mclk") == 0) {
            bit = F_UNTIL;
        } else if (strcmp(a, "--verdict") == 0) {
            bit = F_VERDICT;
        } else if (strcmp(a, "--expect") == 0) {
            bit = F_EXPECT;
        } else if (strcmp(a, "--out") == 0) {
            bit = F_OUT;
        } else if (strcmp(a, "--chunk-mclk") == 0) {
            bit = F_CHUNK;
        } else if (strcmp(a, "--max-bytes") == 0) {
            bit = F_MAXB;
        } else if (strcmp(a, "--test-raise-after-chunks") == 0) {
            bit = F_RAISE;
        } else if (strcmp(a, "--test-sink-records") == 0) {
            bit = F_SINK;
        } else {
            return strncmp(a, "--", 2u) == 0 ? "usage_unknown_flag" : "usage_unexpected_argument";
        }
        if ((seen & bit) != 0u) {
            return "usage_repeated_flag";
        }
        seen |= bit;
        v = take(argc, argv, &i);
        if (v == NULL) {
            return "usage_missing_value";
        }
        err = NULL;
        switch (bit) {
        case F_ROM:
            o->rom = v;
            break;
        case F_PROFILE:
            err = parse_profile(v, o);
            break;
        case F_MAPPER:
            o->mapper = v;
            break;
        case F_ORDER:
            o->byte_order = strcmp(v, "pce") == 0 ? 1u : (strcmp(v, "tg16") == 0 ? 2u : 0u);
            err = o->byte_order == 0u ? "usage_byte_order" : NULL;
            break;
        case F_HEADER:
            o->header = strcmp(v, "none") == 0 ? 1u : (strcmp(v, "copier_512") == 0 ? 2u : 0u);
            err = o->header == 0u ? "usage_header" : NULL;
            break;
        case F_SEED:
            err = parse_u64(v, &o->seed) == 0 ? NULL : "usage_seed";
            o->has_seed = 1;
            break;
        case F_INPUT:
            o->input = v;
            break;
        case F_UNTIL:
            err = parse_u64(v, &o->until) == 0 && o->until <= MAX_BOUND ? NULL : "usage_until_mclk";
            break;
        case F_VERDICT:
            err = parse_verdict(v, o);
            break;
        case F_EXPECT:
            err = parse_expect(v, &o->expect);
            break;
        case F_OUT:
            o->out = v;
            break;
        case F_CHUNK:
            err = (parse_u64(v, &n) == 0 && n >= 1u && n <= DSR_PROGRESS_GRID && DSR_PROGRESS_GRID % n == 0u) ? NULL : "usage_chunk_mclk";
            o->chunk = n;
            break;
        case F_MAXB:
            err = parse_u64(v, &o->max_bytes) == 0 && o->max_bytes <= MAX_BOUND ? NULL : "usage_max_bytes";
            break;
        case F_RAISE:
            err = (parse_u64(v, &o->raise_after) == 0 && o->raise_after >= 1u) ? NULL : "usage_raise_after";
            o->has_raise = 1;
            break;
        default:
            err = (parse_u64(v, &o->sink_cap) == 0 && o->sink_cap >= 1u && o->sink_cap <= DS_SINK_MAX_RECORDS) ? NULL : "usage_sink_records";
            o->has_sink_cap = 1;
            break;
        }
        if (err != NULL) {
            *detail = v;
            return err;
        }
    }
    *detail = NULL;
    if (o->rom == NULL || o->profile_id == NULL || o->out == NULL || (seen & (F_UNTIL | F_VERDICT)) != (F_UNTIL | F_VERDICT)) {
        return o->rom == NULL ? "usage_missing_rom" : (o->profile_id == NULL ? "usage_missing_profile" : (o->out == NULL ? "usage_missing_out" : ((seen & F_VERDICT) == 0u ? "usage_missing_verdict" : "usage_missing_until_mclk")));
    }
    return NULL;
}

/* ---- inputs ---- */

/* read at most cap_plus_one bytes; the caller treats more than the real cap as too large. NULL on success, else a reason token */
static const char *read_bounded(const char *path, uint8_t *buf, size_t cap_plus_one, size_t *n)
{
    FILE *fp = fopen(path, "rb");
    size_t got = 0u;

    if (fp == NULL) {
        return "read_open_failed";
    }
    while (got < cap_plus_one) {
        size_t r = fread(buf + got, 1u, cap_plus_one - got, fp);

        if (r == 0u) {
            break;
        }
        got += r;
    }
    if (ferror(fp)) {
        fclose(fp);
        return "read_failed";
    }
    fclose(fp);
    *n = got;
    return NULL;
}

static void hex_of(const uint8_t digest[DS_SHA256_BYTES], char *out)
{
    static const char digits[] = "0123456789abcdef";
    unsigned i;

    for (i = 0u; i < DS_SHA256_BYTES; i++) {
        out[2u * i] = digits[(digest[i] >> 4u) & 0xFu];
        out[2u * i + 1u] = digits[digest[i] & 0xFu];
    }
    out[2u * DS_SHA256_BYTES] = '\0';
}

/* ---- the run ---- */

struct run {
    struct dsr_opts *o;
    struct ds_instance *inst;
    struct dsr_art art[ART_COUNT];
    struct ds_insn_sink isk;
    struct ds_dev_sink dsk;
    struct ds_vid_sink vsk;
    struct ds_psg_sink psk;
    struct ds_pcm_sink csk;
    uint8_t *ibuf;
    uint8_t *dbuf;
    uint8_t *vbuf;
    uint8_t *pbuf;
    uint8_t *cbuf;
    uint32_t rec_cap;
    uint32_t pcm_cap;
    int pcm_header;
    uint64_t machine_time;
    uint64_t steps;
    struct ds_unmod unmod; /* the sum over the calls; first_* from the first call that saw one */
    const char *fail;   /* a harness failure reason, NULL when none */
    const char *stop;   /* until, callback, cancelled or aborted */
    int cancelled;
};

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t le64(const uint8_t *p)
{
    return (uint64_t)le32(p) | ((uint64_t)le32(p + 4) << 32);
}

/* one progress row from the DSV1 block in work RAM: the state is the word absent or two lowercase hex digits, the rest decimal, zero when absent */
static int progress_row(struct run *r)
{
    struct dsr_dsv1_view v;
    char state[8];
    char line[128];
    int n;

    dsr_dsv1_view(r->inst->ram8k + DSR_DSV1_OFF, &v);
    if (v.present) {
        snprintf(state, sizeof state, "%02x", v.state & 0xFFu);
    } else {
        snprintf(state, sizeof state, "absent");
    }
    n = snprintf(line, sizeof line, "%llu\t%.8s\t%u\t%u\t%u\t%u\n", (unsigned long long)r->machine_time, state, v.progress, v.pass, v.fail, v.notrun);
    if (n <= 0 || (size_t)n >= sizeof line || dsr_art_write(&r->art[ART_PROGRESS], line, (size_t)n) != 0) {
        return -1;
    }
    r->art[ART_PROGRESS].records++;
    return 0;
}

/* drain one record sink of one call into its artifact: lost above zero is a harness failure and the chunk is not written (never truncation) */
static const char *drain_records(struct dsr_art *a, const uint8_t *hdr, const uint8_t *recs, uint32_t cap, uint32_t unit, const char *lost_reason)
{
    uint32_t count = le32(hdr);
    uint32_t lost = le32(hdr + 4);

    if (lost != 0u) {
        a->lost += lost;
        return lost_reason;
    }
    if (count > cap) {
        return "sink_count_over_capacity";
    }
    if (dsr_art_write(a, recs, (size_t)count * (size_t)unit) != 0) {
        return "write_failed";
    }
    a->records += count;
    return NULL;
}

static const char *drain_chunk(struct run *r)
{
    const char *why = NULL;
    unsigned ex = r->o->expect;

    if ((ex & DSR_EXP_TRACE) != 0u) {
        why = drain_records(&r->art[ART_TRACE_INSN], r->isk.header, r->ibuf, r->rec_cap, DS_INSN_RECORD_BYTES, "lost_trace_insn");
        if (why == NULL) {
            why = drain_records(&r->art[ART_TRACE_DEV], r->dsk.header, r->dbuf, r->rec_cap, DS_DEV_RECORD_BYTES, "lost_trace_dev");
        }
    }
    if (why == NULL && (ex & DSR_EXP_PSG) != 0u) {
        why = drain_records(&r->art[ART_PSG], r->psk.header, r->pbuf, r->rec_cap, DS_PSG_RECORD_BYTES, "lost_psg");
    }
    if (why == NULL && (ex & DSR_EXP_VIDEO) != 0u) {
        struct dsr_art *a = &r->art[ART_VIDEO];
        uint32_t lost = le32(r->vsk.header + 4);
        uint64_t bytes = le64(r->vsk.header + 16);

        if (lost != 0u) {
            a->lost += lost;
            why = "lost_video";
        } else if (bytes > VID_CHUNK_BYTES) {
            why = "sink_count_over_capacity";
        } else if (dsr_art_write(a, r->vbuf, (size_t)bytes) != 0) {
            why = "write_failed";
        } else {
            a->records += le32(r->vsk.header);
        }
    }
    if (why == NULL && (ex & DSR_EXP_PCM) != 0u) {
        struct dsr_art *a = &r->art[ART_PCM];
        uint32_t lost = le32(r->csk.header + 4);

        if (lost != 0u) {
            a->lost += lost;
            why = "lost_pcm";
        } else if (!r->pcm_header && dsr_art_put_pcm_header(a, le64(r->csk.header + 16), le32(r->csk.header + 24)) != 0) {
            why = "write_failed";
        } else {
            r->pcm_header = 1;
            why = drain_records(a, r->csk.header, r->cbuf, r->pcm_cap, DS_PCM_FRAME_BYTES, "lost_pcm");
        }
    }
    return why;
}

static uint64_t bytes_written(const struct run *r)
{
    uint64_t total = 0u;
    unsigned i;

    for (i = 0u; i < (unsigned)ART_COUNT; i++) {
        total += r->art[i].bytes;
    }
    return total;
}

static void add_unmod(struct ds_unmod *sum, const struct ds_unmod *call)
{
    unsigned k;

    for (k = 0u; k < (unsigned)DS_UNMOD_KINDS; k++) {
        sum->count[k] += call->count[k];
    }
    if (sum->first_kind == (uint32_t)DS_UNMOD_NONE) {
        sum->first_kind = call->first_kind;
        sum->first_phys = call->first_phys;
        sum->first_pc = call->first_pc;
    }
}

/* the one line of --count-unmodelled: stdout only, no artifact and no manifest entry */
static void print_unmod(const struct ds_unmod *u)
{
    static const char *const names[DS_UNMOD_KINDS] = {"none", "io_r", "io_w", "bank_r", "bank_w", "rom_w"};

    printf("UNMODELLED io_r=%llu io_w=%llu bank_r=%llu bank_w=%llu rom_w=%llu first=%s first_bank=0x%02x first_offset=0x%04x first_pc=0x%04x " EVIDENCE "\n", (unsigned long long)u->count[DS_UNMOD_IO_R], (unsigned long long)u->count[DS_UNMOD_IO_W],
           (unsigned long long)u->count[DS_UNMOD_BANK_R], (unsigned long long)u->count[DS_UNMOD_BANK_W], (unsigned long long)u->count[DS_UNMOD_ROM_W], u->first_kind < (uint32_t)DS_UNMOD_KINDS ? names[u->first_kind] : "none", (unsigned)(u->first_phys >> 13u),
           (unsigned)(u->first_phys & 0x1FFFu), (unsigned)u->first_pc);
}

/* the chunk loop: one ds_run call per chunk up to min(until, the next multiple of the chunk), the sinks drained and hashed after every call (D-254) */
static void run_chunks(struct run *r)
{
    const struct dsr_opts *o = r->o;
    uint64_t chunks = 0u;
    uint64_t t = r->inst->machine_time;

    for (;;) {
        struct ds_run_request rq;
        struct ds_run_result res;
        struct ds_unmod um;
        uint64_t next = (t / o->chunk + 1u) * o->chunk;
        uint64_t target = o->until < next ? o->until : next;
        const char *why;
        uint32_t reason;

        memset(&rq, 0, sizeof rq);
        memset(&res, 0, sizeof res);
        rq.struct_size = (uint32_t)sizeof rq;
        rq.until_mclk = target;
        rq.stop = o->stop_on_verdict ? dsr_dsv1_done : NULL;
        rq.insn = (o->expect & DSR_EXP_TRACE) != 0u ? &r->isk : NULL;
        rq.dev = (o->expect & DSR_EXP_TRACE) != 0u ? &r->dsk : NULL;
        rq.vid = (o->expect & DSR_EXP_VIDEO) != 0u ? &r->vsk : NULL;
        rq.psg = (o->expect & DSR_EXP_PSG) != 0u ? &r->psk : NULL;
        rq.pcm = (o->expect & DSR_EXP_PCM) != 0u ? &r->csk : NULL;
        rq.unmod = o->count_unmod ? &um : NULL;
        reason = ds_run(r->inst, &rq, &res);
        if (reason == (uint32_t)DS_RUN_REASON_REFUSED) {
            r->fail = ds_run_refusal_name(res.refusal) != NULL ? ds_run_refusal_name(res.refusal) : "run_refused";
            r->stop = "aborted";
            return;
        }
        if (o->count_unmod) {
            add_unmod(&r->unmod, &um);
        }
        t = res.machine_time;
        r->machine_time = t;
        r->steps += res.steps;
        chunks++;
        why = drain_chunk(r);
        if (why != NULL) {
            r->fail = why;
            r->stop = "aborted";
            return;
        }
        if (reason == (uint32_t)DS_RUN_REASON_UNTIL && target % DSR_PROGRESS_GRID == 0u && target < o->until && (o->expect & DSR_EXP_PROGRESS) != 0u && progress_row(r) != 0) {
            r->fail = "write_failed";
            r->stop = "aborted";
            return;
        }
        if (bytes_written(r) > o->max_bytes) {
            r->fail = "budget";
            r->stop = "aborted";
            return;
        }
        if (reason == (uint32_t)DS_RUN_REASON_CALLBACK) {
            r->stop = "callback";
            return;
        }
        if (t >= o->until) {
            r->stop = "until";
            return;
        }
        if (o->has_raise && chunks == o->raise_after) {
            raise(SIGTERM); /* the deterministic test hook: the flag is set here and seen just below, never a race */
        }
        if (g_cancel != 0) {
            r->cancelled = 1;
            r->stop = "cancelled";
            return;
        }
    }
}

/* ---- the end of a run: the closing rows and files, the judgment and the manifest ---- */

static int put_text(struct run *r, unsigned id, const char *text, size_t len, uint64_t records)
{
    struct dsr_art *a = &r->art[id];

    if (dsr_art_open(a, r->o->out, id) != 0 || dsr_art_write(a, text, len) != 0) {
        dsr_art_close(a);
        return -1;
    }
    a->records = records;
    return dsr_art_close(a);
}

static void finish_time(struct run *r)
{
    char text[256];
    uint64_t over = r->machine_time > r->o->until ? r->machine_time - r->o->until : 0u;
    int n = snprintf(text, sizeof text, "[time]\nuntil_mclk = %llu\nmachine_time = %llu\nstop = \"%.12s\"\novershoot = %llu\nsteps = %llu\n", (unsigned long long)r->o->until, (unsigned long long)r->machine_time, r->stop, (unsigned long long)over, (unsigned long long)r->steps);

    if (n <= 0 || (size_t)n >= sizeof text || put_text(r, ART_TIME, text, (size_t)n, 1u) != 0) {
        r->fail = r->fail != NULL ? r->fail : "write_failed";
    }
}

static void finish_identity(struct run *r, const struct ds_input_event *input_events, uint32_t input_event_count)
{
    struct ds_text_run trun;
    char *text = (char *)malloc(TEXT_CAP);
    size_t len = 0u;
    uint32_t row;
    unsigned k;

    trun.result = NULL;
    trun.model_bound = 0u;
    trun.input_events = input_event_count != 0u ? input_events : NULL;
    trun.input_event_count = input_event_count;
    for (k = 0u; k < r->o->nmodel; k++) {
        for (row = 0u; row < (uint32_t)DS_MODEL_COUNT; row++) {
            if (strcmp(r->o->model_name[k], ds_model_name(row)) == 0) {
                trun.model_bound |= UINT32_C(1) << row;
            }
        }
    }
    if (text == NULL || ds_text_record(r->inst, &trun, text, TEXT_CAP, &len) != DS_TEXT_OK || put_text(r, ART_IDENTITY, text, len, 1u) != 0) {
        r->fail = r->fail != NULL ? r->fail : "identity_record_failed";
    }
    free(text);
}

static void close_streams(struct run *r)
{
    unsigned i;

    if ((r->o->expect & DSR_EXP_PCM) != 0u && !r->pcm_header && r->art[ART_PCM].open) {
        /* a run that was cancelled before its first chunk: the header of a machine at time 0 (the first frame is ceil(0 / 192) = 0) */
        if (dsr_art_put_pcm_header(&r->art[ART_PCM], 0u, DSR_PCM_SAMPLE_MCLK) != 0) {
            r->fail = r->fail != NULL ? r->fail : "write_failed";
        }
        r->pcm_header = 1;
    }
    for (i = 0u; i < (unsigned)ART_COUNT; i++) {
        if (i != (unsigned)ART_TIME && i != (unsigned)ART_IDENTITY && dsr_art_close(&r->art[i]) != 0) {
            r->fail = r->fail != NULL ? r->fail : "write_failed";
        }
    }
}

/* the machine-time bound and the artifact estimate of D-255: PCM frames of 8 bytes per 192 clocks, instruction, device and PSG records of 24 bytes at one per 6 clocks; video is not estimated */
static uint64_t estimate_bytes(const struct dsr_opts *o)
{
    uint64_t est = 0u;
    uint64_t recs = o->until / 6u + 1u;

    if ((o->expect & DSR_EXP_PCM) != 0u) {
        est += (o->until / 192u + 1u) * 8u + 33u;
    }
    if ((o->expect & DSR_EXP_PSG) != 0u) {
        est += recs * 24u + 17u;
    }
    if ((o->expect & DSR_EXP_TRACE) != 0u) {
        est += 2u * recs * 24u;
    }
    return est;
}

/* open the streams the request expects; the headers of DSPE and DSVR are constants, the DSPA header waits for the first call (first and sample_mclk come from the sink) */
static const char *open_streams(struct run *r)
{
    static const struct {
        unsigned bit;
        unsigned id;
    } streams[] = {{DSR_EXP_PROGRESS, ART_PROGRESS}, {DSR_EXP_VIDEO, ART_VIDEO}, {DSR_EXP_PSG, ART_PSG}, {DSR_EXP_PCM, ART_PCM}, {DSR_EXP_TRACE, ART_TRACE_INSN}, {DSR_EXP_TRACE, ART_TRACE_DEV}};
    size_t k;

    for (k = 0u; k < sizeof streams / sizeof streams[0]; k++) {
        if ((r->o->expect & streams[k].bit) != 0u && dsr_art_open(&r->art[streams[k].id], r->o->out, streams[k].id) != 0) {
            return "out_open_failed";
        }
    }
    if ((r->o->expect & DSR_EXP_PROGRESS) != 0u) {
        static const char head[] = "machine_time\tstate\tprogress\tpass\tfail\tnotrun\n";

        if (dsr_art_write(&r->art[ART_PROGRESS], head, sizeof head - 1u) != 0) {
            return "write_failed";
        }
    }
    if (((r->o->expect & DSR_EXP_PSG) != 0u && dsr_art_put_psg_header(&r->art[ART_PSG]) != 0) || ((r->o->expect & DSR_EXP_VIDEO) != 0u && dsr_art_put_video_header(&r->art[ART_VIDEO]) != 0)) {
        return "write_failed";
    }
    return NULL;
}

int main(int argc, char **argv)
{
    static struct run r;
    static struct dsr_opts o;
    static struct dsr_manifest man;
    static struct ds_script_event sev[DS_SCRIPT_MAX_EVENTS];
    static struct ds_input_event iev[DS_SCRIPT_MAX_EVENTS];
    struct ds_boot_request rq;
    struct ds_boot_result res;
    struct ds_script_error serr;
    uint8_t digest[DS_SHA256_BYTES];
    uint8_t *rom;
    uint8_t *script = NULL;
    uint8_t *raw;
    size_t rom_len = 0u;
    size_t script_len = 0u;
    size_t isz;
    size_t ial;
    uint32_t nev = 0u;
    uint32_t code;
    const char *why;
    const char *detail = NULL;
    unsigned outcome;
    unsigned k;
    uint32_t f;

    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        printf("duospool-run 0.x, no stability promise\nabi_version=%u\nrole=in-tree runner of the private core, not the independent installed-package consumer\n" EVIDENCE "\n", (unsigned)DUOSPOOL_ABI_VERSION);
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--verify") == 0) {
        return dsr_verify_main(argv[2]);
    }
    if (argc == 3 && strcmp(argv[1], "--summary") == 0) {
        return dsr_summary_main(argv[2]);
    }
    why = parse_args(argc, argv, &o, &detail);
    if (why != NULL) {
        usage();
        return fail_early(why, detail);
    }
    memset(&r, 0, sizeof r);
    r.o = &o;

    /* the inputs: one bounded ROM buffer and (optionally) the script, read before anything is created */
    rom = (uint8_t *)malloc((size_t)DS_ROM_CAP + 513u);
    if (rom == NULL) {
        return fail_early("out_of_memory", NULL);
    }
    why = read_bounded(o.rom, rom, (size_t)DS_ROM_CAP + 513u, &rom_len);
    if (why != NULL) {
        return fail_early(why, "rom");
    }
    if (rom_len > (size_t)DS_ROM_CAP + 512u) {
        return fail_early("rom_too_large", NULL);
    }
    if (o.input != NULL) {
        script = (uint8_t *)malloc((size_t)DS_SCRIPT_MAX_BYTES + 1u);
        if (script == NULL) {
            return fail_early("out_of_memory", NULL);
        }
        why = read_bounded(o.input, script, (size_t)DS_SCRIPT_MAX_BYTES + 1u, &script_len);
        if (why != NULL) {
            return fail_early(why, "input");
        }
        code = ds_script_parse(script, script_len, sev, DS_SCRIPT_MAX_EVENTS, &nev, &serr);
        if (code != 0u) {
            char where[40];

            snprintf(where, sizeof where, "line %u", (unsigned)serr.line);
            return fail_early(ds_script_error_name(code) != NULL ? ds_script_error_name(code) : "script_refused", where);
        }
    }

    /* boot: caller memory from malloc, the profile and the declarations of the request, then the models and the input schedule */
    isz = ds_instance_size();
    ial = ds_instance_align();
    raw = (uint8_t *)malloc(isz + ial);
    if (raw == NULL) {
        return fail_early("out_of_memory", NULL);
    }
    memset(&rq, 0, sizeof rq);
    memset(&res, 0, sizeof res);
    rq.struct_size = (uint32_t)sizeof rq;
    rq.profile_id = o.profile_id;
    rq.profile_rev = o.rev;
    for (f = 0u; f < (uint32_t)DS_FIELD_COUNT; f++) {
        rq.bindings.value[f] = o.bind[f];
    }
    rq.mapper = o.mapper;
    rq.byte_order = o.byte_order;
    rq.header = o.header;
    rq.content = rom;
    rq.len = rom_len;
    rq.has_seed = o.has_seed ? 1u : 0u;
    rq.powerup_seed = o.has_seed ? o.seed : 0u;
    code = ds_boot((void *)(((uintptr_t)raw + ial - 1u) / ial * ial), isz, &rq, &res);
    if (code != 0u) {
        return fail_early(ds_refusal_name(code) != NULL ? ds_refusal_name(code) : "boot_refused", res.field_index != DS_NO_FIELD && ds_field_name(res.field_index) != NULL ? ds_field_name(res.field_index) : NULL);
    }
    r.inst = res.instance;
    for (k = 0u; k < o.nmodel; k++) {
        code = ds_model_set(r.inst, o.model_name[k], o.model_value[k]);
        if (code != 0u) {
            return fail_early(ds_model_refusal_name(code) != NULL ? ds_model_refusal_name(code) : "model_refused", o.model_name[k]);
        }
    }
    if (nev != 0u) {
        uint32_t e;

        for (e = 0u; e < nev; e++) {
            iev[e].at = sev[e].at;
            iev[e].port = sev[e].port;
            iev[e].mask = sev[e].mask;
        }
        code = ds_input_push(r.inst, iev, nev);
        if (code != 0u) {
            return fail_early(ds_input_refusal_name(code) != NULL ? ds_input_refusal_name(code) : "input_refused", NULL);
        }
    }
    if (estimate_bytes(&o) > o.max_bytes) {
        return fail_early("budget_estimate", NULL);
    }

    /* the sinks of the chunk, only for the artifacts that were asked for */
    r.rec_cap = (uint32_t)((o.chunk + 5u) / 6u + 2u);
    if (o.has_sink_cap && o.sink_cap < r.rec_cap) {
        r.rec_cap = (uint32_t)o.sink_cap;
    }
    r.pcm_cap = (uint32_t)((o.chunk + ds_max_step_mclk() + 191u) / 192u + 2u);
    if ((o.expect & DSR_EXP_TRACE) != 0u) {
        r.ibuf = (uint8_t *)malloc((size_t)r.rec_cap * DS_INSN_RECORD_BYTES);
        r.dbuf = (uint8_t *)malloc((size_t)r.rec_cap * DS_DEV_RECORD_BYTES);
        r.isk.records = r.ibuf;
        r.isk.capacity = r.rec_cap;
        r.dsk.records = r.dbuf;
        r.dsk.capacity = r.rec_cap;
        if (r.ibuf == NULL || r.dbuf == NULL) {
            return fail_early("out_of_memory", NULL);
        }
    }
    if ((o.expect & DSR_EXP_PSG) != 0u) {
        r.pbuf = (uint8_t *)malloc((size_t)r.rec_cap * DS_PSG_RECORD_BYTES);
        r.psk.records = r.pbuf;
        r.psk.capacity = r.rec_cap;
        if (r.pbuf == NULL) {
            return fail_early("out_of_memory", NULL);
        }
    }
    if ((o.expect & DSR_EXP_VIDEO) != 0u) {
        r.vbuf = (uint8_t *)malloc(VID_CHUNK_BYTES);
        r.vsk.bytes = r.vbuf;
        r.vsk.capacity = VID_CHUNK_BYTES;
        if (r.vbuf == NULL) {
            return fail_early("out_of_memory", NULL);
        }
    }
    if ((o.expect & DSR_EXP_PCM) != 0u) {
        r.cbuf = (uint8_t *)malloc((size_t)r.pcm_cap * DS_PCM_FRAME_BYTES);
        r.csk.frames = r.cbuf;
        r.csk.capacity = r.pcm_cap;
        if (r.cbuf == NULL) {
            return fail_early("out_of_memory", NULL);
        }
    }

    /* from here on files are created: OUT is new or empty, then the streams are opened with the exclusive mode */
    why = dsr_out_prepare(o.out);
    if (why != NULL) {
        return fail_early(why, NULL);
    }
    {
        static const unsigned exp_of[ART_COUNT] = {DSR_EXP_PROGRESS, DSR_EXP_TIME, DSR_EXP_VIDEO, DSR_EXP_PSG, DSR_EXP_PCM, DSR_EXP_TRACE, DSR_EXP_TRACE, 0u};
        unsigned id;

        for (id = 0u; id < (unsigned)ART_COUNT; id++) {
            dsr_art_init(&r.art[id], id == (unsigned)ART_IDENTITY || (o.expect & exp_of[id]) != 0u);
        }
    }
    (void)signal(SIGINT, on_signal);
    (void)signal(SIGTERM, on_signal);
    r.stop = "aborted";
    r.fail = open_streams(&r);
    if (r.fail == NULL) {
        r.machine_time = r.inst->machine_time;
        run_chunks(&r);
    }

    /* the end: the closing progress row, the streams closed, then the time and identity files, the judgment and the manifest last */
    r.machine_time = r.inst->machine_time;
    if (r.art[ART_PROGRESS].open && progress_row(&r) != 0) {
        r.fail = r.fail != NULL ? r.fail : "write_failed";
    }
    close_streams(&r);
    if ((o.expect & DSR_EXP_TIME) != 0u) {
        finish_time(&r);
    }
    finish_identity(&r, nev != 0u ? iev : NULL, nev);

    {
        struct dsr_dsv1_verdict v;

        v.outcome = DSR_pass;
        v.reason = o.verdict_dsv1 ? "dsv1_done_all_pass" : "observe_only";
        if (o.verdict_dsv1) {
            dsr_dsv1_judge(r.inst->ram8k + DSR_DSV1_OFF, o.verdict_id, o.verdict_checks, &v);
        }
        outcome = v.outcome;
        why = v.reason;
        if (r.cancelled && ds_outcome_max(outcome, DSR_cancelled) == DSR_cancelled) {
            outcome = DSR_cancelled;
            why = "signal";
        }
        if (r.fail != NULL) {
            outcome = DSR_harness_failure;
            why = r.fail;
        }
    }
    ds_sha256(rom, rom_len, digest);
    hex_of(digest, man.content_hex);
    man.content_len = (uint64_t)rom_len;
    if (script != NULL) {
        ds_sha256(script, script_len, digest);
        hex_of(digest, man.input_hex);
        man.input_events = nev;
    }
    man.opts = &o;
    man.abi_version = (unsigned)DUOSPOOL_ABI_VERSION;
    man.art = r.art;
    man.outcome = ds_outcome_name(outcome);
    man.reason = why;
    man.stop = r.stop;
    man.judged_by = o.verdict_dsv1 ? "dsv1" : "none";
    if (dsr_manifest_write(o.out, &man) != 0) {
        outcome = DSR_harness_failure;
        why = "manifest_write_failed";
    } else {
        /* the final outcome and the exit code come from the verify path (D-255), the same code `--verify` runs: it re-reads the manifest just written and every expected artifact, and its result is never lower than the outcome as judged */
        struct dsr_verify vr;

        dsr_verify_dir(o.out, &vr);
        if (vr.outcome != outcome) {
            outcome = vr.outcome;
            why = vr.reason;
        }
    }
    if (o.count_unmod) {
        print_unmod(&r.unmod);
    }
    printf("outcome=%s reason=%.60s stop=%.12s " EVIDENCE "\n", ds_outcome_name(outcome), why, r.stop);
    return (int)outcome;
}
