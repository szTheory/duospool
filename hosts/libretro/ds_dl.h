/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * ds_dl.h - dlopen, dlsym, dlclose and dlerror for the headless harness: <dlfcn.h>, or the same four names over the Windows
 * loader. It also supplies timespec_get where the Windows C library has none. TEST CODE.
 */
#ifndef DS_DL_H
#define DS_DL_H

#ifndef _WIN32
#include <dlfcn.h>
#else
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <stdint.h>
#include <stdio.h>
#include <time.h>

#define RTLD_NOW 0
#define RTLD_LOCAL 0

/* a full path with the separators of the system: the loader searches other places for a bare name */
static inline void *dlopen(const char *path, int flags)
{
    char full[MAX_PATH];
    DWORD n = GetFullPathNameA(path, (DWORD)sizeof full, full, NULL);

    (void)flags;
    if (n == 0u || n >= (DWORD)sizeof full) {
        return NULL;
    }
    return (void *)LoadLibraryA(full);
}

/* a function pointer reaches an object pointer only through an integer in ISO C */
static inline void *dlsym(void *handle, const char *name)
{
    return (void *)(uintptr_t)GetProcAddress((HMODULE)handle, name);
}

static inline int dlclose(void *handle)
{
    return FreeLibrary((HMODULE)handle) ? 0 : -1;
}

static inline const char *dlerror(void)
{
    static char text[64];

    (void)snprintf(text, sizeof text, "Windows error %lu", (unsigned long)GetLastError());
    return text;
}

#ifndef TIME_UTC
#define TIME_UTC 1
/* only differences of two readings are used, so a monotonic counter serves */
static inline int ds_timespec_get(struct timespec *out, int base)
{
    LARGE_INTEGER frequency;
    LARGE_INTEGER counter;

    if (!QueryPerformanceFrequency(&frequency) || !QueryPerformanceCounter(&counter) || frequency.QuadPart <= 0) {
        return 0;
    }
    out->tv_sec = (time_t)(counter.QuadPart / frequency.QuadPart);
    out->tv_nsec = (long)((counter.QuadPart % frequency.QuadPart) * 1000000000 / frequency.QuadPart);
    return base;
}
#define timespec_get ds_timespec_get
#endif
#endif

#endif
