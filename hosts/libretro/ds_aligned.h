/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * ds_aligned.h - the one allocate and free pair for aligned host memory. MinGW has no aligned_alloc, and the block of
 * _aligned_malloc (which takes size first, then alignment) may only be released by _aligned_free, so every aligned block is
 * made and released through these two. As for aligned_alloc, align is a power of two and size a multiple of it.
 */
#ifndef DS_ALIGNED_H
#define DS_ALIGNED_H

#include <stdlib.h>
#ifdef _WIN32
#include <malloc.h>
#endif

static inline void *ds_aligned_alloc(size_t align, size_t size)
{
#ifdef _WIN32
    return _aligned_malloc(size, align);
#else
    return aligned_alloc(align, size);
#endif
}

static inline void ds_aligned_free(void *block)
{
#ifdef _WIN32
    _aligned_free(block);
#else
    free(block);
#endif
}

#endif
