/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/* Positive control: a clean src/api file may include the public header and call the core. */
#include <stdint.h>

#include "duospool/duospool.h"

uint32_t api_core_get(uint32_t i);

uint32_t duospool_toy_one(void)
{
    return api_core_get(1u) + (uint32_t)DUOSPOOL_ABI_VERSION;
}

uint32_t duospool_toy_two(void)
{
    return api_core_get(2u);
}
