/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * artifact.c - the artifact writers of the headless runner (plan 06-03; D-253, D-254, D-255, D-257, T-06-09, T-06-13). The runner is a user binary, so POSIX directory calls are allowed here (_POSIX_C_SOURCE below); everything else is strict C11.
 * The byte layouts of the streams already exist (DSPE of D-196, DSPA and DSVR of D-197 and D-163, the 24-byte insn and dev records of ds_obs.h) and are written here from this file's own small writer, which shares no code with the conformance writers of tests/conformance, so a comparison
 * of the two is an independent cross-check of the byte layout (and still E0 repeatability: a matching digest proves the same bytes, never that the layout is right).
 * Files live in one new or empty directory under fixed ASCII names, are created with the exclusive mode wbx (an existing name is an error) and are never named from input. A manifest holds no path, pid, time or build id.
 */
#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "ds_core.h"
#include "ds_sha256.h"
#include "duospool_run.h"

static const char *const art_file[ART_COUNT] = {"progress.tsv", "time.txt", "video.dsvr", "psg.dspe", "pcm.dspa", "trace.insn", "trace.dev", "identity.record"};
static const char *const art_table[ART_COUNT] = {"artifact_progress", "artifact_time", "artifact_video", "artifact_psg", "artifact_pcm", "artifact_trace_insn", "artifact_trace_dev", "artifact_identity"};

const char *dsr_art_file(unsigned id)
{
    return id < (unsigned)ART_COUNT ? art_file[id] : "";
}

const char *dsr_art_table(unsigned id)
{
    return id < (unsigned)ART_COUNT ? art_table[id] : "";
}

void dsr_art_init(struct dsr_art *a, int expected)
{
    memset(a, 0, sizeof *a);
    a->expected = expected;
    ds_sha256_init(&a->sha);
}

/* DIR/NAME into path (at most 1,100 bytes); 0 on success. The directory text is bounded, never copied unbounded */
static int join_path(char *path, size_t cap, const char *dir, const char *name)
{
    size_t dl = strlen(dir);
    size_t nl = strlen(name);

    if (dl == 0u || dl > 900u || nl > 40u || dl + 1u + nl + 1u > cap) {
        return -1;
    }
    memcpy(path, dir, dl);
    path[dl] = '/';
    memcpy(path + dl + 1u, name, nl + 1u);
    return 0;
}

int dsr_art_open(struct dsr_art *a, const char *dir, unsigned id)
{
    char path[1100];

    if (id >= (unsigned)ART_COUNT || a->open || join_path(path, sizeof path, dir, art_file[id]) != 0) {
        return -1;
    }
    a->fp = fopen(path, "wbx"); /* C11 exclusive creation: an existing name is an error, a link planted at the name is never followed */
    if (a->fp == NULL) {
        return -1;
    }
    a->open = 1;
    return 0;
}

int dsr_art_write(struct dsr_art *a, const void *p, size_t n)
{
    if (!a->open) {
        return -1;
    }
    if (n == 0u) {
        return 0;
    }
    if (fwrite(p, 1u, n, a->fp) != n) {
        return -1;
    }
    ds_sha256_update(&a->sha, (const uint8_t *)p, n);
    a->bytes += (uint64_t)n;
    return 0;
}

int dsr_art_close(struct dsr_art *a)
{
    static const char digits[] = "0123456789abcdef";
    uint8_t digest[DS_SHA256_BYTES];
    unsigned i;
    int rc = 0;

    if (!a->open) {
        return 0;
    }
    a->open = 0;
    if (fclose(a->fp) != 0) {
        rc = -1;
    }
    a->fp = NULL;
    ds_sha256_final(&a->sha, digest);
    for (i = 0u; i < DS_SHA256_BYTES; i++) {
        a->hex[2u * i] = digits[(digest[i] >> 4u) & 0xFu];
        a->hex[2u * i + 1u] = digits[digest[i] & 0xFu];
    }
    a->hex[2u * DS_SHA256_BYTES] = '\0';
    a->present = rc == 0;
    return rc;
}

static void put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

int dsr_art_put_psg_header(struct dsr_art *a)
{
    uint8_t h[17];

    memcpy(h, "duospool-psg", 12u);
    h[12] = 0u;
    put_le32(h + 13, 1u);
    return dsr_art_write(a, h, sizeof h);
}

int dsr_art_put_pcm_header(struct dsr_art *a, uint64_t first, uint32_t sample_mclk)
{
    uint8_t h[33];

    memcpy(h, "duospool-pcm", 12u);
    h[12] = 0u;
    put_le32(h + 13, 1u);
    put_le32(h + 17, sample_mclk);
    h[21] = 2u;
    h[22] = 0u;
    h[23] = 1u;
    h[24] = 0u;
    put_le32(h + 25, (uint32_t)(first & 0xFFFFFFFFu));
    put_le32(h + 29, (uint32_t)(first >> 32));
    return dsr_art_write(a, h, sizeof h);
}

int dsr_art_put_video_header(struct dsr_art *a)
{
    uint8_t h[19];

    memcpy(h, "duospool-video", 14u);
    h[14] = 0u;
    put_le32(h + 15, 1u);
    return dsr_art_write(a, h, sizeof h);
}

const char *dsr_out_prepare(const char *dir)
{
    struct stat st;
    DIR *d;
    struct dirent *e;
    int empty = 1;

    if (dir[0] == '\0' || strlen(dir) > 900u) {
        return "out_bad_path";
    }
    if (lstat(dir, &st) != 0) {
        if (errno != ENOENT) {
            return "out_stat_failed";
        }
        return mkdir(dir, 0777) == 0 ? NULL : "out_mkdir_failed";
    }
    if (S_ISLNK(st.st_mode)) {
        return "out_is_a_link";
    }
    if (!S_ISDIR(st.st_mode)) {
        return "out_not_a_directory";
    }
    d = opendir(dir);
    if (d == NULL) {
        return "out_open_failed";
    }
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0) {
            empty = 0;
            break;
        }
    }
    closedir(d);
    return empty ? NULL : "out_not_empty";
}

/* ---- the manifest: canonical [table] and key = value text, built in one bounded buffer ---- */

struct tb {
    char buf[16384];
    size_t len;
    int bad;
};

static void tb_raw(struct tb *t, const char *s)
{
    size_t n = strlen(s);

    if (t->bad || t->len + n >= sizeof t->buf) {
        t->bad = 1;
        return;
    }
    memcpy(t->buf + t->len, s, n);
    t->len += n;
    t->buf[t->len] = '\0';
}

/* a string value: printable ASCII with no double quote and no backslash, at most 200 characters (D-69); anything else marks the whole text bad and nothing is ever escaped */
static void tb_quoted(struct tb *t, const char *s)
{
    size_t i;
    size_t n = strlen(s);

    if (n > 200u) {
        t->bad = 1;
        return;
    }
    for (i = 0u; i < n; i++) {
        if (s[i] < 0x20 || s[i] > 0x7E || s[i] == '"' || s[i] == '\\') {
            t->bad = 1;
            return;
        }
    }
    tb_raw(t, "\"");
    tb_raw(t, s);
    tb_raw(t, "\"");
}

static void tb_u64(struct tb *t, uint64_t v)
{
    char tmp[24];
    size_t i = sizeof tmp - 1u;

    tmp[i] = '\0';
    do {
        tmp[--i] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    } while (v != 0u);
    tb_raw(t, tmp + i);
}

static void kv_str(struct tb *t, const char *key, const char *val)
{
    tb_raw(t, key);
    tb_raw(t, " = ");
    tb_quoted(t, val);
    tb_raw(t, "\n");
}

static void kv_u64(struct tb *t, const char *key, uint64_t val)
{
    tb_raw(t, key);
    tb_raw(t, " = ");
    tb_u64(t, val);
    tb_raw(t, "\n");
}

static void kv_yes(struct tb *t, const char *key, int yes)
{
    kv_str(t, key, yes ? "yes" : "no");
}

static void table(struct tb *t, const char *name)
{
    if (t->len != 0u) {
        tb_raw(t, "\n");
    }
    tb_raw(t, "[");
    tb_raw(t, name);
    tb_raw(t, "]\n");
}

static const char *order_name(uint32_t v)
{
    return v == 1u ? "pce" : (v == 2u ? "tg16" : "undeclared");
}

static const char *header_name(uint32_t v)
{
    return v == 1u ? "none" : (v == 2u ? "copier_512" : "undeclared");
}

/* the expect list in its fixed order, whatever order the request gave */
static void expect_text(char *out, size_t cap, unsigned expect)
{
    static const struct {
        unsigned bit;
        const char *name;
    } names[] = {{DSR_EXP_PROGRESS, "progress"}, {DSR_EXP_TIME, "time"}, {DSR_EXP_VIDEO, "video"}, {DSR_EXP_PSG, "psg"}, {DSR_EXP_PCM, "pcm"}, {DSR_EXP_TRACE, "trace"}};
    size_t len = 0u;
    size_t i;

    out[0] = '\0';
    for (i = 0u; i < sizeof names / sizeof names[0]; i++) {
        size_t n = strlen(names[i].name);

        if ((expect & names[i].bit) != 0u && len + n + 2u < cap) {
            if (len != 0u) {
                out[len++] = ',';
            }
            memcpy(out + len, names[i].name, n + 1u);
            len += n;
        }
    }
}

static void manifest_request(struct tb *t, const struct dsr_manifest *m)
{
    const struct dsr_opts *o = m->opts;
    char exp[64];
    uint32_t i;
    uint32_t row;

    table(t, "request");
    kv_str(t, "profile", o->profile_id);
    kv_u64(t, "rev", o->rev);
    kv_str(t, "mapper", o->mapper != NULL ? o->mapper : "undeclared");
    kv_str(t, "byte_order", order_name(o->byte_order));
    kv_str(t, "header", header_name(o->header));
    kv_yes(t, "has_seed", o->has_seed);
    kv_u64(t, "seed", o->has_seed ? o->seed : 0u);
    for (i = 0u; i < (uint32_t)DS_FIELD_COUNT; i++) {
        if (o->bind[i] != NULL) {
            tb_raw(t, "bind_");
            kv_str(t, ds_field_name(i), o->bind[i]);
        }
    }
    for (row = 0u; row < (uint32_t)DS_MODEL_COUNT; row++) {
        unsigned k;

        for (k = 0u; k < o->nmodel; k++) {
            if (strcmp(o->model_name[k], ds_model_name(row)) == 0) {
                tb_raw(t, "model_");
                kv_str(t, ds_model_name(row), o->model_value[k]);
            }
        }
    }
    kv_u64(t, "until_mclk", o->until);
    tb_raw(t, "verdict = \"");
    if (o->verdict_dsv1) {
        tb_raw(t, "dsv1:");
        tb_u64(t, o->verdict_id);
        tb_raw(t, ":");
        tb_u64(t, o->verdict_checks);
    } else {
        tb_raw(t, "none");
    }
    tb_raw(t, "\"\n");
    kv_yes(t, "stop_on_verdict", o->stop_on_verdict);
    expect_text(exp, sizeof exp, o->expect);
    kv_str(t, "expect", exp);
    kv_u64(t, "max_bytes", o->max_bytes);
}

int dsr_manifest_write(const char *dir, const struct dsr_manifest *m)
{
    static struct tb t;
    char path[1100];
    unsigned id;
    FILE *fp;
    int ok;

    t.len = 0u;
    t.bad = 0;
    t.buf[0] = '\0';
    table(&t, "manifest");
    kv_u64(&t, "format", 1u);
    kv_str(&t, "tool", "duospool-run");
    kv_u64(&t, "abi_version", m->abi_version);
    kv_u64(&t, "progress_grid_mclk", DSR_PROGRESS_GRID);
    manifest_request(&t, m);
    table(&t, "inputs");
    kv_str(&t, "content_sha256", m->content_hex);
    kv_u64(&t, "content_len", m->content_len);
    kv_str(&t, "input_sha256", m->input_hex[0] != '\0' ? m->input_hex : "none");
    kv_u64(&t, "input_events", m->input_events);
    for (id = 0u; id < (unsigned)ART_COUNT; id++) {
        const struct dsr_art *a = &m->art[id];

        table(&t, art_table[id]);
        kv_str(&t, "file", art_file[id]);
        kv_yes(&t, "expected", a->expected);
        kv_yes(&t, "present", a->present);
        kv_u64(&t, "bytes", a->bytes);
        kv_u64(&t, "records", a->records);
        kv_u64(&t, "lost", a->lost);
        kv_str(&t, "sha256", a->present ? a->hex : "none");
    }
    table(&t, "outcome");
    kv_str(&t, "outcome", m->outcome);
    kv_str(&t, "reason", m->reason);
    kv_str(&t, "stop", m->stop);
    kv_str(&t, "judged_by", m->judged_by);
    table(&t, "claims");
    kv_str(&t, "tier", "E0 repeatability only");
    kv_str(&t, "statement", "no accuracy or hardware claim");
    if (t.bad || join_path(path, sizeof path, dir, "run.manifest") != 0) {
        return -1;
    }
    fp = fopen(path, "wbx");
    if (fp == NULL) {
        return -1;
    }
    ok = fwrite(t.buf, 1u, t.len, fp) == t.len;
    return (fclose(fp) == 0 && ok) ? 0 : -1;
}
