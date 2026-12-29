/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * Enumerator control, never compiled: each condition form that scripts/lib/mutant-enum.pl takes, and the conditions it must leave alone.
 * expected.tsv is the whole list; return (uint32_t)DS_SNAPREF_field; in this comment and "return code;" in a string are no refusals.
 */

static uint32_t chain(const uint8_t *data, size_t length, uint32_t count)
{
    /* a plain || chain with a nested group */
    if (data == NULL || length < 8u ||
        (count > 1u && (data[0] != 'a' || data[1] != '|'))) {
        return (uint32_t)DS_SNAPREF_argument;
    }
    return (uint32_t)DS_SNAPREF_NONE;
}

static uint32_t selected(uint32_t divider, uint64_t line, int commit, struct rd *r)
{
    uint32_t same = 1u;
    uint32_t code;

    for (uint32_t i = 0u; i < 4u; i++) {
        if (r_u8(r) != "tag!"[i]) {
            same = 0u;
        }
    }
    if (commit) { /* a commit flag, not a check: it must not be listed */
        r->p += 4;
        return (uint32_t)DS_SNAPREF_NONE;
    }
    /* a ternary inside an if: each arm is a condition and the selector is not */
    if (divider == 0u ? line != 0u : !divider_ok(divider)) {
        return (uint32_t)DS_SNAPREF_field;
    }
    code = other(r);
    if (code != (uint32_t)DS_SNAPREF_NONE) {
        return code;
    }
    /* an inverted ternary in a return: the refusal is the false arm */
    return same != 0u ? (uint32_t)DS_SNAPREF_NONE : (uint32_t)DS_SNAPREF_profile;
}

static uint32_t gathered(uint32_t select, uint32_t rem, uint32_t frozen)
{
    uint32_t bad = 0u;

    bad |= (select & ~7u) != 0u ? 1u : 0u; /* a ternary in bad |= */
    if (frozen != 0u) {
        bad |= rem != 0u ? 1u : 0u;
    } else if (rem == 0u || rem > 4096u) {
        bad |= 1u;
    }
    return bad != 0u ? (uint32_t)DS_SNAPREF_field : (uint32_t)DS_SNAPREF_NONE;
}

static int mask_ok(uint32_t mask)
{
    return (mask & ~0xFFu) == 0u && (mask & 0x50u) != 0x50u && (mask & 0xA0u) != 0xA0u;
}

static int block_ok(const uint8_t *block, uint32_t length)
{
    if (length != 0u) {
        if (block[0] != 1u || !mask_ok(length)) {
            return 0;
        }
    }
    return 1;
}
