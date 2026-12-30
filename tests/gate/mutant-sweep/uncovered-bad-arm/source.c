/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/* Enumerator control, never compiled: an arm of bad |= other than 0 and 1 hides a check and must stop the sweep (line 9). */

static uint32_t stage(uint32_t kind)
{
    uint32_t bad = 0u;

    bad |= kind > 2u ? 1u : check_more(kind);
    return bad != 0u ? (uint32_t)DS_SNAPREF_field : (uint32_t)DS_SNAPREF_NONE;
}
