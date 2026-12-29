/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * checkpoint_fuzz.c - the seeded, fixed-iteration mutation run over the provider restore that the gate runs under ASan and UBSan
 * (REFU-03). Every iteration builds a patch list that changes at least one byte of the seed state and hands it to ds_fuzz_checkpoint.
 * The same seed gives the same inputs. About one input in sixteen keeps the stored seal.
 * usage: ds_checkpoint_fuzz [--iterations N] [--no-reseal] [--plant drift]
 * --no-reseal keeps the stored seal on every input, so nothing may be accepted: the run must end as vacuous. --plant drift is a bug
 * of the harness that the refusal invariant must catch.
 * exit : 0 pass | 1 a broken invariant or a vacuous run | 2 harness error, or an input accepted without resealing
 */
#include "fuzz.h"
#include "target_checkpoint.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CK_DEFAULT_ITERATIONS 256u
#define CK_INPUT_ROOM 512u /* 1 + 4 operations of at most 4 + 64 bytes */

static uint64_t rng = UINT64_C(0x9E3779B97F4A7C15);

static uint64_t next(void)
{
    rng ^= rng << 13u;
    rng ^= rng >> 7u;
    rng ^= rng << 17u;
    return rng;
}

static size_t below(size_t n)
{
    return (size_t)(next() % n);
}

/* half of the bytes are boundary values, which reach the range checks more often than random ones */
static uint8_t value(void)
{
    static const uint8_t boundary[] = {0x00u, 0x01u, 0x02u, 0x03u, 0x04u, 0x7Fu, 0x80u, 0xFEu, 0xFFu};

    return below(2u) != 0u ? (uint8_t)next() : boundary[below(sizeof boundary)];
}

/* one patch list, mostly of one operation so that some are accepted, at times of up to 4; every area equally likely */
static size_t generate(uint8_t *d)
{
    const size_t areas = ds_fuzz_checkpoint_areas();
    const size_t ops = below(4u) != 0u ? 1u : 2u + below(3u);
    size_t n = 1u;
    size_t op;
    size_t i;

    d[0] = below(16u) == 0u ? 1u : 0u;
    for (op = 0u; op < ops; op++) {
        size_t area = below(areas);
        size_t count = 1u + below(4u);
        const uint64_t offset = next();

        if (area == DS_FUZZ_CHECKPOINT_AREA_LENGTH) {
            count = below(2u) != 0u ? 0u : 1u + below(64u); /* a truncation or an extension */
        } else if (below(8u) == 0u) {
            count = 1u + below(32u);
        }
        if (area == DS_FUZZ_CHECKPOINT_AREA_CORE || area == DS_FUZZ_CHECKPOINT_AREA_LENGTH) {
            area += areas * below(2u); /* the second half of the core stream is above 16 bits */
        }
        d[n++] = (uint8_t)area;
        d[n++] = (uint8_t)offset;
        d[n++] = (uint8_t)(offset >> 8u);
        d[n++] = (uint8_t)count;
        for (i = 0u; i < count; i++) {
            d[n++] = value();
        }
    }
    return n;
}

int main(int argc, char **argv)
{
    uint8_t d[CK_INPUT_ROOM];
    unsigned long iterations = CK_DEFAULT_ITERATIONS;
    unsigned long i;
    int reseal = 1;
    int a;

    for (a = 1; a < argc; a++) {
        if (strcmp(argv[a], "--no-reseal") == 0) {
            reseal = 0;
            ds_fuzz_checkpoint_set_reseal(0);
        } else if (strcmp(argv[a], "--plant") == 0 && a + 1 < argc && strcmp(argv[a + 1], "drift") == 0) {
            ds_fuzz_checkpoint_plant_drift();
            a++;
        } else if (strcmp(argv[a], "--iterations") == 0 && a + 1 < argc) {
            iterations = strtoul(argv[++a], NULL, 10);
        } else {
            fprintf(stderr, "HARNESS_ERROR checkpoint_fuzz: bad argument: %s\n", argv[a]);
            return 2;
        }
    }
    if (ds_fuzz_checkpoint_start() != 0) {
        return 2;
    }
    for (i = 0u; i < iterations; i++) {
        size_t n;

        do {
            n = generate(d);
        } while (!ds_fuzz_checkpoint_changes(d, n));
        if (ds_fuzz_checkpoint(d, n) != 0) {
            printf("CHECKPOINT_FUZZ_FAIL iteration=%lu\n", i);
            return 1;
        }
    }
    printf("CHECKPOINT_FUZZ iterations=%lu accepted=%lu refused=%lu unchanged=%lu\n", iterations, ds_fuzz_checkpoint_counts.accepted,
           ds_fuzz_checkpoint_counts.refused, ds_fuzz_checkpoint_counts.unchanged);
    if (!reseal) {
        if (ds_fuzz_checkpoint_counts.accepted != 0u) {
            printf("CHECKPOINT_FUZZ_UNSEALED_ACCEPT accepted=%lu\n", ds_fuzz_checkpoint_counts.accepted);
            return 2;
        }
        printf("CHECKPOINT_FUZZ_VACUOUS accepted=0\n");
        return 1;
    }
    if (ds_fuzz_checkpoint_counts.accepted == 0u || ds_fuzz_checkpoint_counts.refused == 0u || ds_fuzz_checkpoint_counts.unchanged != 0u) {
        printf("CHECKPOINT_FUZZ_VACUOUS accepted=%lu refused=%lu unchanged=%lu\n", ds_fuzz_checkpoint_counts.accepted,
               ds_fuzz_checkpoint_counts.refused, ds_fuzz_checkpoint_counts.unchanged);
        return 1;
    }
    return 0;
}
