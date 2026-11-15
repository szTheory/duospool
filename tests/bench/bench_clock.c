/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * bench_clock.c - the one place of ds_bench that reads a clock (plan 06-08; D-271). The monotonic clock is clock_gettime(CLOCK_MONOTONIC), which needs _POSIX_C_SOURCE 200809L under strict C11; the define is here and in no other file of the
 * benchmark. Everything else reaches a clock only through struct bench_clock, so a test can hand ds_bench a canned clock (a list of readings) and exercise the statistics, the record and the refusals at no cost in time.
 * A clock that cannot be read, that goes backwards in the probe or whose measured resolution is coarser than 1 ms is refused here (BENCH_CLOCK, exit 2 in the tool): a timing taken with it would mean nothing.
 */
#define _POSIX_C_SOURCE 200809L

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#include "bench.h"

#define PROBE_READS 2000000u          /* the most reads of the resolution probe */
#define PROBE_MAX_DELTA_NS 1000000u   /* a step above 1 ms is a clock too coarse to time a run of milliseconds */
#define CANNED_FIRST_START 1000000000u
#define CANNED_GAP_NS 1000000000u     /* the start readings of two canned iterations are this far apart */
#define CANNED_MAX_DIGITS 15u

static int read_monotonic(struct bench_clock *c, uint64_t *ns)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0 || ts.tv_sec < 0 || ts.tv_nsec < 0 || ts.tv_nsec >= 1000000000L) {
        c->why = "clock_gettime(CLOCK_MONOTONIC) failed or gave a value out of range";
        return 1;
    }
    if ((uint64_t)ts.tv_sec > (UINT64_MAX - 999999999u) / 1000000000u) {
        c->why = "the monotonic clock value does not fit nanoseconds in a u64";
        return 1;
    }
    *ns = (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
    return 0;
}

int bench_clock_real(struct bench_clock *c)
{
    uint64_t first;
    uint64_t prev;
    uint64_t now;
    unsigned i;

    memset(c, 0, sizeof *c);
    c->name = "monotonic";
    c->read = read_monotonic;
    if (read_monotonic(c, &first) != 0) {
        return 1;
    }
    prev = first;
    /* the probe: successive reads never go back, and the value moves by at most 1 ms within a bounded number of reads (the measured resolution) */
    for (i = 0u; i < PROBE_READS; i++) {
        if (read_monotonic(c, &now) != 0) {
            return 1;
        }
        if (now < prev) {
            c->why = "the monotonic clock went backwards in the probe";
            return 1;
        }
        prev = now;
        if (now != first) {
            if (now - first > (uint64_t)PROBE_MAX_DELTA_NS) {
                c->why = "the measured resolution of the monotonic clock is coarser than 1 ms";
                return 1;
            }
            return 0;
        }
    }
    c->why = "the monotonic clock did not move in the probe: its resolution is coarser than 1 ms";
    return 1;
}

static int read_canned(struct bench_clock *c, uint64_t *ns)
{
    if (c->pos >= c->count) {
        c->why = "the canned clock holds no more readings";
        return 1;
    }
    *ns = c->list[c->pos];
    c->pos++;
    return 0;
}

/* a decimal of 1 to CANNED_MAX_DIGITS digits at s[0..len): 0 and the value, or 1 */
static int number(const char *s, size_t len, uint64_t *out)
{
    uint64_t v = 0u;
    size_t i;

    if (len < 1u || len > (size_t)CANNED_MAX_DIGITS) {
        return 1;
    }
    for (i = 0u; i < len; i++) {
        if (s[i] < '0' || s[i] > '9') {
            return 1;
        }
        v = v * 10u + (uint64_t)(s[i] - '0');
    }
    *out = v;
    return 0;
}

int bench_clock_canned(struct bench_clock *c, const char *spec)
{
    const char *p = spec;
    unsigned it = 0u;

    memset(c, 0, sizeof *c);
    c->name = "canned";
    c->read = read_canned;
    if (spec == NULL || spec[0] == '\0' || strlen(spec) > 512u) {
        c->why = "the canned clock spec is empty or longer than 512 characters";
        return 1;
    }
    for (;;) {
        const char *end = strchr(p, ',');
        size_t len = end != NULL ? (size_t)(end - p) : strlen(p);
        const char *x = memchr(p, 'x', len);
        int back = 0;
        uint64_t d = 0u;
        uint64_t k = 1u;
        const char *num = p;
        size_t nlen = x != NULL ? (size_t)(x - p) : len;
        uint64_t j;

        if (nlen > 0u && num[0] == '-') {
            back = 1;
            num++;
            nlen--;
        }
        if (number(num, nlen, &d) != 0) {
            c->why = "an item of the canned clock spec is not D, DxK or -D with D a decimal of at most 15 digits";
            return 1;
        }
        if (x != NULL && (number(x + 1, len - (size_t)(x - p) - 1u, &k) != 0 || k < 1u || k > (uint64_t)BENCH_CANNED_MAX)) {
            c->why = "the repeat count K of an item DxK of the canned clock spec is not 1 to 64";
            return 1;
        }
        for (j = 0u; j < k; j++) {
            uint64_t start;

            if (it >= BENCH_CANNED_MAX) {
                c->why = "the canned clock spec describes more than 64 iterations";
                return 1;
            }
            start = (uint64_t)CANNED_FIRST_START + (uint64_t)it * (uint64_t)CANNED_GAP_NS;
            c->list[2u * it] = start;
            if (back) {
                c->list[2u * it + 1u] = d >= start ? 0u : start - d;
            } else {
                c->list[2u * it + 1u] = start + d;
            }
            it++;
        }
        if (end == NULL) {
            break;
        }
        p = end + 1;
    }
    c->count = 2u * it;
    c->iterations = it;
    return 0;
}
