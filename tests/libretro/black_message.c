/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * black_message.c - the adapter's player message over the no-paint probe (SESSION-03). It includes the adapter source through the
 * state host, so the real retro_run path is driven and the frontend call is recorded, not simulated. The black notice is a one-shot
 * at 300 completed runs, later than the 60-run log line: zero messages at 299 runs, exactly one after two more. The extended field
 * set is judged when the frontend offers message interface version 1, the basic one when it does not. The run-failure text is
 * judged in run-fail mode, which the gate reaches through a source mutation that forces the branch. The painted mode boots the
 * painting consumer-io fixture and asserts the notice never fires for a guest that draws, so the max_nonblack == 0 condition is
 * exercised in both directions. The run-fail-long mode drives the forced-failure mutant past the 300-run threshold and requires
 * exactly the run-failure text, so the black notice is proven suppressed once a run failure has been reported.
 * usage: black_message probe.pce black-ext|black-basic|run-fail|run-fail-long|painted
 */
#include "../state/state_host.h"

#define BLACK_TEXT "DuoSpool: no picture after five seconds. The game may not be starting. See the log."
#define RUN_FAIL_TEXT "DuoSpool: the emulator stopped this run. See the log."
#define BLACK_RUNS 300

static void forget_messages(void)
{
    host_ext_messages = 0u;
    host_basic_messages = 0u;
    host_message_frames = 0u;
    host_message_text[0] = '\0';
    memset(&host_message, 0, sizeof host_message);
}

static int fail(const char *reason)
{
    printf("BLACK_MESSAGE FAIL reason=%s\n", reason);
    return 1;
}

static int harness_stop(const char *what)
{
    fprintf(stderr, "HARNESS_ERROR black_message: %s\n", what);
    return 2;
}

/* exactly one message, on the path this frontend offers, with the wanted text */
static int judge_one(const char *want)
{
    const int basic = host_message_version == 0u;

    if (host_ext_messages + host_basic_messages == 0u) {
        return fail("no-message");
    }
    if (host_ext_messages != (basic ? 0u : 1u) || host_basic_messages != (basic ? 1u : 0u) ||
        strcmp(host_message_text, want) != 0 ||
        (basic ? host_message_frames != 240u
               : host_message.duration != 4000u || host_message.priority != 2u || host_message.level != RETRO_LOG_WARN ||
                     host_message.target != RETRO_MESSAGE_TARGET_ALL || host_message.type != RETRO_MESSAGE_TYPE_NOTIFICATION ||
                     host_message.progress != -1)) {
        return fail("wrong-message");
    }
    return 0;
}

static int black_case(void)
{
    int i;

    /* the log one-shot at 60 runs must not have reached the player, and neither must anything else */
    for (i = 0; i < BLACK_RUNS - 1; i++) {
        if (!host_frame(0)) {
            return harness_stop("no frame while waiting for the black notice");
        }
    }
    if (host_ext_messages != 0u || host_basic_messages != 0u) {
        return fail("early-message");
    }
    for (i = 0; i < 2; i++) {
        if (!host_frame(0)) {
            return harness_stop("no frame at the black notice");
        }
    }
    return judge_one(BLACK_TEXT);
}

/* the forced-failure mutant: past the 300-run threshold, exactly the run-failure text, never the black notice on top of it */
static int run_fail_long_case(void)
{
    int i;

    for (i = 0; i < BLACK_RUNS + 1; i++) {
        retro_run();
    }
    return judge_one(RUN_FAIL_TEXT);
}

/* a guest that paints must never be nagged: run past the 300-run threshold and require zero messages */
static int painted_case(void)
{
    int i;

    for (i = 0; i < BLACK_RUNS + 1; i++) {
        if (!host_frame(0)) {
            return harness_stop("no frame while running the painting fixture");
        }
    }
    if (g.max_nonblack == 0u) {
        return fail("fixture-did-not-paint");
    }
    if (host_ext_messages != 0u || host_basic_messages != 0u) {
        return fail("unexpected-message");
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *mode;
    uint8_t *rom;
    size_t rom_size = 0u;
    int result;

    if (argc != 3) {
        fprintf(stderr, "usage: %s probe.pce black-ext|black-basic|run-fail|run-fail-long|painted\n", argv[0]);
        return 2;
    }
    mode = argv[2];
    if (strcmp(mode, "black-ext") != 0 && strcmp(mode, "black-basic") != 0 && strcmp(mode, "run-fail") != 0 &&
        strcmp(mode, "run-fail-long") != 0 && strcmp(mode, "painted") != 0) {
        fprintf(stderr, "usage: %s probe.pce black-ext|black-basic|run-fail|run-fail-long|painted\n", argv[0]);
        return 2;
    }
    host_message_version = strcmp(mode, "black-basic") == 0 ? 0u : 1u;
    rom = host_read_file(argv[1], &rom_size);
    if (rom == NULL || !host_boot(rom, rom_size, DS_CONSOLE_LABEL_TG16)) {
        free(rom);
        return harness_stop("could not boot the probe");
    }
    forget_messages();
    if (strcmp(mode, "run-fail") == 0) {
        /* the gate reaches this mode with a source mutant that forces the run-failure branch on the first run */
        retro_run();
        result = judge_one(RUN_FAIL_TEXT);
    } else if (strcmp(mode, "run-fail-long") == 0) {
        result = run_fail_long_case();
    } else if (strcmp(mode, "painted") == 0) {
        result = painted_case();
    } else {
        result = black_case();
    }
    if (result == 0) {
        printf("BLACK_MESSAGE ok mode=%s\n", mode);
    }
    retro_deinit();
    free(rom);
    return result;
}
