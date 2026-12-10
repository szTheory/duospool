/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * ds_libretro_limits.h - the adapter's host-facing content limit (phase 14; IN-04). The adapter is a public-API host layer and does
 * not include the private core header, so the cap is stated here once for the adapter and the harness. The harness includes
 * src/core/ds_core.h and static-asserts this value against DS_ROM_CAP, so a core cap change that is not mirrored here breaks the
 * build instead of silently accepting content the core refuses (or refusing content it accepts).
 */
#ifndef DS_LIBRETRO_LIMITS_H
#define DS_LIBRETRO_LIMITS_H

/* the loader content cap: the core's structural DS_ROM_CAP (src/core/ds_core.h), restated for the public-API host layer */
#define DS_LIBRETRO_MAX_CONTENT 1048576u

#endif
