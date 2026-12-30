/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * libfuzzer_main.c - the one shim between a libFuzzer engine and the targets of tests/fuzz (plan 06-07; D-265, D-267). It is compiled only when the option DS_FUZZ is on (the fuzz preset), once per target, with
 * -DDS_FUZZ_ENTRY=ds_fuzz_loader, ds_fuzz_script, ds_fuzz_state or ds_fuzz_checkpoint, and linked with the libFuzzer runtime (-fsanitize=fuzzer, or the archive named by DS_LIBFUZZER_ARCHIVE). The fast gate never builds it: the fast path is the
 * engine-free replay driver. macOS fuzzing is best effort and unclaimed (Linux CI is the authority).
 * LLVMFuzzerTestOneInput returns 0 when the target held its invariants and aborts when it did not, so an invariant failure is a crash to the engine and a saved input like any other.
 * LLVMFuzzerInitialize reads and removes a plant selection from its own argument list, in either spelling: "--plant NAME" or "--plant=NAME" (a libFuzzer engine ignores an argument that starts with two dashes and
 * reads one without a dash as a corpus directory, so the single-argument form is the one to use on an engine command line). An unknown plant name ends the process with status 2. Nothing is read from the environment.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fuzz.h"

#ifndef DS_FUZZ_ENTRY
#error "DS_FUZZ_ENTRY must name the target function: ds_fuzz_loader, ds_fuzz_script, ds_fuzz_state or ds_fuzz_checkpoint"
#endif

int LLVMFuzzerInitialize(int *argc, char ***argv);
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

static void drop_args(int *argc, char **argv, int at, int count)
{
    int i;

    for (i = at; i + count < *argc; i++) {
        argv[i] = argv[i + count];
    }
    *argc -= count;
}

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    int i = 1;

    while (i < *argc) {
        const char *a = (*argv)[i];
        const char *name = NULL;
        int used = 0;

        if (strcmp(a, "--plant") == 0 && i + 1 < *argc) {
            name = (*argv)[i + 1];
            used = 2;
        } else if (strncmp(a, "--plant=", 8u) == 0) {
            name = a + 8;
            used = 1;
        }
        if (name != NULL) {
            if (ds_fuzz_plant_select(name) != 0) {
                fprintf(stderr, "unknown plant '%.40s': trap, heap or shift\n", name);
                exit(2);
            }
            drop_args(argc, *argv, i, used);
        } else {
            i++;
        }
    }
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    static const uint8_t one = 0u;

    if (data == NULL) {
        data = &one;
        size = 0u;
    }
    if (DS_FUZZ_ENTRY(data, size) != 0) {
        abort();
    }
    return 0;
}
