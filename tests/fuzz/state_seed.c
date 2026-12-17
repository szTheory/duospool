/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * state_seed.c - writes the valid state of the in-code image (target_state.c) to the file named by its argument: the seed of the
 * libFuzzer target `state`, made at run time so that no state file is committed. TEST CODE.
 * exit : 0 written | 2 usage or harness error
 */
#include "target_state.h"

#include <stdio.h>

int main(int argc, char **argv)
{
    const uint8_t *seed;
    size_t size = 0u;
    FILE *file;
    int ok;

    if (argc != 2) {
        fprintf(stderr, "usage: ds_fuzz_state_seed OUT\n");
        return 2;
    }
    seed = ds_fuzz_state_seed(&size);
    file = seed != NULL ? fopen(argv[1], "wb") : NULL;
    if (file == NULL) {
        fprintf(stderr, "HARNESS_ERROR ds_fuzz_state_seed: no state or no output file\n");
        return 2;
    }
    ok = fwrite(seed, 1u, size, file) == size;
    if (fclose(file) != 0 || !ok) {
        fprintf(stderr, "HARNESS_ERROR ds_fuzz_state_seed: short write\n");
        return 2;
    }
    return 0;
}
