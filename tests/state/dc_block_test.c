/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * dc_block_test.c - the adapter's DC blocker: coefficient, 1/e settle and Q16 residual (DC-01, DC-04). Header-only and linked
 * against nothing, so the arithmetic is proven without a ROM, a module or the core.
 *
 * Case 1 feeds a step from zero (sample 0 is zero, never a priming first sample) of 971 for 20,000 samples and requires the tail
 * sum over samples 18,000..19,999 to stay within one count per sample of zero. Case 2 records the first sample at or after i = 1
 * whose absolute output is at most floor(971/e) = 357 and requires it inside the band derived from tau = 65536 / DS_DC_K
 * (1,771 +/- 20% = 1,417..2,125). Case 3 feeds a negative step and bounds the Q16 accumulator residual at +/-1024: the correct
 * round-half-away build freezes near -884, while a floor-rounding feedback (`product >> 16`) freezes near -1771. Case 4 reuses that
 * negative step and requires every tail output to be exactly zero: the correct build rounds the small-negative accumulator to 0,
 * while a floor of the output (`acc >> 16`) gives -1 on every tail sample. Case 5 starts the accumulator at INT32_MAX and INT32_MIN,
 * applies one large step, and requires it pinned exactly to the int16 Q16 bounds, so removing either clamp is red.
 *
 * Measured basis: with a Q16 accumulator the feedback truncation error is below one Q16 unit per sample, so truncation toward zero
 * is sub-LSB in this structure and is not claimed to be caught. Flooring a negative product is the documented P14 failure: it
 * leaves a residual outside the bound, which case 3 observes. The accumulator freezes once the per-sample reduction rounds to zero,
 * so the tail output is zero even though the residual is not; case 4 pins that output rounding directly.
 *
 * stdout: DC_BLOCK_PASS constant_tail_mean=<n> constant_bound=1 settle_index=<n> settle_band=1417-2125 step_peak=<n> residual=<n>
 *         DC_BLOCK_FAIL reason=<constant|settle|residual|output|clamp> constant_tail_mean=<n> settle_index=<n> residual=<n> output_nonzero=<n>
 * exit  : 0 pass | 1 a case failed | 2 harness error
 */
#include "dc_block.h"

#include <stdint.h>
#include <stdio.h>

#define DC_TEST_SAMPLES 20000
#define DC_TEST_TAIL_FIRST 18000
#define DC_TEST_TAIL_COUNT (DC_TEST_SAMPLES - DC_TEST_TAIL_FIRST)
#define DC_TEST_STEP 971
#define DC_TEST_CROSSING 357
#define DC_TEST_RESIDUAL_BOUND 1024

/* the tail sum of a constant step from zero; the first sample is the zero before the step */
static long long tail_sum(int16_t step)
{
    struct ds_dc_state s = {0, 0};
    long long sum = 0;
    int i;

    for (i = 0; i < DC_TEST_SAMPLES; i++) {
        int16_t x = 0;
        int16_t y;

        if (i != 0) {
            x = step;
        }
        y = ds_dc_apply(&s, x);
        if (i >= DC_TEST_TAIL_FIRST) {
            sum += (long long)y;
        }
    }
    return sum;
}

/* the first index at or after i = 1 whose absolute output is at most the 1/e crossing, and the peak absolute output */
static int settle_index(int *peak)
{
    struct ds_dc_state s = {0, 0};
    int index = -1;
    int high = 0;
    int i;

    for (i = 0; i < 6000; i++) {
        int16_t x = 0;
        int16_t y;
        int magnitude;

        if (i != 0) {
            x = (int16_t)DC_TEST_STEP;
        }
        y = ds_dc_apply(&s, x);
        magnitude = y < 0 ? -(int)y : (int)y;
        if (magnitude > high) {
            high = magnitude;
        }
        if (index < 0 && i >= 1 && magnitude <= DC_TEST_CROSSING) {
            index = i;
        }
    }
    *peak = high;
    return index;
}

/* the tail sum of a negative step, the Q16 accumulator residual it freezes at, and the count of non-zero tail outputs */
static int32_t negative_residual(long long *sum, int *nonzero)
{
    struct ds_dc_state s = {0, 0};
    long long total = 0;
    int count = 0;
    int i;

    for (i = 0; i < DC_TEST_SAMPLES; i++) {
        int16_t x = 0;
        int16_t y;

        if (i != 0) {
            x = (int16_t)-DC_TEST_STEP;
        }
        y = ds_dc_apply(&s, x);
        if (i >= DC_TEST_TAIL_FIRST) {
            total += (long long)y;
            if (y != 0) {
                count++;
            }
        }
    }
    *sum = total;
    *nonzero = count;
    return s.acc;
}

/* the accumulator clamp: a crafted or restored int32_t accumulator beyond the int16 Q16 range is pinned exactly to the bound, so
 * the int32_t store cannot truncate and the recursion cannot overflow */
static int32_t clamp_acc(int32_t start, int16_t step)
{
    struct ds_dc_state s;

    s.acc = start;
    s.prev = 0;
    (void)ds_dc_apply(&s, step);
    return s.acc;
}

int main(void)
{
    const int tau = 65536 / DS_DC_K;
    const int low = tau - tau / 5;
    const int high = tau + tau / 5;
    const long long constant_sum = tail_sum((int16_t)DC_TEST_STEP);
    const long long constant_mean = constant_sum / DC_TEST_TAIL_COUNT;
    const int64_t acc_max = (int64_t)32767 * 65536;
    const int64_t acc_min = -(int64_t)32768 * 65536;
    int peak = 0;
    const int settle = settle_index(&peak);
    long long negative_sum = 0;
    int output_nonzero = 0;
    const int32_t residual = negative_residual(&negative_sum, &output_nonzero);
    const int32_t clamp_high = clamp_acc(INT32_MAX, (int16_t)32767);
    const int32_t clamp_low = clamp_acc(INT32_MIN, (int16_t)-32768);
    const char *reason = "";
    int ok = 1;

    if (tau <= 0) {
        fprintf(stderr, "HARNESS_ERROR DS_DC_K does not give a positive time constant\n");
        return 2;
    }
    if (constant_sum < -DC_TEST_TAIL_COUNT || constant_sum > DC_TEST_TAIL_COUNT) {
        ok = 0;
        reason = "constant";
    }
    if (settle < low || settle > high) {
        if (ok) {
            reason = "settle";
        }
        ok = 0;
    }
    if (negative_sum < -DC_TEST_TAIL_COUNT || negative_sum > DC_TEST_TAIL_COUNT || residual > DC_TEST_RESIDUAL_BOUND ||
        residual < -DC_TEST_RESIDUAL_BOUND) {
        if (ok) {
            reason = "residual";
        }
        ok = 0;
    }
    if (output_nonzero != 0) {
        if (ok) {
            reason = "output";
        }
        ok = 0;
    }
    if ((int64_t)clamp_high != acc_max || (int64_t)clamp_low != acc_min) {
        if (ok) {
            reason = "clamp";
        }
        ok = 0;
    }
    if (!ok) {
        printf("DC_BLOCK_FAIL reason=%s constant_tail_mean=%lld settle_index=%d residual=%ld output_nonzero=%d\n", reason, constant_mean,
               settle, (long)residual, output_nonzero);
        return 1;
    }
    printf("DC_BLOCK_PASS constant_tail_mean=%lld constant_bound=1 settle_index=%d settle_band=%d-%d step_peak=%d residual=%ld\n",
           constant_mean, settle, low, high, peak, (long)residual);
    return 0;
}
