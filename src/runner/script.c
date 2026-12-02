/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * script.c - ds_script_parse, the one parser of the .dsin input script (plan 06-02; D-256, D-257, T-06-05 to T-06-07). The format, the limits and the contract are in script.h, the closed error set and its order in script_refusals.def.
 * The order of the passes (the first error found is the error reported), pinned by the precedence rows of tests/conformance/scriptkinds.c:
 *   1  size: a length above 65,536 is too_large at line 0 (a length of exactly 65,536 passes this pass)
 *   2  bytes: any byte outside 0x20 to 0x7E other than LF and CR is non_ascii at its line (NUL, TAB and 0x7F included; CR is deliberately outside this class so that the next pass can see it)
 *   3  carriage returns: the first CR is cr at its line
 *   4  line lengths: a line of more than 160 characters, its LF not counted, is line_too_long
 *   5  the header: line 1 must be exactly the text duospool-input 1 (an empty buffer is this error at line 1)
 *   6  the event lines in order, up to the first line that is exactly end: an empty line, a leading, trailing or doubled space and a line with fewer than three fields are syntax; then the AT field (number), the PORT field (port), the button tokens left to right (button, duplicate_button)
 *   7  the event count against min(cap, 1,024): too_many, at the line of the first event past the limit
 *   8  the end line: none that is terminated by LF is no_end (a missing final LF is this case; the line is the number of LF bytes plus one)
 *   9  any byte after the LF of the end line is trailing, at the line after it
 * Planner choices where the decision text is silent: the last segment of a buffer that does not end in LF is a line for the length pass and the byte passes, but it is never an event line (a script that stops there is no_end, or trailing when end came before it); a field that is not made
 * of digits is the error of its own field (number for AT, port for PORT, button for a token), the structure of the line (syntax) being judged first.
 * Numbers: the AT field is read one digit at a time into an unsigned 64-bit value, and before every step it is checked that value times ten plus the digit still fits (the test is made by dividing the room that is left, so no wider type is assumed); the PORT field keeps its value only up
 * to six. No function of the C library is used for any of it, and no string function either: the buffer is data with an explicit length, compared byte by byte.
 */
#include <stddef.h>
#include <stdint.h>

#include "ds_core.h"
#include "script.h"

/* the one place that ties the limits of a script to the core's: a drift of either side fails the build, never a run */
_Static_assert((uint32_t)DS_SCRIPT_MAX_EVENTS == (uint32_t)DS_INPUT_MAX, "the event limit of a script is not the core's input limit");
_Static_assert((uint32_t)DS_SCRIPT_PORTS == (uint32_t)DS_PORT_COUNT, "the port limit of a script is not the core's port count");
_Static_assert(sizeof(struct ds_script_event) == sizeof(struct ds_input_event), "struct ds_script_event is not the size of struct ds_input_event");
_Static_assert(offsetof(struct ds_script_event, at) == offsetof(struct ds_input_event, at), "ds_script_event.at is not where ds_input_event.at is");
_Static_assert(offsetof(struct ds_script_event, port) == offsetof(struct ds_input_event, port), "ds_script_event.port is not where ds_input_event.port is");
_Static_assert(offsetof(struct ds_script_event, mask) == offsetof(struct ds_input_event, mask), "ds_script_event.mask is not where ds_input_event.mask is");

/* the error names, generated from script_refusals.def: slot 0 and every slot past the last row stay NULL */
#define DS_SCRIPTREF(name, number) [number] = "script." #name,
static const char *const script_names[DS_SCRIPTREF_SLOTS] = {
#include "script_refusals.def"
};
#undef DS_SCRIPTREF

/* the slot ceiling: the rows are numbered 1..N without a gap or a reuse, so N is the row count and must leave a slot below DS_SCRIPTREF_SLOTS */
#define DS_SCRIPTREF(name, number) +1
enum { DS_SCRIPTREF_ROWS = 0
#include "script_refusals.def"
};
#undef DS_SCRIPTREF
_Static_assert(DS_SCRIPTREF_ROWS < (int)DS_SCRIPTREF_SLOTS, "script_refusals.def has more rows than DS_SCRIPTREF_SLOTS slots");

const char *ds_script_error_name(uint32_t code)
{
    return code < (uint32_t)DS_SCRIPTREF_SLOTS ? script_names[code] : NULL;
}

/* the eight button names and their bits in the CD BIOS mask layout of ds_core.h */
struct button_name {
    const char *text;
    size_t len;
    uint32_t bit;
};

static const struct button_name buttons[8] = {
    {"i", 1u, 0x01u}, {"ii", 2u, 0x02u}, {"select", 6u, 0x04u}, {"run", 3u, 0x08u}, {"up", 2u, 0x10u}, {"right", 5u, 0x20u}, {"down", 4u, 0x40u}, {"left", 4u, 0x80u},
};

/* 1 when the n bytes at s are exactly the text of length len */
static int same_text(const uint8_t *s, size_t n, const char *text, size_t len)
{
    size_t i;

    if (n != len) {
        return 0;
    }
    for (i = 0u; i < len; i++) {
        if (s[i] != (uint8_t)text[i]) {
            return 0;
        }
    }
    return 1;
}

/* the AT field: 1 to 20 digits and a value that fits 64 bits, one digit at a time; 0 on success */
static int read_at(const uint8_t *s, size_t n, uint64_t *out)
{
    uint64_t v = 0u;
    size_t i;

    if (n == 0u || n > 20u) {
        return -1;
    }
    for (i = 0u; i < n; i++) {
        uint64_t digit;

        if (s[i] < (uint8_t)'0' || s[i] > (uint8_t)'9') {
            return -1;
        }
        digit = (uint64_t)(s[i] - (uint8_t)'0');
        if (v > (UINT64_MAX - digit) / UINT64_C(10)) {
            return -1; /* value times ten plus the digit would not fit */
        }
        v = v * UINT64_C(10) + digit;
    }
    *out = v;
    return 0;
}

/* the PORT field: digits only with a value of 1 to 5 (leading zeros are digits); a value past 5 is kept as 6, so a long field cannot overflow; 0 on success */
static int read_port(const uint8_t *s, size_t n, uint32_t *out)
{
    uint32_t v = 0u;
    size_t i;

    if (n == 0u) {
        return -1;
    }
    for (i = 0u; i < n; i++) {
        if (s[i] < (uint8_t)'0' || s[i] > (uint8_t)'9') {
            return -1;
        }
        v = v * 10u + (uint32_t)(s[i] - (uint8_t)'0');
        if (v > DS_SCRIPT_PORTS) {
            v = DS_SCRIPT_PORTS + 1u;
        }
    }
    if (v < 1u || v > DS_SCRIPT_PORTS) {
        return -1;
    }
    *out = v;
    return 0;
}

/* the button tokens in [s, s + n), one or more separated by single spaces (the structure is already judged): the mask, or the code of the first bad token (button or duplicate_button) */
static uint32_t read_buttons(const uint8_t *s, size_t n, uint32_t *mask)
{
    size_t ntok = 1u;
    size_t p;
    uint32_t held = 0u;

    for (p = 0u; p < n; p++) {
        if (s[p] == (uint8_t)' ') {
            ntok++;
        }
    }
    p = 0u;
    while (p <= n) {
        size_t e = p;
        size_t k;
        int found = 0;

        while (e < n && s[e] != (uint8_t)' ') {
            e++;
        }
        if (same_text(s + p, e - p, "none", 4u)) {
            if (ntok != 1u) {
                return (uint32_t)DS_SCRIPTREF_button; /* none beside another token */
            }
            found = 1;
        }
        for (k = 0u; k < 8u && !found; k++) {
            if (same_text(s + p, e - p, buttons[k].text, buttons[k].len)) {
                if ((held & buttons[k].bit) != 0u) {
                    return (uint32_t)DS_SCRIPTREF_duplicate_button;
                }
                held |= buttons[k].bit;
                found = 1;
            }
        }
        if (!found) {
            return (uint32_t)DS_SCRIPTREF_button;
        }
        p = e + 1u;
    }
    *mask = held;
    return 0u;
}

/* one event line of n bytes at s (no LF): the event, or the code of its first error */
static uint32_t read_event(const uint8_t *s, size_t n, struct ds_script_event *out)
{
    size_t spaces = 0u;
    size_t a_end = 0u;
    size_t p_end;
    size_t i;
    uint64_t at = 0u;
    uint32_t port = 0u;
    uint32_t mask = 0u;
    uint32_t code;

    if (n == 0u || s[0] == (uint8_t)' ' || s[n - 1u] == (uint8_t)' ') {
        return (uint32_t)DS_SCRIPTREF_syntax;
    }
    for (i = 0u; i < n; i++) {
        if (s[i] == (uint8_t)' ') {
            if (i > 0u && s[i - 1u] == (uint8_t)' ') {
                return (uint32_t)DS_SCRIPTREF_syntax; /* a doubled space */
            }
            if (spaces == 0u) {
                a_end = i;
            }
            spaces++;
        }
    }
    if (spaces < 2u) {
        return (uint32_t)DS_SCRIPTREF_syntax; /* no PORT or no button list */
    }
    p_end = a_end + 1u;
    while (s[p_end] != (uint8_t)' ') {
        p_end++; /* a second space exists (spaces >= 2), so this ends inside the line */
    }
    if (read_at(s, a_end, &at) != 0) {
        return (uint32_t)DS_SCRIPTREF_number;
    }
    if (read_port(s + a_end + 1u, p_end - a_end - 1u, &port) != 0) {
        return (uint32_t)DS_SCRIPTREF_port;
    }
    code = read_buttons(s + p_end + 1u, n - p_end - 1u, &mask);
    if (code != 0u) {
        return code;
    }
    out->at = at;
    out->port = port;
    out->mask = mask;
    return 0u;
}

static uint32_t refuse(uint32_t code, uint32_t line, uint32_t *n, struct ds_script_error *err)
{
    if (n != NULL) {
        *n = 0u;
    }
    if (err != NULL) {
        err->code = code;
        err->line = line;
    }
    return code;
}

uint32_t ds_script_parse(const uint8_t *buf, size_t len, struct ds_script_event *ev, uint32_t cap, uint32_t *n, struct ds_script_error *err)
{
    static const char header[] = "duospool-input 1";
    size_t i;
    size_t start;
    size_t pos;
    uint32_t line;
    uint32_t lf_lines; /* the number of LF bytes plus one */
    uint32_t limit;
    uint32_t count = 0u;
    uint32_t over_line = 0u;
    uint32_t end_line = 0u;
    size_t end_pos = 0u;
    int have_end = 0;

    if (n != NULL) {
        *n = 0u;
    }
    if (err != NULL) {
        err->code = 0u;
        err->line = 0u;
    }
    if (buf == NULL) {
        len = 0u;
    }
    if (ev == NULL) {
        cap = 0u;
    }
    limit = cap < DS_SCRIPT_MAX_EVENTS ? cap : DS_SCRIPT_MAX_EVENTS;

    /* 1 size */
    if (len > (size_t)DS_SCRIPT_MAX_BYTES) {
        return refuse((uint32_t)DS_SCRIPTREF_too_large, 0u, n, err);
    }
    /* 2 bytes */
    line = 1u;
    for (i = 0u; i < len; i++) {
        if (buf[i] == (uint8_t)'\n') {
            line++;
        } else if (buf[i] != (uint8_t)'\r' && (buf[i] < (uint8_t)0x20 || buf[i] > (uint8_t)0x7E)) {
            return refuse((uint32_t)DS_SCRIPTREF_non_ascii, line, n, err);
        }
    }
    lf_lines = line;
    /* 3 carriage returns */
    line = 1u;
    for (i = 0u; i < len; i++) {
        if (buf[i] == (uint8_t)'\n') {
            line++;
        } else if (buf[i] == (uint8_t)'\r') {
            return refuse((uint32_t)DS_SCRIPTREF_cr, line, n, err);
        }
    }
    /* 4 line lengths: the last segment is a line even when no LF ends it */
    line = 1u;
    start = 0u;
    for (i = 0u; i <= len; i++) {
        if (i == len || buf[i] == (uint8_t)'\n') {
            if (i - start > (size_t)DS_SCRIPT_MAX_LINE) {
                return refuse((uint32_t)DS_SCRIPTREF_line_too_long, line, n, err);
            }
            start = i + 1u;
            line++;
        }
    }
    /* 5 the header: line 1 is [0, pos) and pos is its LF, or len when no LF ends it */
    pos = 0u;
    while (pos < len && buf[pos] != (uint8_t)'\n') {
        pos++;
    }
    if (!same_text(buf, pos, header, sizeof header - 1u)) {
        return refuse((uint32_t)DS_SCRIPTREF_header, 1u, n, err);
    }
    /* 6 the event lines, each LF-terminated, up to the end line; pos is the LF that ends the line before */
    line = 1u;
    while (pos < len) {
        size_t s = pos + 1u;
        size_t e = s;
        struct ds_script_event one;
        uint32_t code;

        line++;
        while (e < len && buf[e] != (uint8_t)'\n') {
            e++;
        }
        if (e >= len) {
            break; /* a last segment with no LF: never an event line, and not an end line either */
        }
        if (same_text(buf + s, e - s, "end", 3u)) {
            have_end = 1;
            end_line = line;
            end_pos = e;
            break;
        }
        code = read_event(buf + s, e - s, &one);
        if (code != 0u) {
            return refuse(code, line, n, err);
        }
        if (count < limit) {
            ev[count] = one;
        } else if (over_line == 0u) {
            over_line = line;
        }
        count++;
        pos = e;
    }
    /* 7 the event count */
    if (count > limit) {
        return refuse((uint32_t)DS_SCRIPTREF_too_many, over_line, n, err);
    }
    /* 8 the end line */
    if (!have_end) {
        return refuse((uint32_t)DS_SCRIPTREF_no_end, lf_lines, n, err);
    }
    /* 9 text after the end line */
    if (end_pos + 1u < len) {
        return refuse((uint32_t)DS_SCRIPTREF_trailing, end_line + 1u, n, err);
    }
    if (n != NULL) {
        *n = count;
    }
    return 0u;
}
