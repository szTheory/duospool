/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * script.h - the .dsin input script and its one parser (plan 06-02; D-256, D-257, T-06-05 to T-06-07). A deliberate, recorded exception to D-40 and D-51 (hand-edited data is read by one sh and awk parser): the headless runner must work with no sh and no awk,
 * so the runner reads a user script with the C parser below, and the committed twins of the five pad scripts are compared with the awk flattener on every gate run (tests/conformance/scriptkinds.c), so the two parsers cannot drift unseen.
 *
 * The format (ASCII, LF only, at most 65,536 bytes and 160 characters per line, at most 1,024 events):
 *   duospool-input 1          the first line, exactly this text
 *   AT PORT button...         one line per event: AT is a decimal number of master clocks (1 to 20 digits, at most 18446744073709551615), PORT is 1 to 5,
 *                             the buttons are i ii select run up right down left, each at most once, in any order, separated by single spaces, or the one word none alone
 *   end                       the last line, so that a truncated file never reads as a smaller script
 * Every line, the end line included, ends with LF. The mask of an event is the CD BIOS layout of ds_core.h (i 1, ii 2, select 4, run 8, up 16, right 32, down 64, left 128; none is 0).
 *
 * This parser judges the text only. The meaning of a schedule (a populated port, UP with DOWN, the order and the lateness of the times) stays with ds_input_push and its refusals (src/core/input_refusals.def): a script that parses may still be refused there, and there is
 * no second rule set. The error set is closed (script_refusals.def); the error reported is the first of a fixed order of passes, which that file lists.
 *
 * ds_script_parse is pure and total: no allocation, no file or stream, no clock, no environment, no function of the C library; the numbers are read digit by digit with an overflow check; the buffer is data of exactly len bytes with no terminator assumed and is never read past len;
 * the same bytes give the same result on every call. Evidence tier E0 (a mechanism, not a claim about any pad or any hardware).
 */
#ifndef DS_SCRIPT_H
#define DS_SCRIPT_H

#include <stddef.h>
#include <stdint.h>

/* the limits of a script (D-256); the event limit is the core's DS_INPUT_MAX and the port limit its DS_PORT_COUNT, which script.c asserts */
#define DS_SCRIPT_MAX_BYTES 65536u
#define DS_SCRIPT_MAX_EVENTS 1024u
#define DS_SCRIPT_MAX_LINE 160u
#define DS_SCRIPT_PORTS 5u

/* one parsed event: from machine time at (master clocks) the pad on port (1 to 5) holds exactly the buttons of mask. The layout equals the core's struct ds_input_event, which script.c asserts, and it has no padding */
struct ds_script_event {
    uint64_t at;
    uint32_t port;
    uint32_t mask;
};
_Static_assert(sizeof(struct ds_script_event) == 16u, "struct ds_script_event has padding");

/* why a parse was refused: code is a DS_SCRIPTREF_ value (0 when accepted) and line is 1-based, 0 when no line is meant (a script that is too large) or when accepted */
struct ds_script_error {
    uint32_t code;
    uint32_t line;
};
_Static_assert(sizeof(struct ds_script_error) == 8u, "struct ds_script_error has padding");

/* the closed error set, built from script_refusals.def: DS_SCRIPTREF_too_large = 1 and so on. The name table has DS_SCRIPTREF_SLOTS slots (a row numbered at or above it fails to compile in script.c) */
enum ds_script_code {
    DS_SCRIPT_OK = 0,
#define DS_SCRIPTREF(name, number) DS_SCRIPTREF_##name = number,
#include "script_refusals.def"
#undef DS_SCRIPTREF
    DS_SCRIPTREF_SLOTS = 16
};

/* the name of an error code as script.NAME, or NULL for 0 (accepted) and for a code that is not a row of script_refusals.def */
const char *ds_script_error_name(uint32_t code);

/*
 * Parse the script of len bytes at buf. Returns 0 when accepted and otherwise the DS_SCRIPTREF_ code of the first error; err (when not NULL) receives the code and the 1-based line, and *n (when not NULL) the number of events written, 0 on every error.
 * At most min(cap, DS_SCRIPT_MAX_EVENTS) events are accepted: one more is too_many, and ev (NULL is a cap of 0) is written only below that limit. After an error the entries of ev below the limit may have been written and mean nothing: look at *n and the return value.
 * A NULL buf is an empty buffer. No other argument is required: NULL err and NULL n are allowed.
 */
uint32_t ds_script_parse(const uint8_t *buf, size_t len, struct ds_script_event *ev, uint32_t cap, uint32_t *n, struct ds_script_error *err);

#endif
