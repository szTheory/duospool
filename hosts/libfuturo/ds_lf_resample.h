/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * ds_lf_resample.h - the integer-only converter of the LibFuturo adapter from the native PCM rate (one stereo frame per 192 master
 * clocks, about 111862 Hz) to 48000 Hz stereo. No floating point, no libm, no globals: every byte of state is in the caller's
 * struct ds_lf_resampler, and a zeroed struct is the start of a stream.
 *
 * Output rate and pacing. The adapter declares 59826/1000 frames per second and 358995 master clocks per frame, so one second of the
 * declared pace is 358995 * 59.826 master clocks and one native frame spans step / den output frames, with
 *     step = 192 * 48000 * 1000 = 9216000000
 *     den  = 358995 * 59826     = 21477234870
 * The ratio is derived from the two declared values, not from a crystal frequency, so the output averages exactly 48000 / 59.826
 * frames per guest frame and a host that paces at the declared rate cannot drift. N native frames give exactly floor(N * step / den)
 * output frames, however they are split into calls.
 *
 * Filter. The step down is about 2.33 to 1. A plain box average would leave aliases only about 4 to 6 dB down, so each channel first
 * passes a fixed 63-tap Q15 low-pass FIR at the native rate: a windowed sinc with a Hamming window,
 *     x = n - 31, fc = 20000 / 111862 cycles per native frame
 *     h[n] = sin(2 pi fc x) / (pi x), h[31] = 2 fc
 *     w[n] = 0.54 - 0.46 cos(2 pi n / 62)
 * scaled to unit sum, rounded to Q15, with the rounding remainder added to the centre tap so the taps sum to exactly 32768 and a
 * constant input comes out unchanged.
 *
 * Interpolation. Each output instant falls between two consecutive native instants; the output is the linear interpolation of the two
 * filtered values at that exact rational position, truncated toward zero and clamped to int16.
 */
#ifndef DS_LF_RESAMPLE_H
#define DS_LF_RESAMPLE_H

#include <stdint.h>

#define DS_LF_RS_RATE 48000u
#define DS_LF_RS_STEP INT64_C(9216000000)
#define DS_LF_RS_DEN INT64_C(21477234870)
#define DS_LF_RS_TAPS 63u

struct ds_lf_resampler {
    int16_t history[2][DS_LF_RS_TAPS]; /* the last native frames per channel, a ring whose newest entry is at pos */
    int32_t cur[2];                    /* the filtered value at the newest native instant */
    int64_t phase;                     /* output time past the last output instant, in units of 1 / den output frames */
    uint32_t pos;
};

/* advance the output clock by one native frame; 1 when an output instant falls in that interval. step < den, so never more than one */
static inline int ds_lf_rs_clock(int64_t *phase)
{
    *phase += DS_LF_RS_STEP;
    if (*phase < DS_LF_RS_DEN) {
        return 0;
    }
    *phase -= DS_LF_RS_DEN;
    return 1;
}

static inline int32_t ds_lf_rs_fir(const int16_t history[DS_LF_RS_TAPS], uint32_t newest)
{
    static const int16_t taps[DS_LF_RS_TAPS] = {
        -7, 22, 29, 1, -40, -44, 13, 80, 65,
        -50, -147, -81, 126, 241, 71, -258, -356, -9,
        469, 481, -146, -793, -602, 473, 1323, 703, -1214,
        -2448, -770, 4026, 9372, 11708, 9372, 4026, -770, -2448,
        -1214, 703, 1323, 473, -602, -793, -146, 481, 469,
        -9, -356, -258, 71, 241, 126, -81, -147, -50,
        65, 80, 13, -44, -40, 1, 29, 22, -7,
    };
    int64_t sum = 0;
    uint32_t at = newest;
    uint32_t i;

    for (i = 0u; i < DS_LF_RS_TAPS; i++) {
        sum += (int64_t)taps[i] * (int64_t)history[at];
        at = at == 0u ? DS_LF_RS_TAPS - 1u : at - 1u;
    }
    return (int32_t)(sum / 32768);
}

/* the output instant lies (step - phase) / step of the way from the previous native instant to the current one */
static inline int16_t ds_lf_rs_between(int32_t prev, int32_t cur, int64_t phase)
{
    int64_t value = (int64_t)prev + ((int64_t)cur - (int64_t)prev) * (DS_LF_RS_STEP - phase) / DS_LF_RS_STEP;

    if (value > INT16_MAX) {
        return INT16_MAX;
    }
    if (value < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)value;
}

/* feed one native stereo frame; returns the number of 48000 Hz stereo frames written to out, 0 or 1 */
static inline uint32_t ds_lf_rs_push(struct ds_lf_resampler *rs, int16_t left, int16_t right, int16_t out[2])
{
    int32_t prev_left = rs->cur[0];
    int32_t prev_right = rs->cur[1];

    rs->pos = rs->pos + 1u < DS_LF_RS_TAPS ? rs->pos + 1u : 0u;
    rs->history[0][rs->pos] = left;
    rs->history[1][rs->pos] = right;
    rs->cur[0] = ds_lf_rs_fir(rs->history[0], rs->pos);
    rs->cur[1] = ds_lf_rs_fir(rs->history[1], rs->pos);
    if (!ds_lf_rs_clock(&rs->phase)) {
        return 0u;
    }
    out[0] = ds_lf_rs_between(prev_left, rs->cur[0], rs->phase);
    out[1] = ds_lf_rs_between(prev_right, rs->cur[1], rs->phase);
    return 1u;
}

#endif
