/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/* Enumerator control, never compiled: a ternary arm the enumerator does not know must stop the sweep, not drop the return (line 10). */

static uint32_t stage(uint32_t kind, uint32_t length)
{
    if (length == 0u) {
        return (uint32_t)DS_SNAPREF_truncated;
    }
    return kind != 0u ? check_more(kind) : (uint32_t)DS_SNAPREF_NONE;
}
