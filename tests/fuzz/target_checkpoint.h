/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * target_checkpoint.h - what a driver of ds_fuzz_checkpoint (fuzz.h, target_checkpoint.c) may set and read. TEST CODE.
 *
 * The input of the target is a patch list over a saved state that the target captures at run time, so no state is committed:
 *   byte 0   flags; bit 0 keeps the stored seal (without it the seal is recomputed over the patched bytes)
 *   then at most 16 operations of
 *     area    1 byte, modulo the area count. For the area over the whole core stream the quotient gives the offset bits above 16,
 *             and for the length area the same
 *     offset  2 bytes little-endian, modulo the area size
 *     count   1 byte
 *     bytes   count bytes, written at the offset and clipped to the area
 *   an operation that the input cannot complete ends the list
 * The length area changes the file length: count 0 truncates to offset (modulo the length), otherwise the bytes are appended, to at
 * most 64 bytes over the seed. Areas, in this order: 0 envelope head, 1 host block, 2 carry slot, 3 length, 4 whole core stream, then
 * every judged core region in stream order (the RAM, VRAM and SATB bulk are not areas of their own; of SCHD only the last 16 bytes).
 */
#ifndef DS_FUZZ_TARGET_CHECKPOINT_H
#define DS_FUZZ_TARGET_CHECKPOINT_H

#include <stddef.h>
#include <stdint.h>

#define DS_FUZZ_CHECKPOINT_AREA_LENGTH 3u
#define DS_FUZZ_CHECKPOINT_AREA_CORE 4u

/* restores by outcome; unchanged counts the inputs whose patched bytes equal the seed, which are restored like any other */
struct ds_fuzz_checkpoint_counts {
    unsigned long accepted;
    unsigned long refused;
    unsigned long unchanged;
};

extern struct ds_fuzz_checkpoint_counts ds_fuzz_checkpoint_counts;

/* open the provider and capture the seed. 0 on success; a second call does nothing */
int ds_fuzz_checkpoint_start(void);

/* the number of areas; 0 before the target has started */
size_t ds_fuzz_checkpoint_areas(void);

/* 1 when the restored bytes of this input would differ from the seed. Only after a successful start */
int ds_fuzz_checkpoint_changes(const uint8_t *d, size_t n);

/* 0 turns the recomputation of the seal off for every input (on by default) */
void ds_fuzz_checkpoint_set_reseal(int on);

/* a bug of the harness, for the control only: advance the live session after a refusal, so the refusal invariant must fire */
void ds_fuzz_checkpoint_plant_drift(void);

#endif
