/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * state_fuzz.c - the seeded, fixed-iteration mutation run over a valid state that the gate runs under ASan and UBSan (SLOT-04).
 * Every iteration mutates a copy of the baseline and hands it to ds_fuzz_state. The same seed gives the same inputs.
 * usage: state_fuzz [--rom FILE] [--iterations N] [--no-reseal]
 * exit : 0 pass | 1 a broken invariant or a vacuous run | 2 harness error
 */
#include "ds_serial.h"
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

/*
 * The core bytes the validator judges. RAM, VRAM and SATB take any value and an input slot is only compared with zero; together
 * they are about 98% of the snapshot, so a uniform offset would almost never reach a field check.
 */
static struct {
    size_t at;
    size_t len;
} judged[DS_REGION_COUNT];
static size_t judged_count;
static unsigned long core_picks;
static unsigned long core_judged_picks;

/* fill judged[] from the region table; 0 when the walk does not end at the hash */
static int find_judged(size_t size)
{
    uint32_t prefix = 0u;
    size_t at;
    uint32_t i;

    (void)ds_stream_prefix(&prefix);
    at = (size_t)DS_STATE_OFF_CORE + prefix + 4u; /* the prefix and the serial version */
    for (i = 0u; i < DS_REGION_COUNT; i++) {
        const char *tag = NULL;
        uint32_t len = 0u;

        if (ds_region_frame(i, &tag, &len) == 0u) {
            return 0;
        }
        at += 8u; /* the tag and the length */
        if (strcmp(tag, "SCHD") == 0) { /* after the slots: the count, the reserved word and the held levels */
            judged[judged_count].at = at + len - 16u;
            judged[judged_count++].len = 16u;
        } else if (strcmp(tag, "RAM8") != 0 && strcmp(tag, "VRAM") != 0 && strcmp(tag, "SATB") != 0) {
            judged[judged_count].at = at;
            judged[judged_count++].len = len;
        }
        at += len;
    }
    return at + DS_STATE_HASH_BYTES == size;
}

static int is_judged(size_t at)
{
    size_t i;

    for (i = 0u; i < judged_count; i++) {
        if (at >= judged[i].at && at - judged[i].at < judged[i].len) {
            return 1;
        }
    }
    return 0;
}

static int changes_judged(const uint8_t *buf, const uint8_t *baseline)
{
    size_t i;

    for (i = 0u; i < judged_count; i++) {
        if (memcmp(buf + judged[i].at, baseline + judged[i].at, judged[i].len) != 0) {
            return 1;
        }
    }
    return 0;
}

/*
 * An offset before the hash, with the header, the carry and the core equally likely. Three core offsets in four pick a judged
 * region first, each equally, so a short region such as CPU0 is not lost beside the palette; the fourth is uniform over the core.
 */
static size_t offset(size_t size)
{
    size_t area = below(3u);

    if (area == 0u) {
        return below(DS_STATE_OFF_CARRY);
    }
    if (area == 1u) {
        return DS_STATE_OFF_CARRY + below(DS_STATE_CARRY_BYTES);
    }
    size_t at;

    if (below(4u) != 0u) {
        size_t i = below(judged_count);

        at = judged[i].at + below(judged[i].len);
    } else {
        at = DS_STATE_OFF_CORE + below(size - DS_STATE_HASH_BYTES - DS_STATE_OFF_CORE);
    }
    core_picks++;
    core_judged_picks += is_judged(at) ? 1u : 0u;
    return at;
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
    unsigned long judged_accepted = 0u;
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
    if (buf == NULL || !find_judged(size)) {
        fprintf(stderr, "HARNESS_ERROR state_fuzz: no baseline state or no region walk\n");
        free(buf);
        return 2;
    }
    for (i = 0u; i < iterations; i++) {
        unsigned long accepted = ds_fuzz_state_counts.accepted;
        size_t len;

        memcpy(buf, baseline, size);
        len = mutate(buf, baseline, size);
        if (ds_fuzz_state(buf, len) != 0) {
            printf("STATE_FUZZ_FAIL iteration=%lu\n", i);
            free(buf);
            return 1;
        }
        if (ds_fuzz_state_counts.accepted != accepted && len == size && changes_judged(buf, baseline)) {
            judged_accepted++;
        }
    }
    free(buf);
    printf("STATE_FUZZ iterations=%lu accepted=%lu refused=%lu unsealed=%lu identical=%lu judged_offsets=%lu/%lu "
           "judged_accepted=%lu\n",
           iterations, ds_fuzz_state_counts.accepted, ds_fuzz_state_counts.refused, ds_fuzz_state_counts.unsealed,
           ds_fuzz_state_counts.identical, core_judged_picks, core_picks, judged_accepted);
    if (ds_fuzz_state_counts.accepted == 0u) {
        printf("STATE_FUZZ_VACUOUS accepted=0\n");
        return 1;
    }
    if (ds_fuzz_state_counts.refused == 0u || ds_fuzz_state_counts.unsealed == 0u || ds_fuzz_state_counts.identical != 0u) {
        printf("STATE_FUZZ_VACUOUS refused=%lu unsealed=%lu identical=%lu\n", ds_fuzz_state_counts.refused,
               ds_fuzz_state_counts.unsealed, ds_fuzz_state_counts.identical);
        return 1;
    }
    if (judged_accepted == 0u) {
        printf("STATE_FUZZ_VACUOUS judged_accepted=0\n");
        return 1;
    }
    return 0;
}
