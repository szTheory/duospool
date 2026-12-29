/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/* Enumerator control, never compiled: a refusal that no condition of the enumerator controls (a switch case) must stop the sweep, not pass unmutated. */

static uint32_t stage(uint32_t kind, uint32_t length)
{
    if (length == 0u) {
        return (uint32_t)DS_SNAPREF_truncated;
    }
    switch (kind) {
    case 3u:
        return (uint32_t)DS_SNAPREF_field;
    default:
        return (uint32_t)DS_SNAPREF_NONE;
    }
}
