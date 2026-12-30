/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/* Enumerator control, never compiled: a refusal code outside a return that is a refusal must stop the sweep (line 11). */

static uint32_t stage(uint32_t kind, uint32_t length, uint32_t *out)
{
    if (length == 0u) {
        return (uint32_t)DS_SNAPREF_truncated;
    }
    if (kind > 2u) {
        *out = (uint32_t)DS_SNAPREF_field;
    }
    return (uint32_t)DS_SNAPREF_NONE;
}
