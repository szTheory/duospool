/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * scriptkinds.c - the case kinds of the .dsin input script parser (plan 06-02; D-256, D-257, D-276, T-06-05 to T-06-07). Test code only, never installed. The parser is src/runner/script.c; its closed error set is src/runner/script_refusals.def.
 *   script_parse            a literal table of rows: each is a buffer (a string, or a recipe for the large and boundary buffers built in memory), the code and the 1-based line the parser must report, and for an accepted row the events written by hand from the grammar. Every
 *                           row is parsed twice with different poison in the event arrays and must give the same result. Besides the table: a cap of 0, a NULL buffer, event, count and error argument, events written only below the limit, and the names of the codes.
 *   script_refusal_coverage DEFERRED (D-86 pattern, evaluated after every other case): every member of script_refusals.def must have been observed, at least twice, by a script_parse row, the name table has no gap, and the limits are the 65,536 bytes, 1,024 events and 160 characters of D-256.
 *   script_twin             the .dsin twin of a pad script (tests/conformance/inputs/STEM.dsin) parsed by the C parser and compared field by field with the rows scripts/conformance-flatten --inputs printed for the TOML sibling, which the runner already loaded (the awk flattener is the oracle, so the two parsers cannot drift unseen),
 *                           plus two drift controls that show the comparator able to fail (plan 06-02 Task 2, T-06-06).
 * Evidence tier E0: the rows pin the decisions of D-256 and the order of the passes of script.c; they are not a claim about any pad, and the semantic rules of a schedule stay with ds_input_push (a parsed script may still be refused there).
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds_core.h"
#include "runner.h"
#include "script.h"

/* the closed set of codes is the 13 rows of script_refusals.def: a new row is a change of this file too */
_Static_assert((uint32_t)DS_SCRIPTREF_trailing == 13u, "script_refusals.def changed: update the rows and the name list of scriptkinds.c");
_Static_assert((uint32_t)DS_SCRIPTREF_SLOTS > (uint32_t)DS_SCRIPTREF_trailing, "no free slot after the last code");

#define HDR "duospool-input 1\n"

/* how a row's buffer is made: G_LIT the literal text; G_EVENTS the header, a events "I 1 run" (I = 0, 1, ...) and then the literal text; G_LINE the header, b events "0 1 run", a characters x and then the literal text; G_AFTER_END the header, the line end and a characters x with no LF;
 * G_BYTES a buffer of exactly a bytes (the header, the line end and then lines of x, the last one with no LF), with the byte put (when not 0) as its first filler byte; G_HDRLEN the header line padded with spaces to a characters, then the literal text */
enum { G_LIT, G_EVENTS, G_LINE, G_AFTER_END, G_BYTES, G_HDRLEN };

struct srow {
    const char *name;
    int gen;
    const char *text;
    size_t len;
    uint32_t a;
    uint32_t b;
    uint8_t put;
    uint32_t cap; /* the cap given to the parser, 0 for the default of INPUT_PARSE_MAX (more than the 1,024 limit) */
    uint32_t code;
    uint32_t line;
    uint32_t nev; /* an accepted literal row: the number of events written below */
    struct ds_script_event ev[5];
};

#define LIT(s) .gen = G_LIT, .text = s, .len = sizeof s - 1u
#define GEN(g, a_, b_, tail) .gen = g, .a = a_, .b = b_, .text = tail, .len = sizeof tail - 1u
#define REF(name_, line_) .code = (uint32_t)DS_SCRIPTREF_##name_, .line = line_

/* the rows; every event and every line number below is written by hand from the grammar of script.h, never computed with the parser */
static const struct srow rows[] = {
    /* ---- accepted ---- */
    {.name = "empty_script", LIT(HDR "end\n"), .nev = 0u},
    {.name = "one_event_run", LIT(HDR "0 1 run\nend\n"), .nev = 1u, .ev = {{0u, 1u, 8u}}},
    {.name = "all_eight_buttons", LIT(HDR "5 1 i ii select run up right down left\nend\n"), .nev = 1u, .ev = {{5u, 1u, 255u}}},
    {.name = "all_eight_reverse_order", LIT(HDR "255 5 left down right up run select ii i\nend\n"), .nev = 1u, .ev = {{255u, 5u, 255u}}},
    {.name = "none_alone", LIT(HDR "10 3 none\nend\n"), .nev = 1u, .ev = {{10u, 3u, 0u}}},
    {.name = "tokens_in_any_order", LIT(HDR "7 5 left i\nend\n"), .nev = 1u, .ev = {{7u, 5u, 129u}}},
    {.name = "single_buttons", LIT(HDR "1 1 i\n2 1 ii\n3 1 select\n4 1 run\n5 1 up\nend\n"), .nev = 5u, .ev = {{1u, 1u, 1u}, {2u, 1u, 2u}, {3u, 1u, 4u}, {4u, 1u, 8u}, {5u, 1u, 16u}}},
    {.name = "u64_maximum", LIT(HDR "18446744073709551615 1 run\nend\n"), .nev = 1u, .ev = {{UINT64_C(18446744073709551615), 1u, 8u}}},
    {.name = "u64_just_below_maximum", LIT(HDR "18446744073709551614 1 right\nend\n"), .nev = 1u, .ev = {{UINT64_C(18446744073709551614), 1u, 32u}}},
    {.name = "twenty_digits_with_leading_zeros", LIT(HDR "00000000000000000001 1 ii\nend\n"), .nev = 1u, .ev = {{1u, 1u, 2u}}},
    {.name = "port_with_leading_zero", LIT(HDR "7 01 select\nend\n"), .nev = 1u, .ev = {{7u, 1u, 4u}}},
    {.name = "five_ports", LIT(HDR "0 1 run\n0 2 run\n0 3 run\n0 4 run\n0 5 run\nend\n"), .nev = 5u, .ev = {{0u, 1u, 8u}, {0u, 2u, 8u}, {0u, 3u, 8u}, {0u, 4u, 8u}, {0u, 5u, 8u}}},
    {.name = "order_is_the_cores_business", LIT(HDR "9 1 run\n3 1 i\n3 1 ii\nend\n"), .nev = 3u, .ev = {{9u, 1u, 8u}, {3u, 1u, 1u}, {3u, 1u, 2u}}},
    {.name = "opposites_are_the_cores_business", LIT(HDR "1 1 up down\n2 1 left right\nend\n"), .nev = 2u, .ev = {{1u, 1u, 80u}, {2u, 1u, 160u}}},
    {.name = "events_1024", GEN(G_EVENTS, 1024u, 0u, "end\n"), .nev = 1024u},
    {.name = "events_1024_cap_1024", GEN(G_EVENTS, 1024u, 0u, "end\n"), .cap = 1024u, .nev = 1024u},
    {.name = "events_3_cap_3", LIT(HDR "1 1 i\n2 1 ii\n3 1 run\nend\n"), .cap = 3u, .nev = 3u, .ev = {{1u, 1u, 1u}, {2u, 1u, 2u}, {3u, 1u, 8u}}},
    /* ---- too_large (line 0): 65,536 bytes pass the size pass, one more does not ---- */
    {.name = "size_65536_passes_the_size_pass", GEN(G_BYTES, 65536u, 0u, ""), REF(trailing, 3u)},
    {.name = "too_large_65537", GEN(G_BYTES, 65537u, 0u, ""), REF(too_large, 0u)},
    {.name = "too_large_65538", GEN(G_BYTES, 65538u, 0u, ""), REF(too_large, 0u)},
    /* ---- header ---- */
    {.name = "header_empty_buffer", LIT(""), REF(header, 1u)},
    {.name = "header_lf_only", LIT("\n"), REF(header, 1u)},
    {.name = "header_version_2", LIT("duospool-input 2\nend\n"), REF(header, 1u)},
    {.name = "header_version_10", LIT("duospool-input 10\nend\n"), REF(header, 1u)},
    {.name = "header_capital_d", LIT("Duospool-input 1\nend\n"), REF(header, 1u)},
    {.name = "header_trailing_space", LIT("duospool-input 1 \nend\n"), REF(header, 1u)},
    {.name = "header_no_version", LIT("duospool-input\nend\n"), REF(header, 1u)},
    {.name = "header_one_x", LIT("duospool-input 1x\nend\n"), REF(header, 1u)},
    {.name = "header_is_end", LIT("end\nend\n"), REF(header, 1u)},
    {.name = "header_missing_event_first", LIT("0 1 run\nend\n"), REF(header, 1u)},
    {.name = "header_line_160_chars_wrong_text", GEN(G_HDRLEN, 160u, 0u, "\nend\n"), REF(header, 1u)},
    /* ---- non_ascii: a byte outside 0x20 to 0x7E other than LF and CR ---- */
    {.name = "non_ascii_nul", LIT(HDR "0 1 ru\0n\nend\n"), REF(non_ascii, 2u)},
    {.name = "non_ascii_tab", LIT(HDR "0\t1 run\nend\n"), REF(non_ascii, 2u)},
    {.name = "non_ascii_0x7f", LIT(HDR "0 1 run\x7f\nend\n"), REF(non_ascii, 2u)},
    {.name = "non_ascii_0x1f", LIT(HDR "0 1 run\x1f\nend\n"), REF(non_ascii, 2u)},
    {.name = "non_ascii_0x80", LIT(HDR "0 1 run\x80\nend\n"), REF(non_ascii, 2u)},
    {.name = "non_ascii_utf8_on_line_3", LIT(HDR "0 1 run\n\xc3\xa9\nend\n"), REF(non_ascii, 3u)},
    {.name = "non_ascii_in_the_header", LIT("duospool-input\xff 1\nend\n"), REF(non_ascii, 1u)},
    {.name = "non_ascii_nul_after_end", LIT(HDR "end\n\0"), REF(non_ascii, 3u)},
    {.name = "tilde_0x7e_is_ascii", LIT(HDR "~\nend\n"), REF(syntax, 2u)},
    /* ---- cr: the first carriage return ---- */
    {.name = "cr_crlf_file", LIT("duospool-input 1\r\nend\r\n"), REF(cr, 1u)},
    {.name = "cr_on_line_2", LIT(HDR "0 1 run\r\nend\n"), REF(cr, 2u)},
    {.name = "cr_inside_a_line", LIT(HDR "0 1\rrun\nend\n"), REF(cr, 2u)},
    {.name = "cr_lone_at_the_end", LIT(HDR "end\n\r"), REF(cr, 3u)},
    /* ---- line_too_long: 160 characters pass, 161 do not (the LF is not counted) ---- */
    {.name = "line_160_chars_is_a_syntax_error", GEN(G_LINE, 160u, 0u, "\nend\n"), REF(syntax, 2u)},
    {.name = "line_161_chars", GEN(G_LINE, 161u, 0u, "\nend\n"), REF(line_too_long, 2u)},
    {.name = "line_200_chars_after_an_event", GEN(G_LINE, 200u, 1u, "\nend\n"), REF(line_too_long, 3u)},
    {.name = "line_161_chars_unterminated_last_line", GEN(G_LINE, 161u, 0u, ""), REF(line_too_long, 2u)},
    {.name = "after_end_160_chars_is_trailing", GEN(G_AFTER_END, 160u, 0u, ""), REF(trailing, 3u)},
    {.name = "after_end_161_chars_is_too_long", GEN(G_AFTER_END, 161u, 0u, ""), REF(line_too_long, 3u)},
    {.name = "header_line_161_chars", GEN(G_HDRLEN, 161u, 0u, "\nend\n"), REF(line_too_long, 1u)},
    /* ---- syntax ---- */
    {.name = "syntax_empty_line", LIT(HDR "0 1 run\n\nend\n"), REF(syntax, 3u)},
    {.name = "syntax_one_field", LIT(HDR "5\nend\n"), REF(syntax, 2u)},
    {.name = "syntax_no_button_list", LIT(HDR "5 1\nend\n"), REF(syntax, 2u)},
    {.name = "syntax_leading_space", LIT(HDR " 5 1 run\nend\n"), REF(syntax, 2u)},
    {.name = "syntax_trailing_space", LIT(HDR "5 1 run \nend\n"), REF(syntax, 2u)},
    {.name = "syntax_double_space_after_at", LIT(HDR "5  1 run\nend\n"), REF(syntax, 2u)},
    {.name = "syntax_double_space_before_button", LIT(HDR "5 1  run\nend\n"), REF(syntax, 2u)},
    {.name = "syntax_only_a_space", LIT(HDR " \nend\n"), REF(syntax, 2u)},
    {.name = "syntax_end_with_trailing_space", LIT(HDR "end \n"), REF(syntax, 2u)},
    {.name = "syntax_uppercase_end", LIT(HDR "END\n"), REF(syntax, 2u)},
    {.name = "syntax_xend_is_not_end", LIT(HDR "0 1 run\nxend\n"), REF(syntax, 3u)},
    /* ---- number: the AT field ---- */
    {.name = "number_u64_maximum_plus_one", LIT(HDR "18446744073709551616 1 run\nend\n"), REF(number, 2u)},
    {.name = "number_u64_maximum_plus_ten", LIT(HDR "18446744073709551625 1 run\nend\n"), REF(number, 2u)},
    {.name = "number_twenty_nines", LIT(HDR "99999999999999999999 1 run\nend\n"), REF(number, 2u)},
    {.name = "number_21_digits", LIT(HDR "100000000000000000000 1 run\nend\n"), REF(number, 2u)},
    {.name = "number_21_zeros", LIT(HDR "000000000000000000000 1 run\nend\n"), REF(number, 2u)},
    {.name = "number_letters", LIT(HDR "abc 1 run\nend\n"), REF(number, 2u)},
    {.name = "number_negative", LIT(HDR "-1 1 run\nend\n"), REF(number, 2u)},
    {.name = "number_hex", LIT(HDR "0x10 1 run\nend\n"), REF(number, 2u)},
    {.name = "number_decimal_point", LIT(HDR "1.5 1 run\nend\n"), REF(number, 2u)},
    {.name = "number_digit_then_letter", LIT(HDR "12x 1 run\nend\n"), REF(number, 2u)},
    /* ---- port: the PORT field, 1 to 5 ---- */
    {.name = "port_0", LIT(HDR "5 0 run\nend\n"), REF(port, 2u)},
    {.name = "port_00", LIT(HDR "5 00 run\nend\n"), REF(port, 2u)},
    {.name = "port_6", LIT(HDR "5 6 run\nend\n"), REF(port, 2u)},
    {.name = "port_10", LIT(HDR "5 10 run\nend\n"), REF(port, 2u)},
    {.name = "port_a_letter", LIT(HDR "5 x run\nend\n"), REF(port, 2u)},
    {.name = "port_negative", LIT(HDR "5 -1 run\nend\n"), REF(port, 2u)},
    {.name = "port_26_digits", LIT(HDR "5 99999999999999999999999999 run\nend\n"), REF(port, 2u)},
    /* ---- button ---- */
    {.name = "button_unknown", LIT(HDR "5 1 bogus\nend\n"), REF(button, 2u)},
    {.name = "button_uppercase", LIT(HDR "5 1 RUN\nend\n"), REF(button, 2u)},
    {.name = "button_iii", LIT(HDR "5 1 iii\nend\n"), REF(button, 2u)},
    {.name = "button_prefix_of_a_name", LIT(HDR "5 1 sel\nend\n"), REF(button, 2u)},
    {.name = "button_second_token_bad", LIT(HDR "5 1 run bogus\nend\n"), REF(button, 2u)},
    {.name = "button_none_then_a_button", LIT(HDR "5 1 none run\nend\n"), REF(button, 2u)},
    {.name = "button_a_button_then_none", LIT(HDR "5 1 run none\nend\n"), REF(button, 2u)},
    {.name = "button_none_twice", LIT(HDR "5 1 none none\nend\n"), REF(button, 2u)},
    /* ---- duplicate_button ---- */
    {.name = "duplicate_run_twice", LIT(HDR "5 1 run run\nend\n"), REF(duplicate_button, 2u)},
    {.name = "duplicate_i_ii_i", LIT(HDR "5 1 i ii i\nend\n"), REF(duplicate_button, 2u)},
    {.name = "duplicate_up_up", LIT(HDR "5 1 up up\nend\n"), REF(duplicate_button, 2u)},
    {.name = "duplicate_after_all_eight", LIT(HDR "5 1 i ii select run up right down left i\nend\n"), REF(duplicate_button, 2u)},
    {.name = "duplicate_left_run_left", LIT(HDR "5 1 left run left\nend\n"), REF(duplicate_button, 2u)},
    /* ---- too_many: 1,024 events pass, 1,025 do not; the line is that of the first event past the limit (event k is on line k + 1) ---- */
    {.name = "too_many_1025_events", GEN(G_EVENTS, 1025u, 0u, "end\n"), REF(too_many, 1026u)},
    {.name = "too_many_2000_events", GEN(G_EVENTS, 2000u, 0u, "end\n"), REF(too_many, 1026u)},
    {.name = "too_many_cap_3_four_events", LIT(HDR "1 1 i\n2 1 ii\n3 1 run\n4 1 up\nend\n"), .cap = 3u, REF(too_many, 5u)},
    {.name = "too_many_cap_1_two_events", LIT(HDR "1 1 i\n2 1 ii\nend\n"), .cap = 1u, REF(too_many, 3u)},
    /* ---- no_end: the line is the number of LF bytes plus one ---- */
    {.name = "no_end_after_an_event", LIT(HDR "0 1 run\n"), REF(no_end, 3u)},
    {.name = "no_end_header_with_lf", LIT(HDR), REF(no_end, 2u)},
    {.name = "no_end_header_without_lf", LIT("duospool-input 1"), REF(no_end, 1u)},
    {.name = "no_end_end_without_final_lf", LIT(HDR "end"), REF(no_end, 2u)},
    {.name = "no_end_unterminated_event", LIT(HDR "0 1 run"), REF(no_end, 2u)},
    {.name = "no_end_unterminated_bad_event_is_no_syntax_error", LIT(HDR "0 1"), REF(no_end, 2u)},
    {.name = "no_end_unterminated_end_after_events", LIT(HDR "0 1 run\n1 1 i\nend"), REF(no_end, 4u)},
    /* ---- trailing: the line after the end line ---- */
    {.name = "trailing_text_after_end", LIT(HDR "end\nx\n"), REF(trailing, 3u)},
    {.name = "trailing_empty_line_after_end", LIT(HDR "end\n\n"), REF(trailing, 3u)},
    {.name = "trailing_second_end", LIT(HDR "end\nend\n"), REF(trailing, 3u)},
    {.name = "trailing_unterminated_after_end", LIT(HDR "end\nx"), REF(trailing, 3u)},
    {.name = "trailing_event_after_end", LIT(HDR "0 1 run\nend\n0 1 run\n"), REF(trailing, 4u)},
    {.name = "trailing_a_bad_line_after_end_is_not_parsed", LIT(HDR "0 1 run\nend\nbogus bogus\n"), REF(trailing, 4u)},
    /* ---- precedence: one row per adjacent pair of passes, the earlier pass wins ---- */
    {.name = "prec_size_over_bytes", GEN(G_BYTES, 65537u, 0u, ""), .put = 0xFFu, REF(too_large, 0u)},
    {.name = "prec_bytes_over_size_65536", GEN(G_BYTES, 65536u, 0u, ""), .put = 0xFFu, REF(non_ascii, 3u)},
    {.name = "prec_bytes_over_cr_cr_first", LIT("duospool-input 1\r\n0 1 run\xff\nend\n"), REF(non_ascii, 2u)},
    {.name = "prec_bytes_over_cr_byte_first", LIT(HDR "0 1 run\xff\r\nend\n"), REF(non_ascii, 2u)},
    {.name = "prec_cr_over_length", GEN(G_LINE, 161u, 0u, "\r\nend\n"), REF(cr, 2u)},
    {.name = "prec_length_over_header", GEN(G_HDRLEN, 161u, 0u, "\nend\n"), REF(line_too_long, 1u)},
    {.name = "prec_header_over_lines", LIT("duospool-input 2\n\nend\n"), REF(header, 1u)},
    {.name = "prec_first_bad_line_wins", LIT(HDR "5 1 bogus\n5\nend\n"), REF(button, 2u)},
    {.name = "prec_syntax_over_number", LIT(HDR "abc  1 run\nend\n"), REF(syntax, 2u)},
    {.name = "prec_syntax_over_number_trailing_space", LIT(HDR "abc 1 run \nend\n"), REF(syntax, 2u)},
    {.name = "prec_syntax_over_port", LIT(HDR "5 9\nend\n"), REF(syntax, 2u)},
    {.name = "prec_number_over_port", LIT(HDR "abc 9 bogus\nend\n"), REF(number, 2u)},
    {.name = "prec_port_over_button", LIT(HDR "5 9 bogus\nend\n"), REF(port, 2u)},
    {.name = "prec_button_before_duplicate_by_token_order", LIT(HDR "5 1 bogus run run\nend\n"), REF(button, 2u)},
    {.name = "prec_duplicate_before_button_by_token_order", LIT(HDR "5 1 run run bogus\nend\n"), REF(duplicate_button, 2u)},
    {.name = "prec_lines_over_count", GEN(G_EVENTS, 1025u, 0u, "bogus\n"), REF(syntax, 1027u)},
    {.name = "prec_count_over_no_end", GEN(G_EVENTS, 1025u, 0u, ""), REF(too_many, 1026u)},
    {.name = "prec_count_over_trailing", GEN(G_EVENTS, 1025u, 0u, "end\nx\n"), REF(too_many, 1026u)},
    {.name = "prec_syntax_over_no_end", LIT(HDR "0 1 run\n\n"), REF(syntax, 3u)},
};

#define NROWS (sizeof rows / sizeof rows[0])

/* the rows that observed a code: the coverage kind wants every member of script_refusals.def seen at least twice */
static unsigned char sr_seen[DS_SCRIPTREF_SLOTS];

/* a bounded buffer builder */
struct bb {
    uint8_t *p;
    size_t cap;
    size_t len;
    int over;
};

static void bb_put(struct bb *b, const void *d, size_t n)
{
    if (b->len + n > b->cap) {
        b->over = 1;
        return;
    }
    if (n > 0u) {
        memcpy(b->p + b->len, d, n);
    }
    b->len += n;
}

static void bb_fill(struct bb *b, uint8_t ch, size_t n)
{
    if (b->len + n > b->cap) {
        b->over = 1;
        return;
    }
    memset(b->p + b->len, (int)ch, n);
    b->len += n;
}

static uint8_t sbuf[(size_t)DS_SCRIPT_MAX_BYTES + 16u];
static struct ds_script_event sev1[INPUT_PARSE_MAX];
static struct ds_script_event sev2[INPUT_PARSE_MAX];

/* the buffer of a row into sbuf: the length, or 0 and b->over set when the recipe does not fit */
static void build(const struct srow *r, struct bb *b)
{
    uint32_t i;

    b->p = sbuf;
    b->cap = sizeof sbuf;
    b->len = 0u;
    b->over = 0;
    switch (r->gen) {
    case G_LIT:
        bb_put(b, r->text, r->len);
        break;
    case G_EVENTS:
        bb_put(b, HDR, sizeof HDR - 1u);
        for (i = 0u; i < r->a; i++) {
            char line[40];
            int n = snprintf(line, sizeof line, "%u 1 run\n", (unsigned)i);

            if (n < 0 || (size_t)n >= sizeof line) {
                b->over = 1;
                return;
            }
            bb_put(b, line, (size_t)n);
        }
        bb_put(b, r->text, r->len);
        break;
    case G_LINE:
        bb_put(b, HDR, sizeof HDR - 1u);
        for (i = 0u; i < r->b; i++) {
            bb_put(b, "0 1 run\n", 8u);
        }
        bb_fill(b, (uint8_t)'x', (size_t)r->a);
        bb_put(b, r->text, r->len);
        break;
    case G_AFTER_END:
        bb_put(b, HDR "end\n", sizeof HDR + 3u);
        bb_fill(b, (uint8_t)'x', (size_t)r->a);
        break;
    case G_HDRLEN:
        bb_put(b, HDR, sizeof HDR - 2u); /* the header text without its LF */
        bb_fill(b, (uint8_t)' ', (size_t)r->a - (sizeof HDR - 2u));
        bb_put(b, r->text, r->len);
        break;
    case G_BYTES: {
        size_t left;

        bb_put(b, HDR "end\n", sizeof HDR + 3u); /* 21 bytes */
        left = (size_t)r->a >= b->len ? (size_t)r->a - b->len : 0u;
        while (left > 0u) {
            size_t chunk = left >= 80u ? 80u : left;

            bb_fill(b, (uint8_t)'x', chunk >= 80u ? 79u : chunk);
            if (chunk >= 80u) {
                bb_put(b, "\n", 1u);
            }
            left -= chunk;
        }
        if (r->put != 0u && b->len > 21u) {
            b->p[21] = r->put;
        }
        break;
    }
    default:
        b->over = 1;
        break;
    }
}

/* one assertion of a row, with the row's name in the message when it fails */
static void rcheck(struct ctx *c, const struct srow *r, int cond, const char *what)
{
    char msg[160];

    if (cond) {
        check(c, 1, "");
        return;
    }
    snprintf(msg, sizeof msg, "row %.50s: %.90s", r->name, what);
    check(c, 0, msg);
}

static void run_row(struct ctx *c, const struct srow *r)
{
    struct bb b;
    uint32_t cap = r->cap != 0u ? r->cap : (uint32_t)INPUT_PARSE_MAX;
    uint32_t n1 = 99u;
    uint32_t n2 = 99u;
    struct ds_script_error er1;
    struct ds_script_error er2;
    uint32_t res1;
    uint32_t res2;
    uint32_t want_n;
    uint32_t i;

    build(r, &b);
    if (b.over) {
        harness_error(c, "a row of the script_parse table does not fit its buffer");
        return;
    }
    er1.code = 77u;
    er1.line = 77u;
    er2 = er1;
    memset(sev1, 0xA5, sizeof sev1);
    memset(sev2, 0x5A, sizeof sev2);
    res1 = ds_script_parse(sbuf, b.len, sev1, cap, &n1, &er1);
    res2 = ds_script_parse(sbuf, b.len, sev2, cap, &n2, &er2);
    rcheck(c, r, res1 == r->code, "the parse returned another code than the row names");
    rcheck(c, r, er1.code == r->code, "the error struct holds another code than the row names");
    rcheck(c, r, er1.line == r->line, "the error struct holds another line than the row names");
    if (r->code == 0u) {
        want_n = r->gen == G_EVENTS ? r->a : r->nev;
        rcheck(c, r, n1 == want_n, "the event count is not the one the row names");
        if (r->gen == G_EVENTS) {
            int all = 1;

            for (i = 0u; i < n1 && i < (uint32_t)INPUT_PARSE_MAX; i++) {
                all = all && sev1[i].at == (uint64_t)i && sev1[i].port == 1u && sev1[i].mask == 8u; /* the recipe's event i is I 1 run: at I, port 1, mask 8 */
            }
            rcheck(c, r, all, "a generated event is not at I, port 1, mask 8");
        } else {
            for (i = 0u; i < r->nev && i < 5u; i++) {
                rcheck(c, r, sev1[i].at == r->ev[i].at, "an event time is not the one written by hand");
                rcheck(c, r, sev1[i].port == r->ev[i].port, "an event port is not the one written by hand");
                rcheck(c, r, sev1[i].mask == r->ev[i].mask, "an event mask is not the one written by hand");
            }
        }
    } else {
        rcheck(c, r, n1 == 0u, "a refused parse reports a nonzero event count");
    }
    rcheck(c, r, res1 == res2 && er1.code == er2.code && er1.line == er2.line && n1 == n2 && (n1 == 0u || n1 > (uint32_t)INPUT_PARSE_MAX || memcmp(sev1, sev2, (size_t)n1 * sizeof sev1[0]) == 0),
           "a second call on the same bytes gave another result");
    if (res1 == r->code && res1 < (uint32_t)DS_SCRIPTREF_SLOTS && sr_seen[res1] < 255u) {
        sr_seen[res1]++;
    }
}

/* the cases that are not a buffer recipe: a cap of 0, NULL arguments, events written only below the limit */
static void run_extras(struct ctx *c)
{
    static const char none_script[] = HDR "end\n";
    static const char one_script[] = HDR "4 1 run\nend\n";
    static const char three_script[] = HDR "1 1 i\n2 1 ii\n3 1 run\nend\n";
    struct ds_script_event ev[6];
    struct ds_script_error er;
    uint32_t n = 99u;
    uint32_t i;
    int untouched = 1;

    /* a cap of 0 holds the script with no event and refuses one event as too_many at its own line; a NULL event array is a cap of 0 */
    check(c, ds_script_parse((const uint8_t *)none_script, sizeof none_script - 1u, ev, 0u, &n, &er) == 0u && n == 0u && er.code == 0u && er.line == 0u, "a script with no event is not accepted with a cap of 0");
    check(c, ds_script_parse((const uint8_t *)one_script, sizeof one_script - 1u, ev, 0u, &n, &er) == (uint32_t)DS_SCRIPTREF_too_many && er.line == 2u && n == 0u, "one event is not too_many at line 2 with a cap of 0");
    check(c, ds_script_parse((const uint8_t *)one_script, sizeof one_script - 1u, NULL, 6u, &n, &er) == (uint32_t)DS_SCRIPTREF_too_many && er.line == 2u, "one event is not too_many at line 2 with a NULL event array");
    check(c, ds_script_parse((const uint8_t *)none_script, sizeof none_script - 1u, NULL, 6u, &n, &er) == 0u && n == 0u, "a script with no event is not accepted with a NULL event array");
    /* events are written only below the limit: a cap of 2 and three events write the first two at most and never the third */
    memset(ev, 0xA5, sizeof ev);
    check(c, ds_script_parse((const uint8_t *)three_script, sizeof three_script - 1u, ev, 2u, &n, &er) == (uint32_t)DS_SCRIPTREF_too_many && er.line == 4u && n == 0u, "three events are not too_many at line 4 with a cap of 2");
    for (i = 2u; i < 6u; i++) {
        untouched = untouched && ev[i].at == UINT64_C(0xA5A5A5A5A5A5A5A5) && ev[i].port == 0xA5A5A5A5u && ev[i].mask == 0xA5A5A5A5u;
    }
    check(c, untouched, "an event was written at or past the cap");
    /* NULL for the count and the error struct is allowed, and the result is the same */
    check(c, ds_script_parse((const uint8_t *)three_script, sizeof three_script - 1u, ev, 6u, NULL, NULL) == 0u, "an accepted script with a NULL count and error struct is not accepted");
    check(c, ds_script_parse((const uint8_t *)one_script, 3u, ev, 6u, NULL, NULL) == (uint32_t)DS_SCRIPTREF_header, "a refused script with a NULL count and error struct is not refused as header");
    /* a NULL buffer is an empty buffer (header at line 1), also with a length that claims bytes */
    n = 99u;
    check(c, ds_script_parse(NULL, 0u, ev, 6u, &n, &er) == (uint32_t)DS_SCRIPTREF_header && er.line == 1u && n == 0u, "a NULL buffer of length 0 is not the empty script");
    check(c, ds_script_parse(NULL, 40u, ev, 6u, &n, &er) == (uint32_t)DS_SCRIPTREF_header && er.line == 1u && n == 0u, "a NULL buffer with a length is not the empty script");
    /* the length is the buffer: bytes past it are never read (a script cut at the LF of the header is no_end, one cut inside the header is a header error) */
    check(c, ds_script_parse((const uint8_t *)none_script, 17u, ev, 6u, &n, &er) == (uint32_t)DS_SCRIPTREF_no_end && er.line == 2u, "the header and its LF cut from a longer buffer is not no_end at line 2");
    check(c, ds_script_parse((const uint8_t *)none_script, 16u, ev, 6u, &n, &er) == (uint32_t)DS_SCRIPTREF_no_end && er.line == 1u, "the header text cut from a longer buffer is not no_end at line 1");
    check(c, ds_script_parse((const uint8_t *)none_script, 15u, ev, 6u, &n, &er) == (uint32_t)DS_SCRIPTREF_header && er.line == 1u, "a header cut inside its text is not a header error");
}

/* the names of the codes: script.NAME in the order of the .def (written here by hand), NULL for 0 and for every code that is no row */
static void run_names(struct ctx *c)
{
    static const char *const want[13] = {"script.too_large", "script.header", "script.non_ascii", "script.cr", "script.line_too_long", "script.syntax", "script.number",
                                         "script.port",      "script.button", "script.duplicate_button", "script.too_many", "script.no_end", "script.trailing"};
    uint32_t i;

    for (i = 1u; i <= 13u; i++) {
        const char *name = ds_script_error_name(i);

        check(c, name != NULL && strcmp(name, want[i - 1u]) == 0, "an error name is not script.NAME of its row of script_refusals.def");
    }
    check(c, ds_script_error_name(0u) == NULL, "code 0 (accepted) has a name");
    check(c, ds_script_error_name(14u) == NULL && ds_script_error_name(15u) == NULL, "a code past the last row has a name");
    check(c, ds_script_error_name((uint32_t)DS_SCRIPTREF_SLOTS) == NULL && ds_script_error_name(0xFFFFFFFFu) == NULL, "a code at or past the slot count has a name");
}

void kind_script_parse(const struct kase *k, struct ctx *c, char *got, size_t gotcap)
{
    size_t i;
    unsigned codes = 0u;
    uint32_t n;

    (void)k;
    for (i = 0u; i < NROWS; i++) {
        run_row(c, &rows[i]);
        if (c->harness) {
            return;
        }
    }
    run_extras(c);
    run_names(c);
    for (n = 1u; n < (uint32_t)DS_SCRIPTREF_SLOTS; n++) {
        codes += sr_seen[n] != 0u ? 1u : 0u;
    }
    check(c, NROWS >= 40u, "the script_parse table has fewer than forty rows");
    snprintf(got, gotcap, "rows=%u codes=%u", (unsigned)NROWS, codes);
}

/*
 * script_refusal_coverage (DEFERRED, D-86 pattern): every member of script_refusals.def was observed by at least two rows of script_parse, the name table has no gap, every name prints as script.NAME, and the limits are the 65,536 bytes, 1,024 events and 160 characters of D-256.
 */
void kind_script_refusal_coverage(const struct kase *k, struct ctx *c, char *got, size_t gotcap)
{
    uint32_t n;
    unsigned members = 0u;
    unsigned seen = 0u;
    int gap = 0;
    int ended = 0;

    (void)k;
    for (n = 1u; n < (uint32_t)DS_SCRIPTREF_SLOTS; n++) {
        const char *name = ds_script_error_name(n);

        if (name == NULL) {
            ended = 1;
            continue;
        }
        gap = gap || ended;
        members++;
        seen += sr_seen[n] >= 2u ? 1u : 0u;
        check(c, strncmp(name, "script.", 7u) == 0, "a script error name does not start with script.");
        check(c, sr_seen[n] >= 2u, "a script error code was observed by fewer than two script_parse rows");
        if (sr_seen[n] < 2u) {
            emit_err("script_refusal_coverage: %s was observed by %u script_parse rows\n", name, (unsigned)sr_seen[n]);
        }
    }
    check(c, members > 0u, "script_refusals.def has no member");
    check(c, !gap, "the name table of script_refusals.def has a gap");
    check(c, (unsigned)DS_SCRIPT_MAX_BYTES == 65536u && (unsigned)DS_SCRIPT_MAX_EVENTS == 1024u && (unsigned)DS_SCRIPT_MAX_LINE == 160u && (unsigned)DS_SCRIPT_PORTS == 5u, "the script limits are not the 65,536 bytes, 1,024 events, 160 characters and five ports of D-256");
    snprintf(got, gotcap, "members=%u observed=%u", members, seen);
}

/*
 * script_twin (plan 06-02 Task 2; D-256, T-06-06): the .dsin twin of one of the five pad scripts is parsed by the C parser and compared, field by field, with the rows that scripts/conformance-flatten --inputs printed for its TOML sibling (the rows the runner already loaded for the case key input: the awk flattener is the oracle,
 * so the two parsers of the same data cannot drift unseen). The request and the input key of the case name the same stem; the twin is tests/conformance/inputs/STEM.dsin, read with a bound of 65,537 bytes (a file past 65,536 bytes is a fault of the case) and parsed with ds_script_parse, which must accept it. One assertion for the event count and one
 * per time, port and mask, so a twin that is shorter, longer or different in one bit fails. A twin whose TOML sibling is not among the loaded rows is a fault of the case, never a pass.
 * expect equal is the twin comparison. expect drift=move and expect drift=drop are the controls of the comparator (a comparator that compared the parse with itself would pass every real twin and fail these two): the parsed events of the twin are compared once unperturbed (they must be equal) and once after one event time is moved by one clock or the last
 * event is dropped, and the case passes only if the comparison reports exactly that difference.
 */
#define TWIN_DIR "tests/conformance/inputs/"

/* the number of fields (time, port, mask) of the common events that differ, and in *count_diff whether the numbers of events differ; with assert_each every comparison is also one assertion of the case */
static unsigned twin_compare(struct ctx *c, int assert_each, const struct ds_script_event *p, uint32_t pn, const struct ds_input_event *r, uint32_t rn, unsigned *count_diff)
{
    unsigned fields = 0u;
    uint32_t common = pn < rn ? pn : rn;
    uint32_t i;
    char msg[120];

    *count_diff = pn != rn ? 1u : 0u;
    if (assert_each) {
        check(c, pn == rn, "the twin and its TOML sibling hold different numbers of events");
    }
    for (i = 0u; i < common; i++) {
        int at_eq = p[i].at == r[i].at;
        int port_eq = p[i].port == r[i].port;
        int mask_eq = p[i].mask == r[i].mask;

        fields += (at_eq ? 0u : 1u) + (port_eq ? 0u : 1u) + (mask_eq ? 0u : 1u);
        if (assert_each) {
            snprintf(msg, sizeof msg, "event %u: the time of the twin differs from the flattener row", (unsigned)(i + 1u));
            check(c, at_eq, msg);
            snprintf(msg, sizeof msg, "event %u: the port of the twin differs from the flattener row", (unsigned)(i + 1u));
            check(c, port_eq, msg);
            snprintf(msg, sizeof msg, "event %u: the mask of the twin differs from the flattener row", (unsigned)(i + 1u));
            check(c, mask_eq, msg);
        }
    }
    return fields;
}

/* the twin file of a stem into sbuf: NULL and its length, or why not (a fault of the case) */
static const char *twin_read(const char *stem, size_t *len)
{
    char path[96];
    FILE *fp;
    size_t got;
    int n = snprintf(path, sizeof path, TWIN_DIR "%.40s.dsin", stem);

    *len = 0u;
    if (n < 0 || (size_t)n >= sizeof path) {
        return "the stem of a script_twin case is too long";
    }
    fp = fopen(path, "rb");
    if (fp == NULL) {
        return "the .dsin twin of a script_twin case cannot be opened under tests/conformance/inputs";
    }
    got = fread(sbuf, 1u, (size_t)DS_SCRIPT_MAX_BYTES + 1u, fp);
    if (ferror(fp)) {
        fclose(fp);
        return "the .dsin twin of a script_twin case cannot be read";
    }
    fclose(fp);
    if (got > (size_t)DS_SCRIPT_MAX_BYTES) {
        return "the .dsin twin of a script_twin case is longer than the 65,536 bytes of a script";
    }
    *len = got;
    return NULL;
}

void kind_script_twin(const struct kase *k, struct ctx *c, char *got, size_t gotcap)
{
    static struct ds_input_event rows_ev[INPUT_PARSE_MAX];
    struct ds_script_error er;
    const char *stem = k->val[K_REQUEST];
    const char *err;
    char msg[160];
    size_t len = 0u;
    unsigned rn = 0u;
    unsigned cd = 0u;
    uint32_t pn = 0u;
    uint32_t res;
    int declared = 0;
    int drift = 0; /* 1 move, 2 drop */
    unsigned diffs;

    if (!k->has[K_INPUT] || strcmp(stem, k->val[K_INPUT]) != 0) {
        harness_error(c, "a script_twin case names one stem in its request and in its input key");
        return;
    }
    if (strcmp(k->val[K_EXPECT], "drift=move") == 0) {
        drift = 1;
    } else if (strcmp(k->val[K_EXPECT], "drift=drop") == 0) {
        drift = 2;
    } else if (strcmp(k->val[K_EXPECT], "equal") != 0) {
        harness_error(c, "the expect of a script_twin case is equal, drift=move or drift=drop");
        return;
    }
    err = input_events(k, rows_ev, INPUT_PARSE_MAX, &rn, &declared);
    if (err == NULL && !declared) {
        err = "a script_twin case names its TOML sibling in the input key";
    }
    if (err == NULL) {
        err = twin_read(stem, &len);
    }
    if (err != NULL) {
        harness_error(c, err);
        return;
    }
    res = ds_script_parse(sbuf, len, sev1, (uint32_t)INPUT_PARSE_MAX, &pn, &er);
    if (res != 0u) {
        snprintf(msg, sizeof msg, "the twin %.40s is refused by the parser as %.40s at line %u", stem, ds_script_error_name(res) != NULL ? ds_script_error_name(res) : "an unnamed code", (unsigned)er.line);
        check(c, 0, msg);
        return;
    }
    if (drift == 0) {
        (void)twin_compare(c, 1, sev1, pn, rows_ev, rn, &cd);
    } else {
        /* the control: equal before the perturbation (so the difference below is the perturbation's), exactly the perturbation's difference after it */
        diffs = twin_compare(c, 0, sev1, pn, rows_ev, rn, &cd);
        check(c, diffs == 0u && cd == 0u, "the drift control twin is not equal to its TOML sibling before the perturbation");
        if ((drift == 1 && pn < 2u) || (drift == 2 && pn < 1u)) {
            harness_error(c, "the twin of a drift control has too few events to perturb");
            return;
        }
        if (drift == 1) {
            sev1[1].at += 1u; /* one clock later */
        } else {
            pn -= 1u; /* the last event dropped */
        }
        diffs = twin_compare(c, 0, sev1, pn, rows_ev, rn, &cd);
        if (drift == 1) {
            check(c, diffs == 1u && cd == 0u, "the comparison did not report exactly the one event time that was moved by one clock");
        } else {
            check(c, diffs == 0u && cd == 1u, "the comparison did not report exactly the one event that was dropped");
        }
    }
    snprintf(got, gotcap, "events=%u", (unsigned)pn);
}
