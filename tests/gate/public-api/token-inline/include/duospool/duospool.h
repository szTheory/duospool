/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * duospool.h - a toy header for the public-api-check controls, provisional 0.x like the real one. Two functions, no state.
 * THREADS: one thread at a time; the toy has no state at all.
 */
#ifndef DUOSPOOL_H
#define DUOSPOOL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUOSPOOL_ABI_VERSION 1u

#define DUOSPOOL_API extern

inline uint32_t duospool_twice(uint32_t v) { return v * 2u; }
DUOSPOOL_API uint32_t duospool_toy_one(void);
DUOSPOOL_API uint32_t duospool_toy_two(void);

#ifdef __cplusplus
}
#endif

#endif
