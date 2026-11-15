/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * bench_stats.c - the statistics of ds_bench (plan 06-08; D-272, D-273): min, median, raw MAD and max of nanosecond samples, the noise and too-short tests, the rate and the 3-significant-figure rounding.
 * Integer arithmetic only. The range of a sample (1 to BENCH_NS_MAX = 10^15 ns) is what makes every product below fit a u64, and a value outside it is refused and never clamped. There is no mean, no standard deviation, no high percentile and
 * no confidence interval: at 15 samples they would say more than the data does.
 */
#include <stdint.h>
#include <stdio.h>

#include "bench.h"

/* insertion sort of a short array */
static void sort_u64(uint64_t *a, unsigned n)
{
    unsigned i;

    for (i = 1u; i < n; i++) {
        uint64_t v = a[i];
        unsigned j = i;

        while (j > 0u && a[j - 1u] > v) {
            a[j] = a[j - 1u];
            j--;
        }
        a[j] = v;
    }
}

int bench_stats_compute(const uint64_t *samples, unsigned n, struct bench_stats *out)
{
    uint64_t s[BENCH_ITERATIONS];
    uint64_t dev[BENCH_ITERATIONS];
    unsigned i;

    if (samples == NULL || out == NULL || n < 1u || n > BENCH_ITERATIONS) {
        return 1;
    }
    for (i = 0u; i < n; i++) {
        if (samples[i] < 1u || samples[i] > (uint64_t)BENCH_NS_MAX) {
            return 1;
        }
        s[i] = samples[i];
    }
    sort_u64(s, n);
    out->min = s[0];
    out->max = s[n - 1u];
    out->median = s[(n - 1u) / 2u];
    for (i = 0u; i < n; i++) {
        dev[i] = s[i] >= out->median ? s[i] - out->median : out->median - s[i];
    }
    sort_u64(dev, n);
    out->mad = dev[(n - 1u) / 2u];
    return 0;
}

int bench_stats_noisy(const struct bench_stats *s)
{
    /* mad and median are at most 10^15, so both products fit a u64 */
    return s->mad * 100u > s->median * (uint64_t)BENCH_NOISE_PERCENT;
}

int bench_stats_too_short(const uint64_t *samples, unsigned n)
{
    unsigned i;

    for (i = 0u; i < n; i++) {
        if (samples[i] < (uint64_t)BENCH_TOO_SHORT_NS) {
            return 1;
        }
    }
    return 0;
}

int bench_rate(uint64_t units, uint64_t ns, uint64_t *out)
{
    uint64_t q;
    uint64_t rem;
    uint64_t frac = 0u;
    unsigned k;

    if (out == NULL || ns < 1u || ns > (uint64_t)BENCH_NS_MAX) {
        return 1;
    }
    q = units / ns;
    rem = units % ns;
    /* the fractional part: floor(rem x 10^9 / ns) by nine steps of long division (rem < ns <= 10^15, so rem x 10 fits) */
    for (k = 0u; k < 9u; k++) {
        rem *= 10u;
        frac = frac * 10u + rem / ns;
        rem %= ns;
    }
    if (q > UINT64_MAX / 1000000000u || q * 1000000000u > UINT64_MAX - frac) {
        return 1;
    }
    *out = q * 1000000000u + frac;
    return 0;
}

int bench_round3(uint64_t v, uint64_t *out)
{
    uint64_t p = 1u;
    uint64_t r;

    if (out == NULL) {
        return 1;
    }
    while (v / p >= 1000u) {
        p *= 10u;
    }
    if (p == 1u) {
        *out = v;
        return 0;
    }
    r = v / p;
    if (v % p >= p / 2u) {
        r++;
    }
    if (r > UINT64_MAX / p) {
        return 1;
    }
    *out = r * p;
    return 0;
}

/* one line of the selftest: the case name and whether it held */
static int stat_line(const char *name, int ok)
{
    printf("BENCH_STATS %s %s\n", name, ok ? "ok" : "FAIL");
    return ok ? 0 : 1;
}

static int round_is(uint64_t v, uint64_t want)
{
    uint64_t got = 0u;

    return bench_round3(v, &got) == 0 && got == want;
}

int bench_stats_selftest(void)
{
    int bad = 0;
    struct bench_stats st;
    uint64_t one[1] = {7000000u};
    uint64_t same[5] = {9000000u, 9000000u, 9000000u, 9000000u, 9000000u};
    uint64_t odd[5] = {50u, 10u, 40u, 20u, 30u};
    uint64_t even[4] = {40u, 10u, 30u, 20u};
    uint64_t huge[2] = {5u, (uint64_t)BENCH_NS_MAX + 1u};
    uint64_t zero[2] = {5u, 0u};
    uint64_t edge_short[2] = {(uint64_t)BENCH_TOO_SHORT_NS, (uint64_t)BENCH_TOO_SHORT_NS - 1u};
    uint64_t edge_ok[2] = {(uint64_t)BENCH_TOO_SHORT_NS, (uint64_t)BENCH_TOO_SHORT_NS + 1u};
    uint64_t r = 0u;
    struct bench_stats nz;
    int edge_a;
    int edge_b;

    /* n = 1: every statistic is the sample, the MAD is 0, and a lone sample is not noisy */
    bad |= stat_line("n1", bench_stats_compute(one, 1u, &st) == 0 && st.min == 7000000u && st.median == 7000000u && st.mad == 0u && st.max == 7000000u && !bench_stats_noisy(&st));
    /* MAD 0 with five equal samples */
    bad |= stat_line("mad0", bench_stats_compute(same, 5u, &st) == 0 && st.mad == 0u && st.median == 9000000u && !bench_stats_noisy(&st));
    /* odd count: median 30; deviations 20 10 0 10 20 sort to 0 10 10 20 20, MAD 10 */
    bad |= stat_line("odd", bench_stats_compute(odd, 5u, &st) == 0 && st.min == 10u && st.median == 30u && st.mad == 10u && st.max == 50u);
    /* even count: the lower middle rule, median 20 (not 25); deviations 10 0 10 20 sort to 0 10 10 20, MAD 10 */
    bad |= stat_line("even", bench_stats_compute(even, 4u, &st) == 0 && st.median == 20u && st.mad == 10u);
    /* a sample outside 1 to 10^15 and a count outside 1 to 18 are refused */
    bad |= stat_line("range", bench_stats_compute(huge, 2u, &st) == 1 && bench_stats_compute(zero, 2u, &st) == 1 && bench_stats_compute(one, 0u, &st) == 1 && bench_stats_compute(one, BENCH_ITERATIONS + 1u, &st) == 1);
    /* the noise rule at its edge: MAD x 100 equal to median x 5 is not noisy, one more is */
    nz.min = 1u;
    nz.max = 1u;
    nz.median = 100u;
    nz.mad = 5u;
    edge_a = bench_stats_noisy(&nz);
    nz.mad = 6u;
    edge_b = bench_stats_noisy(&nz);
    bad |= stat_line("noisy_edge", edge_a == 0 && edge_b == 1);
    /* the too-short rule at its edge: 4,999,999 is short, 5,000,000 is not */
    bad |= stat_line("too_short_edge", bench_stats_too_short(edge_short, 2u) == 1 && bench_stats_too_short(edge_ok, 2u) == 0);
    /* rounding to 3 significant figures: below 1000 unchanged, the edge 1000, 123456 down, 125500 half up, and the carry 999500 up to 1000000 (the integer form of 999.5) */
    bad |= stat_line("round_edges", round_is(0u, 0u) && round_is(999u, 999u) && round_is(1000u, 1000u) && round_is(1004u, 1000u) && round_is(1005u, 1010u) && round_is(123456u, 123000u) && round_is(125500u, 126000u) && round_is(999499u, 999000u) && round_is(999500u, 1000000u));
    /* the rate: 7,500,006 clocks in 50,000,000 ns is 150,000,120 per second; a quotient below 1 keeps its fraction; ns outside the range is refused */
    bad |= stat_line("rate_basic", bench_rate(7500006u, 50000000u, &r) == 0 && r == 150000120u && bench_rate(1u, 3u, &r) == 0 && r == 333333333u && bench_rate(5u, 0u, &r) == 1 && bench_rate(5u, (uint64_t)BENCH_NS_MAX + 1u, &r) == 1);
    /* the overflow guard: the largest u64 per second cannot be said, a quotient that just fits is said exactly */
    bad |= stat_line("rate_overflow", bench_rate(UINT64_MAX, 1u, &r) == 1 && bench_rate(UINT64_MAX / 1000000000u, 1u, &r) == 0 && r == (UINT64_MAX / 1000000000u) * 1000000000u && bench_rate(UINT64_MAX, (uint64_t)BENCH_NS_MAX, &r) == 0);
    /* the largest u64 rounds to 3 figures without overflow (rounding up cannot cross the top: 184.5 x 10^17 is above it) */
    bad |= stat_line("round_top", round_is(UINT64_MAX, UINT64_C(18400000000000000000)));
    return bad;
}
