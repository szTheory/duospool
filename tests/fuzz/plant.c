/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * plant.c - the three planted bugs of the fuzz pipeline and the small state the two targets share (plan 06-07; D-269, T-06-25). TEST CODE, never part of the library: the plants live here and nowhere in src/core or
 * src/api, and the Phase 1 placement (a planted bug inside core.c behind DS_PLANTED_BUG) is deliberately not repeated.
 * A plant is reached only when (1) it was selected by name through ds_fuzz_plant_select, which the replay driver and the libFuzzer shim call for an explicit --plant flag and nothing else (no environment
 * variable is read anywhere in tests/fuzz), (2) the four bytes at offset 12 of the input (the first four bytes after the 12-byte header of the loader) are the magic of the plant compared as ONE 32-bit
 * value, so an engine's comparison tracing sees one comparison to satisfy, and (3) the core answered the boot with success for an image of the size class of that plant, which a quiet run cannot know without
 * reaching the instrumented boot code. With nothing selected the code below is unreachable.
 *   trap   a deliberate trap instruction (death by signal), 256 KiB image, magic "TRAP"
 *   heap   a one-byte write past a small heap buffer, which AddressSanitizer reports as heap-buffer-overflow, 384 KiB image, magic "HEAP"
 *   shift  a left shift of 1 into the sign bit of an int, which UndefinedBehaviorSanitizer reports as a runtime error, 1 MiB image, magic "SHFT"
 * Evidence tier E0: the plants prove that the pipeline reports a crash, not that any real defect is absent.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fuzz.h"

#define MAGIC_TRAP UINT32_C(0x50415254)  /* the bytes T R A P, read little endian */
#define MAGIC_HEAP UINT32_C(0x50414548)  /* H E A P */
#define MAGIC_SHIFT UINT32_C(0x54464853) /* S H F T */
#define MAGIC_OFFSET 12u
#define IMAGE_256K 262144u
#define IMAGE_384K 393216u
#define IMAGE_1M 1048576u

struct ds_fuzz_info ds_fuzz_last;

enum plant_id { PLANT_NONE = 0, PLANT_TRAP, PLANT_HEAP, PLANT_SHIFT };

static enum plant_id selected = PLANT_NONE;
static volatile int plant_sink; /* a volatile read or write that the optimiser must keep */

int ds_fuzz_fail(const char *target, const char *what)
{
    fprintf(stderr, "INVARIANT %.12s: %.200s\n", target, what);
    return 1;
}

int ds_fuzz_plant_select(const char *name)
{
    if (name == NULL) {
        return -1;
    }
    if (strcmp(name, "none") == 0) {
        selected = PLANT_NONE;
    } else if (strcmp(name, "trap") == 0) {
        selected = PLANT_TRAP;
    } else if (strcmp(name, "heap") == 0) {
        selected = PLANT_HEAP;
    } else if (strcmp(name, "shift") == 0) {
        selected = PLANT_SHIFT;
    } else {
        return -1;
    }
    return 0;
}

static void plant_trap(void)
{
    __builtin_trap();
}

/* one byte past an 8-byte heap buffer; the index and the pointer are volatile so that the store survives -O2 and the compiler cannot warn about a constant defect */
static void plant_heap(void)
{
    volatile unsigned char *volatile p = (volatile unsigned char *)malloc(8u);
    volatile size_t i = 8u;

    if (p == NULL) {
        return;
    }
    p[0] = 0u;
    p[i] = 1u;
    plant_sink = (int)p[i];
    free((void *)p);
}

static void plant_shift(void)
{
    volatile int v = 1;
    volatile int s = 31;
    volatile int r = v << s;

    plant_sink = r;
}

void ds_fuzz_plant_check(const uint8_t *d, size_t n, int boot_ok, size_t image_len)
{
    uint32_t magic;

    if (selected == PLANT_NONE || boot_ok == 0 || d == NULL || n < (size_t)MAGIC_OFFSET + 4u) {
        return;
    }
    magic = (uint32_t)d[MAGIC_OFFSET] | ((uint32_t)d[MAGIC_OFFSET + 1u] << 8) | ((uint32_t)d[MAGIC_OFFSET + 2u] << 16) | ((uint32_t)d[MAGIC_OFFSET + 3u] << 24);
    if (selected == PLANT_TRAP && magic == MAGIC_TRAP && image_len == (size_t)IMAGE_256K) {
        plant_trap();
    }
    if (selected == PLANT_HEAP && magic == MAGIC_HEAP && image_len == (size_t)IMAGE_384K) {
        plant_heap();
    }
    if (selected == PLANT_SHIFT && magic == MAGIC_SHIFT && image_len == (size_t)IMAGE_1M) {
        plant_shift();
    }
}
