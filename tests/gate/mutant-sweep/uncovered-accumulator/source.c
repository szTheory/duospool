/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/* Enumerator control, never compiled: a write of a refusal accumulator in a form the enumerator does not take must stop the sweep (line 10). */

static uint32_t stage(uint32_t kind)
{
    uint32_t bad = 0u;

    if (kind > 2u) {
        bad = 1u;
    }
    return bad != 0u ? (uint32_t)DS_SNAPREF_field : (uint32_t)DS_SNAPREF_NONE;
}
