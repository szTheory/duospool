/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/* Enumerator control, never compiled: an adapter refusal status outside a return that is a refusal must stop the sweep (line 11). */

static lf_status stage(uint32_t kind, uint32_t length, lf_status *out)
{
    if (length == 0u) {
        return LF_INVALID_ARGUMENT;
    }
    if (kind > 2u) {
        *out = LF_LIMIT_EXCEEDED;
    }
    return LF_OK;
}
