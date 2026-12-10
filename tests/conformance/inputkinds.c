/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * inputkinds.c - the input schedule of a case and the refusal rows of ds_input_push (plan 03-27; D-51, D-116, D-117, ER-5, T-03-74 to T-03-76, F4, F5). Test code only. The pad is a test input declared by the case: E2 self-consistency, never evidence about any pad.
 *   The case key input names an input script (the file stem under tests/conformance/inputs). The runner never reads a script: scripts/conformance-flatten --inputs parsed and judged it with the one parser (D-51) and wrote the rows
 *     SCRIPT<TAB>NAME<TAB>N and INPUT<TAB>NAME<TAB>IDX<TAB>AT<TAB>PORT<TAB>MASK  (and a last END row) into the file named by --inputs, which conformance-run and determinism-run pass to every runner invocation, the toy runners included (F5).
 *     input_events reads the rows of NAME into core events; apply_input gives them to a booted instance through ds_input_push before the first step. The core re-validates every event, so a bad row is a refusal there and never undefined behaviour here.
 *   guest expect item refused=input.NAME[,NAME...] (the guest kind of guestkinds.c): the built image is booted and synthetic events, bypassing every script, are pushed directly; each variant of each named code must come back as exactly that code (input_refusals.def) with the
 *     instance byte-identical afterwards, after a valid list has been proven accepted (a core that refused everything must fail) and the codes are kept for the deferred kind input_refusal_coverage, which requires every member of the .def observed. The guest is run only for the late refusal.
 * Evidence tier E0 for the mechanism; the accepted lists are proven by reading the instance and by ds_io_read at the stamps of the events, which are the plan's own protocol literals (ASSUMED LED-IO-0002), not DuoSpool output.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ds_core.h"
#include "runner.h"

const char *inputs_tsv_path;

/* --inputs FILE, parsed beside --oracle (F7: runner.c gets one call): 1 when argv[*a] was this option (and *a moves to its value), otherwise 0 */
int inputkinds_arg(int argc, char **argv, int *a)
{
    if (strcmp(argv[*a], "--inputs") == 0 && *a + 1 < argc) {
        inputs_tsv_path = argv[*a + 1];
        *a += 1;
        return 1;
    }
    return 0;
}

/* the rows of the flattened input scripts, read once and kept for the life of the process */
static char *inputs_text;

/* an unsigned decimal field of at most 20 characters, 0 on success */
static int field_u64(const char *s, uint64_t *out)
{
    return strlen(s) > 0u && strlen(s) <= 20u && strspn(s, "0123456789") == strlen(s) ? parse_u64(s, out) : -1;
}

const char *input_events(const struct kase *k, struct ds_input_event *ev, unsigned cap, unsigned *n, int *declared)
{
    const char *name = k->val[K_INPUT];
    const char *p;
    unsigned want = 0u;
    unsigned count = 0u;
    int have_script = 0;
    int have_end = 0;

    *n = 0u;
    *declared = 0;
    if (!k->has[K_INPUT]) {
        return NULL;
    }
    *declared = 1;
    if (strlen(name) == 0u || strlen(name) > 40u || strspn(name, "abcdefghijklmnopqrstuvwxyz0123456789_") != strlen(name) || name[0] < 'a' || name[0] > 'z') {
        return "the input key of a case names an input script: [a-z][a-z0-9_]*";
    }
    if (inputs_text == NULL) {
        inputs_text = inputs_tsv_path != NULL ? read_file(inputs_tsv_path) : NULL;
        if (inputs_text == NULL) {
            return "no input rows file (--inputs FILE) or it cannot be read: scripts/conformance-run writes build/gate/inputs.tsv";
        }
    }
    for (p = inputs_text; *p != '\0';) {
        const char *eol = strchr(p, '\n');
        size_t len = eol != NULL ? (size_t)(eol - p) : strlen(p);
        char line[160];
        char *f[7];
        int nf;

        if (len >= sizeof line) {
            return "an input row is longer than the reader allows";
        }
        memcpy(line, p, len);
        line[len] = '\0';
        p = eol != NULL ? eol + 1 : p + len;
        if (len == 0u) {
            continue;
        }
        nf = split_tab(line, f, 7);
        if (nf == 2 && strcmp(f[0], "END") == 0) {
            have_end = 1;
        } else if (nf == 3 && strcmp(f[0], "SCRIPT") == 0 && strcmp(f[1], name) == 0) {
            uint64_t v = 0u;

            if (have_script || field_u64(f[2], &v) != 0 || v > (uint64_t)DS_INPUT_MAX) {
                return "a SCRIPT row of the input rows is repeated or has a bad event count";
            }
            have_script = 1;
            want = (unsigned)v;
        } else if (nf == 6 && strcmp(f[0], "INPUT") == 0 && strcmp(f[1], name) == 0) {
            uint64_t idx = 0u;
            uint64_t at = 0u;
            uint64_t port = 0u;
            uint64_t mask = 0u;

            if (field_u64(f[2], &idx) != 0 || field_u64(f[3], &at) != 0 || field_u64(f[4], &port) != 0 || field_u64(f[5], &mask) != 0 || port > 0xFFFFFFFFu || mask > 0xFFFFFFFFu
                || idx != (uint64_t)count + 1u) {
                return "an INPUT row is malformed or out of sequence";
            }
            if (count >= cap) {
                return "an input script holds more events than the parse buffer";
            }
            ev[count].at = at;
            ev[count].port = (uint32_t)port;
            ev[count].mask = (uint32_t)mask;
            count++;
        } else if (!((nf == 3 && strcmp(f[0], "SCRIPT") == 0) || (nf == 6 && strcmp(f[0], "INPUT") == 0))) {
            return "an input row has an unexpected shape";
        }
    }
    if (!have_end) {
        return "the input rows have no closing END row (a truncated file must never read as a smaller set)";
    }
    if (!have_script) {
        return "the input key names a script that the input rows do not hold";
    }
    if (count != want) {
        return "the INPUT rows of a script do not match its SCRIPT event count";
    }
    *n = count;
    return NULL;
}

const char *apply_input(struct ds_instance *inst, const struct kase *k, uint32_t *refusal)
{
    struct ds_input_event ev[INPUT_PARSE_MAX];
    unsigned n = 0u;
    int declared = 0;
    const char *err;

    *refusal = 0u;
    err = input_events(k, ev, INPUT_PARSE_MAX, &n, &declared);
    if (err != NULL || !declared) {
        return err;
    }
    *refusal = ds_input_push(inst, ev, (uint32_t)n);
    return NULL;
}

/* the post-condition of apply_input that a kind which only compares runs with each other must assert (plan 03-29): a case without the key input has nothing to hold, otherwise the instance holds exactly the events the script declares. A kind that forgot the call would compare runs that all lack the input and pass vacuously. */
int input_applied(const struct kase *k, const struct ds_instance *inst)
{
    struct ds_input_event ev[INPUT_PARSE_MAX];
    unsigned n = 0u;
    int declared = 0;

    if (input_events(k, ev, INPUT_PARSE_MAX, &n, &declared) != NULL) {
        return 0;
    }
    return !declared || inst->input_count == (uint32_t)n;
}

/* ---- the refusal rows ---- */

static unsigned char ir_observed[DS_INPUTREF_SLOTS];

/* a valid list of n events: strictly increasing times 10, 20, ..., port 1, the masks alternate RUN (8) and I with UP (0x11) */
static void ir_valid(struct ds_input_event *ev, uint32_t n)
{
    uint32_t i;

    for (i = 0u; i < n; i++) {
        ev[i].at = (uint64_t)(i + 1u) * UINT64_C(10);
        ev[i].port = 1u;
        ev[i].mask = (i & 1u) != 0u ? 0x11u : 0x08u;
    }
}

/* one call that must be refused with want: the instance (inst, live in memory of ds_instance_size() bytes, or NULL) must be byte-identical afterwards */
static void ir_refused(struct ctx *c, struct ds_instance *inst, const struct ds_input_event *ev, uint32_t count, uint32_t want, unsigned *calls)
{
    size_t size = ds_instance_size();
    unsigned char *copy = (unsigned char *)malloc(size);
    uint32_t got;

    if (copy == NULL) {
        harness_error(c, "out of memory for the instance copy");
        return;
    }
    if (inst != NULL) {
        memcpy(copy, inst, size);
    }
    got = ds_input_push(inst, ev, count);
    if (got != want) {
        char msg[160];

        snprintf(msg, sizeof msg, "ds_input_push returned %s (%u), expected %s (%u)", ds_input_refusal_name(got) != NULL ? ds_input_refusal_name(got) : "unknown",
                 got, ds_input_refusal_name(want) != NULL ? ds_input_refusal_name(want) : "unknown", want);
        check(c, 0, msg);
    }
    check(c, ds_input_refusal_name(got) != NULL && (got == 0u || strncmp(ds_input_refusal_name(got), "input.", 6u) == 0), "an input refusal does not print as input.NAME");
    if (inst != NULL) {
        check(c, memcmp(copy, inst, size) == 0, "a refused ds_input_push changed the instance");
    }
    if (got < (uint32_t)DS_INPUTREF_SLOTS) {
        ir_observed[got] = 1u;
    }
    (*calls)++;
    free(copy);
}

/* a refusal row of one event list: n events with the one event at index bad replaced by (port, mask), the other events valid */
static void ir_one_bad(struct ctx *c, struct ds_instance *inst, uint32_t n, uint32_t bad, uint32_t port, uint32_t mask, uint32_t want, unsigned *calls)
{
    struct ds_input_event ev[4];

    ir_valid(ev, n);
    ev[bad].port = port;
    ev[bad].mask = mask;
    ir_refused(c, inst, ev, n, want, calls);
}

static int ir_name_is(const char *list, const char *name)
{
    size_t n = strlen(name);
    const char *p = list;

    while (*p != '\0') {
        const char *comma = strchr(p, ',');
        size_t len = comma != NULL ? (size_t)(comma - p) : strlen(p);

        if (len == n && strncmp(p, name, n) == 0) {
            return 1;
        }
        p = comma != NULL ? comma + 1 : p + len;
    }
    return 0;
}

/* the list names only members of input_refusals.def: 0 when every name is one, -1 otherwise */
static int ir_names_ok(const char *list)
{
    const char *p = list;

    if (strlen(list) == 0u) {
        return -1;
    }
    while (*p != '\0') {
        const char *comma = strchr(p, ',');
        size_t len = comma != NULL ? (size_t)(comma - p) : strlen(p);
        char name[24];
        char full[32];
        uint32_t i;
        int found = 0;

        if (len == 0u || len >= sizeof name) {
            return -1;
        }
        memcpy(name, p, len);
        name[len] = '\0';
        snprintf(full, sizeof full, "input.%s", name);
        for (i = 1u; i < (uint32_t)DS_INPUTREF_SLOTS; i++) {
            if (ds_input_refusal_name(i) != NULL && strcmp(ds_input_refusal_name(i), full) == 0) {
                found = 1;
            }
        }
        if (!found) {
            return -1;
        }
        p = comma != NULL ? comma + 1 : p + len;
    }
    return 0;
}

/* a fresh boot of the case's image: NULL and the instance, or why not (a fault of the case) */
static const char *ir_boot(const struct kase *k, const char *rom, struct booted *b, struct ds_instance **wr)
{
    const struct ds_instance *inst = NULL;
    const char *err = boot_built_rom(rom, k->val[K_REQUEST], b, &inst);

    *wr = err == NULL ? (struct ds_instance *)(void *)b->mem : NULL;
    return err;
}

/* Positive input controls: empty batches are no-ops; pre-run and post-step events merge into a pending queue; accepted runs fold due values into held levels; and equal-time events on two populated ports remain ordered. These are test input assumptions, not hardware evidence. */
static void ir_accepts(const struct kase *k, struct ctx *c, const char *rom)
{
    struct booted b;
    struct ds_instance *wr = NULL;
    struct ds_input_event ev[4];
    struct ds_input_event post;
    struct ds_input_event stale;
    struct ds_input_event earlier;
    struct ds_input_event later;
    struct ds_input_event release;
    struct ds_input_event bad_bits[2];
    struct ds_input_event bad_late[2];
    struct ds_input_event duplicate[2];
    struct ds_input_event due;
    struct ds_run_request rq;
    struct ds_run_result res;
    unsigned late_calls = 0u;
    unsigned atomic_calls = 0u;
    unsigned char *run_copy = NULL;
    uint64_t now;
    const char *err;
    uint32_t i;
    int zero_tail = 1;

    err = ir_boot(k, rom, &b, &wr);
    if (err != NULL) {
        harness_error(c, err);
        return;
    }
    check(c, wr->o_latch == 0xFFu && wr->slot_type[0] == (uint8_t)DS_SLOT_PAD2 && wr->slot_type[1] == 0u && wr->slot_type[4] == 0u && wr->input_count == 0u, "a fresh instance does not hold the $FF latch, one pad on port 1 and an empty schedule");
    check(c, ds_input_push(wr, NULL, 0u) == (uint32_t)DS_INPUTREF_NONE && ds_input_push(wr, ev, 0u) == (uint32_t)DS_INPUTREF_NONE && wr->input_count == 0u, "an empty input list was not accepted twice");
    ir_valid(ev, 2u);
    check(c, ds_input_push(wr, ev, 2u) == (uint32_t)DS_INPUTREF_NONE && wr->input_count == 2u, "a valid input list before the first step was not accepted");
    for (i = 2u; i < DS_INPUT_MAX; i++) {
        zero_tail = zero_tail && wr->input_ev[i].at == 0u && wr->input_ev[i].port == 0u && wr->input_ev[i].mask == 0u;
    }
    check(c, wr->input_ev[0].at == 10u && wr->input_ev[0].port == 1u && wr->input_ev[0].mask == 0x08u && wr->input_ev[1].at == 20u && wr->input_ev[1].mask == 0x11u && zero_tail, "the accepted list was not copied whole with every unused slot zero");
    ds_io_write(wr, 0x00u); /* SEL 0, CLR 0: the buttons */
    check(c, ds_io_read(wr, 9u) == 0xFFu && ds_io_read(wr, 10u) == 0xF7u && ds_io_read(wr, 19u) == 0xF7u && ds_io_read(wr, 20u) == 0xFEu, "the buttons read at the stamps of the events are not nothing, RUN, RUN and I (d6 = d7 = 1)");
    ds_io_write(wr, 0x01u); /* SEL 1, CLR 0: the directions */
    check(c, ds_io_read(wr, 9u) == 0xFFu && ds_io_read(wr, 10u) == 0xFFu && ds_io_read(wr, 20u) == 0xFEu, "the directions read at the stamps of the events are not nothing, nothing and UP");
    ds_io_write(wr, 0x02u); /* CLR 1: the nibble is 0 whatever is held */
    check(c, ds_io_read(wr, 20u) == 0xF0u, "a read with CLR 1 is not the nibble 0");
    memset(&rq, 0, sizeof rq);
    memset(&res, 0, sizeof res);
    rq.struct_size = (uint32_t)sizeof rq;
    rq.until_mclk = UINT64_C(20);
    check(c, ds_run(wr, &rq, &res) == (uint32_t)DS_RUN_REASON_UNTIL && res.machine_time >= UINT64_C(20), "the bounded input run did not return an actual time past its bound");
    check(c, wr->input_count == 0u && wr->input_held[0] == 0x11u, "the accepted run did not fold due input levels and free their slots");
    post.at = res.machine_time;
    post.port = 1u;
    post.mask = 0x08u;
    stale = post;
    stale.at--;
    check(c, ds_input_push(wr, &post, 1u) == (uint32_t)DS_INPUTREF_NONE, "an event at the actual returned machine_time was refused");
    ds_io_write(wr, 0x00u);
    check(c, ds_io_read(wr, res.machine_time) == 0xF7u, "the level at the accepted post-step timestamp is not usable by the next pad read");
    ir_refused(c, wr, &stale, 1u, (uint32_t)DS_INPUTREF_late, &late_calls);
    check(c, ds_input_push(wr, NULL, 0u) == (uint32_t)DS_INPUTREF_NONE, "an empty batch was not accepted as a no-op on a running instance");

    now = wr->machine_time;
    rq.until_mclk = now; /* an accepted zero-step run also folds an event exactly at this returned boundary */
    memset(&res, 0, sizeof res);
    check(c, ds_run(wr, &rq, &res) == (uint32_t)DS_RUN_REASON_UNTIL && res.steps == 0u && res.machine_time == now, "an equal-time run did not return without stepping");
    zero_tail = 1;
    for (i = 0u; i < DS_INPUT_MAX; i++) {
        zero_tail = zero_tail && wr->input_ev[i].at == 0u && wr->input_ev[i].port == 0u && wr->input_ev[i].mask == 0u;
    }
    check(c, wr->input_count == 0u && wr->input_held[0] == 0x08u && zero_tail, "the zero-step run did not fold the due level and leave every queue slot zero");

    /* Insert an earlier future event in front of the already queued later level, then preserve both through compaction. Pad reads are model-dependent logical checks, not hardware qualification. */
    later.at = now + UINT64_C(1000000);
    later.port = 1u;
    later.mask = 0x02u;
    earlier.at = now + UINT64_C(500000);
    earlier.port = 1u;
    earlier.mask = 0x01u;
    release.at = now + UINT64_C(1500000);
    release.port = 1u;
    release.mask = 0u;
    check(c, ds_input_push(wr, &later, 1u) == (uint32_t)DS_INPUTREF_NONE && ds_input_push(wr, &earlier, 1u) == (uint32_t)DS_INPUTREF_NONE,
          "a valid earlier future event could not be inserted ahead of an existing later event");
    check(c, wr->input_count == 2u && wr->input_ev[0].at == earlier.at && wr->input_ev[0].mask == earlier.mask && wr->input_ev[1].at == later.at &&
                  wr->input_ev[1].mask == later.mask,
          "the merged pending queue is not in strict (at, port) order");
    check(c, ds_input_push(wr, &release, 1u) == (uint32_t)DS_INPUTREF_NONE && wr->input_count == 3u, "a zero level release was not accepted after future events");
    ds_io_write(wr, 0x00u);
    check(c, ds_io_read(wr, earlier.at - 1u) == 0xF7u && ds_io_read(wr, earlier.at) == 0xFEu && ds_io_read(wr, later.at - 1u) == 0xFEu &&
                  ds_io_read(wr, later.at) == 0xFDu && ds_io_read(wr, release.at - 1u) == 0xFDu && ds_io_read(wr, release.at) == 0xFFu,
          "the intermediate level, preserved later level, or zero-mask release was not visible at its timestamp");
    rq.until_mclk = earlier.at;
    memset(&res, 0, sizeof res);
    check(c, ds_run(wr, &rq, &res) == (uint32_t)DS_RUN_REASON_UNTIL && res.machine_time >= earlier.at && res.machine_time < later.at,
          "the bounded run did not return between the earlier and later input events");
    check(c, wr->input_count == 2u && wr->input_ev[0].at == later.at && wr->input_ev[1].at == release.at && wr->input_held[0] == 0x01u,
          "compaction did not consume only the due event while preserving later keys and its held level");
    zero_tail = 1;
    for (i = wr->input_count; i < DS_INPUT_MAX; i++) {
        zero_tail = zero_tail && wr->input_ev[i].at == 0u && wr->input_ev[i].port == 0u && wr->input_ev[i].mask == 0u;
    }
    check(c, zero_tail, "compaction did not zero the vacated event slots");

    bad_bits[0].at = wr->machine_time + UINT64_C(100000);
    bad_bits[0].port = 1u;
    bad_bits[0].mask = 0x04u;
    bad_bits[1].at = wr->machine_time + UINT64_C(200000);
    bad_bits[1].port = 1u;
    bad_bits[1].mask = 0x100u;
    ir_refused(c, wr, bad_bits, 2u, (uint32_t)DS_INPUTREF_bits, &atomic_calls);
    bad_late[0].at = wr->machine_time + UINT64_C(100000);
    bad_late[0].port = 1u;
    bad_late[0].mask = 0x04u;
    bad_late[1].at = wr->machine_time - UINT64_C(1);
    bad_late[1].port = 1u;
    bad_late[1].mask = 0x08u;
    ir_refused(c, wr, bad_late, 2u, (uint32_t)DS_INPUTREF_late, &atomic_calls);
    duplicate[0].at = wr->machine_time + UINT64_C(250000);
    duplicate[0].port = 1u;
    duplicate[0].mask = 0x04u;
    duplicate[1] = later;
    ir_refused(c, wr, duplicate, 2u, (uint32_t)DS_INPUTREF_order, &atomic_calls);

    due.at = wr->machine_time;
    due.port = 1u;
    due.mask = 0u;
    check(c, ds_input_push(wr, &due, 1u) == (uint32_t)DS_INPUTREF_NONE && wr->input_count == 3u, "a due release could not be queued before refusal testing");
    run_copy = (unsigned char *)malloc(ds_instance_size());
    if (run_copy == NULL) {
        harness_error(c, "out of memory for refused-run state preservation");
        release_boot(&b);
        return;
    }
    memcpy(run_copy, wr, ds_instance_size());
    rq.struct_size = 0u;
    rq.until_mclk = wr->machine_time;
    memset(&res, 0, sizeof res);
    check(c, ds_run(wr, &rq, &res) == (uint32_t)DS_RUN_REASON_REFUSED && res.refusal == (uint32_t)DS_RUNREF_struct_size,
          "the malformed run request was not refused before the due event could be folded");
    check(c, memcmp(run_copy, wr, ds_instance_size()) == 0 && wr->input_count == 3u && wr->input_ev[0].at == due.at && wr->input_held[0] == 0x01u,
          "a refused run folded its due event or changed the pending queue");
    free(run_copy);
    run_copy = NULL;
    rq.struct_size = (uint32_t)sizeof rq;
    rq.until_mclk = wr->machine_time;
    memset(&res, 0, sizeof res);
    check(c, ds_run(wr, &rq, &res) == (uint32_t)DS_RUN_REASON_UNTIL && res.steps == 0u && wr->input_count == 2u && wr->input_held[0] == 0u &&
                  wr->input_ev[0].at == later.at && wr->input_ev[1].at == release.at,
          "the accepted zero-step run did not fold the due release and retain only future events");
    zero_tail = 1;
    for (i = wr->input_count; i < DS_INPUT_MAX; i++) {
        zero_tail = zero_tail && wr->input_ev[i].at == 0u && wr->input_ev[i].port == 0u && wr->input_ev[i].mask == 0u;
    }
    check(c, zero_tail, "the due-release compaction did not clear its vacated tail slots");
    release_boot(&b);

    err = ir_boot(k, rom, &b, &wr);
    if (err != NULL) {
        harness_error(c, err);
        return;
    }
    wr->slot_type[1] = (uint8_t)DS_SLOT_PAD2; /* r1 populates port 1 only; the core's multi-port rule is shown on an instance whose second port the harness populates */
    ev[0].at = 5u;
    ev[0].port = 1u;
    ev[0].mask = 0x60u; /* RIGHT and DOWN: not opposite */
    ev[1].at = 5u;
    ev[1].port = 2u;
    ev[1].mask = 0x90u; /* UP and LEFT: not opposite */
    check(c, ds_input_push(wr, ev, 2u) == (uint32_t)DS_INPUTREF_NONE && wr->input_count == 2u, "two events at one time on two populated ports in increasing port order were not accepted");
    release_boot(&b);
}

void input_refuse(const struct kase *k, struct ctx *c, const struct guest_expect *ex, const char *rom, uint64_t until, char *got, size_t gotcap)
{
    struct booted b;
    struct ds_instance *wr = NULL;
    struct ds_input_event ev[4];
    struct ds_input_event *big;
    unsigned calls = 0u;
    const char *err;
    uint32_t i;
    static const uint32_t bad_ports[6] = {0u, 2u, 3u, 4u, 5u, 6u};
    static const uint32_t bad_masks[7] = {0x50u, 0xA0u, 0xF0u, 0x100u, 0x800u, 0x80000000u, 0xFFFFFFFFu};

    if (ir_names_ok(ex->reason) != 0) {
        harness_error(c, "a refused=input.NAME expect names a code that input_refusals.def does not have");
        return;
    }
    ir_accepts(k, c, rom);
    if (c->harness) {
        return;
    }
    if (ir_name_is(ex->reason, "port") || ir_name_is(ex->reason, "bits") || ir_name_is(ex->reason, "order") || ir_name_is(ex->reason, "queue_full")) {
        err = ir_boot(k, rom, &b, &wr);
        if (err != NULL) {
            harness_error(c, err);
            return;
        }
        if (ir_name_is(ex->reason, "port")) {
            for (i = 0u; i < 6u; i++) { /* ports 2 to 5 are empty in r1 (D-116), 0 and 6 are no port, and each position of the list is judged */
                ir_one_bad(c, wr, 1u, 0u, bad_ports[i], 0x08u, (uint32_t)DS_INPUTREF_port, &calls);
                ir_one_bad(c, wr, 3u, 2u, bad_ports[i], 0x08u, (uint32_t)DS_INPUTREF_port, &calls);
            }
            ir_one_bad(c, wr, 2u, 1u, 0xFFFFFFFFu, 0x08u, (uint32_t)DS_INPUTREF_port, &calls);
            ir_one_bad(c, wr, 2u, 1u, 257u, 0x08u, (uint32_t)DS_INPUTREF_port, &calls); /* 257 is 1 in the low byte and 0x10001 is 1 in the low half: the full word is judged */
            ir_one_bad(c, wr, 2u, 1u, 0x10001u, 0x08u, (uint32_t)DS_INPUTREF_port, &calls);
        }
        if (ir_name_is(ex->reason, "bits")) {
            for (i = 0u; i < 7u; i++) {
                ir_one_bad(c, wr, 1u, 0u, 1u, bad_masks[i], (uint32_t)DS_INPUTREF_bits, &calls);
                ir_one_bad(c, wr, 3u, 2u, 1u, bad_masks[i], (uint32_t)DS_INPUTREF_bits, &calls);
            }
        }
        if (ir_name_is(ex->reason, "order")) {
            ev[0].at = 100u;
            ev[0].port = 1u;
            ev[0].mask = 0x08u;
            ev[1] = ev[0];
            ev[1].at = 99u; /* one earlier than the event before it */
            ir_refused(c, wr, ev, 2u, (uint32_t)DS_INPUTREF_order, &calls);
            ev[1].at = 100u; /* equal time, equal port: the port does not increase */
            ir_refused(c, wr, ev, 2u, (uint32_t)DS_INPUTREF_order, &calls);
            wr->slot_type[1] = (uint8_t)DS_SLOT_PAD2; /* the harness populates port 2 so that a decreasing port at one time can be tested; r1 populates port 1 only */
            ev[0].port = 2u;
            ev[1].port = 1u; /* equal time, the port goes down */
            ir_refused(c, wr, ev, 2u, (uint32_t)DS_INPUTREF_order, &calls);
            wr->slot_type[1] = 0u;
        }
        if (ir_name_is(ex->reason, "queue_full")) {
            big = (struct ds_input_event *)malloc(((size_t)DS_INPUT_MAX + 1u) * sizeof *big);
            if (big == NULL) {
                harness_error(c, "out of memory for the long input list");
                release_boot(&b);
                return;
            }
            for (i = 0u; i < (uint32_t)DS_INPUT_MAX + 1u; i++) {
                big[i].at = (uint64_t)i * UINT64_C(10);
                big[i].port = 1u;
                big[i].mask = (i & 1u) != 0u ? 0x11u : 0x08u;
            }
            check(c, ds_input_push(wr, big, (uint32_t)DS_INPUT_MAX) == (uint32_t)DS_INPUTREF_NONE && wr->input_count == (uint32_t)DS_INPUT_MAX, "a list of exactly 1024 events was not accepted");
            ir_refused(c, wr, &big[DS_INPUT_MAX], 1u, (uint32_t)DS_INPUTREF_queue_full, &calls); /* a valid single event that would exceed pending capacity */
            ir_refused(c, wr, big, (uint32_t)DS_INPUT_MAX + 1u, (uint32_t)DS_INPUTREF_queue_full, &calls);
            ir_refused(c, wr, NULL, 1u, (uint32_t)DS_INPUTREF_queue_full, &calls);
            ir_refused(c, wr, big, 0xFFFFFFFFu, (uint32_t)DS_INPUTREF_queue_full, &calls);
            free(big);
        }
        release_boot(&b);
    }
    if (ir_name_is(ex->reason, "state")) {
        err = ir_boot(k, rom, &b, &wr);
        if (err != NULL) {
            harness_error(c, err);
            return;
        }
        ir_valid(ev, 2u);
        ir_refused(c, NULL, ev, 2u, (uint32_t)DS_INPUTREF_state, &calls); /* an instance that is not booted */
        ir_refused(c, NULL, NULL, 0u, (uint32_t)DS_INPUTREF_state, &calls);
        check(c, ds_input_push(wr, NULL, 0u) == (uint32_t)DS_INPUTREF_NONE, "an empty batch on a valid instance was not accepted");
        release_boot(&b);
    }
    if (ir_name_is(ex->reason, "late")) {
        struct ds_run_request rq;
        struct ds_run_result res;
        uint32_t reason;

        err = ir_boot(k, rom, &b, &wr);
        if (err != NULL) {
            harness_error(c, err);
            return;
        }
        memset(&rq, 0, sizeof rq);
        memset(&res, 0, sizeof res);
        rq.struct_size = (uint32_t)sizeof rq;
        rq.until_mclk = until;
        reason = ds_run(wr, &rq, &res);
        note_run(c, wr->machine_time, reason);
        check(c, reason == (uint32_t)DS_RUN_REASON_UNTIL && res.steps >= 1u && wr->machine_time != 0u, "the run before the late refusal took no step");
        ir_valid(ev, 2u);
        ir_refused(c, wr, ev, 2u, (uint32_t)DS_INPUTREF_late, &calls);
        check(c, ds_input_push(wr, NULL, 0u) == (uint32_t)DS_INPUTREF_NONE, "an empty batch after a run was not accepted as a no-op");
        release_boot(&b);
    }
    check(c, calls >= 1u, "the refuse case made no refused call");
    snprintf(got, gotcap, "calls=%u", calls);
}

/*
 * input_refusal_coverage (DEFERRED, D-86 pattern): every member of input_refusals.def was observed by a refused=input.NAME row, the table has no gap and every name prints as input.NAME, and the limits are the 1024 events and five ports of D-116 and D-117.
 */
void kind_input_refusal_coverage(const struct kase *k, struct ctx *c, char *got, size_t gotcap)
{
    uint32_t n;
    unsigned members = 0u;
    unsigned seen = 0u;

    (void)k;
    for (n = 1u; n < (uint32_t)DS_INPUTREF_SLOTS; n++) {
        const char *name = ds_input_refusal_name(n);

        if (name == NULL) {
            continue;
        }
        members++;
        seen += ir_observed[n] != 0u ? 1u : 0u;
        check(c, strncmp(name, "input.", 6u) == 0, "an input refusal name does not start with input.");
        check(c, ir_observed[n] != 0u, "an input refusal code was never observed by a refused=input.NAME row");
        if (ir_observed[n] == 0u) {
            emit_err("input_refusal_coverage: %s was not observed by any refuse row\n", name);
        }
    }
    check(c, members > 0u, "input_refusals.def has no member");
    check(c, (unsigned)DS_INPUT_MAX == 1024u && (unsigned)DS_PORT_COUNT == 5u, "the input limits are not the 1024 events and five ports of D-116 and D-117");
    snprintf(got, gotcap, "members=%u observed=%u", members, seen);
}

/*
 * exact-edges (plan 03-29; D-115, D-117, D-118, ER-5): the level of a port at a stamp is the mask of the last event of that port whose time is at or before the stamp, so a level change at stamp at is invisible at at - 1 and visible at at and at + 1 (ties inclusive). The image is booted (no guest is run), the declared script is
 * pushed, and for every event of port 1 after time 0 the byte that ds_io_read returns at the three stamps is compared with the protocol byte computed HERE from the held masks of the script: 0xF0 | (~nibble & 0xF) with d6 = d7 = 1 (the default binding, so the request is empty), the nibble being the low half of the mask for the
 * latch SEL 0 (buttons) and the high half for SEL 1 (directions), CLR low. The two bytes before and after an edge must differ for at least one of the two selections, or the edge could not be seen. At least three edges are required. The formula restates D-115 (ASSUMED LED-IO-0002, E2 self-consistency): it is the plan's own protocol text, not DuoSpool output.
 */
static unsigned ie_byte(uint32_t mask, unsigned latch)
{
    uint32_t nibble = (latch & 1u) != 0u ? (mask >> 4u) & 0x0Fu : mask & 0x0Fu;

    return 0xF0u | (~nibble & 0x0Fu);
}

void input_edges(const struct kase *k, struct ctx *c, const char *rom, char *got, size_t gotcap)
{
    struct booted b;
    struct ds_instance *wr = NULL;
    struct ds_input_event ev[INPUT_PARSE_MAX];
    unsigned n = 0u;
    int declared = 0;
    unsigned edges = 0u;
    unsigned reads = 0u;
    unsigned i;
    const char *err;
    uint32_t refusal = 0u;

    err = input_events(k, ev, INPUT_PARSE_MAX, &n, &declared);
    if (err == NULL && (!declared || n == 0u)) {
        err = "an exact-edges case declares an input script with events (the key input)";
    }
    if (err != NULL) {
        harness_error(c, err);
        return;
    }
    err = ir_boot(k, rom, &b, &wr);
    if (err != NULL) {
        harness_error(c, err);
        return;
    }
    err = apply_input(wr, k, &refusal);
    if (err != NULL || refusal != 0u) {
        release_boot(&b);
        harness_error(c, err != NULL ? err : "the input script of the case was refused by ds_input_push");
        return;
    }
    for (i = 0u; i < n; i++) {
        uint32_t prev = 0u;
        unsigned latch;
        unsigned j;
        int differs = 0;

        if (ev[i].port != 1u || ev[i].at == 0u) {
            continue; /* an event at time 0 has no stamp before it, and only port 1 has a pad */
        }
        for (j = 0u; j < i; j++) {
            if (ev[j].port == 1u) {
                prev = ev[j].mask; /* the events are in time order and one port has one event per time, so the last earlier one is the level before this edge */
            }
        }
        for (latch = 0u; latch < 2u; latch++) {
            unsigned before = ie_byte(prev, latch);
            unsigned after = ie_byte(ev[i].mask, latch);
            char msg[160];

            ds_io_write(wr, (uint8_t)latch); /* SEL = latch, CLR 0 */
            snprintf(msg, sizeof msg, "event %u, latch %u: the level one master clock before the event (at - 1) is not the level before it", i + 1u, latch);
            check(c, (unsigned)ds_io_read(wr, ev[i].at - 1u) == before, msg);
            snprintf(msg, sizeof msg, "event %u, latch %u: the level at the stamp of the event (at) is not the new level", i + 1u, latch);
            check(c, (unsigned)ds_io_read(wr, ev[i].at) == after, msg);
            snprintf(msg, sizeof msg, "event %u, latch %u: the level one master clock after the event (at + 1) is not the new level", i + 1u, latch);
            check(c, (unsigned)ds_io_read(wr, ev[i].at + 1u) == after, msg);
            reads += 3u;
            differs = differs || before != after;
        }
        check(c, differs, "an edge of the script changes neither the buttons nor the directions byte, so the test could not see it");
        edges++;
    }
    release_boot(&b);
    check(c, edges >= 3u, "the script has fewer than three events after time 0, so fewer than three edges were tested");
    snprintf(got, gotcap, "edges=%u reads=%u", edges, reads);
}
