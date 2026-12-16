/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * target_state.h - what a driver of ds_fuzz_state (fuzz.h, target_state.c) may set and read. TEST CODE.
 */
#ifndef DS_FUZZ_TARGET_STATE_H
#define DS_FUZZ_TARGET_STATE_H

#include <stddef.h>
#include <stdint.h>

/* inputs that differ from the baseline: accepted or refused; unsealed counts the full-length ones left with their stored hash */
struct ds_fuzz_state_counts {
    unsigned long accepted;
    unsigned long refused;
    unsigned long unsealed;
    unsigned long identical;
};

extern struct ds_fuzz_state_counts ds_fuzz_state_counts;

/* boot this ROM file instead of the in-code image; call before the first use. 0 on success */
int ds_fuzz_state_use_rom(const char *path);

/* 0 turns the recomputation of the hash off (on by default) */
void ds_fuzz_state_set_reseal(int on);

/* the baseline state, the seed of a corpus; NULL when the target could not boot */
const uint8_t *ds_fuzz_state_seed(size_t *len);

#endif
