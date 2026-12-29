/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * api_test.c - ds_api_test, the in-tree tests of the provisional public header include/duospool/duospool.h and of the wrapper behind it (D-241 to D-245).
 * It is a host program: it links the duospool archive and nothing else, includes the public header, and includes the private ds_core.h, ds_serial.h and ds_snapshot.h
 * for the comparison cases only (the core's own refusal names, the sink limits, the instance layout, the snapshot size and the core digest). It is NOT the independent consumer: it shares the build and the
 * private headers with the library, so a green run here is E0 repeatability of the wrapper, nothing more.
 * usage: ds_api_test ROM_DIR     (ROM_DIR holds the assembled fixtures ds-proto.pce and psg-tone.pce, build/gate/fixtures after the fixture build)
 * stdout: one line  APITEST NAME PASS|FAIL  per case (a FAIL carries a reason), then  APITEST_TOTAL N . exit 0 when every case passed, 1 otherwise, 2 for a harness error.
 * The case names are pinned in tests/api/CASES; scripts/check fails on a missing, an extra or a FAIL line.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duospool/duospool.h"
#include "ds_core.h"
#include "ds_obs.h"
#include "ds_serial.h"
#include "ds_snapshot.h"

#define POISON 0xA5u
#define PSG_CAP 16384u
#define PCM_CAP 16384u
#define RUN_SHORT 1200000u
#define RUN_PROTO 4000000u
#define RUN_TONE 3000000u
#define VIDEO_FULL_CAPACITY (8u * 1024u * 1024u)
#define VIDEO_LIMITED_CAPACITY 16384u
#define VIDEO_PCM_CAPACITY 32768u
#define VIDEO_GUARD_BYTES 8u

static unsigned char *g_proto;
static size_t g_proto_len;
static unsigned char *g_tone;
static size_t g_tone_len;

/* a case returns 1 for a pass; on a failure it writes the reason into why (cap bytes) and returns 0 */
#define REQUIRE(cond, text) do { if (!(cond)) { snprintf(why, cap, "%s", (text)); return 0; } } while (0)
/* the multi-step cases clean up at a label done: FAIL records the reason and jumps there */
#define FAIL(text) do { snprintf(why, cap, "%s", (text)); goto done; } while (0)

static const duospool_binding default_bind[7] = {
    {"io_1000_d6_value", "1"}, {"io_1000_d7_value", "1"},      {"lines_per_frame", "262"},  {"psg_tick_divisor", "6"},
    {"content_byte_order", "pce"}, {"content_copier_header", "refuse"}, {"powerup_policy", "zero"},
};

static void fill_request(duospool_boot_request *rq, const unsigned char *content, size_t len)
{
    memset(rq, 0, sizeof *rq);
    rq->struct_size = (uint32_t)sizeof *rq;
    rq->profile_id = "pce-hucard-2btn";
    rq->profile_rev = 1u;
    rq->binding_count = 7u;
    rq->bindings = default_bind;
    rq->mapper = "plain";
    rq->byte_order = DUOSPOOL_BYTE_ORDER_PCE;
    rq->header = DUOSPOOL_HEADER_NONE;
    rq->content = content;
    rq->length = len;
}

/* the memory of one machine, aligned as the library asks, with the raw pointer kept for free */
struct mach { unsigned char *raw; unsigned char *mem; size_t size; duospool_machine *m; };

static const struct mach mach_zero = {NULL, NULL, 0u, NULL};

static int mach_alloc(struct mach *k)
{
    size_t align = duospool_machine_align();

    k->size = duospool_machine_size();
    k->raw = (unsigned char *)malloc(k->size + align);
    if (k->raw == NULL) {
        return 0;
    }
    k->mem = k->raw + ((align - ((uintptr_t)k->raw % align)) % align);
    k->m = NULL;
    return 1;
}

static void mach_free(struct mach *k)
{
    free(k->raw);
    k->raw = NULL;
    k->m = NULL;
}

/* boot a fresh machine for the request; returns the status (0 = booted) */
static uint32_t mach_boot_request(struct mach *k, const duospool_boot_request *rq)
{
    duospool_boot_result res;
    uint32_t st;

    if (!mach_alloc(k)) {
        return 0xffffffffu;
    }
    memset(&res, POISON, sizeof res);
    st = duospool_boot(k->mem, k->size, rq, &res);
    k->m = st == DUOSPOOL_OK ? res.machine : NULL;
    if (st != DUOSPOOL_OK) {
        mach_free(k);
    }
    return st;
}

/* boot a fresh machine over the ROM; returns the status (0 = booted) */
static uint32_t mach_boot(struct mach *k, const unsigned char *rom, size_t len)
{
    duospool_boot_request rq;

    fill_request(&rq, rom, len);
    return mach_boot_request(k, &rq);
}

/* mach_boot with one binding given another value, in a copy made here (the table above stays the one declaration), and a seed when has_seed is nonzero */
static uint32_t mach_boot_with(struct mach *k, const unsigned char *rom, size_t len, const char *name, const char *value, uint32_t has_seed, uint64_t seed)
{
    duospool_binding bind[sizeof default_bind / sizeof default_bind[0]];
    duospool_boot_request rq;
    size_t i;

    memcpy(bind, default_bind, sizeof bind);
    for (i = 0u; i < sizeof bind / sizeof bind[0]; i++) {
        if (strcmp(bind[i].name, name) == 0) {
            bind[i].value = value;
        }
    }
    fill_request(&rq, rom, len);
    rq.bindings = bind;
    rq.has_seed = has_seed;
    rq.powerup_seed = seed;
    return mach_boot_request(k, &rq);
}

/* the sink buffers and descriptors of one run */
struct sinks {
    duospool_sink s[2];
    unsigned char *psg;
    unsigned char *pcm;
};

struct video_buffer {
    unsigned char *raw;
    unsigned char *data;
    size_t capacity;
    size_t allocation;
};

static int video_buffer_new(struct video_buffer *v, size_t capacity)
{
    uintptr_t aligned;

    memset(v, 0, sizeof *v);
    if (capacity > SIZE_MAX - (2u * VIDEO_GUARD_BYTES + DUOSPOOL_SINK_ALIGN)) {
        return 0;
    }
    v->allocation = capacity + 2u * VIDEO_GUARD_BYTES + DUOSPOOL_SINK_ALIGN;
    v->raw = (unsigned char *)malloc(v->allocation);
    if (v->raw == NULL) {
        return 0;
    }
    memset(v->raw, (int)POISON, v->allocation);
    aligned = (uintptr_t)(v->raw + VIDEO_GUARD_BYTES);
    aligned += ((uintptr_t)DUOSPOOL_SINK_ALIGN - aligned % (uintptr_t)DUOSPOOL_SINK_ALIGN) % (uintptr_t)DUOSPOOL_SINK_ALIGN;
    v->data = (unsigned char *)aligned;
    v->capacity = capacity;
    return 1;
}

static void video_buffer_free(struct video_buffer *v)
{
    free(v->raw);
    memset(v, 0, sizeof *v);
}

static int video_guards_ok(const struct video_buffer *v, uint64_t written)
{
    size_t i;

    if (written > (uint64_t)v->capacity) {
        return 0;
    }
    for (i = 0u; i < VIDEO_GUARD_BYTES; i++) {
        if (v->data[-(ptrdiff_t)VIDEO_GUARD_BYTES + (ptrdiff_t)i] != POISON || v->data[v->capacity + i] != POISON) {
            return 0;
        }
    }
    for (i = (size_t)written; i < v->capacity; i++) {
        if (v->data[i] != POISON) {
            return 0;
        }
    }
    return 1;
}

static uint16_t video_le16(const unsigned char *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}

static int video_stream_ok(const unsigned char *bytes, uint64_t length, uint32_t count)
{
    uint64_t offset = 0u;
    uint32_t records = 0u;

    while (offset < length) {
        const unsigned char *record;
        uint32_t record_bytes;
        uint32_t active_w;
        uint32_t expected;

        if (length - offset < 64u) {
            return 0;
        }
        record = bytes + (size_t)offset;
        record_bytes = (uint32_t)video_le16(record + 16u);
        active_w = (uint32_t)video_le16(record + 24u);
        expected = 64u + ((4u * active_w + 7u) & ~7u);
        if (record[35] != 1u || record_bytes != expected || record_bytes > length - offset || (record_bytes & 7u) != 0u) {
            return 0;
        }
        offset += (uint64_t)record_bytes;
        records++;
    }
    return offset == length && records == count;
}

static const struct sinks sinks_zero; /* all zero: a static object */

static int sinks_new(struct sinks *k)
{
    memset(k, 0, sizeof *k);
    k->psg = (unsigned char *)malloc((size_t)PSG_CAP * DUOSPOOL_PSG_RECORD_BYTES);
    k->pcm = (unsigned char *)malloc((size_t)PCM_CAP * DUOSPOOL_PCM_FRAME_BYTES);
    if (k->psg == NULL || k->pcm == NULL) {
        free(k->psg);
        free(k->pcm);
        return 0;
    }
    memset(k->psg, (int)POISON, (size_t)PSG_CAP * DUOSPOOL_PSG_RECORD_BYTES);
    memset(k->pcm, (int)POISON, (size_t)PCM_CAP * DUOSPOOL_PCM_FRAME_BYTES);
    k->s[0].struct_size = (uint32_t)sizeof k->s[0];
    k->s[0].kind = DUOSPOOL_SINK_PSG;
    k->s[0].capacity = PSG_CAP;
    k->s[0].data = k->psg;
    k->s[1].struct_size = (uint32_t)sizeof k->s[1];
    k->s[1].kind = DUOSPOOL_SINK_PCM;
    k->s[1].capacity = PCM_CAP;
    k->s[1].data = k->pcm;
    return 1;
}

static void sinks_free(struct sinks *k)
{
    free(k->psg);
    free(k->pcm);
    k->psg = NULL;
    k->pcm = NULL;
}

/* run machine m to the absolute bound with the given sinks (count 0 to 2); returns the status */
static uint32_t run_to(duospool_machine *m, uint64_t until, duospool_sink *sinks, uint32_t count, duospool_run_result *res)
{
    duospool_run_request rq;

    memset(&rq, 0, sizeof rq);
    rq.struct_size = (uint32_t)sizeof rq;
    rq.until_mclk = until;
    rq.sink_count = count;
    rq.sinks = sinks;
    return duospool_run(m, &rq, res);
}

static int status_is(uint32_t st, const char *name)
{
    const char *got = duospool_refusal_name(st);

    return st != DUOSPOOL_OK && got != NULL && strcmp(got, name) == 0;
}

static int load_file(const char *dir, const char *name, unsigned char **buf, size_t *len)
{
    char path[512];
    FILE *f;
    size_t n;

    if (snprintf(path, sizeof path, "%.400s/%.40s", dir, name) >= (int)sizeof path || (f = fopen(path, "rb")) == NULL) {
        return 0;
    }
    *buf = (unsigned char *)malloc(1u << 20);
    n = *buf != NULL ? fread(*buf, 1u, 1u << 20, f) : 0u; /* the loader of the core refuses more than 1 MiB anyway */
    fclose(f);
    *len = n;
    return n != 0u;
}

/* ---- cases ---- */

static int t_abi_version_matches_macro(char *why, size_t cap)
{
    REQUIRE(duospool_abi_version() == DUOSPOOL_ABI_VERSION, "duospool_abi_version differs from the header macro");
    REQUIRE(DUOSPOOL_ABI_VERSION == 4u, "the pinned manifest says abi 4");
    return 1;
}

static int t_machine_size_and_align(char *why, size_t cap)
{
    size_t a = duospool_machine_align();

    REQUIRE(duospool_machine_size() == ds_instance_size(), "the machine size differs from the core instance size");
    REQUIRE(a == ds_instance_align(), "the machine alignment differs from the core alignment");
    REQUIRE(a != 0u && (a & (a - 1u)) == 0u, "the alignment is not a power of two");
    REQUIRE(duospool_machine_size() % a == 0u, "the size is not a multiple of the alignment");
    return 1;
}

static int t_boot_ds_proto_ok(char *why, size_t cap)
{
    struct mach k = mach_zero;
    duospool_boot_request rq;
    duospool_boot_result res;
    uint32_t st;

    REQUIRE(mach_alloc(&k), "out of memory");
    fill_request(&rq, g_proto, g_proto_len);
    memset(&res, POISON, sizeof res);
    st = duospool_boot(k.mem, k.size, &rq, &res);
    if (st != DUOSPOOL_OK || res.status != DUOSPOOL_OK || res.machine == NULL || res.field_index != DUOSPOOL_NO_FIELD || duospool_refusal_name(st) != NULL) {
        mach_free(&k);
        REQUIRE(0, "a valid boot of ds-proto was refused or its result is wrong");
    }
    mach_free(&k);
    return 1;
}

/* a boot over a poisoned block: the block must be byte identical afterwards, the result must carry the refusal and no machine */
static int boot_refused(struct mach *k, void *mem, size_t cap_bytes, const duospool_boot_request *rq, const char *name, char *why, size_t cap)
{
    unsigned char *snap = (unsigned char *)malloc(k->size);
    duospool_boot_result res;
    uint32_t st;
    int same;
    int named;

    if (snap == NULL) {
        snprintf(why, cap, "%s", "out of memory");
        return 0;
    }
    memset(k->mem, (int)POISON, k->size);
    memcpy(snap, k->mem, k->size);
    memset(&res, POISON, sizeof res);
    st = duospool_boot(mem, cap_bytes, rq, &res);
    same = memcmp(snap, k->mem, k->size) == 0;
    named = status_is(st, name);
    free(snap);
    if (!named) {
        snprintf(why, cap, "the boot was not refused as %.40s (status %lx)", name, (unsigned long)st);
        return 0;
    }
    if (!same || res.status != st || res.machine != NULL || res.field_index != DUOSPOOL_NO_FIELD) {
        snprintf(why, cap, "%s", "a refused boot wrote the block, or the result differs from the status or names a machine");
        return 0;
    }
    return 1;
}

/* the memory block refusals: NULL, one byte short, misaligned. A refusal never writes the block, and the result carries the refusal, no field and no machine */
static int boot_block_case(unsigned v, char *why, size_t cap)
{
    struct mach k = mach_zero;
    duospool_boot_request rq;
    int ok;

    REQUIRE(mach_alloc(&k), "out of memory");
    fill_request(&rq, g_proto, g_proto_len);
    ok = boot_refused(&k, v == 0u ? NULL : (v == 1u ? k.mem : k.mem + 1u), v == 1u ? k.size - 1u : k.size, &rq, "load.memory_invalid", why, cap);
    mach_free(&k);
    return ok;
}

static int t_boot_null_memory(char *why, size_t cap) { return boot_block_case(0u, why, cap); }
static int t_boot_short(char *why, size_t cap) { return boot_block_case(1u, why, cap); }
static int t_boot_misaligned(char *why, size_t cap) { return boot_block_case(2u, why, cap); }

/* the arena of the overlap cases: one content-sized gap before the block and one after it, so that a content can touch the block without sharing a byte */
struct arena { unsigned char *raw; unsigned char *mem; size_t size; };

static int arena_new(struct arena *a, size_t gap)
{
    size_t align = duospool_machine_align();

    a->size = duospool_machine_size();
    a->raw = (unsigned char *)malloc(gap + a->size + gap + align);
    if (a->raw == NULL) {
        return 0;
    }
    a->mem = a->raw + gap;
    a->mem += (align - ((uintptr_t)a->mem % align)) % align;
    return 1;
}

/*
 * One boot over the block of the arena with the pattern written first, the ROM bytes written at content (after the pattern, so a content inside the block keeps
 * them), the request copied to rq_at (a host struct that may lie inside the block) and the result at res_at. With want_refusal the boot must be refused as
 * load.memory_invalid with no machine and the block must be as it was, except the result struct itself when the host put it inside (a refusal writes the
 * result, like the core). Otherwise the boot must succeed.
 */
static int overlap_one(struct arena *a, unsigned char *content, unsigned char *rq_at, unsigned char *res_at, int want_refusal, char *why, size_t cap)
{
    unsigned char *snap = (unsigned char *)malloc(a->size);
    duospool_boot_request rq;
    duospool_boot_result *res = (duospool_boot_result *)(void *)res_at;
    uint32_t st;
    size_t i;
    size_t differ = 0u;

    REQUIRE(snap != NULL, "out of memory");
    for (i = 0u; i < a->size; i++) {
        a->mem[i] = (unsigned char)((i * 131u + 7u) & 0xffu);
    }
    memcpy(content, g_proto, g_proto_len);
    fill_request(&rq, content, g_proto_len);
    memcpy(rq_at, &rq, sizeof rq);
    memset(res, POISON, sizeof *res);
    memcpy(snap, a->mem, a->size);
    st = duospool_boot(a->mem, a->size, (const duospool_boot_request *)(const void *)rq_at, res);
    if (want_refusal) {
        for (i = 0u; i < a->size; i++) {
            const unsigned char *at = a->mem + i;

            if (at >= res_at && at < res_at + sizeof *res) {
                continue;
            }
            differ += a->mem[i] != snap[i] ? 1u : 0u;
        }
        free(snap);
        REQUIRE(status_is(st, "load.memory_invalid") && res->status == st && res->machine == NULL, "an overlapping block was not refused as load.memory_invalid");
        REQUIRE(differ == 0u, "a refused overlapping boot changed the block");
        return 1;
    }
    free(snap);
    REQUIRE(st == DUOSPOOL_OK && res->machine != NULL, "a block that only touches the content was not booted");
    return 1;
}

/* v 0: the content inside the block and touching it on either side; v 1: the request struct inside the block; v 2: the result struct inside the block */
static int overlap_case(unsigned v, char *why, size_t cap)
{
    struct arena a;
    duospool_boot_request rq_store;
    duospool_boot_result res_store;
    unsigned char *rq = (unsigned char *)&rq_store;
    unsigned char *res = (unsigned char *)&res_store;
    int ok;

    REQUIRE(arena_new(&a, g_proto_len), "out of memory");
    if (v == 0u) {
        ok = overlap_one(&a, a.mem + offsetof(struct ds_instance, rom), rq, res, 1, why, cap) /* the content inside the block */
             && overlap_one(&a, a.mem - g_proto_len, rq, res, 0, why, cap)                    /* the content ends exactly where the block starts */
             && overlap_one(&a, a.mem - g_proto_len + 1u, rq, res, 1, why, cap)               /* one byte further in */
             && overlap_one(&a, a.mem + a.size, rq, res, 0, why, cap)                         /* the content starts exactly where the block ends */
             && overlap_one(&a, a.mem + a.size - 1u, rq, res, 1, why, cap);                   /* one byte further in */
    } else {
        ok = overlap_one(&a, a.raw, v == 1u ? a.mem + 64u : rq, v == 2u ? a.mem + 64u : res, 1, why, cap); /* the content in the gap before the block */
    }
    free(a.raw);
    return ok;
}

static int t_boot_overlap_content(char *why, size_t cap) { return overlap_case(0u, why, cap); }
static int t_boot_overlap_request(char *why, size_t cap) { return overlap_case(1u, why, cap); }
static int t_boot_overlap_result(char *why, size_t cap) { return overlap_case(2u, why, cap); }

/* the mutations of a valid boot request that the library must refuse as load.request_invalid (the struct size, the reserved words, the bindings), applied one at a time */
enum { BAD_SIZE_LOW, BAD_SIZE_HIGH, BAD_RESERVED, BAD_RESERVED2, BAD_UNKNOWN, BAD_NULL_NAME, BAD_NULL_VALUE, BAD_DUPLICATE, BAD_COUNT, BAD_NULL_ARRAY, BAD_END };

static void bad_request(duospool_boot_request *rq, duospool_binding *b, unsigned v)
{
    uint32_t i;

    memcpy(b, default_bind, sizeof default_bind);
    b[7].name = "no_such_field";
    b[7].value = "1";
    rq->bindings = b;
    switch (v) {
    case BAD_SIZE_LOW: rq->struct_size -= 1u; break;
    case BAD_SIZE_HIGH: rq->struct_size += 8u; break;
    case BAD_RESERVED: rq->reserved = 1u; break;
    case BAD_RESERVED2: rq->reserved2 = 1u; break;
    case BAD_UNKNOWN: rq->binding_count = 8u; break;
    case BAD_NULL_NAME: rq->binding_count = 8u; b[7].name = NULL; break;
    case BAD_NULL_VALUE: rq->binding_count = 8u; b[7].name = "media_slot"; b[7].value = NULL; break;
    case BAD_DUPLICATE: rq->binding_count = 8u; b[7] = default_bind[2]; break; /* lines_per_frame twice */
    case BAD_COUNT:
        for (i = 0u; i < 16u; i++) {
            b[i] = default_bind[i % 7u];
        }
        rq->binding_count = 16u; /* above the number of profile fields */
        break;
    default: rq->bindings = NULL; rq->binding_count = 1u; break; /* a NULL array with a count */
    }
}

static int boot_bad_range(unsigned lo, unsigned hi, char *why, size_t cap)
{
    struct mach k = mach_zero;
    duospool_boot_request rq;
    duospool_binding b[16];
    unsigned v;
    int ok = 1;

    REQUIRE(mach_alloc(&k), "out of memory");
    for (v = lo; v < hi && ok; v++) {
        fill_request(&rq, g_proto, g_proto_len);
        bad_request(&rq, b, v);
        ok = boot_refused(&k, k.mem, k.size, &rq, "load.request_invalid", why, cap);
    }
    mach_free(&k);
    return ok;
}

static int t_boot_bad_struct_size(char *why, size_t cap) { return boot_bad_range(BAD_SIZE_LOW, BAD_RESERVED, why, cap); }

/* a host built against a smaller request: a heap block that holds only the 4 bytes of struct_size, declaring that size. The wrapper must refuse it as load.request_invalid and read nothing past those 4 bytes (the sanitize preset catches a read past them) */
static int t_boot_short_struct(char *why, size_t cap)
{
    struct mach k = mach_zero;
    unsigned char *small = (unsigned char *)malloc(sizeof(uint32_t));
    uint32_t declared = (uint32_t)sizeof(uint32_t);
    int ok;

    REQUIRE(small != NULL, "out of memory");
    if (!mach_alloc(&k)) {
        free(small);
        REQUIRE(0, "out of memory");
    }
    memcpy(small, &declared, sizeof declared);
    ok = boot_refused(&k, k.mem, k.size, (const duospool_boot_request *)(const void *)small, "load.request_invalid", why, cap);
    free(small);
    mach_free(&k);
    return ok;
}
static int t_boot_reserved_nonzero(char *why, size_t cap) { return boot_bad_range(BAD_RESERVED, BAD_UNKNOWN, why, cap); }
static int t_boot_unknown_binding(char *why, size_t cap) { return boot_bad_range(BAD_UNKNOWN, BAD_DUPLICATE, why, cap); }
static int t_boot_duplicate_binding(char *why, size_t cap) { return boot_bad_range(BAD_DUPLICATE, BAD_END, why, cap); }

/* run the psg-tone machine with both sinks to the bound; the machine stays booted in k */
static int tone_run(struct mach *k, struct sinks *sk, uint64_t until, duospool_run_result *res, char *why, size_t cap)
{
    REQUIRE(mach_boot(k, g_tone, g_tone_len) == DUOSPOOL_OK, "psg-tone was refused");
    REQUIRE(sinks_new(sk), "out of memory");
    REQUIRE(run_to(k->m, until, sk->s, 2u, res) == DUOSPOOL_OK, "a valid run was refused");
    return 1;
}

static int same_digest(duospool_machine *a, duospool_machine *b)
{
    uint8_t da[32];
    uint8_t db[32];

    return duospool_digest(a, da) == DUOSPOOL_OK && duospool_digest(b, db) == DUOSPOOL_OK && memcmp(da, db, 32u) == 0;
}

static int t_run_psg_tone_sinks_twice_identical(char *why, size_t cap)
{
    struct mach ka = mach_zero;
    struct mach kb = mach_zero;
    struct sinks sa = sinks_zero;
    struct sinks sb = sinks_zero;
    duospool_run_result ra;
    duospool_run_result rb;
    int ok = 0;

    if (!tone_run(&ka, &sa, RUN_TONE, &ra, why, cap) || !tone_run(&kb, &sb, RUN_TONE, &rb, why, cap)) {
        goto done;
    }
    if (ra.reason != DUOSPOOL_RUN_UNTIL || ra.machine_time < RUN_TONE || ra.steps == 0u) {
        FAIL("the run did not reach the bound");
    }
    if (sa.s[0].count == 0u || sa.s[1].count == 0u || sa.s[0].lost != 0u || sa.s[1].lost != 0u) {
        FAIL("a sink holds no record or lost records");
    }
    if (sa.s[0].seq != sa.s[0].count || sa.s[1].seq != sa.s[1].count || sa.s[0].bytes != (uint64_t)sa.s[0].count * DUOSPOOL_PSG_RECORD_BYTES ||
        sa.s[1].bytes != (uint64_t)sa.s[1].count * DUOSPOOL_PCM_FRAME_BYTES) {
        FAIL("the counters of a sink are inconsistent");
    }
    if (ra.machine_time != rb.machine_time || ra.steps != rb.steps || ra.overshoot != rb.overshoot || sa.s[0].count != sb.s[0].count || sa.s[1].count != sb.s[1].count ||
        sa.s[1].first != sb.s[1].first || sa.s[0].first != 0u) {
        FAIL("two fresh machines gave different results or counters");
    }
    if (memcmp(sa.psg, sb.psg, (size_t)sa.s[0].bytes) != 0 || memcmp(sa.pcm, sb.pcm, (size_t)sa.s[1].bytes) != 0 || !same_digest(ka.m, kb.m)) {
        FAIL("two fresh machines gave different sink bytes or digests");
    }
    ok = 1;
done:
    sinks_free(&sa);
    sinks_free(&sb);
    mach_free(&ka);
    mach_free(&kb);
    return ok;
}

/* machine A runs to a first bound into buffers that are then freed, and on to the second bound into new buffers; machine B runs to the second bound in one call */
static int t_run_sink_memory_reuse(char *why, size_t cap)
{
    struct mach ka = mach_zero;
    struct mach kb = mach_zero;
    struct sinks s1 = sinks_zero;
    struct sinks s2 = sinks_zero;
    struct sinks sb = sinks_zero;
    duospool_run_result r1;
    duospool_run_result r2;
    duospool_run_result rb;
    int ok = 0;

    if (!tone_run(&ka, &s1, RUN_SHORT, &r1, why, cap)) {
        goto done;
    }
    sinks_free(&s1);
    if (!sinks_new(&s2) || run_to(ka.m, RUN_TONE, s2.s, 2u, &r2) != DUOSPOOL_OK || !tone_run(&kb, &sb, RUN_TONE, &rb, why, cap)) {
        FAIL("the second run was refused");
    }
    if (r1.steps + r2.steps != rb.steps || r2.machine_time != rb.machine_time || !same_digest(ka.m, kb.m)) {
        FAIL("freed and renewed sink memory changed the result");
    }
    ok = 1;
done:
    sinks_free(&s1);
    sinks_free(&s2);
    sinks_free(&sb);
    mach_free(&ka);
    mach_free(&kb);
    return ok;
}

/* the descriptors, the result and the buffers of a refused run are as the poison left them */
static int run_refused(duospool_machine *m, duospool_run_request *rq, const char *name, char *why, size_t cap)
{
    duospool_run_result res;
    duospool_run_result want;
    duospool_sink keep[2];
    uint32_t st;
    uint32_t n = rq != NULL && rq->sinks != NULL && rq->sink_count <= 2u ? rq->sink_count : 0u;

    memset(&res, POISON, sizeof res);
    memcpy(&want, &res, sizeof res);
    if (n != 0u) {
        memcpy(keep, rq->sinks, n * sizeof keep[0]);
    }
    st = duospool_run(m, rq, &res);
    if (!status_is(st, name)) {
        snprintf(why, cap, "the run was not refused as %.40s (status %lx)", name, (unsigned long)st);
        return 0;
    }
    if (memcmp(&res, &want, sizeof res) != 0 || (n != 0u && memcmp(keep, rq->sinks, n * sizeof keep[0]) != 0)) {
        snprintf(why, cap, "%s", "a refused run wrote the result or a descriptor");
        return 0;
    }
    return 1;
}

/* the mutations of a valid run request that the library must refuse, each with the refusal it names; the machine, the descriptors, the result and the buffers must not change */
enum { RB_DUP_KIND, RB_OVER_PSG, RB_OVER_PCM, RB_THREE, RB_BAD_KIND, RB_WRAP, RB_SIZE, RB_RESERVED, RB_SINK_RESERVED, RB_NULL_DATA, RB_END };

static const char *run_bad(duospool_run_request *rq, struct sinks *sk, unsigned v)
{
    rq->sink_count = 2u;
    switch (v) {
    case RB_DUP_KIND: sk->s[1].kind = DUOSPOOL_SINK_PSG; sk->s[1].data = sk->psg; return "run.sink_unsupported"; /* two PSG sinks */
    case RB_OVER_PSG: sk->s[0].capacity = DS_SINK_MAX_RECORDS + 1u; return "run.sink_unsupported"; /* the core's limits, passed through */
    case RB_OVER_PCM: sk->s[1].capacity = DS_PCM_SINK_MAX_FRAMES + 1u; return "run.sink_unsupported";
    case RB_THREE: rq->sink_count = 3u; return "run.sink_unsupported";
    case RB_BAD_KIND: sk->s[1].kind = 99u; return "run.sink_unsupported";
    case RB_WRAP: rq->until_mclk = UINT64_MAX; return "run.time_wrap"; /* a deadline that wraps machine time */
    case RB_SIZE: rq->struct_size += 1u; return "run.struct_size";
    case RB_RESERVED: rq->reserved = 1u; return "run.reserved";
    case RB_SINK_RESERVED: sk->s[0].reserved = 1u; return "run.reserved";
    default: sk->s[0].data = NULL; return "run.memory_invalid"; /* a NULL buffer with a capacity: the core names it */
    }
}

static int run_bad_range(unsigned lo, unsigned hi, char *why, size_t cap)
{
    struct mach k = mach_zero;
    struct sinks sk;
    duospool_run_request rq;
    uint8_t before[32];
    uint8_t after[32];
    unsigned char *pwant;
    size_t pbytes = (size_t)PSG_CAP * DUOSPOOL_PSG_RECORD_BYTES;
    unsigned v;
    int ok = 1;

    memset(&sk, 0, sizeof sk);
    REQUIRE(mach_boot(&k, g_tone, g_tone_len) == DUOSPOOL_OK, "psg-tone was refused");
    pwant = (unsigned char *)malloc(pbytes);
    if (pwant == NULL || !sinks_new(&sk) || duospool_digest(k.m, before) != DUOSPOOL_OK) {
        free(pwant);
        sinks_free(&sk);
        mach_free(&k);
        REQUIRE(0, "out of memory or a digest was refused");
    }
    memcpy(pwant, sk.psg, pbytes);
    for (v = lo; v < hi && ok; v++) {
        struct sinks fresh = sk;
        const char *want;

        memset(&rq, 0, sizeof rq);
        rq.struct_size = (uint32_t)sizeof rq;
        rq.until_mclk = RUN_SHORT;
        want = run_bad(&rq, &fresh, v);
        rq.sinks = fresh.s;
        ok = run_refused(k.m, &rq, want, why, cap);
    }
    if (ok && (memcmp(sk.psg, pwant, pbytes) != 0 || duospool_digest(k.m, after) != DUOSPOOL_OK || memcmp(before, after, 32u) != 0)) {
        snprintf(why, cap, "%s", "a refused run wrote sink memory or changed the machine");
        ok = 0;
    }
    free(pwant);
    sinks_free(&sk);
    mach_free(&k);
    return ok;
}

static int t_run_sink_duplicate_kind(char *why, size_t cap) { return run_bad_range(RB_DUP_KIND, RB_OVER_PSG, why, cap); }
static int t_run_sink_over_capacity(char *why, size_t cap) { return run_bad_range(RB_OVER_PSG, RB_WRAP, why, cap); }
static int t_no_write_on_refusal(char *why, size_t cap) { return run_bad_range(RB_WRAP, RB_END, why, cap); }

static int t_run_null_machine(char *why, size_t cap)
{
    duospool_run_request rq = {(uint32_t)sizeof rq, 0u, 1000u, 0u, 0u, NULL};

    return run_refused(NULL, &rq, "run.instance_null", why, cap);
}

static int t_run_null_request(char *why, size_t cap)
{
    struct mach k = mach_zero;
    int ok;

    REQUIRE(mach_boot(&k, g_proto, g_proto_len) == DUOSPOOL_OK, "ds-proto was refused");
    ok = run_refused(k.m, NULL, "run.request_null", why, cap);
    mach_free(&k);
    return ok;
}

static int t_run_chunk_equivalence(char *why, size_t cap)
{
    struct mach ka = mach_zero;
    struct mach kb = mach_zero;
    duospool_run_result r1;
    duospool_run_result r2;
    duospool_run_result rb;
    int ok = 0;

    if (mach_boot(&ka, g_proto, g_proto_len) != DUOSPOOL_OK || mach_boot(&kb, g_proto, g_proto_len) != DUOSPOOL_OK || run_to(ka.m, 1234567u, NULL, 0u, &r1) != DUOSPOOL_OK ||
        run_to(ka.m, RUN_PROTO, NULL, 0u, &r2) != DUOSPOOL_OK || run_to(kb.m, RUN_PROTO, NULL, 0u, &rb) != DUOSPOOL_OK) {
        FAIL("a boot or a run was refused");
    }
    if (r1.steps + r2.steps != rb.steps || r2.machine_time != rb.machine_time || !same_digest(ka.m, kb.m)) {
        FAIL("run(N) then run(M) differs from run(M)");
    }
    ok = 1;
done:
    mach_free(&ka);
    mach_free(&kb);
    return ok;
}

/* a refused peek leaves the output buffer as the poison left it */
static int peek_refused(const duospool_machine *m, uint32_t offset, int null_out, uint32_t length, const char *name, char *why, size_t cap)
{
    uint8_t out[64];
    uint8_t want[64];
    uint32_t st;

    memset(out, (int)POISON, sizeof out);
    memcpy(want, out, sizeof out);
    st = duospool_peek_ram(m, offset, null_out ? NULL : out, length);
    if (!status_is(st, name) || memcmp(out, want, sizeof out) != 0) {
        snprintf(why, cap, "peek_ram at %lu length %lu was not refused as %.30s, or wrote the output", (unsigned long)offset, (unsigned long)length, name);
        return 0;
    }
    return 1;
}

static int t_peek_ram_bounds(char *why, size_t cap)
{
    struct mach k = mach_zero;
    uint8_t whole[DUOSPOOL_RAM_BYTES];
    uint8_t out[64];
    const struct ds_instance *inst;
    duospool_run_result r;
    int ok = 0;

    REQUIRE(mach_boot(&k, g_proto, g_proto_len) == DUOSPOOL_OK, "ds-proto was refused");
    inst = (const struct ds_instance *)(const void *)k.m;
    if (run_to(k.m, RUN_PROTO, NULL, 0u, &r) != DUOSPOOL_OK) {
        FAIL("a valid run was refused");
    }
    if (duospool_peek_ram(k.m, 0u, whole, DUOSPOOL_RAM_BYTES) != DUOSPOOL_OK || memcmp(whole, inst->ram8k, DUOSPOOL_RAM_BYTES) != 0) {
        FAIL("the whole work RAM read differs from the machine");
    }
    if (duospool_peek_ram(k.m, DUOSPOOL_RAM_BYTES - 64u, out, 64u) != DUOSPOOL_OK || memcmp(out, inst->ram8k + DUOSPOOL_RAM_BYTES - 64u, 64u) != 0) {
        FAIL("the read at the edge differs from the machine");
    }
    if (duospool_peek_ram(k.m, DUOSPOOL_RAM_BYTES, out, 0u) != DUOSPOOL_OK) {
        FAIL("a zero-length read at the end was refused");
    }
    if (!peek_refused(k.m, DUOSPOOL_RAM_BYTES - 16u, 0, 17u, "run.memory_invalid", why, cap) || !peek_refused(k.m, DUOSPOOL_RAM_BYTES + 1u, 0, 0u, "run.memory_invalid", why, cap) ||
        !peek_refused(k.m, 0u, 1, 16u, "run.memory_invalid", why, cap) || !peek_refused(k.m, 16u, 0, 0xfffffff0u, "run.memory_invalid", why, cap) ||
        !peek_refused(k.m, 0xffffffffu, 0, 1u, "run.memory_invalid", why, cap) || !peek_refused(NULL, 0u, 0, 16u, "run.instance_null", why, cap)) {
        goto done;
    }
    ok = 1;
done:
    mach_free(&k);
    return ok;
}

static int t_peek_ram_reads_dsv1_block(char *why, size_t cap)
{
    struct mach k = mach_zero;
    uint8_t b[256];
    duospool_run_result r;
    int ok = 0;

    REQUIRE(mach_boot(&k, g_proto, g_proto_len) == DUOSPOOL_OK, "ds-proto was refused");
    /* the layout of the DSV1 block is the one of fixtures/lib/verdict.inc: magic, state $A5 with its complement, version, checks, fixture id, pass, fail (a repeatability read, not a judge) */
    if (run_to(k.m, RUN_PROTO, NULL, 0u, &r) != DUOSPOOL_OK || duospool_peek_ram(k.m, 0x1F00u, b, 256u) != DUOSPOOL_OK) {
        FAIL("the run or the read was refused");
    }
    if (b[0] != 0x44u || b[1] != 0x53u || b[2] != 0x56u || b[3] != 0x31u || b[4] != 0xA5u || b[5] != 0x5Au || b[6] != 1u || b[7] != 8u || b[8] != 1u || b[9] != 8u || b[10] != 0u) {
        FAIL("the block at work RAM offset 0x1F00 is not a done DSV1 block of 8 passing checks");
    }
    ok = 1;
done:
    mach_free(&k);
    return ok;
}

static int t_run_pcm_first_index(char *why, size_t cap)
{
    struct mach k = mach_zero;
    struct sinks s1 = sinks_zero;
    struct sinks s2 = sinks_zero;
    duospool_run_result r1;
    duospool_run_result r2;
    int ok = 0;

    if (!tone_run(&k, &s1, RUN_SHORT, &r1, why, cap)) {
        goto done;
    }
    if (!sinks_new(&s2) || run_to(k.m, RUN_TONE, s2.s, 2u, &r2) != DUOSPOOL_OK) {
        FAIL("the second run was refused");
    }
    if (s1.s[1].first != 0u || s1.s[0].first != 0u) {
        FAIL("the first PCM index of a run from time 0 is not 0");
    }
    if (s2.s[1].first != (r1.machine_time + (DUOSPOOL_PCM_MCLK_PER_FRAME - 1u)) / DUOSPOOL_PCM_MCLK_PER_FRAME) {
        FAIL("the first PCM index of a second run is not the ceiling of the start time over 192");
    }
    ok = 1;
done:
    sinks_free(&s1);
    sinks_free(&s2);
    mach_free(&k);
    return ok;
}

static int t_run_video_sink_bounds(char *why, size_t cap)
{
    struct mach adequate_machine = mach_zero;
    struct mach limited_machine = mach_zero;
    struct mach empty_machine = mach_zero;
    struct mach paired_machine = mach_zero;
    struct video_buffer adequate = {0};
    struct video_buffer limited = {0};
    struct video_buffer empty = {0};
    struct video_buffer paired = {0};
    duospool_sink adequate_sink;
    duospool_sink limited_sink;
    duospool_sink empty_sink;
    duospool_sink paired_sinks[2];
    duospool_run_result adequate_result;
    duospool_run_result limited_result;
    duospool_run_result empty_result;
    duospool_run_result paired_result;
    unsigned char *pcm = NULL;
    int ok = 0;

    if (!video_buffer_new(&adequate, VIDEO_FULL_CAPACITY) || !video_buffer_new(&limited, VIDEO_LIMITED_CAPACITY) || !video_buffer_new(&empty, 0u) ||
        !video_buffer_new(&paired, VIDEO_LIMITED_CAPACITY)) {
        FAIL("out of memory for the video buffers");
    }
    if (mach_boot(&adequate_machine, g_proto, g_proto_len) != DUOSPOOL_OK || mach_boot(&limited_machine, g_proto, g_proto_len) != DUOSPOOL_OK ||
        mach_boot(&empty_machine, g_proto, g_proto_len) != DUOSPOOL_OK || mach_boot(&paired_machine, g_proto, g_proto_len) != DUOSPOOL_OK) {
        FAIL("a fresh ds-proto machine was refused");
    }
    memset(&adequate_sink, 0, sizeof adequate_sink);
    adequate_sink.struct_size = (uint32_t)sizeof adequate_sink;
    adequate_sink.kind = DUOSPOOL_SINK_VIDEO;
    adequate_sink.capacity = (uint32_t)adequate.capacity;
    adequate_sink.data = adequate.data;
    if (run_to(adequate_machine.m, RUN_PROTO, &adequate_sink, 1u, &adequate_result) != DUOSPOOL_OK) {
        FAIL("the adequate video run was refused");
    }
    if (adequate_sink.count == 0u || adequate_sink.lost != 0u || adequate_sink.seq != adequate_sink.count || adequate_sink.bytes == 0u ||
        adequate_sink.bytes > adequate.capacity || adequate_sink.first != 0u || !video_stream_ok(adequate.data, adequate_sink.bytes, adequate_sink.count) ||
        !video_guards_ok(&adequate, adequate_sink.bytes)) {
        FAIL("the adequate video run has invalid counters, framing, or canaries");
    }

    memset(&limited_sink, 0, sizeof limited_sink);
    limited_sink.struct_size = (uint32_t)sizeof limited_sink;
    limited_sink.kind = DUOSPOOL_SINK_VIDEO;
    limited_sink.capacity = (uint32_t)limited.capacity;
    limited_sink.data = limited.data;
    if (run_to(limited_machine.m, RUN_PROTO, &limited_sink, 1u, &limited_result) != DUOSPOOL_OK) {
        FAIL("the limited video run was refused");
    }
    if (limited_sink.count == 0u || limited_sink.lost == 0u || limited_sink.seq != (uint64_t)limited_sink.count + limited_sink.lost || limited_sink.bytes == 0u ||
        limited_sink.bytes >= limited.capacity || limited_sink.bytes > adequate_sink.bytes || limited_sink.first != 0u ||
        !video_stream_ok(limited.data, limited_sink.bytes, limited_sink.count) || !video_guards_ok(&limited, limited_sink.bytes) ||
        memcmp(limited.data, adequate.data, (size_t)limited_sink.bytes) != 0) {
        FAIL("the limited video run did not store the adequate run's complete prefix with loss and intact guards");
    }

    memset(&empty_sink, 0, sizeof empty_sink);
    empty_sink.struct_size = (uint32_t)sizeof empty_sink;
    empty_sink.kind = DUOSPOOL_SINK_VIDEO;
    if (run_to(empty_machine.m, RUN_SHORT, &empty_sink, 1u, &empty_result) != DUOSPOOL_OK || empty_sink.data != NULL || empty_sink.capacity != 0u ||
        empty_sink.count != 0u || empty_sink.lost == 0u || empty_sink.seq != empty_sink.lost || empty_sink.bytes != 0u || empty_sink.first != 0u) {
        FAIL("a zero-capacity video sink did not count loss without a buffer");
    }

    pcm = (unsigned char *)malloc((size_t)VIDEO_PCM_CAPACITY * DUOSPOOL_PCM_FRAME_BYTES);
    if (pcm == NULL) {
        FAIL("out of memory for the paired PCM sink");
    }
    memset(pcm, (int)POISON, (size_t)VIDEO_PCM_CAPACITY * DUOSPOOL_PCM_FRAME_BYTES);
    memset(paired_sinks, 0, sizeof paired_sinks);
    paired_sinks[0].struct_size = (uint32_t)sizeof paired_sinks[0];
    paired_sinks[0].kind = DUOSPOOL_SINK_VIDEO;
    paired_sinks[0].capacity = (uint32_t)paired.capacity;
    paired_sinks[0].data = paired.data;
    paired_sinks[1].struct_size = (uint32_t)sizeof paired_sinks[1];
    paired_sinks[1].kind = DUOSPOOL_SINK_PCM;
    paired_sinks[1].capacity = VIDEO_PCM_CAPACITY;
    paired_sinks[1].data = pcm;
    if (run_to(paired_machine.m, RUN_PROTO, paired_sinks, 2u, &paired_result) != DUOSPOOL_OK || paired_sinks[0].count == 0u || paired_sinks[0].lost == 0u ||
        paired_sinks[0].seq != (uint64_t)paired_sinks[0].count + paired_sinks[0].lost || paired_sinks[0].bytes > paired.capacity || paired_sinks[0].first != 0u ||
        !video_stream_ok(paired.data, paired_sinks[0].bytes, paired_sinks[0].count) || !video_guards_ok(&paired, paired_sinks[0].bytes) || paired_sinks[1].count == 0u ||
        paired_sinks[1].seq != (uint64_t)paired_sinks[1].count + paired_sinks[1].lost ||
        paired_sinks[1].bytes != (uint64_t)paired_sinks[1].count * DUOSPOOL_PCM_FRAME_BYTES || paired_sinks[1].first != 0u) {
        FAIL("video and PCM did not use their documented byte and frame units together");
    }
    ok = 1;
done:
    free(pcm);
    video_buffer_free(&adequate);
    video_buffer_free(&limited);
    video_buffer_free(&empty);
    video_buffer_free(&paired);
    mach_free(&adequate_machine);
    mach_free(&limited_machine);
    mach_free(&empty_machine);
    mach_free(&paired_machine);
    return ok;
}

struct watched_memory {
    const unsigned char *data;
    size_t bytes;
};

static int video_run_refused(duospool_machine *machine, duospool_run_request *request, duospool_run_result *result, const char *name, const struct watched_memory *watched,
                             size_t watched_count, char *why, size_t cap)
{
    duospool_run_request request_before = *request;
    duospool_sink sinks_before[2];
    duospool_run_result result_before;
    uint8_t digest_before[DUOSPOOL_DIGEST_BYTES];
    uint8_t digest_after[DUOSPOOL_DIGEST_BYTES];
    unsigned char *copies[2] = {NULL, NULL};
    uint32_t st;
    size_t i;
    uint32_t n = request->sink_count;
    int valid = 0;

    if (n > 2u || watched_count > 2u || (n != 0u && request->sinks == NULL)) {
        snprintf(why, cap, "%s", "invalid refusal-test setup");
        return 0;
    }
    if (n != 0u) {
        memcpy(sinks_before, request->sinks, (size_t)n * sizeof sinks_before[0]);
    }
    memset(result, (int)POISON, sizeof *result);
    memcpy(&result_before, result, sizeof result_before);
    if (duospool_digest(machine, digest_before) != DUOSPOOL_OK) {
        snprintf(why, cap, "%s", "the refusal test could not digest the machine before the call");
        return 0;
    }
    for (i = 0u; i < watched_count; i++) {
        copies[i] = (unsigned char *)malloc(watched[i].bytes);
        if (copies[i] == NULL) {
            snprintf(why, cap, "%s", "out of memory for refusal buffer snapshots");
            goto done;
        }
        memcpy(copies[i], watched[i].data, watched[i].bytes);
    }
    st = duospool_run(machine, request, result);
    if (!status_is(st, name)) {
        snprintf(why, cap, "the run was not refused as %.40s (status %lx)", name, (unsigned long)st);
        goto done;
    }
    if (memcmp(request, &request_before, sizeof request_before) != 0 || memcmp(result, &result_before, sizeof result_before) != 0 ||
        (n != 0u && memcmp(request->sinks, sinks_before, (size_t)n * sizeof sinks_before[0]) != 0)) {
        snprintf(why, cap, "%s", "a refused run changed its public request, result, or sink descriptors");
        goto done;
    }
    for (i = 0u; i < watched_count; i++) {
        if (memcmp(watched[i].data, copies[i], watched[i].bytes) != 0) {
            snprintf(why, cap, "%s", "a refused run changed a watched buffer");
            goto done;
        }
    }
    if (duospool_digest(machine, digest_after) != DUOSPOOL_OK || memcmp(digest_before, digest_after, sizeof digest_before) != 0) {
        snprintf(why, cap, "%s", "a refused run changed the machine digest");
        goto done;
    }
    valid = 1;
done:
    for (i = 0u; i < watched_count; i++) {
        free(copies[i]);
    }
    return valid;
}

static void set_video_sink(duospool_sink *sink, void *data, uint32_t capacity)
{
    memset(sink, 0, sizeof *sink);
    sink->struct_size = (uint32_t)sizeof *sink;
    sink->kind = DUOSPOOL_SINK_VIDEO;
    sink->capacity = capacity;
    sink->data = data;
}

static void set_video_request(duospool_run_request *request, duospool_sink *sinks, uint32_t count)
{
    memset(request, 0, sizeof *request);
    request->struct_size = (uint32_t)sizeof *request;
    request->until_mclk = RUN_SHORT;
    request->sink_count = count;
    request->sinks = sinks;
}

static int t_run_video_sink_refusals(char *why, size_t cap)
{
    struct mach k = mach_zero;
    struct video_buffer first = {0};
    struct video_buffer second = {0};
    unsigned char *audio = NULL;
    duospool_run_request request;
    duospool_run_result result;
    duospool_sink sinks[2];
    struct watched_memory watch[2];
    uintptr_t wrapping;
    int ok = 0;

    if (!video_buffer_new(&first, 128u) || !video_buffer_new(&second, 128u) || mach_boot(&k, g_proto, g_proto_len) != DUOSPOOL_OK) {
        FAIL("out of memory or ds-proto boot refusal");
    }
    set_video_sink(&sinks[0], NULL, 128u);
    set_video_request(&request, sinks, 1u);
    if (!video_run_refused(k.m, &request, &result, "run.memory_invalid", NULL, 0u, why, cap)) {
        goto done;
    }

    set_video_sink(&sinks[0], first.data + 1u, 128u);
    set_video_request(&request, sinks, 1u);
    watch[0].data = first.raw;
    watch[0].bytes = first.allocation;
    if (!video_run_refused(k.m, &request, &result, "run.memory_invalid", watch, 1u, why, cap)) {
        goto done;
    }

    set_video_sink(&sinks[0], NULL, DS_VID_SINK_MAX_BYTES + 1u);
    set_video_request(&request, sinks, 1u);
    if (!video_run_refused(k.m, &request, &result, "run.sink_unsupported", NULL, 0u, why, cap)) {
        goto done;
    }

    wrapping = UINTPTR_MAX - (uintptr_t)7u;
    set_video_sink(&sinks[0], (void *)wrapping, 16u);
    set_video_request(&request, sinks, 1u);
    if (!video_run_refused(k.m, &request, &result, "run.memory_invalid", NULL, 0u, why, cap)) {
        goto done;
    }

    set_video_sink(&sinks[0], k.mem, 8u);
    set_video_request(&request, sinks, 1u);
    if (!video_run_refused(k.m, &request, &result, "run.memory_invalid", NULL, 0u, why, cap)) {
        goto done;
    }

    set_video_sink(&sinks[0], (void *)&request, (uint32_t)sizeof request);
    set_video_request(&request, sinks, 1u);
    /* set_video_request rewrote the overlapped request, so restore the intentionally overlapping pointer after initialization. */
    sinks[0].data = &request;
    if (!video_run_refused(k.m, &request, &result, "run.memory_invalid", NULL, 0u, why, cap)) {
        goto done;
    }

    set_video_sink(&sinks[0], &result, (uint32_t)sizeof result);
    set_video_request(&request, sinks, 1u);
    sinks[0].data = &result;
    if (!video_run_refused(k.m, &request, &result, "run.memory_invalid", NULL, 0u, why, cap)) {
        goto done;
    }

    set_video_sink(&sinks[0], &sinks[0], (uint32_t)sizeof sinks[0]);
    set_video_request(&request, sinks, 1u);
    sinks[0].data = &sinks[0];
    if (!video_run_refused(k.m, &request, &result, "run.memory_invalid", NULL, 0u, why, cap)) {
        goto done;
    }

    audio = (unsigned char *)malloc(128u);
    if (audio == NULL) {
        FAIL("out of memory for the overlapping audio/video range");
    }
    memset(audio, (int)POISON, 128u);
    set_video_sink(&sinks[0], audio, 64u);
    memset(&sinks[1], 0, sizeof sinks[1]);
    sinks[1].struct_size = (uint32_t)sizeof sinks[1];
    sinks[1].kind = DUOSPOOL_SINK_PCM;
    sinks[1].capacity = 8u;
    sinks[1].data = audio;
    set_video_request(&request, sinks, 2u);
    watch[0].data = audio;
    watch[0].bytes = 128u;
    if (!video_run_refused(k.m, &request, &result, "run.memory_invalid", watch, 1u, why, cap)) {
        goto done;
    }

    set_video_sink(&sinks[0], first.data, 64u);
    set_video_sink(&sinks[1], second.data, 64u);
    set_video_request(&request, sinks, 2u);
    watch[0].data = first.raw;
    watch[0].bytes = first.allocation;
    watch[1].data = second.raw;
    watch[1].bytes = second.allocation;
    if (!video_run_refused(k.m, &request, &result, "run.sink_unsupported", watch, 2u, why, cap)) {
        goto done;
    }
    ok = 1;
done:
    free(audio);
    video_buffer_free(&first);
    video_buffer_free(&second);
    mach_free(&k);
    return ok;
}

static int t_digest_equals_core_digest(char *why, size_t cap)
{
    struct mach k = mach_zero;
    uint8_t pub[32];
    uint8_t core[32];
    uint8_t zero[32] = {0};
    uint8_t keep[32];
    duospool_run_result r;
    int ok = 0;

    REQUIRE(mach_boot(&k, g_proto, g_proto_len) == DUOSPOOL_OK, "ds-proto was refused");
    if (run_to(k.m, RUN_SHORT, NULL, 0u, &r) != DUOSPOOL_OK || duospool_digest(k.m, pub) != DUOSPOOL_OK || ds_digest((const struct ds_instance *)(const void *)k.m, core) != DS_OK) {
        FAIL("a run or a digest was refused");
    }
    if (memcmp(pub, core, 32u) != 0 || memcmp(pub, zero, 32u) == 0) {
        FAIL("duospool_digest differs from ds_digest, or is all zero");
    }
    memset(keep, (int)POISON, sizeof keep);
    memcpy(pub, keep, sizeof pub);
    if (!status_is(duospool_digest(k.m, NULL), "run.memory_invalid") || !status_is(duospool_digest(NULL, pub), "run.memory_invalid") || memcmp(pub, keep, 32u) != 0) {
        FAIL("a digest with a NULL argument was not refused as run.memory_invalid, or wrote the output");
    }
    ok = 1;
done:
    mach_free(&k);
    return ok;
}

static int t_input_push_late_and_state(char *why, size_t cap)
{
    struct mach ka = mach_zero;
    struct mach kv = mach_zero;
    struct video_buffer video = {0};
    duospool_sink video_sink;
    duospool_run_request video_request;
    duospool_run_result video_result;
    duospool_input_event ev[2] = {{1000u, 1u, 0x01u}, {5000u, 1u, 0x08u}};
    duospool_input_event *big = (duospool_input_event *)calloc(1025u, sizeof big[0]);
    duospool_run_result r;
    uint8_t before[DUOSPOOL_DIGEST_BYTES];
    uint8_t after[DUOSPOOL_DIGEST_BYTES];
    int ok = 0;

    REQUIRE(big != NULL, "out of memory");
    if (mach_boot(&ka, g_proto, g_proto_len) != DUOSPOOL_OK || duospool_input_push(ka.m, ev, 2u) != DUOSPOOL_OK) {
        FAIL("a boot was refused, or a valid schedule was refused");
    }
    if (run_to(ka.m, RUN_SHORT, NULL, 0u, &r) != DUOSPOOL_OK || r.machine_time < RUN_SHORT || r.machine_time == 0u) {
        FAIL("the run did not return its actual nonzero machine time");
    }
    ev[0].at = r.machine_time;
    ev[0].mask = 0x08u;
    if (duospool_input_push(ka.m, ev, 1u) != DUOSPOOL_OK) {
        FAIL("an event at the returned machine_time was refused");
    }
    ev[0].at = r.machine_time - 1u;
    if (duospool_digest(ka.m, before) != DUOSPOOL_OK || !status_is(duospool_input_push(ka.m, ev, 1u), "input.late") ||
        duospool_digest(ka.m, after) != DUOSPOOL_OK || memcmp(before, after, sizeof before) != 0) {
        FAIL("an event one clock before returned machine_time was not refused without changing state");
    }
    ev[0].at = 1000u;
    ev[0].port = 1u;
    ev[0].mask = 0x01u;
    ev[1].at = 5000u;
    ev[1].port = 1u;
    ev[1].mask = 0x08u;
    if (!status_is(duospool_input_push(NULL, ev, 2u), "input.state") || !status_is(duospool_input_push(ka.m, big, 1025u), "input.queue_full") ||
        !status_is(duospool_input_push(ka.m, NULL, 1u), "input.queue_full")) {
        FAIL("a NULL machine or an oversized list was not refused with the core's code");
    }
    ev[0].at = r.machine_time;
    ev[0].port = 2u; /* the profile populates port 1 only */
    if (!status_is(duospool_input_push(ka.m, ev, 1u), "input.port")) {
        FAIL("an event on an empty port was not refused as input.port");
    }
    if (!video_buffer_new(&video, VIDEO_LIMITED_CAPACITY) || mach_boot(&kv, g_proto, g_proto_len) != DUOSPOOL_OK) {
        FAIL("out of memory or a fresh video-input machine was refused");
    }
    set_video_sink(&video_sink, video.data, (uint32_t)video.capacity);
    set_video_request(&video_request, &video_sink, 1u);
    video_request.until_mclk = RUN_PROTO;
    if (run_to(kv.m, video_request.until_mclk, &video_sink, 1u, &video_result) != DUOSPOOL_OK || video_result.machine_time < video_request.until_mclk ||
        video_sink.count == 0u || video_sink.bytes > (uint64_t)video.capacity || !video_guards_ok(&video, video_sink.bytes)) {
        FAIL("a bounded run with a video sink did not return past its requested bound safely");
    }
    ev[0].at = video_result.machine_time;
    ev[0].port = 1u;
    ev[0].mask = 0x02u;
    if (duospool_input_push(kv.m, ev, 1u) != DUOSPOOL_OK) {
        FAIL("a video-observed run's returned machine_time was not accepted for input");
    }
    ev[0].at = video_result.machine_time - 1u;
    if (duospool_digest(kv.m, before) != DUOSPOOL_OK || !status_is(duospool_input_push(kv.m, ev, 1u), "input.late") ||
        duospool_digest(kv.m, after) != DUOSPOOL_OK || memcmp(before, after, sizeof before) != 0) {
        FAIL("one-clock-earlier input after a video run was not refused without changing state");
    }
    ok = 1;
done:
    free(big);
    mach_free(&ka);
    mach_free(&kv);
    video_buffer_free(&video);
    return ok;
}

/* ---- checkpoints ---- */

#define CK_HOST 16u
#define CK_INSIDE 64u /* an offset well inside the machine block */

static int all_poison(const void *p, size_t n)
{
    const unsigned char *bytes = (const unsigned char *)p;
    size_t i;

    for (i = 0u; i < n; i++) {
        if (bytes[i] != POISON) {
            return 0;
        }
    }
    return 1;
}

/* run m, then queue a press at the returned time and its release later, and run past the press: button I held and one event pending. The end time goes to *at */
static int ck_hold_and_queue(duospool_machine *m, uint64_t *at)
{
    duospool_input_event ev[2] = {{0u, 1u, 0x01u}, {0u, 1u, 0x00u}};
    duospool_run_result r;

    if (run_to(m, RUN_SHORT, NULL, 0u, &r) != DUOSPOOL_OK) {
        return 0;
    }
    ev[0].at = r.machine_time;
    ev[1].at = r.machine_time + RUN_SHORT;
    if (duospool_input_push(m, ev, 2u) != DUOSPOOL_OK || run_to(m, r.machine_time + 2000u, NULL, 0u, &r) != DUOSPOOL_OK) {
        return 0;
    }
    *at = r.machine_time;
    return 1;
}

static int t_checkpoint_size_bounds(char *why, size_t cap)
{
    const size_t empty = 56u + ds_snapshot_size();

    REQUIRE(DUOSPOOL_SNAPSHOT_HOST_MAX == 8192u, "the host maximum is not 8192");
    REQUIRE(duospool_snapshot_size(0u) == empty, "a checkpoint without host bytes is not 56 bytes more than a snapshot");
    REQUIRE(duospool_snapshot_size(DUOSPOOL_SNAPSHOT_HOST_MAX) == empty + 8192u, "a checkpoint with the largest host block has another size");
    REQUIRE(duospool_snapshot_size(DUOSPOOL_SNAPSHOT_HOST_MAX + 1u) == 0u && duospool_snapshot_size(0xffffffffu) == 0u, "a host count above the maximum has a size");
    return 1;
}

static int t_checkpoint_capture_refusals(char *why, size_t cap)
{
    static uint8_t host[DUOSPOOL_SNAPSHOT_HOST_MAX + 1u];
    struct mach k = mach_zero;
    const size_t need = duospool_snapshot_size(CK_HOST);
    uint8_t *out = (uint8_t *)malloc(need);
    uint8_t *block = NULL;
    uint8_t before[DUOSPOOL_DIGEST_BYTES];
    uint8_t after[DUOSPOOL_DIGEST_BYTES];
    size_t msize = 0u;
    int ok = 0;

    REQUIRE(out != NULL, "out of memory");
    memset(out, (int)POISON, need);
    if (mach_boot(&k, g_proto, g_proto_len) != DUOSPOOL_OK || duospool_digest(k.m, before) != DUOSPOOL_OK) {
        FAIL("a boot or a digest was refused");
    }
    msize = duospool_machine_size();
    block = (uint8_t *)malloc(msize);
    if (block == NULL) {
        FAIL("out of memory");
    }
    memcpy(block, k.mem, msize);
    if (!status_is(duospool_snapshot(k.m, host, CK_HOST, out, need - 1u), "snapshot.capacity")) {
        FAIL("a buffer one byte short was not refused as snapshot.capacity");
    }
    if (!status_is(duospool_snapshot(NULL, host, CK_HOST, out, need), "snapshot.argument") || !status_is(duospool_snapshot(k.m, host, CK_HOST, NULL, need), "snapshot.argument") ||
        !status_is(duospool_snapshot(k.m, NULL, CK_HOST, out, need), "snapshot.argument") ||
        !status_is(duospool_snapshot(k.m, host, DUOSPOOL_SNAPSHOT_HOST_MAX + 1u, out, need), "snapshot.argument")) {
        FAIL("a NULL pointer or a host count above the maximum was not refused as snapshot.argument");
    }
    if (!status_is(duospool_snapshot(k.m, host, CK_HOST, k.mem + CK_INSIDE, need), "snapshot.overlap") ||
        !status_is(duospool_snapshot(k.m, k.mem + CK_INSIDE, CK_HOST, out, need), "snapshot.overlap") ||
        !status_is(duospool_snapshot(k.m, out + 8, CK_HOST, out, need), "snapshot.overlap")) {
        FAIL("a buffer over the machine block or over another buffer was not refused as snapshot.overlap");
    }
    if (!all_poison(out, need) || memcmp(block, k.mem, msize) != 0 || duospool_digest(k.m, after) != DUOSPOOL_OK || memcmp(before, after, sizeof before) != 0) {
        FAIL("a refused capture wrote the buffer or the machine");
    }
    ok = 1;
done:
    free(block);
    free(out);
    mach_free(&k);
    return ok;
}

/* one round trip with host_bytes host bytes, NULL host pointers when it is 0 */
static int ck_round_trip(uint32_t host_bytes, char *why, size_t cap)
{
    struct mach ks = mach_zero;
    struct mach kt = mach_zero;
    const size_t need = duospool_snapshot_size(host_bytes);
    uint8_t *data = (uint8_t *)malloc(need);
    uint8_t *host = host_bytes != 0u ? (uint8_t *)malloc(host_bytes) : NULL;
    uint8_t *back = host_bytes != 0u ? (uint8_t *)malloc(host_bytes) : NULL;
    duospool_restore_result res;
    duospool_run_result r;
    uint8_t ds[DUOSPOOL_DIGEST_BYTES];
    uint8_t dt[DUOSPOOL_DIGEST_BYTES];
    uint64_t at = 0u;
    uint32_t i;
    int ok = 0;

    if (data == NULL || (host_bytes != 0u && (host == NULL || back == NULL))) {
        FAIL("out of memory");
    }
    for (i = 0u; i < host_bytes; i++) {
        host[i] = (uint8_t)(i * 7u + 3u);
    }
    if (host_bytes != 0u) {
        memset(back, (int)POISON, host_bytes);
    }
    memset(&res, (int)POISON, sizeof res);
    /* the target first runs to another time, so an equal digest afterwards is the restore's work */
    if (mach_boot(&ks, g_proto, g_proto_len) != DUOSPOOL_OK || mach_boot(&kt, g_proto, g_proto_len) != DUOSPOOL_OK || run_to(kt.m, RUN_SHORT / 4u, NULL, 0u, &r) != DUOSPOOL_OK ||
        !ck_hold_and_queue(ks.m, &at)) {
        FAIL("a boot, a run or an input push was refused");
    }
    if (duospool_snapshot(ks.m, host, host_bytes, data, need) != DUOSPOOL_OK || duospool_digest(ks.m, ds) != DUOSPOOL_OK || duospool_digest(kt.m, dt) != DUOSPOOL_OK) {
        FAIL("a capture or a digest was refused");
    }
    if (memcmp(ds, dt, sizeof ds) == 0) {
        FAIL("source and target are equal before the restore: the case shows nothing");
    }
    if (duospool_restore(kt.m, data, need, back, host_bytes, &res) != DUOSPOOL_OK || duospool_digest(kt.m, dt) != DUOSPOOL_OK) {
        FAIL("a restore or a digest was refused");
    }
    if (memcmp(ds, dt, sizeof ds) != 0 || res.machine_time != at || res.held_mask != 1u || res.pending_inputs != 1u ||
        (host_bytes != 0u && memcmp(host, back, host_bytes) != 0)) {
        FAIL("the restored digest, result or host bytes differ from the source");
    }
    ok = 1;
done:
    free(data);
    free(host);
    free(back);
    mach_free(&ks);
    mach_free(&kt);
    return ok;
}

static int t_checkpoint_round_trip_host_bytes(char *why, size_t cap)
{
    return ck_round_trip(0u, why, cap) && ck_round_trip(DUOSPOOL_SNAPSHOT_HOST_MAX, why, cap);
}

static int t_checkpoint_restore_argument_overlap(char *why, size_t cap)
{
    struct mach ks = mach_zero;
    struct mach kt = mach_zero;
    const size_t need = duospool_snapshot_size(CK_HOST);
    uint8_t *data = (uint8_t *)malloc(need);
    uint8_t *data_was = (uint8_t *)malloc(need);
    uint8_t *block = NULL;
    uint8_t host[CK_HOST] = {0};
    uint8_t back[CK_HOST];
    uint64_t shared[4]; /* host_out and result in one 8-byte aligned place */
    duospool_restore_result res;
    duospool_restore_result *inside;
    duospool_run_result r;
    uint8_t before[DUOSPOOL_DIGEST_BYTES];
    uint8_t after[DUOSPOOL_DIGEST_BYTES];
    uint64_t at = 0u;
    size_t msize = 0u;
    int ok = 0;

    if (data == NULL || data_was == NULL) {
        FAIL("out of memory");
    }
    if (mach_boot(&ks, g_proto, g_proto_len) != DUOSPOOL_OK || mach_boot(&kt, g_proto, g_proto_len) != DUOSPOOL_OK || !ck_hold_and_queue(ks.m, &at) ||
        run_to(kt.m, RUN_SHORT / 4u, NULL, 0u, &r) != DUOSPOOL_OK || duospool_snapshot(ks.m, host, CK_HOST, data, need) != DUOSPOOL_OK ||
        duospool_digest(kt.m, before) != DUOSPOOL_OK) {
        FAIL("a boot, a run, a capture or a digest was refused");
    }
    msize = duospool_machine_size();
    block = (uint8_t *)malloc(msize);
    if (block == NULL) {
        FAIL("out of memory");
    }
    memcpy(block, kt.mem, msize);
    memcpy(data_was, data, need);
    memset(back, (int)POISON, sizeof back);
    memset(&res, (int)POISON, sizeof res);
    memset(shared, (int)POISON, sizeof shared);

    if (!status_is(duospool_restore(NULL, data, need, back, CK_HOST, &res), "snapshot.argument") ||
        !status_is(duospool_restore(kt.m, NULL, need, back, CK_HOST, &res), "snapshot.argument") ||
        !status_is(duospool_restore(kt.m, data, need, back, CK_HOST, NULL), "snapshot.argument") ||
        !status_is(duospool_restore(kt.m, data, need, back, DUOSPOOL_SNAPSHOT_HOST_MAX + 1u, &res), "snapshot.argument") ||
        !status_is(duospool_restore(kt.m, data, need, NULL, CK_HOST, &res), "snapshot.argument")) {
        FAIL("a NULL pointer or a host count above the maximum was not refused as snapshot.argument");
    }
    /* an argument fault answers argument also when the result lies over another buffer: the wrapper judges the arguments before any overlap, and the core never sees the result of the host */
    inside = (duospool_restore_result *)(void *)(data + 32);
    if (!status_is(duospool_restore(NULL, data, need, back, CK_HOST, inside), "snapshot.argument") ||
        !status_is(duospool_restore(kt.m, NULL, need, back, CK_HOST, (duospool_restore_result *)(void *)(kt.mem + CK_INSIDE)), "snapshot.argument") ||
        !status_is(duospool_restore(kt.m, data, need, back, DUOSPOOL_SNAPSHOT_HOST_MAX + 1u, inside), "snapshot.argument") ||
        !status_is(duospool_restore(kt.m, data, need, NULL, CK_HOST, inside), "snapshot.argument")) {
        FAIL("an argument fault with the result over another buffer was not refused as snapshot.argument");
    }
    if (!status_is(duospool_restore(kt.m, kt.mem + CK_INSIDE, need, back, CK_HOST, &res), "snapshot.overlap") ||
        !status_is(duospool_restore(kt.m, data, need, kt.mem + CK_INSIDE, CK_HOST, &res), "snapshot.overlap") ||
        !status_is(duospool_restore(kt.m, data, need, back, CK_HOST, (duospool_restore_result *)(void *)(kt.mem + CK_INSIDE)), "snapshot.overlap")) {
        FAIL("a buffer or the result inside the machine block was not refused as snapshot.overlap");
    }
    if (!status_is(duospool_restore(kt.m, data, need, data + 100, CK_HOST, &res), "snapshot.overlap") ||
        !status_is(duospool_restore(kt.m, data, need, back, CK_HOST, (duospool_restore_result *)(void *)(data + 32)), "snapshot.overlap") ||
        !status_is(duospool_restore(kt.m, data, need, (uint8_t *)shared, CK_HOST, (duospool_restore_result *)(void *)&shared[1]), "snapshot.overlap")) {
        FAIL("overlapping data, host_out or result was not refused as snapshot.overlap");
    }
    if (!all_poison(back, sizeof back) || !all_poison(&res, sizeof res) || !all_poison(shared, sizeof shared) || memcmp(data, data_was, need) != 0 ||
        memcmp(block, kt.mem, msize) != 0 || duospool_digest(kt.m, after) != DUOSPOOL_OK || memcmp(before, after, sizeof before) != 0) {
        FAIL("a refused restore wrote a buffer, the result or the target");
    }
    /* the same checkpoint and buffers are accepted once nothing overlaps: the refusals above had no other reason */
    if (duospool_restore(kt.m, data, need, back, CK_HOST, &res) != DUOSPOOL_OK || res.machine_time != at) {
        FAIL("the unchanged checkpoint was not accepted afterwards");
    }
    ok = 1;
done:
    free(block);
    free(data);
    free(data_was);
    mach_free(&ks);
    mach_free(&kt);
    return ok;
}

/* a restore of length bytes of data with CK_HOST host bytes asked for as host_bytes is refused as name in the snapshot domain, and writes nothing into the result, host_out or the machine */
static int ck_refused(duospool_machine *m, const uint8_t *data, size_t length, uint32_t host_bytes, const char *name, char *why, size_t cap)
{
    uint8_t back[CK_HOST];
    duospool_restore_result res;
    uint8_t before[DUOSPOOL_DIGEST_BYTES];
    uint8_t after[DUOSPOOL_DIGEST_BYTES];
    uint32_t st;
    const char *got;

    memset(back, (int)POISON, sizeof back);
    memset(&res, (int)POISON, sizeof res);
    REQUIRE(duospool_digest(m, before) == DUOSPOOL_OK, "a digest was refused");
    st = duospool_restore(m, data, length, back, host_bytes, &res);
    got = duospool_refusal_name(st);
    if (!status_is(st, name) || DUOSPOOL_STATUS_DOMAIN(st) != DUOSPOOL_DOMAIN_SNAPSHOT) {
        snprintf(why, cap, "wanted %s, got %s", name, got != NULL ? got : "no refusal name");
        return 0;
    }
    REQUIRE(all_poison(&res, sizeof res) && all_poison(back, sizeof back), "a refused restore wrote the result or host_out");
    REQUIRE(duospool_digest(m, after) == DUOSPOOL_OK && memcmp(before, after, sizeof before) == 0, "a refused restore changed the target");
    return 1;
}

static int t_checkpoint_restore_damage(char *why, size_t cap)
{
    struct mach ks = mach_zero;
    struct mach kt = mach_zero;
    const size_t need = duospool_snapshot_size(CK_HOST);
    /* one bit flipped at a byte of the host block, of the stream, of the seal and of the magic (the layout: 24 head bytes, the host block, the stream, 32 bytes of SHA-256) */
    const struct { size_t at; const char *name; } flips[] = {
        {24u, "snapshot.damaged"}, {24u + CK_HOST + 1000u, "snapshot.damaged"}, {need - 1u, "snapshot.damaged"}, {0u, "snapshot.prefix"},
    };
    uint8_t *data = (uint8_t *)malloc(need);
    uint8_t *bad = (uint8_t *)calloc(need + 1u, 1u);
    uint8_t host[CK_HOST] = {0};
    uint8_t back[CK_HOST];
    duospool_restore_result res;
    duospool_run_result r;
    uint64_t at = 0u;
    size_t i;
    int ok = 0;

    if (data == NULL || bad == NULL) {
        FAIL("out of memory");
    }
    if (mach_boot(&ks, g_proto, g_proto_len) != DUOSPOOL_OK || mach_boot(&kt, g_proto, g_proto_len) != DUOSPOOL_OK || !ck_hold_and_queue(ks.m, &at) ||
        run_to(kt.m, RUN_SHORT / 4u, NULL, 0u, &r) != DUOSPOOL_OK || duospool_snapshot(ks.m, host, CK_HOST, data, need) != DUOSPOOL_OK) {
        FAIL("a boot, a run or a capture was refused");
    }
    for (i = 0u; i < sizeof flips / sizeof flips[0]; i++) {
        memcpy(bad, data, need);
        bad[flips[i].at] ^= 0x01u;
        if (!ck_refused(kt.m, bad, need, CK_HOST, flips[i].name, why, cap)) {
            goto done;
        }
    }
    memcpy(bad, data, need); /* bad holds one byte more than the checkpoint */
    if (!ck_refused(kt.m, bad, need - 1u, CK_HOST, "snapshot.truncated", why, cap) || !ck_refused(kt.m, bad, need + 1u, CK_HOST, "snapshot.trailing", why, cap) ||
        !ck_refused(kt.m, bad, need, CK_HOST - 1u, "snapshot.host_size", why, cap)) {
        goto done;
    }
    /* the undamaged checkpoint is accepted by the same target: the refusals had no other reason */
    if (duospool_restore(kt.m, data, need, back, CK_HOST, &res) != DUOSPOOL_OK || res.machine_time != at) {
        FAIL("the undamaged checkpoint was not accepted afterwards");
    }
    ok = 1;
done:
    free(data);
    free(bad);
    mach_free(&ks);
    mach_free(&kt);
    return ok;
}

static int t_checkpoint_restore_foreign(char *why, size_t cap)
{
    struct mach ks = mach_zero;
    struct mach kc = mach_zero; /* other content */
    struct mach kp = mach_zero; /* the other console */
    struct mach kt = mach_zero;
    const size_t need = duospool_snapshot_size(CK_HOST);
    uint8_t *data = (uint8_t *)malloc(need);
    uint8_t host[CK_HOST] = {0};
    uint8_t back[CK_HOST];
    duospool_restore_result res;
    uint64_t at = 0u;
    int ok = 0;

    REQUIRE(data != NULL, "out of memory");
    if (mach_boot(&ks, g_proto, g_proto_len) != DUOSPOOL_OK || mach_boot(&kc, g_tone, g_tone_len) != DUOSPOOL_OK ||
        mach_boot_with(&kp, g_proto, g_proto_len, "io_1000_d6_value", "0", 0u, 0u) != DUOSPOOL_OK || mach_boot(&kt, g_proto, g_proto_len) != DUOSPOOL_OK ||
        !ck_hold_and_queue(ks.m, &at) || duospool_snapshot(ks.m, host, CK_HOST, data, need) != DUOSPOOL_OK) {
        FAIL("a boot, a run or a capture was refused");
    }
    if (!ck_refused(kc.m, data, need, CK_HOST, "snapshot.content", why, cap) || !ck_refused(kp.m, data, need, CK_HOST, "snapshot.profile", why, cap)) {
        goto done;
    }
    if (duospool_restore(kt.m, data, need, back, CK_HOST, &res) != DUOSPOOL_OK || res.machine_time != at) {
        FAIL("the checkpoint was not accepted by a machine of the same content and console");
    }
    ok = 1;
done:
    free(data);
    mach_free(&ks);
    mach_free(&kc);
    mach_free(&kp);
    mach_free(&kt);
    return ok;
}

static int t_checkpoint_restore_other_seed(char *why, size_t cap)
{
    struct mach ks = mach_zero;
    struct mach kt = mach_zero; /* another seed */
    struct mach ku = mach_zero; /* the source's seed */
    const size_t need = duospool_snapshot_size(CK_HOST);
    uint8_t *data = (uint8_t *)malloc(need);
    uint8_t host[CK_HOST] = {0};
    uint8_t back[CK_HOST];
    duospool_restore_result res;
    uint64_t at = 0u;
    int ok = 0;

    REQUIRE(data != NULL, "out of memory");
    if (mach_boot_with(&ks, g_proto, g_proto_len, "powerup_policy", "seeded-prng-v2", 1u, 3u) != DUOSPOOL_OK ||
        mach_boot_with(&kt, g_proto, g_proto_len, "powerup_policy", "seeded-prng-v2", 1u, 4u) != DUOSPOOL_OK ||
        mach_boot_with(&ku, g_proto, g_proto_len, "powerup_policy", "seeded-prng-v2", 1u, 3u) != DUOSPOOL_OK ||
        !ck_hold_and_queue(ks.m, &at) || duospool_snapshot(ks.m, host, CK_HOST, data, need) != DUOSPOOL_OK) {
        FAIL("a seeded boot, a run or a capture was refused");
    }
    if (!ck_refused(kt.m, data, need, CK_HOST, "snapshot.boot_state", why, cap)) {
        goto done;
    }
    if (duospool_restore(ku.m, data, need, back, CK_HOST, &res) != DUOSPOOL_OK || res.machine_time != at) {
        FAIL("the checkpoint was not accepted by a machine booted with the same seed");
    }
    ok = 1;
done:
    free(data);
    mach_free(&ks);
    mach_free(&kt);
    mach_free(&ku);
    return ok;
}

static int t_checkpoint_restore_reports_queue(char *why, size_t cap)
{
    struct mach ks = mach_zero;
    struct mach kb = mach_zero; /* captured right after boot */
    struct mach kt = mach_zero;
    const size_t need = duospool_snapshot_size(0u);
    uint8_t *data = (uint8_t *)malloc(need);
    uint8_t *early = (uint8_t *)malloc(need);
    duospool_restore_result res;
    uint8_t db[DUOSPOOL_DIGEST_BYTES];
    uint8_t dt[DUOSPOOL_DIGEST_BYTES];
    uint64_t at = 0u;
    int ok = 0;

    if (data == NULL || early == NULL) {
        FAIL("out of memory");
    }
    if (mach_boot(&ks, g_proto, g_proto_len) != DUOSPOOL_OK || mach_boot(&kb, g_proto, g_proto_len) != DUOSPOOL_OK || mach_boot(&kt, g_proto, g_proto_len) != DUOSPOOL_OK ||
        !ck_hold_and_queue(ks.m, &at) || duospool_snapshot(ks.m, NULL, 0u, data, need) != DUOSPOOL_OK || duospool_snapshot(kb.m, NULL, 0u, early, need) != DUOSPOOL_OK) {
        FAIL("a boot, a run or a capture was refused");
    }
    memset(&res, (int)POISON, sizeof res);
    if (duospool_restore(kt.m, data, need, NULL, 0u, &res) != DUOSPOOL_OK || res.machine_time != at || res.held_mask != 1u || res.pending_inputs != 1u) {
        FAIL("a capture with a held button and a queued event did not report held_mask 1 and pending_inputs 1");
    }
    memset(&res, (int)POISON, sizeof res);
    if (duospool_restore(kt.m, early, need, NULL, 0u, &res) != DUOSPOOL_OK || res.machine_time != 0u || res.held_mask != 0u || res.pending_inputs != 0u) {
        FAIL("a capture right after boot did not restore with a zero time, mask and queue");
    }
    if (duospool_digest(kb.m, db) != DUOSPOOL_OK || duospool_digest(kt.m, dt) != DUOSPOOL_OK || memcmp(db, dt, sizeof db) != 0) {
        FAIL("the machine restored from the capture right after boot differs from a booted one");
    }
    ok = 1;
done:
    free(data);
    free(early);
    mach_free(&ks);
    mach_free(&kb);
    mach_free(&kt);
    return ok;
}

static int t_refusal_names_round_trip(char *why, size_t cap)
{
    static const uint32_t domain[4] = {DUOSPOOL_DOMAIN_LOAD, DUOSPOOL_DOMAIN_RUN, DUOSPOOL_DOMAIN_INPUT, DUOSPOOL_DOMAIN_SNAPSHOT};
    uint32_t d;
    uint32_t code;
    unsigned named[4] = {0u, 0u, 0u, 0u};

    for (d = 0u; d < 4u; d++) {
        REQUIRE(duospool_refusal_name(DUOSPOOL_STATUS_MAKE(domain[d], 0u)) == NULL, "a status with code 0 has a name");
        for (code = 1u; code <= 31u; code++) {
            const char *want = d == 0u ? ds_refusal_name(code) : (d == 1u ? ds_run_refusal_name(code) : (d == 2u ? ds_input_refusal_name(code) : ds_snapshot_refusal_name(code)));
            const char *got = duospool_refusal_name(DUOSPOOL_STATUS_MAKE(domain[d], code));

            if ((want == NULL) != (got == NULL) || (want != NULL && strcmp(want, got) != 0)) {
                snprintf(why, cap, "domain %lu code %lu: the public name differs from the core's", (unsigned long)domain[d], (unsigned long)code);
                return 0;
            }
            named[d] += got != NULL ? 1u : 0u;
        }
        REQUIRE(duospool_refusal_name(DUOSPOOL_STATUS_MAKE(domain[d], 32u)) == NULL && duospool_refusal_name(DUOSPOOL_STATUS_MAKE(domain[d], 0xffffu)) == NULL, "a code above the core's table has a name");
    }
    REQUIRE(named[0] == 22u && named[1] == 7u && named[2] == 6u && named[3] == 19u, "the number of refusal names of a domain changed: the manifest of this test needs a review");
    REQUIRE(duospool_refusal_name(DUOSPOOL_STATUS_MAKE(DUOSPOOL_DOMAIN_MODEL, 1u)) == NULL && duospool_refusal_name(DUOSPOOL_STATUS_MAKE(DUOSPOOL_DOMAIN_STIM, 1u)) == NULL &&
                duospool_refusal_name(DUOSPOOL_STATUS_MAKE(0u, 1u)) == NULL &&
                duospool_refusal_name(DUOSPOOL_STATUS_MAKE(7u, 1u)) == NULL && duospool_refusal_name(0xffffffffu) == NULL,
            "a reserved or unknown domain has a name");
    return 1;
}

/* ---- the table: the names are pinned in tests/api/CASES ---- */

struct tcase {
    const char *name;
    int (*fn)(char *why, size_t cap);
};

static const struct tcase cases[] = {
    {"abi_version_matches_macro", t_abi_version_matches_macro},
    {"machine_size_and_align", t_machine_size_and_align},
    {"boot_ds_proto_ok", t_boot_ds_proto_ok},
    {"boot_null_memory", t_boot_null_memory},
    {"boot_short", t_boot_short},
    {"boot_misaligned", t_boot_misaligned},
    {"boot_overlap_content", t_boot_overlap_content},
    {"boot_overlap_request", t_boot_overlap_request},
    {"boot_overlap_result", t_boot_overlap_result},
    {"boot_bad_struct_size", t_boot_bad_struct_size},
    {"boot_short_struct", t_boot_short_struct},
    {"boot_reserved_nonzero", t_boot_reserved_nonzero},
    {"boot_unknown_binding", t_boot_unknown_binding},
    {"boot_duplicate_binding", t_boot_duplicate_binding},
    {"run_psg_tone_sinks_twice_identical", t_run_psg_tone_sinks_twice_identical},
    {"run_sink_memory_reuse", t_run_sink_memory_reuse},
    {"run_sink_duplicate_kind", t_run_sink_duplicate_kind},
    {"run_sink_over_capacity", t_run_sink_over_capacity},
    {"run_null_machine", t_run_null_machine},
    {"run_null_request", t_run_null_request},
    {"run_chunk_equivalence", t_run_chunk_equivalence},
    {"peek_ram_bounds", t_peek_ram_bounds},
    {"peek_ram_reads_dsv1_block", t_peek_ram_reads_dsv1_block},
    {"run_pcm_first_index", t_run_pcm_first_index},
    {"run_video_sink_bounds", t_run_video_sink_bounds},
    {"run_video_sink_refusals", t_run_video_sink_refusals},
    {"digest_equals_core_digest", t_digest_equals_core_digest},
    {"input_push_late_and_state", t_input_push_late_and_state},
    {"refusal_names_round_trip", t_refusal_names_round_trip},
    {"no_write_on_refusal", t_no_write_on_refusal},
    {"checkpoint_size_bounds", t_checkpoint_size_bounds},
    {"checkpoint_capture_refusals", t_checkpoint_capture_refusals},
    {"checkpoint_round_trip_host_bytes", t_checkpoint_round_trip_host_bytes},
    {"checkpoint_restore_argument_overlap", t_checkpoint_restore_argument_overlap},
    {"checkpoint_restore_damage", t_checkpoint_restore_damage},
    {"checkpoint_restore_foreign", t_checkpoint_restore_foreign},
    {"checkpoint_restore_other_seed", t_checkpoint_restore_other_seed},
    {"checkpoint_restore_reports_queue", t_checkpoint_restore_reports_queue},
};

int main(int argc, char **argv)
{
    size_t i;
    unsigned fails = 0u;

    if (argc != 2) {
        fprintf(stderr, "usage: ds_api_test ROM_DIR\n");
        return 2;
    }
    if (!load_file(argv[1], "ds-proto.pce", &g_proto, &g_proto_len) || !load_file(argv[1], "psg-tone.pce", &g_tone, &g_tone_len)) {
        fprintf(stderr, "HARNESS_NO_FILE ds-proto.pce or psg-tone.pce is missing in the ROM directory (run the fixture build first)\n");
        return 2;
    }
    for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) {
        char why[160];
        int pass;

        why[0] = '\0';
        pass = cases[i].fn(why, sizeof why);
        if (pass) {
            printf("APITEST %s PASS\n", cases[i].name);
        } else {
            printf("APITEST %s FAIL %.150s\n", cases[i].name, why[0] != '\0' ? why : "no reason recorded");
            fails++;
        }
    }
    printf("APITEST_TOTAL %lu\n", (unsigned long)(sizeof cases / sizeof cases[0]));
    printf("APITEST E0 repeatability of the wrapper only, not the independent consumer, no accuracy claim\n");
    free(g_proto);
    free(g_tone);
    return fails == 0u ? 0 : 1;
}
