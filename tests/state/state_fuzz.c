/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * state_fuzz.c - the seeded, fixed-iteration mutation run over a valid state that the gate runs under ASan and UBSan (SLOT-04).
 * Every iteration mutates a copy of the baseline and hands it to ds_fuzz_state. The same seed gives the same inputs.
 * usage: state_fuzz [--rom FILE] [--iterations N] [--no-reseal]
 * exit : 0 pass | 1 a broken invariant or a vacuous run | 2 harness error
 */
#include "ds_state.h"
#include "fuzz.h"
#include "target_state.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

/* an offset before the hash, with the header, the carry and the core equally likely */
static size_t offset(size_t size)
{
    size_t area = below(3u);

    if (area == 0u) {
        return below(DS_STATE_OFF_CARRY);
    }
    if (area == 1u) {
        return DS_STATE_OFF_CARRY + below(DS_STATE_CARRY_BYTES);
    }
    return DS_STATE_OFF_CORE + below(size - DS_STATE_HASH_BYTES - DS_STATE_OFF_CORE);
}

/* apply one operator to buf, a copy of the size-byte baseline, and return the new length */
static size_t mutate(uint8_t *buf, const uint8_t *baseline, size_t size)
{
    static const uint64_t boundary[] = {0u, 1u, UINT64_C(1) << 31, UINT64_C(1) << 62, UINT64_C(1) << 63, UINT64_MAX};
    const size_t body = size - DS_STATE_HASH_BYTES;
    size_t len = size;
    size_t count;
    size_t at;
    size_t i;

    switch (below(4u)) {
        case 0: /* bit flips */
            count = 1u + below(8u);
            for (i = 0u; i < count; i++) {
                at = offset(size);
                buf[at] ^= (uint8_t)(1u << below(8u));
            }
            break;
        case 1: /* a run of XORs with non-zero bytes */
            at = offset(size);
            count = 1u + below(64u);
            for (i = 0u; i < count && at + i < body; i++) {
                buf[at + i] ^= (uint8_t)(1u + below(255u));
            }
            break;
        case 2: { /* a boundary u32 or u64 */
            uint64_t value = boundary[below(sizeof boundary / sizeof boundary[0])];

            at = offset(size);
            count = below(2u) != 0u ? 8u : 4u;
            for (i = 0u; i < count && at + i < body; i++) {
                buf[at + i] = (uint8_t)(value >> (8u * i));
            }
            break;
        }
        default: /* truncation or a one-byte extension */
            if (below(4u) == 0u) {
                buf[size] = (uint8_t)next();
                len = size + 1u;
            } else {
                len = below(2u) != 0u ? below(size) : below(DS_STATE_OFF_CARRY);
            }
            break;
    }
    /* most snapshot bytes are zero, so an operator can change nothing */
    if (len == size && memcmp(buf, baseline, size) == 0) {
        at = offset(size);
        buf[at] ^= (uint8_t)(1u + below(255u));
    }
    return len;
}

int main(int argc, char **argv)
{
    const uint8_t *baseline;
    uint8_t *buf;
    size_t size = 0u;
    unsigned long iterations = 512u;
    unsigned long i;
    int a;

    for (a = 1; a < argc; a++) {
        if (strcmp(argv[a], "--no-reseal") == 0) {
            ds_fuzz_state_set_reseal(0);
        } else if (strcmp(argv[a], "--rom") == 0 && a + 1 < argc && ds_fuzz_state_use_rom(argv[a + 1]) == 0) {
            a++;
        } else if (strcmp(argv[a], "--iterations") == 0 && a + 1 < argc) {
            iterations = strtoul(argv[++a], NULL, 10);
        } else {
            fprintf(stderr, "HARNESS_ERROR state_fuzz: bad argument or ROM: %s\n", argv[a]);
            return 2;
        }
    }
    baseline = ds_fuzz_state_seed(&size);
    buf = baseline != NULL ? malloc(size + 1u) : NULL;
    if (buf == NULL) {
        fprintf(stderr, "HARNESS_ERROR state_fuzz: no baseline state\n");
        return 2;
    }
    for (i = 0u; i < iterations; i++) {
        size_t len;

        memcpy(buf, baseline, size);
        len = mutate(buf, baseline, size);
        if (ds_fuzz_state(buf, len) != 0) {
            printf("STATE_FUZZ_FAIL iteration=%lu\n", i);
            free(buf);
            return 1;
        }
    }
    free(buf);
    printf("STATE_FUZZ iterations=%lu accepted=%lu refused=%lu unsealed=%lu identical=%lu\n", iterations,
           ds_fuzz_state_counts.accepted, ds_fuzz_state_counts.refused, ds_fuzz_state_counts.unsealed,
           ds_fuzz_state_counts.identical);
    if (ds_fuzz_state_counts.accepted == 0u) {
        printf("STATE_FUZZ_VACUOUS accepted=0\n");
        return 1;
    }
    if (ds_fuzz_state_counts.refused == 0u || ds_fuzz_state_counts.unsealed == 0u || ds_fuzz_state_counts.identical != 0u) {
        printf("STATE_FUZZ_VACUOUS refused=%lu unsealed=%lu identical=%lu\n", ds_fuzz_state_counts.refused,
               ds_fuzz_state_counts.unsealed, ds_fuzz_state_counts.identical);
        return 1;
    }
    return 0;
}
