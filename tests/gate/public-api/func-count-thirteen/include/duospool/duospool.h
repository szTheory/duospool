/* SPDX-License-Identifier: Apache-2.0 */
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

DUOSPOOL_API uint32_t duospool_toy_a(void);
DUOSPOOL_API uint32_t duospool_toy_b(void);
DUOSPOOL_API uint32_t duospool_toy_c(void);
DUOSPOOL_API uint32_t duospool_toy_d(void);
DUOSPOOL_API uint32_t duospool_toy_e(void);
DUOSPOOL_API uint32_t duospool_toy_f(void);
DUOSPOOL_API uint32_t duospool_toy_g(void);
DUOSPOOL_API uint32_t duospool_toy_h(void);
DUOSPOOL_API uint32_t duospool_toy_i(void);
DUOSPOOL_API uint32_t duospool_toy_j(void);
DUOSPOOL_API uint32_t duospool_toy_k(void);
DUOSPOOL_API uint32_t duospool_toy_l(void);
DUOSPOOL_API uint32_t duospool_toy_m(void);

#ifdef __cplusplus
}
#endif

#endif
