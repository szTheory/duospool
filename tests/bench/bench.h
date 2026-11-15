/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * bench.h - ds_bench, the named-workload benchmark (plan 06-08; D-271 to D-274, T-06-27 to T-06-30). A HOST TOOL like ds_runner and duospool-run: a wall clock is legal here and src/core stays clock-free. It is never installed and has no
 * third-party dependency. Evidence tier E0: every run asserts that the machine still does what the pinned values say (a repeatability change detector) and, when it is timed, reports how long that took on one host. It makes no claim about
 * hardware speed or accuracy, and the DSV1 reading it reuses (src/runner/dsv1.c) is a repeatability check and not an independent judge.
 * Three files: bench_stats.c (the integer statistics), bench_clock.c (the one place that reads a clock, behind a function pointer, and a canned clock for the tests) and bench.c (the workloads, the assertions, the record).
 * Exit codes of the tool: 0 every workload passed, 1 an assertion failed (the record is still written, with no rates), 2 refused or harness error.
 */
#ifndef DS_BENCH_H
#define DS_BENCH_H

#include <stddef.h>
#include <stdint.h>

#define BENCH_WARMUP 3u                     /* unrecorded iterations before the samples (D-272) */
#define BENCH_SAMPLES 15u                   /* recorded iterations */
#define BENCH_ITERATIONS (BENCH_WARMUP + BENCH_SAMPLES)
#define BENCH_TOO_SHORT_NS 5000000u         /* a sample under 5 ms is quality too_short and not a failure */
#define BENCH_NS_MAX 1000000000000000u      /* a sample above 10^15 ns is outside the checked range: it is refused, so no product below can overflow a u64 */
#define BENCH_NOISE_PERCENT 5u              /* noisy when MAD x 100 exceeds median x 5 */
#define BENCH_CANNED_MAX 64u                /* the most iterations a canned clock can hold */

/* ---- bench_stats.c: pure integer statistics over nanosecond samples ---- */

struct bench_stats {
    uint64_t min;
    uint64_t median; /* the lower middle of the sorted samples for an even count */
    uint64_t mad;    /* the raw median absolute deviation (not scaled), by the same lower-middle rule */
    uint64_t max;
};

/* n in 1 to BENCH_ITERATIONS, every sample in 1 to BENCH_NS_MAX; 0 on success, 1 for a count or a sample outside that range (nothing written) */
int bench_stats_compute(const uint64_t *samples, unsigned n, struct bench_stats *out);
/* 1 when mad x 100 > median x 5 */
int bench_stats_noisy(const struct bench_stats *s);
/* 1 when any of the n samples is under BENCH_TOO_SHORT_NS */
int bench_stats_too_short(const uint64_t *samples, unsigned n);
/* units per second = units x 10^9 / ns, floor, with no intermediate that can overflow; 0 on success, 1 when ns is outside 1 to BENCH_NS_MAX or the result does not fit a u64 (nothing written) */
int bench_rate(uint64_t units, uint64_t ns, uint64_t *out);
/* v rounded half up to 3 significant figures (a value below 1000 is unchanged); 0 on success, 1 when the rounded value would not fit a u64 (nothing written) */
int bench_round3(uint64_t v, uint64_t *out);
/* the edge cases of the above: prints BENCH_STATS NAME ok|FAIL lines, returns 0 only when every line is ok */
int bench_stats_selftest(void);

/* ---- bench_clock.c: the clock behind a function pointer ---- */

struct bench_clock {
    const char *name;                                    /* "monotonic" or "canned" */
    int (*read)(struct bench_clock *c, uint64_t *ns);    /* 0 and the reading in nanoseconds, else nonzero with why set */
    const char *why;                                     /* the reason of the last failure, a static string */
    uint64_t list[2u * BENCH_CANNED_MAX];                /* the canned readings: a start and an end per iteration */
    unsigned count;                                      /* readings in list */
    unsigned pos;                                        /* next reading to give */
    unsigned iterations;                                 /* iterations the spec described (count / 2) */
};

/* the real clock: clock_gettime(CLOCK_MONOTONIC); 0 on success, 1 when it cannot be read, goes backwards in a probe, or its measured resolution is coarser than 1 ms (c->why says which) */
int bench_clock_real(struct bench_clock *c);
/*
 * A canned clock for the tests. SPEC is a comma list of items, each an iteration whose end reading is D ns after its start reading: D, or DxK for K such iterations in a row, with D a decimal of at most 15 digits and K 1 to 64; a
 * leading minus (-D) makes an iteration whose end reading is D ns BEFORE its start (a clock that goes backwards) and 0 makes one of zero length. The start readings are 10^9 ns apart from one another. 0 on success, 1 for an unknown token,
 * a number out of range or more than BENCH_CANNED_MAX iterations (c->why says which).
 */
int bench_clock_canned(struct bench_clock *c, const char *spec);

#endif
