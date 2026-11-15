/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/* Clean core file of an api control: a const table, no host call. */
#include <stdint.h>

const uint8_t api_core_tab[4] = { 1, 2, 3, 4 };

uint32_t api_core_get(uint32_t i)
{
    return api_core_tab[i & 3u];
}
