/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * target_loader.c - ds_fuzz_loader, the structure-aware fuzz target of the HuCard loader (plan 06-07; D-265, D-266, D-257). TEST CODE. It uses the PUBLIC header only (duospool_boot, duospool_run, duospool_digest,
 * duospool_refusal_name): the host owns the machine memory, so the poison checks below work, and the harness cannot widen the surface. Evidence tier E0: it can only crash or break an invariant.
 *
 * The input is a 12-byte header followed by the code (the tail). A short input reads its missing header bytes as 0, so every byte string is an input. The header chooses (a table index is taken modulo the table):
 *   byte 0   size class: an index into SIZE_TAB, the boundary lengths of fixtures/manifest/len_*.toml (0 1 54 55 56 57 63 64 65 119 120 121 127 128 129 8191 8192 8193 262144 393216 1048576, then 786432 appended), modulo 22
 *            so 18 is 256 KiB, 19 is 384 KiB, 20 is 1 MiB and 21 is 768 KiB, the accepted sizes in the table
 *   byte 1   bit 0 adds 512 bytes of copier prefix to the image; bits 1-2 the mapper: 0 "plain", 1 undeclared (NULL), 2 "sf2" (unsupported), 3 "" (unsupported);
 *            bit 3 passes a NULL content pointer with the real length; bit 4 gives the machine block one byte too few; bit 5 gives a block misaligned by one byte; bits 6-7 are ignored
 *   byte 2   byte order declaration: 0 undeclared, 1 pce, 2 tg16, anything else is that number
 *   byte 3   header declaration: 0 undeclared, 1 none, 2 copier_512, anything else is that number
 *   byte 4   bits 0-2 the power-up policy bound: ZERO "zero", v1 to v4 "seeded-prng-v1" to "-v4", "bogus", "zero", "" (index 0 to 7); bit 7 says that a seed is given
 *   byte 5   bits 0-2 the profile id: 0 to 5 "pce-hucard-2btn", 6 "pce-hucard-9btn" (unknown), 7 "" (empty); bit 3 asks for revision 2 instead of 1
 *   byte 6   the bindings: bit 0 io_1000_d6_value 1 (else 0), bit 1 io_1000_d7_value 1, bit 2 lines_per_frame 263 (else 262), bit 3 psg_tick_divisor 3 (else 6), bit 4 content_byte_order tg16 (else pce), bit 5
 *            content_copier_header declared-512 (else refuse); bits 6-7: 1 drops the powerup_policy binding, 2 makes the lines_per_frame value 300 characters long, 3 makes it empty
 *   byte 7   bit 0 binds the first field a second time; bit 1 binds a name that is no field
 *   bytes 8-11  the power-up seed, a little-endian number used in both halves of the 64-bit seed
 * The tail is the code: its last two bytes are placed at image offset 0x1FFE, the reset vector of the HuCard (bank 0 is mapped at logical $E000, so offset 0x1000 is $F000 and the vector $FFFE), and the bytes before
 * them at image offset 0x1000, so a tail that ends with 00 F0 runs from $F000. The rest of the image is the byte 0xEA (NOP) and the copier prefix, when asked for, is 512 bytes of 0xC5.
 * Invariants on every exec: a refusal has a name in the LOAD domain, a field index that is DUOSPOOL_NO_FIELD or small, a NULL machine and leaves the whole host memory byte-identical against a 0xA5 poison;
 * an accepted boot has the status 0, the block as its machine and no field; the same image booted into a 0xA5 block and into a 0x5A block gives the same digest, runs to 20,000 master clocks with no refusal
 * and gives the same digest, the same machine time and the same sinks (so the machine state never depends on what the host memory held before).
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duospool/duospool.h"
#include "fuzz.h"

#define HDR_BYTES 12u
#define SIZE_CLASSES 22u
#define CODE_OFFSET 0x1000u
#define VECTOR_OFFSET 0x1FFEu
#define COPIER_BYTES 512u
#define NOP_BYTE 0xEAu
#define COPIER_BYTE 0xC5u
#define POISON_A 0xA5
#define POISON_B 0x5A
#define RUN_MCLK UINT64_C(20000)
#define PSG_CAP 64u
#define PCM_CAP 128u
#define OVERLONG_BYTES 300u
#define FIELD_INDEX_SANE 64u /* the public header names no field count: a field index at or above this is garbage, whatever the profile grows to */
#define MAX_BINDINGS 9u

static const size_t size_tab[SIZE_CLASSES] = {
    0u, 1u, 54u, 55u, 56u, 57u, 63u, 64u, 65u, 119u, 120u, 121u, 127u, 128u, 129u, 8191u, 8192u, 8193u, 262144u, 393216u, 1048576u, 786432u,
};

static const char *const policy_tab[8] = {"zero", "seeded-prng-v1", "seeded-prng-v2", "seeded-prng-v3", "seeded-prng-v4", "bogus", "zero", ""};
static const char *const profile_tab[8] = {"pce-hucard-2btn", "pce-hucard-2btn", "pce-hucard-2btn", "pce-hucard-2btn", "pce-hucard-2btn", "pce-hucard-2btn", "pce-hucard-9btn", ""};
static const char *const mapper_tab[4] = {"plain", NULL, "sf2", ""};

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* copy n bytes of src to dst + off, but only as far as the image (len bytes) reaches */
static void place(uint8_t *dst, size_t len, size_t off, const uint8_t *src, size_t n)
{
    if (off >= len) {
        return;
    }
    if (n > len - off) {
        n = len - off;
    }
    if (n != 0u) {
        memcpy(dst + off, src, n);
    }
}

static int all_bytes(const uint8_t *p, size_t n, uint8_t v)
{
    size_t i;

    for (i = 0u; i < n; i++) {
        if (p[i] != v) {
            return 0;
        }
    }
    return 1;
}

/* the memory of one machine: an allocation of the size and alignment the library asks, with room for the one-byte skews, filled with a poison byte */
struct block {
    uint8_t *raw;
    size_t raw_len;
    uint8_t *mem;
    size_t mem_size;
};

static int block_new(struct block *b, uint8_t poison, int skew_short, int skew_align)
{
    const size_t align = duospool_machine_align();
    const size_t size = duospool_machine_size();

    b->raw_len = ((size + 2u * align + align - 1u) / align) * align;
    b->raw = (uint8_t *)aligned_alloc(align, b->raw_len);
    if (b->raw == NULL) {
        return 0;
    }
    memset(b->raw, poison, b->raw_len);
    b->mem = skew_align != 0 ? b->raw + 1u : b->raw;
    b->mem_size = skew_short != 0 ? size - 1u : size;
    return 1;
}

/* one run's sinks and results, so that two runs can be compared */
struct run_out {
    uint8_t *psg;
    uint8_t *pcm;
    duospool_sink sink[2];
    duospool_run_result res;
    uint8_t digest[DUOSPOOL_DIGEST_BYTES];
};

static int run_new(struct run_out *r)
{
    memset(r, 0, sizeof *r);
    r->psg = (uint8_t *)malloc((size_t)PSG_CAP * DUOSPOOL_PSG_RECORD_BYTES);
    r->pcm = (uint8_t *)malloc((size_t)PCM_CAP * DUOSPOOL_PCM_FRAME_BYTES);
    if (r->psg == NULL || r->pcm == NULL) {
        free(r->psg);
        free(r->pcm);
        r->psg = NULL;
        r->pcm = NULL;
        return 0;
    }
    memset(r->psg, POISON_A, (size_t)PSG_CAP * DUOSPOOL_PSG_RECORD_BYTES);
    memset(r->pcm, POISON_A, (size_t)PCM_CAP * DUOSPOOL_PCM_FRAME_BYTES);
    r->sink[0].struct_size = (uint32_t)sizeof r->sink[0];
    r->sink[0].kind = DUOSPOOL_SINK_PSG;
    r->sink[0].capacity = PSG_CAP;
    r->sink[0].data = r->psg;
    r->sink[1].struct_size = (uint32_t)sizeof r->sink[1];
    r->sink[1].kind = DUOSPOOL_SINK_PCM;
    r->sink[1].capacity = PCM_CAP;
    r->sink[1].data = r->pcm;
    return 1;
}

static void run_free(struct run_out *r)
{
    free(r->psg);
    free(r->pcm);
    r->psg = NULL;
    r->pcm = NULL;
}

/* run to the bound and take the digest; returns an invariant text or NULL */
static const char *run_once(duospool_machine *m, struct run_out *r)
{
    duospool_run_request rq;
    uint32_t st;

    memset(&rq, 0, sizeof rq);
    rq.struct_size = (uint32_t)sizeof rq;
    rq.until_mclk = RUN_MCLK;
    rq.sink_count = 2u;
    rq.sinks = r->sink;
    st = duospool_run(m, &rq, &r->res);
    if (st != DUOSPOOL_OK) {
        return "a bounded run of an accepted machine was refused";
    }
    if (r->res.reason != DUOSPOOL_RUN_UNTIL || r->res.machine_time < RUN_MCLK || r->res.overshoot != r->res.machine_time - RUN_MCLK) {
        return "a bounded run ended with an inconsistent reason, machine time or overshoot";
    }
    if (r->sink[0].count > PSG_CAP || r->sink[1].count > PCM_CAP || r->sink[0].seq != (uint64_t)r->sink[0].count + r->sink[0].lost || r->sink[1].seq != (uint64_t)r->sink[1].count + r->sink[1].lost) {
        return "a sink counter is inconsistent (count, lost and seq)";
    }
    if (duospool_digest(m, r->digest) != DUOSPOOL_OK) {
        return "the digest of an accepted machine was refused";
    }
    return NULL;
}

static int same_run(const struct run_out *a, const struct run_out *b)
{
    if (a->res.machine_time != b->res.machine_time || a->res.steps != b->res.steps || a->res.overshoot != b->res.overshoot || memcmp(a->digest, b->digest, sizeof a->digest) != 0) {
        return 0;
    }
    if (a->sink[0].count != b->sink[0].count || a->sink[0].lost != b->sink[0].lost || a->sink[1].count != b->sink[1].count || a->sink[1].lost != b->sink[1].lost || a->sink[1].first != b->sink[1].first) {
        return 0;
    }
    return memcmp(a->psg, b->psg, (size_t)a->sink[0].count * DUOSPOOL_PSG_RECORD_BYTES) == 0 && memcmp(a->pcm, b->pcm, (size_t)a->sink[1].count * DUOSPOOL_PCM_FRAME_BYTES) == 0;
}

int ds_fuzz_loader(const uint8_t *d, size_t n)
{
    static const uint8_t zero_byte = 0u;
    static char overlong[OVERLONG_BYTES + 1u];
    uint8_t h[HDR_BYTES];
    const uint8_t *tail;
    size_t tail_len;
    size_t body_len;
    size_t image_len;
    uint8_t *image = NULL;
    duospool_binding bind[MAX_BINDINGS];
    uint32_t nbind = 0u;
    duospool_boot_request rq;
    duospool_boot_result res;
    duospool_boot_result res_b;
    struct block ba;
    struct block bb;
    struct run_out ra;
    struct run_out rb;
    const char *why = NULL;
    uint32_t damage;
    uint32_t st;
    uint32_t st_b;
    uint32_t seed32;
    int rc = 0;

    if (d == NULL) {
        d = &zero_byte;
    }
    if (n > DS_FUZZ_INPUT_CAP) {
        n = DS_FUZZ_INPUT_CAP;
    }
    memset(&ba, 0, sizeof ba);
    memset(&bb, 0, sizeof bb);
    memset(&ra, 0, sizeof ra);
    memset(&rb, 0, sizeof rb);
    memset(h, 0, sizeof h);
    memcpy(h, d, n < HDR_BYTES ? n : (size_t)HDR_BYTES);
    tail = d + (n > HDR_BYTES ? HDR_BYTES : n);
    tail_len = n > HDR_BYTES ? n - HDR_BYTES : 0u;
    memset(overlong, '9', OVERLONG_BYTES);
    overlong[OVERLONG_BYTES] = '\0';
    ds_fuzz_last.outcome = DS_FUZZ_OUT_NONE;
    ds_fuzz_last.boot = "none";
    ds_fuzz_last.parse = "none";
    ds_fuzz_last.push = "none";

    /* the image: NOP everywhere, the copier prefix, the code at 0x1000 and its last two bytes on the reset vector */
    body_len = size_tab[h[0] % SIZE_CLASSES];
    image_len = body_len + ((h[1] & 1u) != 0u ? (size_t)COPIER_BYTES : 0u);
    image = (uint8_t *)malloc(image_len != 0u ? image_len : 1u);
    if (image == NULL) {
        return ds_fuzz_fail("loader", "the harness could not allocate the image");
    }
    memset(image, NOP_BYTE, image_len);
    if ((h[1] & 1u) != 0u) {
        memset(image, COPIER_BYTE, COPIER_BYTES);
    }
    if (tail_len >= 2u) {
        place(image, image_len, CODE_OFFSET, tail, tail_len - 2u < (size_t)VECTOR_OFFSET - CODE_OFFSET ? tail_len - 2u : (size_t)VECTOR_OFFSET - CODE_OFFSET);
        place(image, image_len, VECTOR_OFFSET, tail + tail_len - 2u, 2u);
    } else {
        place(image, image_len, CODE_OFFSET, tail, tail_len);
    }

    /* the request */
    seed32 = le32(h + 8);
    bind[0].name = "io_1000_d6_value";
    bind[0].value = (h[6] & 1u) != 0u ? "1" : "0";
    bind[1].name = "io_1000_d7_value";
    bind[1].value = (h[6] & 2u) != 0u ? "1" : "0";
    bind[2].name = "lines_per_frame";
    bind[2].value = (h[6] & 4u) != 0u ? "263" : "262";
    bind[3].name = "psg_tick_divisor";
    bind[3].value = (h[6] & 8u) != 0u ? "3" : "6";
    bind[4].name = "content_byte_order";
    bind[4].value = (h[6] & 16u) != 0u ? "tg16" : "pce";
    bind[5].name = "content_copier_header";
    bind[5].value = (h[6] & 32u) != 0u ? "declared-512" : "refuse";
    bind[6].name = "powerup_policy";
    bind[6].value = policy_tab[h[4] & 7u];
    nbind = 7u;
    damage = (uint32_t)(h[6] >> 6);
    if (damage == 1u) {
        nbind = 6u;
    } else if (damage == 2u) {
        bind[2].value = overlong;
    } else if (damage == 3u) {
        bind[2].value = "";
    }
    if ((h[7] & 1u) != 0u) {
        bind[nbind] = bind[0];
        nbind++;
    }
    if ((h[7] & 2u) != 0u) {
        bind[nbind].name = "no_such_field";
        bind[nbind].value = "x";
        nbind++;
    }
    memset(&rq, 0, sizeof rq);
    rq.struct_size = (uint32_t)sizeof rq;
    rq.profile_id = profile_tab[h[5] & 7u];
    rq.profile_rev = (h[5] & 8u) != 0u ? 2u : 1u;
    rq.binding_count = nbind;
    rq.bindings = bind;
    rq.mapper = mapper_tab[(h[1] >> 1) & 3u];
    rq.byte_order = h[2];
    rq.header = h[3];
    rq.content = (h[1] & 8u) != 0u ? NULL : image;
    rq.length = image_len;
    rq.powerup_seed = (uint64_t)seed32 | ((uint64_t)seed32 << 32);
    rq.has_seed = (h[4] & 0x80u) != 0u ? 1u : 0u;

    if (!block_new(&ba, POISON_A, (h[1] & 16u) != 0u, (h[1] & 32u) != 0u)) {
        free(image);
        return ds_fuzz_fail("loader", "the harness could not allocate the machine memory");
    }
    memset(&res, POISON_A, sizeof res);
    st = duospool_boot(ba.mem, ba.mem_size, &rq, &res);

    if (st != DUOSPOOL_OK) {
        /* a refusal: named, in the LOAD domain, a sane field index, no machine, and the host memory untouched */
        ds_fuzz_last.outcome = DS_FUZZ_OUT_REFUSAL;
        ds_fuzz_last.boot = duospool_refusal_name(st);
        if (ds_fuzz_last.boot == NULL || DUOSPOOL_STATUS_DOMAIN(st) != DUOSPOOL_DOMAIN_LOAD) {
            ds_fuzz_last.boot = "none";
            why = "a boot refusal has no name in the LOAD domain";
        } else if (res.status != st || res.machine != NULL) {
            why = "the boot result disagrees with the returned status or holds a machine after a refusal";
        } else if (res.field_index != DUOSPOOL_NO_FIELD && res.field_index >= FIELD_INDEX_SANE) {
            why = "a boot refusal names a field index that is neither the none value nor small";
        } else if (!all_bytes(ba.raw, ba.raw_len, (uint8_t)POISON_A)) {
            why = "a refused boot wrote into the host memory";
        }
        if (why != NULL) {
            rc = ds_fuzz_fail("loader", why);
        }
        goto done;
    }

    /* an accepted boot: the answer is complete, and the machine is the block */
    ds_fuzz_last.outcome = DS_FUZZ_OUT_ACCEPTED;
    ds_fuzz_last.boot = "ok";
    if (res.status != DUOSPOOL_OK || res.field_index != DUOSPOOL_NO_FIELD || res.machine == NULL || (const void *)res.machine != (const void *)ba.mem) {
        rc = ds_fuzz_fail("loader", "an accepted boot has a result that is not ok, no field and the block as its machine");
        goto done;
    }
    ds_fuzz_plant_check(d, n, 1, image_len);

    if (!block_new(&bb, POISON_B, 0, 0)) {
        rc = ds_fuzz_fail("loader", "the harness could not allocate the second machine memory");
        goto done;
    }
    memset(&res_b, POISON_B, sizeof res_b);
    st_b = duospool_boot(bb.mem, bb.mem_size, &rq, &res_b);
    if (st_b != DUOSPOOL_OK || res_b.machine == NULL) {
        rc = ds_fuzz_fail("loader", "the same request booted into a 0x5A block was refused after it was accepted into a 0xA5 block");
        goto done;
    }
    if (!run_new(&ra)) {
        rc = ds_fuzz_fail("loader", "the harness could not allocate the sinks");
        goto done;
    }
    if (!run_new(&rb)) {
        rc = ds_fuzz_fail("loader", "the harness could not allocate the second sinks");
        goto done;
    }
    if (duospool_digest(res.machine, ra.digest) != DUOSPOOL_OK || duospool_digest(res_b.machine, rb.digest) != DUOSPOOL_OK || memcmp(ra.digest, rb.digest, sizeof ra.digest) != 0) {
        rc = ds_fuzz_fail("loader", "the digest of a fresh machine depends on the memory it was booted into");
        goto done;
    }
    why = run_once(res.machine, &ra);
    if (why == NULL) {
        why = run_once(res_b.machine, &rb);
    }
    if (why != NULL) {
        rc = ds_fuzz_fail("loader", why);
        goto done;
    }
    if (!same_run(&ra, &rb)) {
        rc = ds_fuzz_fail("loader", "two runs of one request in different host memory differ in digest, time or sinks");
    }

done:
    run_free(&rb);
    run_free(&ra);
    free(bb.raw);
    free(ba.raw);
    free(image);
    return rc;
}
