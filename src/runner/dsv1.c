/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * dsv1.c - the DSV1 guest-progress block of the headless runner (plan 06-03; D-124, D-250, D-255, D-257). The block is 256 bytes of work RAM at offset 0x1F00 and is data: the runner copies it out and decodes it with no trust in any byte.
 * dsr_dsv1_judge is a SECOND implementation of the rules of judge_dsv1 in tests/conformance/guestkinds.c, written from the layout and not from that function's code. It is not an independent oracle: the headless stage compares it with the conformance judge for the same ROMs,
 * and an agreement shows repeatability of one reading of the rules, never that the rules are right (E0). The layout, byte by byte:
 *   0..3 "DSV1"  4 state (00 and FF complement at 5, 01 and FE, or A5 and 5A for done)  6 version 1  7 check count  8 fixture id  9 pass  A fail  B notrun  C progress  D error flags  E,F zero
 *   10..6F result bytes (50 pass, 46 fail, 00 not run), 70..7F zero, 80..DF observed bytes, E0,E1 the 16-bit sum of bytes 6..DF, E2..FD zero, FE 5A and FF A5 (the trailer)
 * Bytes of the result and observed ranges beyond the check count must be zero.
 */
#include <stddef.h>
#include <stdint.h>

#include "ds_core.h"
#include "duospool_run.h"

#define DSV1_RES 0x10u
#define DSV1_OBS 0x80u
#define DSV1_PASS 0x50u
#define DSV1_FAIL 0x46u

const char *ds_outcome_name(unsigned outcome)
{
    static const char *const names[DSR_OUTCOME_COUNT] = {
#define DS_OUTCOME(n) #n,
#include "outcomes.def"
#undef DS_OUTCOME
    };

    return outcome < (unsigned)DSR_OUTCOME_COUNT ? names[outcome] : "unknown";
}

/* the rank of an outcome in the precedence of D-255, higher wins */
static unsigned rank_of(unsigned outcome)
{
    switch (outcome) {
    case DSR_harness_failure:
        return 6u;
    case DSR_cancelled:
        return 5u;
    case DSR_missing_artifact:
        return 4u;
    case DSR_guest_failure:
        return 3u;
    case DSR_timeout:
        return 2u;
    case DSR_skip:
        return 1u;
    default:
        return 0u;
    }
}

unsigned ds_outcome_max(unsigned a, unsigned b)
{
    return rank_of(b) > rank_of(a) ? b : a;
}

static int has_magic(const uint8_t *b)
{
    return b[0] == 0x44u && b[1] == 0x53u && b[2] == 0x56u && b[3] == 0x31u;
}

void dsr_dsv1_view(const uint8_t blk[DSR_DSV1_SIZE], struct dsr_dsv1_view *v)
{
    v->present = has_magic(blk);
    v->state = v->present ? blk[4] : 0u;
    v->progress = v->present ? blk[0x0C] : 0u;
    v->pass = v->present ? blk[9] : 0u;
    v->fail = v->present ? blk[0x0A] : 0u;
    v->notrun = v->present ? blk[0x0B] : 0u;
}

int dsr_dsv1_done(const struct ds_instance *inst, void *ctx)
{
    (void)ctx;
    return inst->ram8k[DSR_DSV1_OFF + 4u] == 0xA5u && inst->ram8k[DSR_DSV1_OFF + 5u] == 0x5Au;
}

static void verdict(struct dsr_dsv1_verdict *out, unsigned outcome, const char *reason)
{
    out->outcome = outcome;
    out->reason = reason;
}

void dsr_dsv1_judge(const uint8_t blk[DSR_DSV1_SIZE], unsigned want_id, unsigned want_checks, struct dsr_dsv1_verdict *out)
{
    unsigned state = blk[4];
    unsigned nchk = blk[7];
    unsigned npass = 0u;
    unsigned nfail = 0u;
    unsigned nnot = 0u;
    unsigned sum = 0u;
    unsigned any_fail = 0u;
    unsigned i;

    if (!has_magic(blk)) {
        verdict(out, DSR_timeout, "dsv1_no_block");
        return;
    }
    if (!((state == 0x00u && blk[5] == 0xFFu) || (state == 0x01u && blk[5] == 0xFEu) || (state == 0xA5u && blk[5] == 0x5Au))) {
        verdict(out, DSR_guest_failure, "dsv1_state_invalid");
        return;
    }
    for (i = 0u; i < DSR_DSV1_MAX_CHECKS; i++) {
        any_fail |= (unsigned)(blk[DSV1_RES + i] == DSV1_FAIL);
    }
    if (state != 0xA5u) {
        if (blk[0x0D] != 0u) {
            verdict(out, DSR_guest_failure, "dsv1_error_flag_before_done");
        } else if (any_fail != 0u) {
            verdict(out, DSR_guest_failure, "dsv1_fail_before_done");
        } else {
            verdict(out, DSR_timeout, "dsv1_not_done");
        }
        return;
    }
    if (nchk == 0u) {
        verdict(out, DSR_harness_failure, "dsv1_zero_checks");
        return;
    }
    if (nchk != want_checks || blk[8] != want_id) {
        verdict(out, DSR_harness_failure, "dsv1_id_or_count_differs");
        return;
    }
    if (blk[6] != 1u) {
        verdict(out, DSR_guest_failure, "dsv1_version");
        return;
    }
    if (nchk > DSR_DSV1_MAX_CHECKS) {
        verdict(out, DSR_guest_failure, "dsv1_check_count_above_96");
        return;
    }
    if (blk[0xFE] != 0x5Au || blk[0xFF] != 0xA5u) {
        verdict(out, DSR_guest_failure, "dsv1_trailer");
        return;
    }
    for (i = 0u; i < DSR_DSV1_SIZE; i++) {
        int reserved = i == 0x0Eu || i == 0x0Fu || (i >= 0x70u && i <= 0x7Fu) || (i >= 0xE2u && i <= 0xFDu);
        int unused = i >= DSV1_RES + nchk && i < DSV1_RES + DSR_DSV1_MAX_CHECKS;
        int unused_obs = i >= DSV1_OBS + nchk && i < DSV1_OBS + DSR_DSV1_MAX_CHECKS;

        if ((reserved || unused || unused_obs) && blk[i] != 0u) {
            verdict(out, DSR_guest_failure, "dsv1_reserved_byte");
            return;
        }
        if (i >= 6u && i <= 0xDFu) {
            sum += blk[i];
        }
    }
    for (i = 0u; i < nchk; i++) {
        unsigned r = blk[DSV1_RES + i];

        npass += (unsigned)(r == DSV1_PASS);
        nfail += (unsigned)(r == DSV1_FAIL);
        nnot += (unsigned)(r == 0u);
        if (r != DSV1_PASS && r != DSV1_FAIL && r != 0u) {
            verdict(out, DSR_guest_failure, "dsv1_result_byte");
            return;
        }
    }
    if (blk[9] != npass || blk[0x0A] != nfail || blk[0x0B] != nnot || blk[0x0C] != nchk) {
        verdict(out, DSR_guest_failure, "dsv1_summary");
        return;
    }
    if (blk[0x0D] != 0u) {
        verdict(out, DSR_guest_failure, "dsv1_error_flags");
        return;
    }
    if ((sum & 0xFFFFu) != (unsigned)(blk[0xE0] | (blk[0xE1] << 8))) {
        verdict(out, DSR_guest_failure, "dsv1_checksum");
        return;
    }
    if (npass != nchk) {
        verdict(out, DSR_guest_failure, nnot != 0u && nfail == 0u ? "dsv1_check_not_run" : "dsv1_check_failed");
        return;
    }
    verdict(out, DSR_pass, "dsv1_done_all_pass");
}
