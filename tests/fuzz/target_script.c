/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * target_script.c - ds_fuzz_script, the fuzz target of the .dsin input script (plan 06-07; D-265, D-266 as ruled by D-279 and corrected by D-281). TEST CODE. The input is the script text itself, cut to 4096 bytes and
 * handed to ds_script_parse in a buffer that is exactly its length and NOT NUL-terminated, so a read past the end is a heap-buffer-overflow. Evidence tier E0: it can only crash or break an invariant.
 * Invariants on every exec:
 *   parse twice, into event arrays poisoned with different bytes, gives the same code, the same line, the same count and (when accepted) the same events; a refusal has a name and a line that is at most the number of
 *   lines of the text (the LF count plus one), a refusal reports no events, and an accepted parse reports no error;
 *   an accepted event list is pushed with duospool_input_push on a machine freshly booted from the all-zero 256 KiB image, and the answer is success or a typed refusal with a name in the INPUT domain; a refusal leaves the
 *   whole machine block byte-identical (no write on refusal); a success is followed by a run to 20,000 master clocks that is not refused;
 *   the prediction (D-279 b as corrected by D-281): when every event is on port 1 (the populated port of the profile), no event presses UP with DOWN or LEFT with RIGHT, and the times STRICTLY increase, the push must
 *   succeed, so the parser is at least as strict as the core where the three decidable rules of the core hold. The literal "every accepted event is accepted by the core" cannot hold (a port other than 1 is refused by
 *   design), and two events at one time on one port are refused with input.order, so equal times are outside the predictable set: such a script must still answer success or a typed refusal, never a crash.
 * A script that the parser refuses is not pushed (the push item of the REPLAY line is "none").
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duospool/duospool.h"
#include "fuzz.h"
#include "script.h"

#define IMAGE_BYTES 262144u
#define RUN_MCLK UINT64_C(20000)
#define POISON_A 0xA5
#define POISON_B 0x5A
#define PAD_UP 0x10u
#define PAD_RIGHT 0x20u
#define PAD_DOWN 0x40u
#define PAD_LEFT 0x80u

static const duospool_binding default_bind[7] = {
    {"io_1000_d6_value", "1"}, {"io_1000_d7_value", "1"}, {"lines_per_frame", "262"}, {"psg_tick_divisor", "6"}, {"content_byte_order", "pce"}, {"content_copier_header", "refuse"}, {"powerup_policy", "zero"},
};

/* the image that every exec boots: all zero, 256 KiB, a static object (test code may hold writable state) */
static uint8_t zero_image[IMAGE_BYTES];

/* the events of a parse are compared with these two arrays, poisoned differently, so an event that the parser did not write shows */
static struct ds_script_event ev_a[DS_SCRIPT_MAX_EVENTS];
static struct ds_script_event ev_b[DS_SCRIPT_MAX_EVENTS];
static duospool_input_event push_ev[DS_SCRIPT_MAX_EVENTS];

/* the number of lines of a text: the LF count plus one (an unterminated last line is a line) */
static uint32_t line_count(const uint8_t *buf, size_t len)
{
    uint32_t lines = 1u;
    size_t i;

    for (i = 0u; i < len; i++) {
        if (buf[i] == (uint8_t)'\n') {
            lines++;
        }
    }
    return lines;
}

/* is this list inside the set where the core's three decidable rules say that the push succeeds? */
static int predictable(const struct ds_script_event *ev, uint32_t n)
{
    uint32_t i;

    for (i = 0u; i < n; i++) {
        if (ev[i].port != 1u || (ev[i].mask & (PAD_UP | PAD_DOWN)) == (PAD_UP | PAD_DOWN) || (ev[i].mask & (PAD_LEFT | PAD_RIGHT)) == (PAD_LEFT | PAD_RIGHT)) {
            return 0;
        }
        if (i > 0u && ev[i].at <= ev[i - 1u].at) {
            return 0;
        }
    }
    return 1;
}

/* boot the all-zero image, push the list, and judge the answer; returns an invariant text or NULL. The machine memory is allocated here and freed here */
static const char *push_and_run(const struct ds_script_event *ev, uint32_t n)
{
    const size_t align = duospool_machine_align();
    const size_t size = duospool_machine_size();
    const size_t block_len = ((size + align - 1u) / align) * align;
    uint8_t *mem;
    uint8_t *copy;
    duospool_boot_request rq;
    duospool_boot_result res;
    duospool_run_request run_rq;
    duospool_run_result run_res;
    const char *why = NULL;
    uint32_t st;
    uint32_t i;

    mem = (uint8_t *)aligned_alloc(align, block_len);
    copy = (uint8_t *)malloc(size);
    if (mem == NULL || copy == NULL) {
        free(mem);
        free(copy);
        return "the harness could not allocate the machine memory";
    }
    memset(mem, POISON_A, block_len);
    memset(&rq, 0, sizeof rq);
    rq.struct_size = (uint32_t)sizeof rq;
    rq.profile_id = "pce-hucard-2btn";
    rq.profile_rev = 1u;
    rq.binding_count = 7u;
    rq.bindings = default_bind;
    rq.mapper = "plain";
    rq.byte_order = DUOSPOOL_BYTE_ORDER_PCE;
    rq.header = DUOSPOOL_HEADER_NONE;
    rq.content = zero_image;
    rq.length = IMAGE_BYTES;
    memset(&res, POISON_A, sizeof res);
    st = duospool_boot(mem, size, &rq, &res);
    if (st != DUOSPOOL_OK || res.machine == NULL) {
        why = "the harness could not boot the all-zero 256 KiB image";
        goto done;
    }
    for (i = 0u; i < n; i++) {
        push_ev[i].at = ev[i].at;
        push_ev[i].port = ev[i].port;
        push_ev[i].mask = ev[i].mask;
    }
    memcpy(copy, mem, size);
    st = duospool_input_push(res.machine, n != 0u ? push_ev : NULL, n);
    if (st != DUOSPOOL_OK) {
        ds_fuzz_last.push = duospool_refusal_name(st);
        if (ds_fuzz_last.push == NULL || DUOSPOOL_STATUS_DOMAIN(st) != DUOSPOOL_DOMAIN_INPUT) {
            ds_fuzz_last.push = "none";
            why = "a refused push has no name in the INPUT domain";
        } else if (memcmp(copy, mem, size) != 0) {
            why = "a refused push wrote into the machine";
        } else if (predictable(ev, n)) {
            why = "the push of a port-1 script of valid combinations with strictly increasing times was refused (D-281)";
        }
        goto done;
    }
    ds_fuzz_last.push = "ok";
    memset(&run_rq, 0, sizeof run_rq);
    run_rq.struct_size = (uint32_t)sizeof run_rq;
    run_rq.until_mclk = RUN_MCLK;
    st = duospool_run(res.machine, &run_rq, &run_res);
    if (st != DUOSPOOL_OK || run_res.reason != DUOSPOOL_RUN_UNTIL || run_res.machine_time < RUN_MCLK) {
        why = "a bounded run after an accepted push was refused or ended early";
    }

done:
    free(copy);
    free(mem);
    return why;
}

int ds_fuzz_script(const uint8_t *d, size_t n)
{
    struct ds_script_error err_a;
    struct ds_script_error err_b;
    uint32_t count_a = 0xA5A5A5A5u;
    uint32_t count_b = 0x5A5A5A5Au;
    uint32_t code_a;
    uint32_t code_b;
    uint8_t *buf;
    const char *why;

    if (n > DS_FUZZ_INPUT_CAP) {
        n = DS_FUZZ_INPUT_CAP;
    }
    ds_fuzz_last.outcome = DS_FUZZ_OUT_NONE;
    ds_fuzz_last.boot = "none";
    ds_fuzz_last.parse = "none";
    ds_fuzz_last.push = "none";
    /* exactly n bytes, no terminator; a NULL pointer at size 0 is replaced by a valid one-byte allocation of which none is read */
    buf = (uint8_t *)malloc(n != 0u ? n : 1u);
    if (buf == NULL) {
        return ds_fuzz_fail("script", "the harness could not allocate the script buffer");
    }
    if (n != 0u) {
        memcpy(buf, d, n);
    }
    memset(ev_a, POISON_A, sizeof ev_a);
    memset(ev_b, POISON_B, sizeof ev_b);
    err_a.code = 0xA5A5A5A5u;
    err_a.line = 0xA5A5A5A5u;
    err_b.code = 0x5A5A5A5Au;
    err_b.line = 0x5A5A5A5Au;
    code_a = ds_script_parse(buf, n, ev_a, DS_SCRIPT_MAX_EVENTS, &count_a, &err_a);
    code_b = ds_script_parse(buf, n, ev_b, DS_SCRIPT_MAX_EVENTS, &count_b, &err_b);
    if (code_a != code_b || err_a.code != err_b.code || err_a.line != err_b.line || count_a != count_b || err_a.code != code_a) {
        free(buf);
        return ds_fuzz_fail("script", "parsing the same bytes twice gave different answers, or the returned code differs from the error code");
    }
    if (code_a != 0u) {
        ds_fuzz_last.outcome = DS_FUZZ_OUT_REFUSAL;
        ds_fuzz_last.parse = ds_script_error_name(code_a);
        if (ds_fuzz_last.parse == NULL) {
            ds_fuzz_last.parse = "none";
            free(buf);
            return ds_fuzz_fail("script", "a parse refusal has no name");
        }
        if (count_a != 0u || err_a.line > line_count(buf, n)) {
            free(buf);
            return ds_fuzz_fail("script", "a parse refusal reports events or a line beyond the last line of the text");
        }
        free(buf);
        return 0;
    }
    if (err_a.line != 0u || count_a > DS_SCRIPT_MAX_EVENTS || memcmp(ev_a, ev_b, (size_t)count_a * sizeof ev_a[0]) != 0) {
        free(buf);
        return ds_fuzz_fail("script", "an accepted parse reports a line, too many events, or events that differ between two parses");
    }
    ds_fuzz_last.outcome = DS_FUZZ_OUT_SCRIPT_OK;
    ds_fuzz_last.parse = "ok";
    free(buf);
    why = push_and_run(ev_a, count_a);
    if (why != NULL) {
        return ds_fuzz_fail("script", why);
    }
    return 0;
}
