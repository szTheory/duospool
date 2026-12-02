/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/* Negative control: an allocator call in src/api, with its own prototype. */
#include <stddef.h>

void *malloc(size_t size);

void *api_bad_alloc(void)
{
    return malloc(16);
}
