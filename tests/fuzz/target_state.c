/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * target_state.c - ds_fuzz_state, the fuzz target of the save-state load path (SLOT-04). TEST CODE. It drives the adapter's own
 * retro_unserialize (tests/state/state_host.h). Invariants: an accepted input runs a frame and the baseline then loads again; a
 * refused input leaves the serialized state byte-identical. Evidence tier E0: it can only crash or break an invariant.
 *
 * A file of the right length gets a fresh SHA-256, or every input would stop at the hash. About one in sixteen keeps the stored one,
 * chosen by an FNV-1a of the body (which mutation changes), never by the stored hash (which it rarely touches).
 */
#include "state_host.h"

#include "fuzz.h"
#include "target_state.h"

struct ds_fuzz_state_counts ds_fuzz_state_counts;

static uint8_t *seed;
static uint8_t *input;
static uint8_t *check;
static size_t state_size;
static int reseal_on = 1;

/* boot, run the five scripted frames and keep the state */
static int start(const uint8_t *rom, size_t size)
{
    if (!host_boot(rom, size, DS_CONSOLE_LABEL_TG16) || !host_warm_up()) {
        return -1;
    }
    state_size = ds_state_size();
    seed = malloc(state_size);
    input = malloc(state_size + 1u);
    check = malloc(state_size);
    if (seed == NULL || input == NULL || check == NULL || !retro_serialize(seed, state_size)) {
        free(seed);
        seed = NULL;
        return -1;
    }
    return 0;
}

int ds_fuzz_state_use_rom(const char *path)
{
    size_t size = 0u;
    uint8_t *rom = host_read_file(path, &size);
    int rc = seed == NULL && rom != NULL ? start(rom, size) : -1;

    free(rom);
    return rc;
}

/* a 256 KiB image that branches to itself: no fixture, no assembler and no file */
static int start_in_code(void)
{
    const size_t size = 262144u;
    uint8_t *rom = malloc(size);
    int rc;

    if (rom == NULL) {
        return -1;
    }
    memset(rom, 0xEA, size);
    rom[0x1000] = 0x80u; /* BRA to itself at $F000 */
    rom[0x1001] = 0xFEu;
    rom[0x1FFE] = 0x00u; /* the reset vector */
    rom[0x1FFF] = 0xF0u;
    rc = start(rom, size);
    free(rom);
    return rc;
}

void ds_fuzz_state_set_reseal(int on)
{
    reseal_on = on;
}

const uint8_t *ds_fuzz_state_seed(size_t *len)
{
    if (seed == NULL && start_in_code() != 0) {
        return NULL;
    }
    *len = state_size;
    return seed;
}

static int broken(const char *what)
{
    fprintf(stderr, "INVARIANT state: %s\n", what);
    return 1;
}

static int is_seed_state(void)
{
    return retro_serialize(check, state_size) && memcmp(check, seed, state_size) == 0;
}

int ds_fuzz_state(const uint8_t *d, size_t n)
{
    size_t len;
    size_t i;

    if (seed == NULL && start_in_code() != 0) {
        return broken("could not boot the target");
    }
    len = n > state_size + 1u ? state_size + 1u : n;
    if (len != 0u) {
        memcpy(input, d, len);
    }
    if (len == state_size && reseal_on) {
        uint32_t fnv = 2166136261u;

        for (i = 0u; i < state_size - DS_STATE_HASH_BYTES; i++) {
            fnv = (fnv ^ input[i]) * 16777619u;
        }
        if ((fnv & 0x0Fu) != 0u) {
            host_reseal(input, len);
        } else {
            ds_fuzz_state_counts.unsealed++;
        }
    }
    if (len == state_size && memcmp(input, seed, len) == 0) {
        ds_fuzz_state_counts.identical++;
        return 0;
    }
    if (!retro_unserialize(input, len)) {
        ds_fuzz_state_counts.refused++;
        return is_seed_state() ? 0 : broken("a refused state changed the machine");
    }
    ds_fuzz_state_counts.accepted++;
    (void)host_frame(0); /* an accepted machine may stop making progress; it must not crash */
    if (!retro_unserialize(seed, state_size) || !is_seed_state()) {
        return broken("the baseline did not load after an accepted state");
    }
    return 0;
}
