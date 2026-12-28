/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * dc_block.h - the adapter's integer DC blocker (DC-01, DC-02). Header-only and <stdint.h> only, so a unit test can include it and
 * the state codec can carry its state without pulling in the adapter.
 *
 * One first-order high-pass per channel, differentiator-first with a Q16 output accumulator: y[n] = x[n] - x[n-1] + R*y[n-1] with
 * R = 1 - K/65536. K = 37 is round(65536 * 2*pi*10 / 111862), a 10 Hz cutoff at the adapter's 111,862 Hz sample rate: about -0.55 dB
 * at the 27.3 Hz bottom tone and a time constant of 65536/37 = 1,771 samples. The coefficient, the post-quantization cutoff and the
 * measured residual are E0 modelling choices, properties of this adapter, not of the hardware.
 *
 * The division rounds half away from zero and is never a right shift on a signed value: a shift floors, is implementation-defined for
 * a negative value, and leaves a truncation bias near 46% of the input offset at steady state. The output is clamped to the int16
 * range, and the accumulator is clamped to that range in Q16, so the recursion cannot overflow under -fwrapv.
 */
#ifndef DS_DC_BLOCK_H
#define DS_DC_BLOCK_H

#include <stdint.h>

struct ds_dc_state {
    int32_t acc;  /* the Q16 output accumulator */
    int16_t prev; /* the previous input sample */
};

#define DS_DC_K 37
#define DS_DC_R (65536 - DS_DC_K)

/* advance one sample through the blocker; s must be zeroed before the first sample of a stream */
static inline int16_t ds_dc_apply(struct ds_dc_state *s, int16_t x)
{
    const int64_t d = (int64_t)x - (int64_t)s->prev;
    const int64_t product = (int64_t)DS_DC_R * (int64_t)s->acc;
    const int64_t feedback = product >= 0 ? (product + 32768) / 65536 : (product - 32768) / 65536;
    int64_t acc = feedback + d * 65536;
    int64_t out;

    if (acc > (int64_t)32767 * 65536) {
        acc = (int64_t)32767 * 65536;
    }
    if (acc < -(int64_t)32768 * 65536) {
        acc = -(int64_t)32768 * 65536;
    }
    s->prev = x;
    s->acc = (int32_t)acc;
    out = acc >= 0 ? (acc + 32768) / 65536 : (acc - 32768) / 65536;
    /* unreachable after the accumulator clamp above: out is already in [-32768, 32767]. Kept only in case that clamp changes. */
    if (out > 32767) {
        out = 32767;
    }
    if (out < -32768) {
        out = -32768;
    }
    return (int16_t)out;
}

#endif
