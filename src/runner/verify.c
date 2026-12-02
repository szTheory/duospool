/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * verify.c - the verify path of the headless runner (plan 06-04; D-252, D-254, D-255, T-06-10, T-06-11). One reader of run.manifest, used by `duospool-run --verify DIR` and by the run itself after it has written its manifest, so the final outcome and exit code of a run come
 * from the same code that judges a directory later.
 * The manifest is untrusted text: it is read with a bounded read (at most 64 KiB, more is harness_failure), by a small hand-rolled reader of exactly the canonical layout that artifact.c prints (known tables in a fixed order, known keys in a fixed order, quoted strings of printable ASCII
 * without quote or backslash, canonical decimal integers; no allocation and no library number parsing), and anything else is a malformed manifest, which is harness_failure. The names of the files that are opened come from the fixed table of artifact.c and never from the manifest text.
 * The result is the higher precedence (D-255: harness_failure, cancelled, missing_artifact, guest_failure, timeout, pass) of the outcome the manifest records and the check of the directory: an absent manifest, or an expected artifact that is not present, is absent, short, long or whose sha256 differs from the
 * recorded one, gives missing_artifact; a recorded lost count above zero gives harness_failure (a manifest never hides a lost record). An expected artifact therefore never reads as a pass without its bytes. Evidence tier E0 (repeatability): a matching digest proves the same bytes were read back, never that
 * they are right.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds_sha256.h"
#include "duospool_run.h"

#define EVIDENCE "evidence=E0-repeatability-only"
#define SIZE_CAP (UINT64_C(1) << 41) /* a recorded size above this is a mismatch by construction: no real artifact is that large (the byte budget is at most 2^40) */

/* ---- the reader of the canonical layout ---- */

struct vtext {
    const char *p;
    size_t n;
};

struct reader {
    const char *cur;
    const char *end;
};

/* the next LF terminated line without its LF; a last line without LF is malformed. 0 on success */
static int next_line(struct reader *r, struct vtext *line)
{
    const char *p = r->cur;

    while (p < r->end && *p != '\n') {
        p++;
    }
    if (p >= r->end) {
        return -1;
    }
    line->p = r->cur;
    line->n = (size_t)(p - r->cur);
    r->cur = p + 1;
    return 0;
}

static int text_is(const struct vtext *t, const char *s)
{
    size_t n = strlen(s);

    return t->n == n && memcmp(t->p, s, n) == 0;
}

/* a table header [name], preceded by one blank line except for the first table */
static int read_table(struct reader *r, const char *name, int blank_before)
{
    struct vtext l;
    size_t n = strlen(name);

    if (blank_before && (next_line(r, &l) != 0 || l.n != 0u)) {
        return -1;
    }
    if (next_line(r, &l) != 0 || l.n != n + 2u || l.p[0] != '[' || l.p[n + 1u] != ']' || memcmp(l.p + 1, name, n) != 0) {
        return -1;
    }
    return 0;
}

/* a line "key = value": val is what follows the three characters " = " */
static int read_key(struct reader *r, const char *key, struct vtext *val)
{
    struct vtext l;
    size_t n = strlen(key);

    if (next_line(r, &l) != 0 || l.n < n + 3u || memcmp(l.p, key, n) != 0 || memcmp(l.p + n, " = ", 3u) != 0) {
        return -1;
    }
    val->p = l.p + n + 3u;
    val->n = l.n - n - 3u;
    return 0;
}

/* a quoted string of printable ASCII without quote or backslash, at most 200 characters (D-69); inner is the text between the quotes */
static int unquote(const struct vtext *v, struct vtext *inner)
{
    size_t i;

    if (v->n < 2u || v->n > 202u || v->p[0] != '"' || v->p[v->n - 1u] != '"') {
        return -1;
    }
    for (i = 1u; i + 1u < v->n; i++) {
        unsigned char c = (unsigned char)v->p[i];

        if (c < 0x20u || c > 0x7Eu || c == (unsigned char)'"' || c == (unsigned char)'\\') {
            return -1;
        }
    }
    inner->p = v->p + 1;
    inner->n = v->n - 2u;
    return 0;
}

/* a canonical decimal: digits only, no leading zero unless the value is 0, at most 20 digits and no overflow of 64 bits */
static int to_u64(const struct vtext *v, uint64_t *out)
{
    uint64_t x = 0u;
    size_t i;

    if (v->n == 0u || v->n > 20u || (v->n > 1u && v->p[0] == '0')) {
        return -1;
    }
    for (i = 0u; i < v->n; i++) {
        unsigned d;

        if (v->p[i] < '0' || v->p[i] > '9') {
            return -1;
        }
        d = (unsigned)(v->p[i] - '0');
        if (x > (UINT64_MAX - d) / 10u) {
            return -1;
        }
        x = x * 10u + d;
    }
    *out = x;
    return 0;
}

static int str_key(struct reader *r, const char *key, struct vtext *inner)
{
    struct vtext v;

    return read_key(r, key, &v) != 0 ? -1 : unquote(&v, inner);
}

static int num_key(struct reader *r, const char *key, uint64_t *out)
{
    struct vtext v;

    return read_key(r, key, &v) != 0 ? -1 : to_u64(&v, out);
}

static int str_key_is(struct reader *r, const char *key, const char *want)
{
    struct vtext in;

    return str_key(r, key, &in) == 0 && text_is(&in, want) ? 0 : -1;
}

static int yes_no(const struct vtext *in, int *out)
{
    if (text_is(in, "yes")) {
        *out = 1;
        return 0;
    }
    if (text_is(in, "no")) {
        *out = 0;
        return 0;
    }
    return -1;
}

/* the bind_FIELD and model_NAME lines of the request table, between seed and until_mclk: a prefix, a name of lowercase letters, digits and underscores, a quoted value */
static int read_variable_lines(struct reader *r)
{
    for (;;) {
        struct reader save = *r;
        struct vtext l;
        size_t i;
        size_t pre;

        if (next_line(r, &l) != 0) {
            return -1;
        }
        if (l.n > 6u && memcmp(l.p, "bind_", 5u) == 0) {
            pre = 5u;
        } else if (l.n > 6u && memcmp(l.p, "model_", 6u) == 0) {
            pre = 6u;
        } else {
            *r = save;
            return 0;
        }
        for (i = pre; i < l.n && l.p[i] != ' '; i++) {
            if (!((l.p[i] >= 'a' && l.p[i] <= 'z') || (l.p[i] >= '0' && l.p[i] <= '9') || l.p[i] == '_')) {
                return -1;
            }
        }
        if (i == pre || i - pre > 60u || l.n < i + 4u || memcmp(l.p + i, " = ", 3u) != 0) {
            return -1;
        }
        {
            struct vtext v;
            struct vtext in;

            v.p = l.p + i + 3u;
            v.n = l.n - i - 3u;
            if (unquote(&v, &in) != 0) {
                return -1;
            }
        }
    }
}

/* what the verify path keeps of one artifact table */
struct vart {
    int expected;
    int present;
    uint64_t bytes;
    uint64_t lost;
    char sha[2u * DS_SHA256_BYTES + 1u];
};

struct vparsed {
    struct vart art[ART_COUNT];
    unsigned recorded;
};

static int sha_form(const struct vtext *in, int present, char *out)
{
    size_t i;

    if (!present) {
        return text_is(in, "none") ? 0 : -1;
    }
    if (in->n != 2u * DS_SHA256_BYTES) {
        return -1;
    }
    for (i = 0u; i < in->n; i++) {
        if (!((in->p[i] >= '0' && in->p[i] <= '9') || (in->p[i] >= 'a' && in->p[i] <= 'f'))) {
            return -1;
        }
    }
    memcpy(out, in->p, in->n);
    out[in->n] = '\0';
    return 0;
}

/* the expect list of the request as bits, in the one order the writer prints it (progress,time,video,psg,pcm,trace); any other text, an empty list or a repeated name is not canonical. 0 on success */
static int expect_bits(const struct vtext *t, unsigned *bits)
{
    static const struct {
        const char *name;
        unsigned bit;
    } names[] = {{"progress", DSR_EXP_PROGRESS}, {"time", DSR_EXP_TIME}, {"video", DSR_EXP_VIDEO}, {"psg", DSR_EXP_PSG}, {"pcm", DSR_EXP_PCM}, {"trace", DSR_EXP_TRACE}};
    size_t pos = 0u;
    size_t k;

    *bits = 0u;
    for (k = 0u; k < sizeof names / sizeof names[0]; k++) {
        size_t n = strlen(names[k].name);

        if (t->n - pos >= n && memcmp(t->p + pos, names[k].name, n) == 0 && (pos + n == t->n || t->p[pos + n] == ',')) {
            *bits |= names[k].bit;
            pos += n;
            if (pos < t->n) {
                pos++; /* the comma; a list that ends in one leaves pos at the end and is caught below */
                if (pos == t->n) {
                    return -1;
                }
            }
        }
    }
    return pos == t->n && *bits != 0u ? 0 : -1;
}

/* the whole manifest: 0 on success, otherwise a reason token naming the first thing that is not canonical */
static const char *parse_manifest(const char *buf, size_t len, struct vparsed *pm)
{
    struct reader r;
    struct vtext in;
    struct vtext ex;
    unsigned want;
    uint64_t x;
    unsigned id;
    unsigned o;
    int found;

    r.cur = buf;
    r.end = buf + len;
    memset(pm, 0, sizeof *pm);
    if (read_table(&r, "manifest", 0) != 0 || num_key(&r, "format", &x) != 0 || x != 1u || str_key_is(&r, "tool", "duospool-run") != 0 || num_key(&r, "abi_version", &x) != 0 || num_key(&r, "progress_grid_mclk", &x) != 0) {
        return "manifest_shape_manifest";
    }
    if (read_table(&r, "request", 1) != 0 || str_key(&r, "profile", &in) != 0 || num_key(&r, "rev", &x) != 0 || str_key(&r, "mapper", &in) != 0 || str_key(&r, "byte_order", &in) != 0 || str_key(&r, "header", &in) != 0 || str_key(&r, "has_seed", &in) != 0
        || num_key(&r, "seed", &x) != 0 || read_variable_lines(&r) != 0 || num_key(&r, "until_mclk", &x) != 0 || str_key(&r, "verdict", &in) != 0 || str_key(&r, "stop_on_verdict", &in) != 0 || str_key(&r, "expect", &ex) != 0 || num_key(&r, "max_bytes", &x) != 0) {
        return "manifest_shape_request";
    }
    if (read_table(&r, "inputs", 1) != 0 || str_key(&r, "content_sha256", &in) != 0 || num_key(&r, "content_len", &x) != 0 || str_key(&r, "input_sha256", &in) != 0 || num_key(&r, "input_events", &x) != 0) {
        return "manifest_shape_inputs";
    }
    for (id = 0u; id < (unsigned)ART_COUNT; id++) {
        struct vart *a = &pm->art[id];
        int ok;

        if (read_table(&r, dsr_art_table(id), 1) != 0) {
            return "manifest_shape_artifact";
        }
        if (str_key(&r, "file", &in) != 0 || !text_is(&in, dsr_art_file(id))) {
            return "manifest_shape_file_name"; /* the name must be the fixed one: a path, an absolute name or any other text is malformed */
        }
        ok = str_key(&r, "expected", &in) == 0 && yes_no(&in, &a->expected) == 0 && str_key(&r, "present", &in) == 0 && yes_no(&in, &a->present) == 0 && num_key(&r, "bytes", &a->bytes) == 0 && num_key(&r, "records", &x) == 0 && num_key(&r, "lost", &a->lost) == 0
             && str_key(&r, "sha256", &in) == 0 && sha_form(&in, a->present, a->sha) == 0;
        if (!ok) {
            return "manifest_shape_artifact";
        }
    }
    /* the artifacts the request asked for are the artifacts the tables expect: a manifest whose tables say expected = "no" for what the request lists is not what this runner wrote, and would pass with nothing checked */
    if (expect_bits(&ex, &want) != 0) {
        return "manifest_shape_request";
    }
    for (id = 0u; id < (unsigned)ART_COUNT; id++) {
        unsigned bit = 0u;

        switch (id) {
        case ART_PROGRESS: bit = DSR_EXP_PROGRESS; break;
        case ART_TIME: bit = DSR_EXP_TIME; break;
        case ART_VIDEO: bit = DSR_EXP_VIDEO; break;
        case ART_PSG: bit = DSR_EXP_PSG; break;
        case ART_PCM: bit = DSR_EXP_PCM; break;
        case ART_TRACE_INSN:
        case ART_TRACE_DEV: bit = DSR_EXP_TRACE; break;
        default: break; /* the identity record has no bit: the runner always writes it, and the check of it stays with the table */
        }
        if (id != (unsigned)ART_IDENTITY && pm->art[id].expected != ((want & bit) != 0u)) {
            return "manifest_shape_artifact";
        }
    }
    if (read_table(&r, "outcome", 1) != 0 || str_key(&r, "outcome", &in) != 0) {
        return "manifest_shape_outcome";
    }
    found = 0;
    for (o = 0u; o < (unsigned)DSR_OUTCOME_COUNT; o++) {
        if (text_is(&in, ds_outcome_name(o))) {
            pm->recorded = o;
            found = 1;
        }
    }
    if (!found || str_key(&r, "reason", &in) != 0 || str_key(&r, "stop", &in) != 0 || str_key(&r, "judged_by", &in) != 0) {
        return "manifest_shape_outcome";
    }
    if (read_table(&r, "claims", 1) != 0 || str_key_is(&r, "tier", "E0 repeatability only") != 0 || str_key_is(&r, "statement", "no accuracy or hardware claim") != 0) {
        return "manifest_shape_claims";
    }
    return r.cur == r.end ? NULL : "manifest_shape_trailing";
}

/* ---- the check of the directory ---- */

/* the size and sha256 of DIR/NAME, read through a bounded buffer and at most limit + 1 bytes; -1 when the file cannot be opened or read */
static int measure(const char *dir, const char *name, uint64_t limit, uint64_t *size, char *hex)
{
    static const char digits[] = "0123456789abcdef";
    static uint8_t fbuf[65536];
    char path[1100];
    uint8_t digest[DS_SHA256_BYTES];
    struct ds_sha256 sha;
    uint64_t total = 0u;
    FILE *fp;
    unsigned i;
    int n;

    if (strlen(dir) > 900u) {
        return -1; /* a longer name is refused, never cut: a cut name would read the artifacts of another directory */
    }
    n = snprintf(path, sizeof path, "%s/%.40s", dir, name);
    if (n <= 0 || (size_t)n >= sizeof path) {
        return -1;
    }
    fp = fopen(path, "rb");
    if (fp == NULL) {
        return -1;
    }
    ds_sha256_init(&sha);
    while (total <= limit) {
        uint64_t room = limit + 1u - total;
        size_t want = room < (uint64_t)sizeof fbuf ? (size_t)room : sizeof fbuf;
        size_t got = fread(fbuf, 1u, want, fp);

        if (got == 0u) {
            break;
        }
        ds_sha256_update(&sha, fbuf, got);
        total += (uint64_t)got;
    }
    if (ferror(fp)) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    ds_sha256_final(&sha, digest);
    for (i = 0u; i < DS_SHA256_BYTES; i++) {
        hex[2u * i] = digits[(digest[i] >> 4u) & 0xFu];
        hex[2u * i + 1u] = digits[digest[i] & 0xFu];
    }
    hex[2u * DS_SHA256_BYTES] = '\0';
    *size = total;
    return 0;
}

/* raise the check to outcome when that outcome has the higher precedence, keeping the reason of the first thing found at that rank */
static void raise_check(struct dsr_verify *v, unsigned outcome, const char *reason)
{
    if (ds_outcome_max(v->check, outcome) == outcome && outcome != v->check) {
        v->check = outcome;
        v->reason = reason;
    }
}

void dsr_verify_dir(const char *dir, struct dsr_verify *out)
{
    static char mbuf[DSR_MANIFEST_MAX + 1u];
    static struct vparsed pm;
    char path[1100];
    size_t got = 0u;
    const char *why;
    unsigned id;
    FILE *fp;
    int n;

    out->outcome = DSR_harness_failure;
    out->recorded = DSR_harness_failure;
    out->check = DSR_pass;
    out->reason = "verify_bad_path";
    if (dir[0] == '\0' || strlen(dir) > 900u) {
        return; /* refused before any path is built: a name cut to 900 bytes would verify another directory */
    }
    n = snprintf(path, sizeof path, "%s/run.manifest", dir);
    if (n <= 0 || (size_t)n >= sizeof path) {
        return;
    }
    fp = fopen(path, "rb");
    if (fp == NULL) {
        out->outcome = DSR_missing_artifact; /* no manifest means incomplete, never pass */
        out->recorded = DSR_missing_artifact;
        out->reason = "manifest_absent";
        return;
    }
    while (got < sizeof mbuf) {
        size_t r = fread(mbuf + got, 1u, sizeof mbuf - got, fp);

        if (r == 0u) {
            break;
        }
        got += r;
    }
    if (ferror(fp)) {
        fclose(fp);
        out->reason = "manifest_unreadable";
        return;
    }
    fclose(fp);
    if (got > DSR_MANIFEST_MAX) {
        out->reason = "manifest_oversize";
        return;
    }
    why = parse_manifest(mbuf, got, &pm);
    if (why != NULL) {
        out->reason = why;
        return;
    }
    out->recorded = pm.recorded;
    for (id = 0u; id < (unsigned)ART_COUNT; id++) {
        const struct vart *a = &pm.art[id];
        uint64_t size = 0u;
        char hex[2u * DS_SHA256_BYTES + 1u];

        if (a->lost != 0u) {
            raise_check(out, DSR_harness_failure, "lost_recorded");
        }
        if (!a->expected) {
            continue;
        }
        if (!a->present) {
            raise_check(out, DSR_missing_artifact, "artifact_not_present");
        } else if (measure(dir, dsr_art_file(id), a->bytes < SIZE_CAP ? a->bytes : SIZE_CAP, &size, hex) != 0) {
            raise_check(out, DSR_missing_artifact, "artifact_absent");
        } else if (size != a->bytes) {
            raise_check(out, DSR_missing_artifact, size < a->bytes ? "artifact_short" : "artifact_long");
        } else if (strcmp(hex, a->sha) != 0) {
            raise_check(out, DSR_missing_artifact, "artifact_digest");
        }
    }
    out->outcome = ds_outcome_max(out->recorded, out->check);
    if (out->outcome == out->recorded) {
        out->reason = "as_recorded"; /* the directory holds what the manifest says, or the recorded outcome already outranks what is wrong with it */
    }
}

int dsr_verify_main(const char *dir)
{
    struct dsr_verify v;

    dsr_verify_dir(dir, &v);
    if (v.outcome != (unsigned)DSR_pass) {
        fprintf(stderr, "duospool-run: verify: %.60s\n", v.reason);
    }
    printf("VERIFY outcome=%s " EVIDENCE "\n", ds_outcome_name(v.outcome));
    return (int)v.outcome;
}
