/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * main.c - the independent consumer of the installed DuoSpool package (plan 06-06; D-249, D-259, D-260, D-261; T-06-19 to T-06-22). A copyable example of a host.
 * It includes only <duospool/duospool.h> and the C library, shares no source, header or data with tests/conformance or src/, and judges the DSV1 guest-progress block
 * by itself from the documented layout (below), reading raw work RAM through duospool_peek_ram. It is built against the INSTALLED header and archive alone (consumer/build-cc.sh).
 * Evidence tier E0, repeatability: a pass line shows that this host, through the public boundary, saw the verdict block of one authored fixture; it says nothing about
 * hardware, game support or the quality of the emulation. Every printed line carries the label evidence=E0-repeatability-only.
 *
 * usage: consumer --rom FILE --fixture NAME --id N --checks N --until N [--evidence] [--pcm | --video | --io-proof MODE]
 *   --rom       the fixture image (a HuCard image, read with a bounded read and never a path from the image)
 *   --fixture   the fixture name as printed, lowercase letters, digits and underscores, at most 40 characters
 *   --id        the fixture id the guest must report in its DSV1 block (1 to 255)      --checks  the number of checks it must report (1 to 96)
 *   --until     the absolute machine-time bound, in master clocks of the machine, for the one duospool_run call
 *   --evidence  a second line with the final machine time and the SHA-256 of the machine state (duospool_digest), lowercase hex
 *   --pcm       attaches the PSG and PCM sinks and prints a second line  pcm structure=ok|bad grid_mclk=N : the first PCM frame index is 0 and the frame count is within
 *               one of the machine time divided by the grid
 *   --video     attaches a bounded video sink and independently checks DSVR record framing and per-run counters; mutually exclusive with --pcm
 *   --io-proof  runs a fresh input, raw-video or checkpoint proof (correct, none, wrong, video, queue, video-small, video-invalid, video-bad-literal,
 *               checkpoint, checkpoint-skip-restore). checkpoint saves one machine, restores it into a second one that had run elsewhere and continues both;
 *               checkpoint-skip-restore leaves the restore out and must end guest_failure with reason=checkpoint_diverged
 * stdout: outcome=NAME fixture=NAME id=N checks=N pass=N fail=N stop=until|none [reason=TEXT] evidence=E0-repeatability-only
 * exit  : the outcome ordinal: 0 pass | 1 guest_failure | 2 timeout | 3 harness_failure (a refused call, a bad request, an unreadable image, an ABI mismatch with reason=abi_mismatch)
 *         A bad PCM structure is a guest failure; a bad video structure is a harness failure. No path is ever printed.
 *
 * The profile is pce-hucard-2btn revision 1 with mapper plain, byte order pce, header none and the seven default bindings below, all literals of this file.
 *
 * The DSV1 block (256 bytes at work-RAM offset 0x1F00, written by the guest):
 *   00..03 "DSV1"  04 state: 00 idle (complement FF), 01 running (FE), A5 done (5A)  05 the complement  06 version, 1  07 the check count  08 the fixture id
 *   09 pass count  0A fail count  0B not-run count  0C progress, equal to the check count when done  0D error flags  0E and 0F zero
 *   10..6F one result byte per check: 50 passed, 46 failed, 00 not run (bytes past the check count are zero)  70..7F zero
 *   80..DF one observed byte per check (bytes past the check count are zero)  E0 E1 the 16-bit little-endian sum of bytes 06..DF  E2..FD zero  FE 5A  FF A5 (the trailer)
 * Outcomes: no magic at the deadline is timeout; a state that is not done is timeout, unless the guest wrote an error flag or a failed check first (guest_failure); a done block
 * is harness_failure when the check count or the id differs from the request or the count is zero, guest_failure for any structural fault or failed check, and pass only when
 * every check byte is 50 and the block is consistent.
 */
#include <duospool/duospool.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ABI_PIN 4u /* the ABI number this source was written against: compared with the library and with the header macro before anything else (D-259) */

#define ROM_CAP 1048576u /* the largest image the profile accepts; a host-side bound for the read, the library refuses more as well */
#define ROM_READ_CAP (ROM_CAP + 513u) /* a copier-prefixed image is refused by the library, never stripped; the read is bounded so that it can name the refusal */
#define BLOCK_OFFSET 0x1F00u
#define BLOCK_SIZE 256u
#define MAX_CHECKS 96u
#define PSG_CAPACITY 4096u
#define PCM_SLACK 64u
#define PCM_FRAME_LIMIT (1u << 20)
#define VIDEO_CAPACITY (1u << 20)
#define VIDEO_HEADER_BYTES 64u
#define VIDEO_COUNT_LIMIT 1024u
#define VIDEO_MAX_DOTS 682u
#define IO_PAD_OFFSET 0x0410u
#define IO_EVENT_OFFSET_MCLK UINT64_C(0) /* The fixture checks readiness before its next pad poll, so the authored boundary offset is zero. */
#define IO_READY_MAX_MCLK UINT64_C(1000000)
#define IO_POLL_WINDOW_MCLK UINT64_C(4096)
#define IO_VIDEO_WINDOW_MCLK UINT64_C(720000)
#define IO_VIDEO_CAPACITY (2u * 1024u * 1024u)
#define IO_EVENT_BATCH 1024u
#define IO_CANARY_BYTES 8u
#define CK_HOST_BYTES 16u
#define CK_PCM_CAPACITY 8192u
#define CK_TARGET_MCLK UINT64_C(150000)
#define CK_SOURCE_PAST_MCLK UINT64_C(2000)
#define CK_RELEASE_OFFSET_MCLK UINT64_C(200000)
#define CK_AUDIO_WINDOW_MCLK UINT64_C(400000)
#define FIXTURE_MAX 40u
#define LABEL "evidence=E0-repeatability-only"

enum { OUT_PASS = 0, OUT_GUEST_FAILURE = 1, OUT_TIMEOUT = 2, OUT_HARNESS_FAILURE = 3 };

static const duospool_binding profile_binding[7] = {
    {"io_1000_d6_value", "1"}, {"io_1000_d7_value", "1"},          {"lines_per_frame", "262"}, {"psg_tick_divisor", "6"},
    {"content_byte_order", "pce"}, {"content_copier_header", "refuse"}, {"powerup_policy", "zero"},
};

struct options {
    const char *rom;
    const char *fixture;
    unsigned id;
    unsigned checks;
    uint64_t until;
    int evidence;
    int pcm;
    int video;
    const char *io_proof;
};

struct verdict {
    int outcome;
    const char *reason; /* NULL for a pass */
    unsigned pass;
    unsigned fail;
};

static const char *outcome_name(int outcome)
{
    switch (outcome) {
    case OUT_PASS:
        return "pass";
    case OUT_GUEST_FAILURE:
        return "guest_failure";
    case OUT_TIMEOUT:
        return "timeout";
    default:
        return "harness_failure";
    }
}

static void say(const struct options *o, const struct verdict *v, const char *stop)
{
    printf("outcome=%s fixture=%s id=%u checks=%u pass=%u fail=%u stop=%s", outcome_name(v->outcome), o->fixture, o->id, o->checks, v->pass, v->fail, stop);
    if (v->reason != NULL) {
        printf(" reason=%s", v->reason);
    }
    printf(" " LABEL "\n");
}

static void set_verdict(struct verdict *v, int outcome, const char *reason)
{
    v->outcome = outcome;
    v->reason = reason;
}

/* ---- the DSV1 judge, written from the layout in the head comment ---- */

static int state_pair_ok(unsigned state, unsigned complement)
{
    return (state == 0x00u && complement == 0xFFu) || (state == 0x01u && complement == 0xFEu) || (state == 0xA5u && complement == 0x5Au);
}

/* a byte that the layout fixes at zero: the two spare bytes, the gap after the results, the gap after the observed bytes, the unused entries past the check count */
static int must_be_zero(unsigned i, unsigned checks)
{
    if (i == 0x0Eu || i == 0x0Fu || (i >= 0x70u && i <= 0x7Fu) || (i >= 0xE2u && i <= 0xFDu)) {
        return 1;
    }
    if (i >= 0x10u + checks && i < 0x10u + MAX_CHECKS) {
        return 1;
    }
    return i >= 0x80u + checks && i < 0x80u + MAX_CHECKS;
}

static void judge(const uint8_t *b, unsigned want_id, unsigned want_checks, struct verdict *v)
{
    unsigned i;
    unsigned checks = b[7];
    unsigned npass = 0u;
    unsigned nfail = 0u;
    unsigned nnot = 0u;
    unsigned sum = 0u;
    unsigned stored;

    v->pass = 0u;
    v->fail = 0u;
    if (b[0] != 'D' || b[1] != 'S' || b[2] != 'V' || b[3] != '1') {
        set_verdict(v, OUT_TIMEOUT, "no_block");
        return;
    }
    if (!state_pair_ok(b[4], b[5])) {
        set_verdict(v, OUT_GUEST_FAILURE, "state_invalid");
        return;
    }
    if (b[4] != 0xA5u) {
        int any_failed = 0;

        for (i = 0u; i < MAX_CHECKS; i++) {
            any_failed = any_failed || b[0x10u + i] == 0x46u;
        }
        if (b[0x0D] != 0u) {
            set_verdict(v, OUT_GUEST_FAILURE, "error_flag_before_done");
        } else if (any_failed) {
            set_verdict(v, OUT_GUEST_FAILURE, "fail_before_done");
        } else {
            set_verdict(v, OUT_TIMEOUT, "not_done");
        }
        return;
    }
    if (checks == 0u) {
        set_verdict(v, OUT_HARNESS_FAILURE, "zero_checks");
        return;
    }
    if (checks != want_checks || b[8] != want_id) {
        set_verdict(v, OUT_HARNESS_FAILURE, "id_or_count_differs");
        return;
    }
    if (b[6] != 1u) {
        set_verdict(v, OUT_GUEST_FAILURE, "version");
        return;
    }
    if (checks > MAX_CHECKS) {
        set_verdict(v, OUT_GUEST_FAILURE, "count_above_96");
        return;
    }
    if (b[0xFE] != 0x5Au || b[0xFF] != 0xA5u) {
        set_verdict(v, OUT_GUEST_FAILURE, "trailer");
        return;
    }
    for (i = 0u; i < BLOCK_SIZE; i++) {
        if (must_be_zero(i, checks) && b[i] != 0u) {
            set_verdict(v, OUT_GUEST_FAILURE, "reserved_byte");
            return;
        }
        if (i >= 0x06u && i <= 0xDFu) {
            sum += b[i];
        }
    }
    for (i = 0u; i < checks; i++) {
        unsigned r = b[0x10u + i];

        if (r == 0x50u) {
            npass++;
        } else if (r == 0x46u) {
            nfail++;
        } else if (r == 0x00u) {
            nnot++;
        } else {
            set_verdict(v, OUT_GUEST_FAILURE, "result_byte");
            return;
        }
    }
    v->pass = npass;
    v->fail = nfail;
    if (b[0x09] != npass || b[0x0A] != nfail || b[0x0B] != nnot || b[0x0C] != checks) {
        set_verdict(v, OUT_GUEST_FAILURE, "summary");
        return;
    }
    if (b[0x0D] != 0u) {
        set_verdict(v, OUT_GUEST_FAILURE, "error_flags");
        return;
    }
    stored = (unsigned)b[0xE0] | ((unsigned)b[0xE1] << 8);
    if ((sum & 0xFFFFu) != stored) {
        set_verdict(v, OUT_GUEST_FAILURE, "checksum");
        return;
    }
    if (npass != checks) {
        set_verdict(v, OUT_GUEST_FAILURE, nnot != 0u && nfail == 0u ? "check_not_run" : "check_failed");
        return;
    }
    set_verdict(v, OUT_PASS, NULL);
}

/* ---- options ---- */

static int parse_u64(const char *s, uint64_t *out)
{
    uint64_t acc = 0u;
    size_t i;

    if (s == NULL || s[0] == '\0') {
        return 0;
    }
    for (i = 0u; s[i] != '\0'; i++) {
        uint64_t digit;

        if (s[i] < '0' || s[i] > '9') {
            return 0;
        }
        digit = (uint64_t)(s[i] - '0');
        if (acc > (UINT64_MAX - digit) / 10u) {
            return 0;
        }
        acc = acc * 10u + digit;
    }
    *out = acc;
    return 1;
}

static int name_ok(const char *s)
{
    size_t i;

    if (s == NULL || s[0] == '\0') {
        return 0;
    }
    for (i = 0u; s[i] != '\0'; i++) {
        int lower = s[i] >= 'a' && s[i] <= 'z';
        int digit = s[i] >= '0' && s[i] <= '9';

        if (i >= FIXTURE_MAX || !(lower || digit || s[i] == '_')) {
            return 0;
        }
    }
    return 1;
}

static int io_proof_name_ok(const char *s)
{
    return s != NULL && (strcmp(s, "correct") == 0 || strcmp(s, "none") == 0 || strcmp(s, "wrong") == 0 || strcmp(s, "video") == 0 || strcmp(s, "queue") == 0 ||
                         strcmp(s, "video-small") == 0 || strcmp(s, "video-invalid") == 0 || strcmp(s, "video-bad-literal") == 0 || strcmp(s, "checkpoint") == 0 ||
                         strcmp(s, "checkpoint-skip-restore") == 0);
}

static int parse_options(int argc, char **argv, struct options *o)
{
    int i;
    int have_rom = 0;
    int have_fixture = 0;
    int have_id = 0;
    int have_checks = 0;
    int have_until = 0;
    uint64_t n;

    memset(o, 0, sizeof *o);
    o->fixture = "unnamed";
    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char *next = i + 1 < argc ? argv[i + 1] : NULL;

        if (strcmp(a, "--evidence") == 0) {
            o->evidence = 1;
        } else if (strcmp(a, "--pcm") == 0) {
            o->pcm = 1;
        } else if (strcmp(a, "--video") == 0) {
            o->video = 1;
        } else if (strcmp(a, "--io-proof") == 0 && io_proof_name_ok(next)) {
            o->io_proof = next;
            i++;
        } else if (strcmp(a, "--rom") == 0 && next != NULL) {
            o->rom = next;
            have_rom = 1;
            i++;
        } else if (strcmp(a, "--fixture") == 0 && name_ok(next)) {
            o->fixture = next;
            have_fixture = 1;
            i++;
        } else if (strcmp(a, "--id") == 0 && parse_u64(next, &n) && n >= 1u && n <= 255u) {
            o->id = (unsigned)n;
            have_id = 1;
            i++;
        } else if (strcmp(a, "--checks") == 0 && parse_u64(next, &n) && n >= 1u && n <= MAX_CHECKS) {
            o->checks = (unsigned)n;
            have_checks = 1;
            i++;
        } else if (strcmp(a, "--until") == 0 && parse_u64(next, &n) && n >= 1u) {
            o->until = n;
            have_until = 1;
            i++;
        } else {
            return 0;
        }
    }
    return have_rom && have_fixture && have_id && have_checks && have_until && !(o->pcm && o->video) && !(o->io_proof != NULL && (o->pcm || o->video));
}

/* ---- the host's memory ---- */

struct host {
    uint8_t *rom;
    size_t rom_len;
    void *machine_memory;
    void *spare_memory; /* a second machine of the checkpoint proof */
    uint8_t *psg;
    uint8_t *pcm;
    uint8_t *video;
};

static void host_free(struct host *h)
{
    free(h->rom);
    free(h->machine_memory);
    free(h->spare_memory);
    free(h->psg);
    free(h->pcm);
    free(h->video);
    memset(h, 0, sizeof *h);
}

/* the bounded read: at most ROM_READ_CAP bytes are taken, a longer file is refused (the buffer never grows with the file) */
static const char *read_rom(const char *path, struct host *h)
{
    FILE *f = fopen(path, "rb");
    size_t got;

    if (f == NULL) {
        return "rom_unreadable";
    }
    h->rom = (uint8_t *)malloc((size_t)ROM_READ_CAP + 1u);
    if (h->rom == NULL) {
        fclose(f);
        return "out_of_memory";
    }
    got = fread(h->rom, 1u, (size_t)ROM_READ_CAP + 1u, f);
    if (ferror(f)) {
        fclose(f);
        return "rom_unreadable";
    }
    fclose(f);
    if (got > (size_t)ROM_READ_CAP) {
        return "rom_too_large";
    }
    h->rom_len = got;
    return NULL;
}

static void hex32(const uint8_t d[32], char out[65])
{
    static const char digits[] = "0123456789abcdef";
    size_t i;

    for (i = 0u; i < 32u; i++) {
        out[2u * i] = digits[d[i] >> 4];
        out[2u * i + 1u] = digits[d[i] & 0x0Fu];
    }
    out[64] = '\0';
}

static const char *status_text(uint32_t status)
{
    const char *name = duospool_refusal_name(status);

    return name != NULL ? name : "unknown_status";
}

static uint16_t video_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}

static uint32_t video_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) | ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

static uint64_t video_u64(const uint8_t *p)
{
    return (uint64_t)video_u32(p) | ((uint64_t)video_u32(p + 4u) << 32u);
}

/* Check only the byte framing needed to walk a bounded DSVR v1 record prefix. */
static int video_records(const uint8_t *bytes, uint64_t length, uint32_t count)
{
    uint64_t offset = 0u;
    uint32_t seen = 0u;

    if (bytes == NULL || length == 0u) {
        return 0;
    }
    while (offset < length) {
        const uint8_t *record;
        uint32_t record_bytes;
        uint32_t active_w;
        uint32_t payload_bytes;
        uint32_t line;
        uint32_t frame_lines;
        uint32_t line_mclk;

        if (length - offset < (uint64_t)VIDEO_HEADER_BYTES) {
            return 0;
        }
        record = bytes + (size_t)offset;
        record_bytes = (uint32_t)video_u16(record + 16u);
        line = (uint32_t)video_u16(record + 12u);
        frame_lines = (uint32_t)video_u16(record + 14u);
        line_mclk = (uint32_t)video_u16(record + 18u);
        active_w = (uint32_t)video_u16(record + 24u);
        if (active_w > VIDEO_MAX_DOTS || frame_lines == 0u || line >= frame_lines || line_mclk == 0u || video_u64(record + 56u) != 0u) {
            return 0;
        }
        payload_bytes = (4u * active_w + 7u) & ~7u;
        if (record[35] != 1u || record_bytes != VIDEO_HEADER_BYTES + payload_bytes || (record_bytes & 7u) != 0u || (uint64_t)record_bytes > length - offset) {
            return 0;
        }
        offset += (uint64_t)record_bytes;
        seen++;
    }
    return offset == length && seen == count;
}

/* A DSVR frame is eligible only when all line records are present and line zero starts after readiness. */
static const uint8_t *io_video_background(const uint8_t *bytes, uint64_t length, uint64_t ready_time, uint64_t *frame_start, const char **why)
{
    uint64_t offset = 0u;

    *why = "video_frame_missing";
    while (offset < length) {
        const uint8_t *record = bytes + (size_t)offset;
        uint32_t record_bytes = (uint32_t)video_u16(record + 16u);
        uint32_t line = (uint32_t)video_u16(record + 12u);

        if (line == 0u && video_u64(record) > ready_time) {
            uint32_t frame = video_u32(record + 8u);
            uint32_t frame_lines = (uint32_t)video_u16(record + 14u);
            uint64_t frame_offset = offset;
            uint32_t expected_line;
            const uint8_t *selected = NULL;
            int complete = frame_lines <= VIDEO_COUNT_LIMIT;

            for (expected_line = 0u; complete && expected_line < frame_lines; expected_line++) {
                const uint8_t *line_record;
                uint32_t line_record_bytes;
                uint32_t line_flags;

                if (frame_offset > length || length - frame_offset < (uint64_t)VIDEO_HEADER_BYTES) {
                    complete = 0;
                    break;
                }
                line_record = bytes + (size_t)frame_offset;
                line_record_bytes = (uint32_t)video_u16(line_record + 16u);
                if (video_u32(line_record + 8u) != frame || (uint32_t)video_u16(line_record + 12u) != expected_line || (uint32_t)video_u16(line_record + 14u) != frame_lines) {
                    complete = 0;
                    break;
                }
                line_flags = (uint32_t)line_record[31];
                if (selected == NULL && (line_flags & 0x05u) == 0x05u && (line_flags & 0x12u) == 0u) {
                    selected = line_record;
                }
                frame_offset += (uint64_t)line_record_bytes;
            }
            if (complete && selected != NULL) {
                *frame_start = video_u64(record);
                *why = NULL;
                return selected;
            }
            if (complete) {
                *why = "video_background_missing";
            }
        }
        offset += (uint64_t)record_bytes;
    }
    return NULL;
}

static const char *io_run_until(duospool_machine *machine, uint64_t until, duospool_sink *sink, duospool_run_result *result)
{
    duospool_run_request request;
    uint32_t status;

    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.until_mclk = until;
    request.sink_count = sink == NULL ? 0u : 1u;
    request.sinks = sink;
    memset(result, 0, sizeof *result);
    status = duospool_run(machine, &request, result);
    if (status != DUOSPOOL_OK) {
        return status_text(status);
    }
    if (result->reason != DUOSPOOL_RUN_UNTIL || result->machine_time < until || result->overshoot != result->machine_time - until) {
        return "run_result";
    }
    return NULL;
}

static int io_failure(const char *mode, int outcome, const char *reason)
{
    printf("io-proof mode=%s outcome=%s reason=%s " LABEL "\n", mode, outcome_name(outcome), reason);
    return outcome;
}

static const char *io_reboot_ready(void *memory, size_t memory_size, const duospool_boot_request *request, duospool_boot_result *boot, uint64_t ready_bound,
                                  duospool_run_result *ready_run)
{
    duospool_run_result first_run;
    struct verdict verdict;
    uint8_t block[BLOCK_SIZE];
    uint8_t neutral;
    uint32_t status;
    const char *why;

    memset(boot, 0, sizeof *boot);
    status = duospool_boot(memory, memory_size, request, boot);
    if (status != DUOSPOOL_OK || boot->machine == NULL) {
        return status != DUOSPOOL_OK ? status_text(status) : "no_machine";
    }
    status = duospool_peek_ram(boot->machine, BLOCK_OFFSET, block, BLOCK_SIZE);
    if (status != DUOSPOOL_OK) {
        return status_text(status);
    }
    if (memcmp(block, "DSV1", 4u) == 0 && block[4] == 0xA5u && block[5] == 0x5Au) {
        return "pre_step_done";
    }
    why = io_run_until(boot->machine, UINT64_C(1), NULL, &first_run);
    if (why != NULL) {
        return why;
    }
    if (first_run.machine_time <= UINT64_C(1) || first_run.overshoot == 0u || first_run.steps == 0u || ready_bound <= first_run.machine_time) {
        return "whole_step_overshoot";
    }
    why = io_run_until(boot->machine, ready_bound, NULL, ready_run);
    if (why != NULL) {
        return why;
    }
    status = duospool_peek_ram(boot->machine, BLOCK_OFFSET, block, BLOCK_SIZE);
    if (status != DUOSPOOL_OK) {
        return status_text(status);
    }
    memset(&verdict, 0, sizeof verdict);
    judge(block, 30u, 1u, &verdict);
    if (verdict.outcome != OUT_PASS) {
        return verdict.reason != NULL ? verdict.reason : "fixture_readiness";
    }
    status = duospool_peek_ram(boot->machine, IO_PAD_OFFSET, &neutral, 1u);
    if (status != DUOSPOOL_OK) {
        return status_text(status);
    }
    return neutral == 0xFFu ? NULL : "neutral_pad";
}

static const char *io_digest(duospool_machine *machine, uint8_t digest[DUOSPOOL_DIGEST_BYTES])
{
    uint32_t status = duospool_digest(machine, digest);

    return status == DUOSPOOL_OK ? NULL : status_text(status);
}

static int io_queue_proof(const char *mode, duospool_machine *machine, uint64_t ready_time)
{
    duospool_input_event events[IO_EVENT_BATCH];
    duospool_input_event event;
    duospool_input_event duplicate_batch[2];
    duospool_run_result batch_run;
    duospool_run_result release_run;
    duospool_run_result press_run;
    uint8_t raw_batch = 0u;
    uint8_t raw_release = 0u;
    uint8_t raw_press = 0u;
    uint8_t digest_before[DUOSPOOL_DIGEST_BYTES];
    uint8_t digest_after[DUOSPOOL_DIGEST_BYTES];
    uint8_t pending_digest[DUOSPOOL_DIGEST_BYTES];
    uint8_t check_digest[DUOSPOOL_DIGEST_BYTES];
    char digest_before_hex[65];
    char digest_after_hex[65];
    uint64_t batch_last;
    uint64_t batch_request;
    uint64_t release_request;
    uint64_t press_request;
    uint64_t pending_at;
    uint32_t status;
    uint32_t i;
    const char *why;
    const char *late_name;
    const char *bits_name;
    const char *duplicate_name;
    const char *full_name;

    if ((uint64_t)IO_EVENT_BATCH + IO_POLL_WINDOW_MCLK > UINT64_MAX - ready_time) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "queue_time_overflow");
    }
    batch_last = ready_time + (uint64_t)IO_EVENT_BATCH;
    batch_request = batch_last + IO_POLL_WINDOW_MCLK;
    for (i = 0u; i < IO_EVENT_BATCH; i++) {
        events[i].at = ready_time + (uint64_t)i + UINT64_C(1);
        events[i].port = 1u;
        events[i].mask = (i & 1u) == 0u ? 0u : 1u;
    }
    status = duospool_input_push(machine, events, IO_EVENT_BATCH);
    if (status != DUOSPOOL_OK) {
        return io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
    }
    why = io_run_until(machine, batch_request, NULL, &batch_run);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    status = duospool_peek_ram(machine, IO_PAD_OFFSET, &raw_batch, 1u);
    if (status != DUOSPOOL_OK) {
        return io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
    }
    if (IO_POLL_WINDOW_MCLK > UINT64_MAX - batch_run.machine_time) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "queue_time_overflow");
    }
    event.at = batch_run.machine_time;
    event.port = 1u;
    event.mask = 0u;
    status = duospool_input_push(machine, &event, 1u);
    if (status != DUOSPOOL_OK) {
        return io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
    }
    release_request = batch_run.machine_time + IO_POLL_WINDOW_MCLK;
    why = io_run_until(machine, release_request, NULL, &release_run);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    status = duospool_peek_ram(machine, IO_PAD_OFFSET, &raw_release, 1u);
    if (status != DUOSPOOL_OK) {
        return io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
    }
    if (IO_POLL_WINDOW_MCLK > UINT64_MAX - release_run.machine_time) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "queue_time_overflow");
    }
    event.at = release_run.machine_time;
    event.mask = 1u;
    status = duospool_input_push(machine, &event, 1u);
    if (status != DUOSPOOL_OK) {
        return io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
    }
    press_request = release_run.machine_time + IO_POLL_WINDOW_MCLK;
    why = io_run_until(machine, press_request, NULL, &press_run);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    status = duospool_peek_ram(machine, IO_PAD_OFFSET, &raw_press, 1u);
    if (status != DUOSPOOL_OK) {
        return io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
    }

    event.at = press_run.machine_time > 0u ? press_run.machine_time - UINT64_C(1) : UINT64_C(0);
    event.mask = 1u;
    why = io_digest(machine, digest_before);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    status = duospool_input_push(machine, &event, 1u);
    late_name = status_text(status);
    why = io_digest(machine, digest_after);
    if (why != NULL || late_name == NULL || strcmp(late_name, "input.late") != 0 || memcmp(digest_before, digest_after, sizeof digest_before) != 0) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why != NULL ? why : "late_refusal_mutated");
    }
    event.at = press_run.machine_time;
    event.mask = 0x100u;
    why = io_digest(machine, digest_before);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    status = duospool_input_push(machine, &event, 1u);
    bits_name = status_text(status);
    why = io_digest(machine, digest_after);
    if (why != NULL || bits_name == NULL || strcmp(bits_name, "input.bits") != 0 || memcmp(digest_before, digest_after, sizeof digest_before) != 0) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why != NULL ? why : "bits_refusal_mutated");
    }
    if (UINT64_C(1000) + (uint64_t)IO_EVENT_BATCH > UINT64_MAX - press_run.machine_time) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "queue_time_overflow");
    }
    pending_at = press_run.machine_time + UINT64_C(1000);
    event.at = pending_at;
    event.mask = 0u;
    status = duospool_input_push(machine, &event, 1u);
    if (status != DUOSPOOL_OK) {
        return io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
    }
    duplicate_batch[0].at = pending_at - UINT64_C(1);
    duplicate_batch[0].port = 1u;
    duplicate_batch[0].mask = 1u;
    duplicate_batch[1].at = pending_at;
    duplicate_batch[1].port = 1u;
    duplicate_batch[1].mask = 0u;
    why = io_digest(machine, pending_digest);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    status = duospool_input_push(machine, duplicate_batch, 2u);
    duplicate_name = status_text(status);
    why = io_digest(machine, check_digest);
    if (why != NULL || duplicate_name == NULL || strcmp(duplicate_name, "input.order") != 0 || memcmp(pending_digest, check_digest, sizeof pending_digest) != 0) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why != NULL ? why : "duplicate_refusal_mutated");
    }

    for (i = 0u; i < IO_EVENT_BATCH - 1u; i++) {
        events[i].at = pending_at + (uint64_t)i + UINT64_C(1);
        events[i].port = 1u;
        events[i].mask = (i & 1u) == 0u ? 1u : 0u;
    }
    status = duospool_input_push(machine, events, IO_EVENT_BATCH - 1u);
    if (status != DUOSPOOL_OK) {
        return io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
    }
    event.at = pending_at + (uint64_t)IO_EVENT_BATCH;
    event.port = 1u;
    event.mask = 0u;
    why = io_digest(machine, digest_before);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    status = duospool_input_push(machine, &event, 1u);
    full_name = status_text(status);
    why = io_digest(machine, digest_after);
    if (why != NULL || full_name == NULL || strcmp(full_name, "input.queue_full") != 0 || memcmp(digest_before, digest_after, sizeof digest_before) != 0) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why != NULL ? why : "queue_full_refusal_mutated");
    }
    hex32(digest_before, digest_before_hex);
    hex32(digest_after, digest_after_hex);
    printf("io-queue accepted=1024 ready_mclk=%llu first_at=%llu last_at=%llu batch_request=%llu batch_returned=%llu batch_raw=%02X consumed_1025_at=%llu release_request=%llu release_returned=%llu release_raw=%02X consumed_1026_at=%llu press_request=%llu press_returned=%llu press_raw=%02X late=%s bits=%s duplicate=%s queue_full=%s atomic_refusals=ok refusal_digest_equal=1 digest_before=%s digest_after=%s evidence=E0-repeatability-only\n",
           (unsigned long long)ready_time, (unsigned long long)(ready_time + UINT64_C(1)), (unsigned long long)batch_last, (unsigned long long)batch_request, (unsigned long long)batch_run.machine_time,
           (unsigned)raw_batch, (unsigned long long)batch_run.machine_time, (unsigned long long)release_request, (unsigned long long)release_run.machine_time, (unsigned)raw_release,
           (unsigned long long)release_run.machine_time, (unsigned long long)press_request, (unsigned long long)press_run.machine_time, (unsigned)raw_press, late_name, bits_name,
           duplicate_name, full_name, digest_before_hex, digest_after_hex);
    if (raw_batch != 0xFEu || raw_release != 0xFFu || raw_press != 0xFEu) {
        return io_failure(mode, OUT_GUEST_FAILURE, "queue_guest_value");
    }
    printf("io-proof mode=queue outcome=pass events=1026 " LABEL "\n");
    return OUT_PASS;
}

static uint32_t io_last_record_bytes(const uint8_t *bytes, uint64_t length, uint32_t count)
{
    uint64_t offset = 0u;
    uint32_t last = 0u;
    uint32_t seen;

    for (seen = 0u; seen < count; seen++) {
        uint32_t record_bytes = (uint32_t)video_u16(bytes + (size_t)offset + 16u);

        last = record_bytes;
        offset += (uint64_t)record_bytes;
    }
    return offset == length ? last : 0u;
}

static int io_video_literal_matches(uint32_t active_x, uint32_t active_w, uint16_t first_index, uint16_t first_color, uint16_t expected_index)
{
    return active_x == 24u && active_w == 256u && first_index == expected_index && first_color == 0x0166u;
}

static int io_video_small_proof(const char *mode, struct host *h, size_t rounded, const duospool_boot_request *boot_request,
                                duospool_boot_result *boot_result, const duospool_run_result *ready_run)
{
    duospool_sink adequate_sink;
    duospool_sink limited_sink;
    duospool_run_result adequate_run;
    duospool_run_result limited_run;
    duospool_boot_result second_boot;
    duospool_run_result second_ready;
    uint8_t *guarded = NULL;
    uint8_t *limited_bytes = NULL;
    uint64_t run_request;
    uint64_t capacity64;
    uint64_t prefix_bytes;
    uint64_t tail_capacity;
    size_t allocation_bytes;
    size_t capacity;
    uint32_t last_record;
    uint32_t i;
    int guards_ok = 1;
    int suffix_ok = 1;
    int prefix_equal;
    const char *why;
    const char *failure = NULL;

    if (IO_VIDEO_WINDOW_MCLK > UINT64_MAX - ready_run->machine_time) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "video_time_overflow");
    }
    run_request = ready_run->machine_time + IO_VIDEO_WINDOW_MCLK;
    h->video = (uint8_t *)aligned_alloc(DUOSPOOL_SINK_ALIGN, IO_VIDEO_CAPACITY);
    if (h->video == NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "out_of_memory");
    }
    memset(h->video, 0, IO_VIDEO_CAPACITY);
    memset(&adequate_sink, 0, sizeof adequate_sink);
    adequate_sink.struct_size = (uint32_t)sizeof adequate_sink;
    adequate_sink.kind = DUOSPOOL_SINK_VIDEO;
    adequate_sink.capacity = (uint32_t)IO_VIDEO_CAPACITY;
    adequate_sink.data = h->video;
    why = io_run_until(boot_result->machine, run_request, &adequate_sink, &adequate_run);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    if (adequate_sink.bytes > IO_VIDEO_CAPACITY || adequate_sink.count == 0u || adequate_sink.lost != 0u || adequate_sink.first != 0u ||
        adequate_sink.seq != adequate_sink.count || !video_records(h->video, adequate_sink.bytes, adequate_sink.count)) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "adequate_video_structure");
    }
    last_record = io_last_record_bytes(h->video, adequate_sink.bytes, adequate_sink.count);
    if (last_record == 0u || adequate_sink.bytes <= 1u || adequate_sink.bytes < (uint64_t)last_record) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "adequate_video_extent");
    }
    capacity64 = adequate_sink.bytes - UINT64_C(1);
    prefix_bytes = adequate_sink.bytes - (uint64_t)last_record;
    tail_capacity = capacity64 - prefix_bytes;
    if (tail_capacity >= (uint64_t)last_record || capacity64 > UINT32_MAX || capacity64 > (uint64_t)(SIZE_MAX - 2u * IO_CANARY_BYTES - 7u)) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "limited_capacity");
    }
    capacity = (size_t)capacity64;
    allocation_bytes = (capacity + 2u * IO_CANARY_BYTES + 7u) & ~(size_t)7u;
    guarded = (uint8_t *)aligned_alloc(DUOSPOOL_SINK_ALIGN, allocation_bytes);
    if (guarded == NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "out_of_memory");
    }
    memset(guarded, 0xCC, allocation_bytes);
    memset(guarded, 0xA5, IO_CANARY_BYTES);
    limited_bytes = guarded + IO_CANARY_BYTES;
    memset(limited_bytes + capacity, 0x5A, IO_CANARY_BYTES);

    why = io_reboot_ready(h->machine_memory, rounded, boot_request, &second_boot, ready_run->machine_time, &second_ready);
    if (why != NULL) {
        failure = why;
        goto fail;
    }
    if (second_ready.machine_time != ready_run->machine_time) {
        failure = "fresh_ready_time_mismatch";
        goto fail;
    }
    memset(&limited_sink, 0, sizeof limited_sink);
    limited_sink.struct_size = (uint32_t)sizeof limited_sink;
    limited_sink.kind = DUOSPOOL_SINK_VIDEO;
    limited_sink.capacity = (uint32_t)capacity64;
    limited_sink.data = limited_bytes;
    why = io_run_until(second_boot.machine, run_request, &limited_sink, &limited_run);
    if (why != NULL) {
        failure = why;
        goto fail;
    }
    prefix_equal = limited_sink.bytes <= adequate_sink.bytes && memcmp(h->video, limited_bytes, (size_t)limited_sink.bytes) == 0;
    if (limited_sink.first != 0u || limited_sink.bytes != prefix_bytes || limited_sink.bytes > capacity64 || limited_sink.count != adequate_sink.count - 1u ||
        limited_sink.lost == 0u || limited_sink.seq != (uint64_t)limited_sink.count + (uint64_t)limited_sink.lost || !video_records(limited_bytes, limited_sink.bytes, limited_sink.count) ||
        !prefix_equal || tail_capacity >= (uint64_t)last_record) {
        failure = "limited_video_prefix";
        goto fail;
    }
    for (i = 0u; i < IO_CANARY_BYTES; i++) {
        if (guarded[i] != 0xA5u || limited_bytes[capacity + (size_t)i] != 0x5Au) {
            guards_ok = 0;
        }
    }
    for (i = (uint32_t)limited_sink.bytes; i < (uint32_t)capacity64; i++) {
        if (limited_bytes[i] != 0xCCu) {
            suffix_ok = 0;
        }
    }
    if (!guards_ok || !suffix_ok) {
        failure = "limited_video_guard";
        goto fail;
    }
    printf("io-video-small fresh_machines=2 ready_mclk=%llu run_request=%llu adequate_returned=%llu adequate_count=%u adequate_bytes=%llu capacity=%u next_record_bytes=%u tail_capacity=%llu limited_returned=%llu limited_count=%u limited_lost=%u limited_seq=%llu limited_bytes=%llu prefix_bytes=%llu structure=ok prefix_equal=1 canaries=ok suffix=untouched verdict=ok evidence=E0-repeatability-only\n",
           (unsigned long long)ready_run->machine_time, (unsigned long long)run_request, (unsigned long long)adequate_run.machine_time, adequate_sink.count,
           (unsigned long long)adequate_sink.bytes, (unsigned)capacity64, last_record, (unsigned long long)tail_capacity,
           (unsigned long long)limited_run.machine_time, limited_sink.count, limited_sink.lost, (unsigned long long)limited_sink.seq,
           (unsigned long long)limited_sink.bytes, (unsigned long long)prefix_bytes);
    free(guarded);
    printf("io-proof mode=video-small outcome=pass " LABEL "\n");
    return OUT_PASS;

fail:
    free(guarded);
    return io_failure(mode, OUT_HARNESS_FAILURE, failure != NULL ? failure : "video_small_failure");
}

static int io_video_invalid_proof(const char *mode, duospool_machine *machine, void *machine_memory, uint64_t ready_time)
{
    duospool_run_request request;
    duospool_sink sink;
    duospool_sink sink_before;
    duospool_run_result result;
    duospool_run_result result_before;
    uint8_t before[DUOSPOOL_DIGEST_BYTES];
    uint8_t after[DUOSPOOL_DIGEST_BYTES];
    uint8_t overlap_before[64];
    const char *null_name;
    const char *overlap_name;
    const char *why;
    uint32_t status;
    int null_unchanged;
    int overlap_unchanged;

    if (IO_POLL_WINDOW_MCLK > UINT64_MAX - ready_time) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "invalid_video_time_overflow");
    }
    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.until_mclk = ready_time + IO_POLL_WINDOW_MCLK;
    request.sink_count = 1u;
    request.sinks = &sink;
    memset(&sink, 0x5Au, sizeof sink);
    sink.struct_size = (uint32_t)sizeof sink;
    sink.reserved = 0u;
    sink.kind = DUOSPOOL_SINK_VIDEO;
    sink.capacity = 64u;
    sink.data = NULL;
    sink_before = sink;
    memset(&result, 0xA5, sizeof result);
    result_before = result;
    why = io_digest(machine, before);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    status = duospool_run(machine, &request, &result);
    null_name = status_text(status);
    why = io_digest(machine, after);
    null_unchanged = why == NULL && null_name != NULL && strcmp(null_name, "run.memory_invalid") == 0 && memcmp(&sink, &sink_before, sizeof sink) == 0 &&
                     memcmp(&result, &result_before, sizeof result) == 0 && memcmp(before, after, sizeof before) == 0;
    if (!null_unchanged) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why != NULL ? why : "null_storage_refusal_mutated");
    }

    memset(&sink, 0x5Au, sizeof sink);
    sink.struct_size = (uint32_t)sizeof sink;
    sink.reserved = 0u;
    sink.kind = DUOSPOOL_SINK_VIDEO;
    sink.capacity = (uint32_t)sizeof overlap_before;
    sink.data = machine_memory;
    sink_before = sink;
    memcpy(overlap_before, machine_memory, sizeof overlap_before);
    memset(&result, 0xA5, sizeof result);
    result_before = result;
    why = io_digest(machine, before);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    status = duospool_run(machine, &request, &result);
    overlap_name = status_text(status);
    why = io_digest(machine, after);
    overlap_unchanged = why == NULL && overlap_name != NULL && strcmp(overlap_name, "run.memory_invalid") == 0 && memcmp(&sink, &sink_before, sizeof sink) == 0 &&
                        memcmp(&result, &result_before, sizeof result) == 0 && memcmp(before, after, sizeof before) == 0 && memcmp(machine_memory, overlap_before, sizeof overlap_before) == 0;
    if (!overlap_unchanged) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why != NULL ? why : "overlap_refusal_mutated");
    }
    printf("io-video-invalid null_reason=%s null_unchanged=1 overlap_reason=%s overlap_unchanged=1 digest_equal=1 caller_bytes_equal=1 evidence=E0-repeatability-only\n", null_name, overlap_name);
    printf("io-proof mode=video-invalid outcome=pass " LABEL "\n");
    return OUT_PASS;
}

/* ---- the checkpoint proof: one machine saved, restored into another and continued ---- */

/* the sinks of one machine: two windows, each with two sinks of two kinds */
struct ck_side {
    duospool_sink first[2];  /* PSG and PCM */
    duospool_sink second[2]; /* video and PCM */
    duospool_run_result first_run;
    duospool_run_result second_run;
    uint8_t digest[DUOSPOOL_DIGEST_BYTES];
};

static void ck_sink(duospool_sink *sink, uint32_t kind, uint8_t *data, uint32_t capacity)
{
    memset(sink, 0, sizeof *sink);
    sink->struct_size = (uint32_t)sizeof *sink;
    sink->kind = kind;
    sink->capacity = capacity;
    sink->data = data;
}

static const char *ck_run(duospool_machine *machine, uint64_t until, duospool_sink sinks[2], duospool_run_result *result)
{
    duospool_run_request request;
    uint32_t status;

    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.until_mclk = until;
    request.sink_count = 2u;
    request.sinks = sinks;
    memset(result, 0, sizeof *result);
    status = duospool_run(machine, &request, result);
    if (status != DUOSPOOL_OK) {
        return status_text(status);
    }
    return result->reason == DUOSPOOL_RUN_UNTIL && result->machine_time >= until ? NULL : "run_result";
}

/* both windows of one machine from the capture time, then its digest */
static const char *ck_continue(duospool_machine *machine, uint64_t capture_time, struct ck_side *side)
{
    const char *why = ck_run(machine, capture_time + CK_AUDIO_WINDOW_MCLK, side->first, &side->first_run);

    if (why == NULL) {
        why = ck_run(machine, capture_time + CK_AUDIO_WINDOW_MCLK + IO_VIDEO_WINDOW_MCLK, side->second, &side->second_run);
    }
    return why != NULL ? why : io_digest(machine, side->digest);
}

/* the uninterrupted source must have produced something in every sink, or an equal comparison would say nothing */
static int ck_sink_filled(const duospool_sink *sink)
{
    return sink->count != 0u && sink->bytes != 0u && sink->lost == 0u;
}

static int ck_any_nonzero(const duospool_sink *sink)
{
    const uint8_t *bytes = (const uint8_t *)sink->data;
    size_t i;

    for (i = 0u; i < (size_t)sink->bytes; i++) {
        if (bytes[i] != 0u) {
            return 1;
        }
    }
    return 0;
}

static int ck_same_sink(const duospool_sink *a, const duospool_sink *b)
{
    return a->count == b->count && a->lost == b->lost && a->seq == b->seq && a->bytes == b->bytes && a->first == b->first &&
           (a->bytes == 0u || memcmp(a->data, b->data, (size_t)a->bytes) == 0);
}

static int io_checkpoint_proof(const char *mode, duospool_machine *source, struct host *h, size_t memory_size, const duospool_boot_request *request)
{
    const int skip = strcmp(mode, "checkpoint-skip-restore") == 0;
    const size_t psg_bytes = (size_t)PSG_CAPACITY * DUOSPOOL_PSG_RECORD_BYTES;
    const size_t pcm_bytes = (size_t)CK_PCM_CAPACITY * DUOSPOOL_PCM_FRAME_BYTES;
    const size_t side_bytes = psg_bytes + 2u * pcm_bytes + IO_VIDEO_CAPACITY;
    struct ck_side sides[2]; /* 0 the uninterrupted source, 1 the target */
    duospool_boot_result target_boot;
    duospool_machine *target;
    duospool_run_result run;
    duospool_run_result target_run;
    duospool_input_event events[2];
    duospool_restore_result restored;
    uint8_t host_in[CK_HOST_BYTES];
    uint8_t host_back[CK_HOST_BYTES];
    uint8_t source_digest[DUOSPOOL_DIGEST_BYTES];
    uint8_t target_digest[DUOSPOOL_DIGEST_BYTES];
    uint8_t *checkpoint = NULL;
    uint64_t capture_time;
    size_t checkpoint_bytes;
    uint32_t status;
    uint32_t i;
    const char *why;
    int same = 1;
    int code = OUT_HARNESS_FAILURE;

    h->spare_memory = aligned_alloc(duospool_machine_align(), memory_size);
    h->video = (uint8_t *)aligned_alloc(DUOSPOOL_SINK_ALIGN, 2u * side_bytes);
    if (h->spare_memory == NULL || h->video == NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "out_of_memory");
    }
    memset(h->video, 0, 2u * side_bytes);
    memset(sides, 0, sizeof sides);
    for (i = 0u; i < 2u; i++) {
        uint8_t *base = h->video + (size_t)i * side_bytes;

        ck_sink(&sides[i].first[0], DUOSPOOL_SINK_PSG, base, PSG_CAPACITY);
        ck_sink(&sides[i].first[1], DUOSPOOL_SINK_PCM, base + psg_bytes, CK_PCM_CAPACITY);
        ck_sink(&sides[i].second[0], DUOSPOOL_SINK_VIDEO, base + psg_bytes + pcm_bytes, IO_VIDEO_CAPACITY);
        ck_sink(&sides[i].second[1], DUOSPOOL_SINK_PCM, base + psg_bytes + pcm_bytes + IO_VIDEO_CAPACITY, CK_PCM_CAPACITY);
    }

    /* the target: the same boot request, then another time under other input */
    memset(&target_boot, 0, sizeof target_boot);
    status = duospool_boot(h->spare_memory, memory_size, request, &target_boot);
    if (status != DUOSPOOL_OK || target_boot.machine == NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, status != DUOSPOOL_OK ? status_text(status) : "no_machine");
    }
    target = target_boot.machine;
    events[0].at = UINT64_C(1);
    events[0].port = 1u;
    events[0].mask = 2u;
    status = duospool_input_push(target, events, 1u);
    if (status != DUOSPOOL_OK) {
        return io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
    }
    why = io_run_until(target, CK_TARGET_MCLK, NULL, &target_run);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }

    /* the source: button I held and its release still queued at the capture */
    why = io_run_until(source, UINT64_C(1), NULL, &run);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    events[0].at = run.machine_time;
    events[0].port = 1u;
    events[0].mask = 1u;
    events[1].at = run.machine_time + CK_RELEASE_OFFSET_MCLK;
    events[1].port = 1u;
    events[1].mask = 0u;
    status = duospool_input_push(source, events, 2u);
    if (status != DUOSPOOL_OK) {
        return io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
    }
    why = io_run_until(source, run.machine_time + CK_SOURCE_PAST_MCLK, NULL, &run);
    if (why != NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, why);
    }
    capture_time = run.machine_time;
    for (i = 0u; i < CK_HOST_BYTES; i++) {
        host_in[i] = (uint8_t)(0xC0u + i);
    }
    checkpoint_bytes = duospool_snapshot_size(CK_HOST_BYTES);
    if (checkpoint_bytes == 0u || (checkpoint = (uint8_t *)malloc(checkpoint_bytes)) == NULL) {
        return io_failure(mode, OUT_HARNESS_FAILURE, "checkpoint_size");
    }
    status = duospool_snapshot(source, host_in, CK_HOST_BYTES, checkpoint, checkpoint_bytes);
    if (status != DUOSPOOL_OK) {
        code = io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
        goto done;
    }

    if (!skip) {
        memset(&restored, 0, sizeof restored);
        memset(host_back, 0, sizeof host_back);
        status = duospool_restore(target, checkpoint, checkpoint_bytes, host_back, CK_HOST_BYTES, &restored);
        if (status != DUOSPOOL_OK) {
            code = io_failure(mode, OUT_HARNESS_FAILURE, status_text(status));
            goto done;
        }
        why = io_digest(source, source_digest);
        if (why == NULL) {
            why = io_digest(target, target_digest);
        }
        if (why != NULL) {
            code = io_failure(mode, OUT_HARNESS_FAILURE, why);
            goto done;
        }
        if (restored.machine_time != capture_time || restored.held_mask != 1u || restored.pending_inputs != 1u || memcmp(host_in, host_back, sizeof host_in) != 0 ||
            memcmp(source_digest, target_digest, sizeof source_digest) != 0) {
            code = io_failure(mode, OUT_GUEST_FAILURE, "checkpoint_diverged");
            goto done;
        }
    }

    why = ck_continue(source, capture_time, &sides[0]);
    if (why == NULL) {
        why = ck_continue(target, capture_time, &sides[1]);
    }
    if (why != NULL) {
        code = io_failure(mode, OUT_HARNESS_FAILURE, why);
        goto done;
    }
    for (i = 0u; i < 2u; i++) {
        if (!ck_sink_filled(&sides[0].first[i]) || !ck_sink_filled(&sides[0].second[i])) {
            code = io_failure(mode, OUT_HARNESS_FAILURE, "checkpoint_vacuous");
            goto done;
        }
        same = same && ck_same_sink(&sides[0].first[i], &sides[1].first[i]) && ck_same_sink(&sides[0].second[i], &sides[1].second[i]);
    }
    if (!ck_any_nonzero(&sides[0].second[1])) {
        code = io_failure(mode, OUT_HARNESS_FAILURE, "checkpoint_silent");
        goto done;
    }
    same = same && sides[0].first_run.machine_time == sides[1].first_run.machine_time && sides[0].second_run.machine_time == sides[1].second_run.machine_time &&
           memcmp(sides[0].digest, sides[1].digest, sizeof sides[0].digest) == 0;
    printf("io-checkpoint capture_mclk=%llu checkpoint_bytes=%llu end_mclk=%llu psg_records=%u pcm_frames=%u pcm_first=%llu video_records=%u video_bytes=%llu pcm2_frames=%u pcm2_first=%llu equal=%d " LABEL "\n",
           (unsigned long long)capture_time, (unsigned long long)checkpoint_bytes, (unsigned long long)sides[0].second_run.machine_time, sides[0].first[0].count, sides[0].first[1].count,
           (unsigned long long)sides[0].first[1].first, sides[0].second[0].count, (unsigned long long)sides[0].second[0].bytes, sides[0].second[1].count,
           (unsigned long long)sides[0].second[1].first, same);
    if (!same) {
        code = io_failure(mode, OUT_GUEST_FAILURE, "checkpoint_diverged");
        goto done;
    }
    printf("io-proof mode=%s outcome=pass " LABEL "\n", mode);
    code = OUT_PASS;
done:
    free(checkpoint);
    return code;
}

static int io_proof(const struct options *o, struct host *h)
{
    duospool_boot_request boot_request;
    duospool_boot_result boot_result;
    duospool_run_result first_run;
    duospool_run_result ready_run;
    duospool_run_result proof_run;
    duospool_run_result release_run;
    duospool_input_event event;
    duospool_sink sink;
    uint8_t block[BLOCK_SIZE];
    size_t size;
    size_t align;
    size_t rounded;
    uint32_t status;
    uint32_t abi;
    uint64_t ready_bound;
    uint64_t run_bound;
    uint64_t event_at;
    uint64_t poll_request;
    uint64_t poll_returned;
    uint64_t poll_overshoot;
    uint64_t release_at = 0u;
    uint64_t release_request = 0u;
    uint8_t neutral = 0u;
    uint8_t actual = 0u;
    uint8_t released = 0u;
    int release_observed = 0;
    int outcome = OUT_PASS;
    struct verdict ready_verdict;
    const char *why;

    if (o->id != 30u || o->checks != 1u) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "fixture_request");
    }
    abi = duospool_abi_version();
    if (abi != DUOSPOOL_ABI_VERSION || abi != ABI_PIN) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "abi_mismatch");
    }
    why = read_rom(o->rom, h);
    if (why != NULL) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, why);
    }
    size = duospool_machine_size();
    align = duospool_machine_align();
    if (size == 0u || align == 0u || (align & (align - 1u)) != 0u || size > SIZE_MAX - (align - 1u)) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "machine_size_or_align");
    }
    rounded = ((size + align - 1u) / align) * align;
    h->machine_memory = aligned_alloc(align, rounded);
    if (h->machine_memory == NULL) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "out_of_memory");
    }
    memset(&boot_request, 0, sizeof boot_request);
    boot_request.struct_size = (uint32_t)sizeof boot_request;
    boot_request.profile_id = "pce-hucard-2btn";
    boot_request.profile_rev = 1u;
    boot_request.binding_count = (uint32_t)(sizeof profile_binding / sizeof profile_binding[0]);
    boot_request.bindings = profile_binding;
    boot_request.mapper = "plain";
    boot_request.byte_order = DUOSPOOL_BYTE_ORDER_PCE;
    boot_request.header = DUOSPOOL_HEADER_NONE;
    boot_request.content = h->rom;
    boot_request.length = h->rom_len;
    memset(&boot_result, 0, sizeof boot_result);
    status = duospool_boot(h->machine_memory, rounded, &boot_request, &boot_result);
    if (status != DUOSPOOL_OK || boot_result.machine == NULL) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, status != DUOSPOOL_OK ? status_text(status) : "no_machine");
    }
    /* before any run: the fixture writes the PSG only during its setup, so the capture must come before that */
    if (strcmp(o->io_proof, "checkpoint") == 0 || strcmp(o->io_proof, "checkpoint-skip-restore") == 0) {
        return io_checkpoint_proof(o->io_proof, boot_result.machine, h, rounded, &boot_request);
    }

    if (duospool_peek_ram(boot_result.machine, BLOCK_OFFSET, block, BLOCK_SIZE) != DUOSPOOL_OK) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "pre_step_peek");
    }
    if (memcmp(block, "DSV1", 4u) == 0 && block[4] == 0xA5u && block[5] == 0x5Au) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "pre_step_done");
    }
    why = io_run_until(boot_result.machine, UINT64_C(1), NULL, &first_run);
    if (why != NULL) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, why);
    }
    if (first_run.machine_time <= UINT64_C(1) || first_run.overshoot == 0u || first_run.steps == 0u) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "whole_step_overshoot");
    }

    ready_bound = o->until < IO_READY_MAX_MCLK ? o->until : IO_READY_MAX_MCLK;
    if (ready_bound <= first_run.machine_time) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "ready_bound");
    }
    why = io_run_until(boot_result.machine, ready_bound, NULL, &ready_run);
    if (why != NULL) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, why);
    }
    memset(&ready_verdict, 0, sizeof ready_verdict);
    if (duospool_peek_ram(boot_result.machine, BLOCK_OFFSET, block, BLOCK_SIZE) != DUOSPOOL_OK) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "readiness_peek");
    }
    judge(block, o->id, o->checks, &ready_verdict);
    if (ready_verdict.outcome != OUT_PASS) {
        say(o, &ready_verdict, "until");
        return ready_verdict.outcome;
    }
    if (duospool_peek_ram(boot_result.machine, IO_PAD_OFFSET, &neutral, 1u) != DUOSPOOL_OK) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "neutral_peek");
    }

    if (strcmp(o->io_proof, "queue") == 0) {
        if (neutral != 0xFFu) {
            return io_failure(o->io_proof, OUT_GUEST_FAILURE, "neutral_pad");
        }
        return io_queue_proof(o->io_proof, boot_result.machine, ready_run.machine_time);
    }
    if (strcmp(o->io_proof, "video-small") == 0) {
        if (neutral != 0xFFu) {
            return io_failure(o->io_proof, OUT_GUEST_FAILURE, "neutral_pad");
        }
        return io_video_small_proof(o->io_proof, h, rounded, &boot_request, &boot_result, &ready_run);
    }
    if (strcmp(o->io_proof, "video-invalid") == 0) {
        if (neutral != 0xFFu) {
            return io_failure(o->io_proof, OUT_GUEST_FAILURE, "neutral_pad");
        }
        return io_video_invalid_proof(o->io_proof, boot_result.machine, h->machine_memory, ready_run.machine_time);
    }

    if (strcmp(o->io_proof, "video") == 0 || strcmp(o->io_proof, "video-bad-literal") == 0) {
        const uint8_t *background;
        uint32_t active_w;
        uint32_t active_x;
        uint16_t first_index;
        uint16_t first_color;
        uint16_t expected_index;
        const char *video_why = NULL;
        uint64_t video_end;
        uint64_t frame_start = 0u;
        int video_ok;

        if (neutral != 0xFFu) {
            printf("io-video fixture=consumer_io ready=%02X verdict=wrong reason=neutral_pad " LABEL "\n", (unsigned)neutral);
            return io_failure(o->io_proof, OUT_GUEST_FAILURE, "neutral_pad");
        }
        if (IO_VIDEO_WINDOW_MCLK > UINT64_MAX - ready_run.machine_time) {
            return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "video_time_overflow");
        }
        video_end = ready_run.machine_time + IO_VIDEO_WINDOW_MCLK;
        h->video = (uint8_t *)aligned_alloc(DUOSPOOL_SINK_ALIGN, IO_VIDEO_CAPACITY);
        if (h->video == NULL) {
            return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "out_of_memory");
        }
        memset(h->video, 0, IO_VIDEO_CAPACITY);
        memset(&sink, 0, sizeof sink);
        sink.struct_size = (uint32_t)sizeof sink;
        sink.kind = DUOSPOOL_SINK_VIDEO;
        sink.capacity = (uint32_t)IO_VIDEO_CAPACITY;
        sink.data = h->video;
        why = io_run_until(boot_result.machine, video_end, &sink, &proof_run);
        if (why != NULL) {
            return io_failure(o->io_proof, OUT_HARNESS_FAILURE, why);
        }
        if (sink.bytes > IO_VIDEO_CAPACITY || sink.first != 0u || sink.count == 0u || sink.bytes == 0u || sink.seq != (uint64_t)sink.count + (uint64_t)sink.lost ||
            !video_records(h->video, sink.bytes, sink.count)) {
            printf("io-video fixture=consumer_io ready_mclk=%llu run_request=%llu run_returned=%llu count=%u lost=%u seq=%llu bytes=%llu capacity=%u structure=bad verdict=harness_failure " LABEL "\n",
                   (unsigned long long)ready_run.machine_time, (unsigned long long)video_end, (unsigned long long)proof_run.machine_time, sink.count, sink.lost,
                   (unsigned long long)sink.seq, (unsigned long long)sink.bytes, (unsigned)IO_VIDEO_CAPACITY);
            return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "video_structure");
        }
        background = io_video_background(h->video, sink.bytes, ready_run.machine_time, &frame_start, &video_why);
        if (background == NULL) {
            return io_failure(o->io_proof, OUT_HARNESS_FAILURE, video_why != NULL ? video_why : "video_frame_missing");
        }
        active_x = (uint32_t)video_u16(background + 22u);
        active_w = (uint32_t)video_u16(background + 24u);
        first_index = video_u16(background + VIDEO_HEADER_BYTES);
        first_color = video_u16(background + VIDEO_HEADER_BYTES + 2u * active_w);
        expected_index = strcmp(o->io_proof, "video-bad-literal") == 0 ? 14u : 15u;
        video_ok = io_video_literal_matches(active_x, active_w, first_index, first_color, expected_index);
        printf("io-video fixture=consumer_io ready_mclk=%llu run_request=%llu run_returned=%llu overshoot=%llu frame_start=%llu frame=%u line=%u active_x=%u active_w=%u first_index=%u first_color=0x%04X count=%u lost=%u seq=%llu bytes=%llu capacity=%u structure=ok verdict=%s model=LED-VID-0010,LED-VID-0001,LED-VID-0003,LED-VID-0004 expected_index=%u expected_color=0x0166 " LABEL "\n",
               (unsigned long long)ready_run.machine_time, (unsigned long long)video_end, (unsigned long long)proof_run.machine_time, (unsigned long long)proof_run.overshoot,
               (unsigned long long)frame_start, video_u32(background + 8u), (unsigned)video_u16(background + 12u), active_x, active_w, (unsigned)first_index, (unsigned)first_color,
               sink.count, sink.lost, (unsigned long long)sink.seq, (unsigned long long)sink.bytes, (unsigned)IO_VIDEO_CAPACITY, video_ok ? "ok" : "wrong_literal", (unsigned)expected_index);
        if (video_ok) {
            printf("io-proof mode=%s outcome=pass " LABEL "\n", o->io_proof);
            return OUT_PASS;
        }
        return io_failure(o->io_proof, OUT_GUEST_FAILURE, "video_literal");
    }

    if (neutral != 0xFFu) {
        printf("io-input mode=%s ready_request=%llu ready_returned=%llu neutral=%02X target=FE verdict=wrong " LABEL "\n", o->io_proof,
               (unsigned long long)ready_bound, (unsigned long long)ready_run.machine_time, (unsigned)neutral);
        return io_failure(o->io_proof, OUT_GUEST_FAILURE, "neutral_pad");
    }
    event_at = ready_run.machine_time;
#if IO_EVENT_OFFSET_MCLK > 0
    if (IO_EVENT_OFFSET_MCLK > UINT64_MAX - event_at) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "input_time_overflow");
    }
#endif
    event_at += IO_EVENT_OFFSET_MCLK;
    if (strcmp(o->io_proof, "none") != 0) {
        memset(&event, 0, sizeof event);
        event.at = event_at;
        event.port = 1u;
        event.mask = strcmp(o->io_proof, "correct") == 0 ? 1u : 2u;
        status = duospool_input_push(boot_result.machine, &event, 1u);
        if (status != DUOSPOOL_OK) {
            return io_failure(o->io_proof, OUT_HARNESS_FAILURE, status_text(status));
        }
    }
    if (IO_POLL_WINDOW_MCLK > UINT64_MAX - ready_run.machine_time) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "input_time_overflow");
    }
    run_bound = ready_run.machine_time + IO_POLL_WINDOW_MCLK;
    poll_request = run_bound;
    why = io_run_until(boot_result.machine, run_bound, NULL, &proof_run);
    if (why != NULL) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, why);
    }
    if (duospool_peek_ram(boot_result.machine, IO_PAD_OFFSET, &actual, 1u) != DUOSPOOL_OK) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "input_peek");
    }
    poll_returned = proof_run.machine_time;
    poll_overshoot = proof_run.overshoot;
    if (actual != 0xFEu) {
        outcome = OUT_GUEST_FAILURE;
    }
    if (strcmp(o->io_proof, "correct") == 0 && outcome == OUT_PASS) {
        if (IO_POLL_WINDOW_MCLK > UINT64_MAX - proof_run.machine_time) {
            return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "release_time_overflow");
        }
        release_at = proof_run.machine_time;
        event.at = release_at;
        event.mask = 0u;
        status = duospool_input_push(boot_result.machine, &event, 1u);
        if (status != DUOSPOOL_OK) {
            return io_failure(o->io_proof, OUT_HARNESS_FAILURE, status_text(status));
        }
        release_request = release_at + IO_POLL_WINDOW_MCLK;
        why = io_run_until(boot_result.machine, release_request, NULL, &release_run);
        if (why != NULL) {
            return io_failure(o->io_proof, OUT_HARNESS_FAILURE, why);
        }
        if (duospool_peek_ram(boot_result.machine, IO_PAD_OFFSET, &released, 1u) != DUOSPOOL_OK) {
            return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "release_peek");
        }
        release_observed = 1;
        if (released != 0xFFu) {
            outcome = OUT_GUEST_FAILURE;
        }
    }
    printf("io-input mode=%s ready_request=%llu ready_returned=%llu ready_overshoot=%llu pre_done=0 neutral=%02X event_submitted=%d event_at=%llu poll_request=%llu poll_returned=%llu poll_overshoot=%llu target=FE actual=%02X release_observed=%d release_at=%llu release_request=%llu release_returned=%llu released=%02X outcome=%s reason=%s " LABEL "\n",
           o->io_proof, (unsigned long long)ready_bound, (unsigned long long)ready_run.machine_time, (unsigned long long)ready_run.overshoot, (unsigned)neutral,
           strcmp(o->io_proof, "none") == 0 ? 0 : 1, (unsigned long long)event_at, (unsigned long long)poll_request, (unsigned long long)poll_returned, (unsigned long long)poll_overshoot,
           (unsigned)actual, release_observed, (unsigned long long)release_at,
           (unsigned long long)release_request,
           (unsigned long long)(release_observed ? release_run.machine_time : UINT64_C(0)), (unsigned)released, outcome_name(outcome), outcome == OUT_PASS ? "none" : "input_value");
    return outcome;
}

/* one consumer run; returns the exit code. host_free is the caller's. */
static int consume(const struct options *o, struct host *h)
{
    struct verdict v;
    duospool_boot_request rq;
    duospool_boot_result br;
    duospool_run_request rr;
    duospool_run_result res;
    duospool_sink sinks[2];
    uint8_t block[BLOCK_SIZE];
    uint8_t digest[DUOSPOOL_DIGEST_BYTES];
    char hex[65];
    const char *why;
    size_t size;
    size_t align;
    size_t rounded;
    uint32_t st;
    uint32_t abi;
    uint32_t sink_count = 0u;
    uint64_t pcm_frames = 0u;
    int pcm_ok = 1;
    int video_ok = 1;
    int code;

    memset(&v, 0, sizeof v);
    /* the ABI comparison comes first: the library, the header macro and the number this source was written against must all be equal */
    abi = duospool_abi_version();
    if (abi != DUOSPOOL_ABI_VERSION || abi != ABI_PIN) {
        set_verdict(&v, OUT_HARNESS_FAILURE, "abi_mismatch");
        say(o, &v, "none");
        return OUT_HARNESS_FAILURE;
    }
    why = read_rom(o->rom, h);
    if (why != NULL) {
        set_verdict(&v, OUT_HARNESS_FAILURE, why);
        say(o, &v, "none");
        return OUT_HARNESS_FAILURE;
    }
    size = duospool_machine_size();
    align = duospool_machine_align();
    if (size == 0u || align == 0u || (align & (align - 1u)) != 0u) {
        set_verdict(&v, OUT_HARNESS_FAILURE, "machine_size_or_align");
        say(o, &v, "none");
        return OUT_HARNESS_FAILURE;
    }
    rounded = ((size + align - 1u) / align) * align;
    h->machine_memory = aligned_alloc(align, rounded);
    if (h->machine_memory == NULL) {
        set_verdict(&v, OUT_HARNESS_FAILURE, "out_of_memory");
        say(o, &v, "none");
        return OUT_HARNESS_FAILURE;
    }
    memset(&rq, 0, sizeof rq);
    rq.struct_size = (uint32_t)sizeof rq;
    rq.profile_id = "pce-hucard-2btn";
    rq.profile_rev = 1u;
    rq.binding_count = (uint32_t)(sizeof profile_binding / sizeof profile_binding[0]);
    rq.bindings = profile_binding;
    rq.mapper = "plain";
    rq.byte_order = DUOSPOOL_BYTE_ORDER_PCE;
    rq.header = DUOSPOOL_HEADER_NONE;
    rq.content = h->rom;
    rq.length = h->rom_len;
    memset(&br, 0, sizeof br);
    st = duospool_boot(h->machine_memory, rounded, &rq, &br);
    if (st != DUOSPOOL_OK || br.machine == NULL) {
        set_verdict(&v, OUT_HARNESS_FAILURE, st != DUOSPOOL_OK ? status_text(st) : "no_machine");
        say(o, &v, "none");
        return OUT_HARNESS_FAILURE;
    }
    memset(sinks, 0, sizeof sinks);
    if (o->pcm) {
        uint64_t frames = o->until / DUOSPOOL_PCM_MCLK_PER_FRAME + PCM_SLACK;

        if (frames > PCM_FRAME_LIMIT) {
            set_verdict(&v, OUT_HARNESS_FAILURE, "pcm_capacity");
            say(o, &v, "none");
            return OUT_HARNESS_FAILURE;
        }
        h->psg = (uint8_t *)malloc((size_t)PSG_CAPACITY * DUOSPOOL_PSG_RECORD_BYTES);
        h->pcm = (uint8_t *)malloc((size_t)frames * DUOSPOOL_PCM_FRAME_BYTES);
        if (h->psg == NULL || h->pcm == NULL) {
            set_verdict(&v, OUT_HARNESS_FAILURE, "out_of_memory");
            say(o, &v, "none");
            return OUT_HARNESS_FAILURE;
        }
        sinks[0].struct_size = (uint32_t)sizeof sinks[0];
        sinks[0].kind = DUOSPOOL_SINK_PSG;
        sinks[0].capacity = PSG_CAPACITY;
        sinks[0].data = h->psg;
        sinks[1].struct_size = (uint32_t)sizeof sinks[1];
        sinks[1].kind = DUOSPOOL_SINK_PCM;
        sinks[1].capacity = (uint32_t)frames;
        sinks[1].data = h->pcm;
        sink_count = 2u;
    } else if (o->video) {
        h->video = (uint8_t *)aligned_alloc(DUOSPOOL_SINK_ALIGN, VIDEO_CAPACITY);
        if (h->video == NULL) {
            set_verdict(&v, OUT_HARNESS_FAILURE, "out_of_memory");
            say(o, &v, "none");
            return OUT_HARNESS_FAILURE;
        }
        sinks[0].struct_size = (uint32_t)sizeof sinks[0];
        sinks[0].kind = DUOSPOOL_SINK_VIDEO;
        sinks[0].capacity = VIDEO_CAPACITY;
        sinks[0].data = h->video;
        sink_count = 1u;
    }
    memset(&rr, 0, sizeof rr);
    rr.struct_size = (uint32_t)sizeof rr;
    rr.until_mclk = o->until;
    rr.sink_count = sink_count;
    rr.sinks = sinks;
    memset(&res, 0, sizeof res);
    st = duospool_run(br.machine, &rr, &res);
    if (st != DUOSPOOL_OK || res.reason != DUOSPOOL_RUN_UNTIL) {
        set_verdict(&v, OUT_HARNESS_FAILURE, st != DUOSPOOL_OK ? status_text(st) : "run_reason");
        say(o, &v, "none");
        return OUT_HARNESS_FAILURE;
    }
    st = duospool_peek_ram(br.machine, BLOCK_OFFSET, block, BLOCK_SIZE);
    if (st != DUOSPOOL_OK) {
        set_verdict(&v, OUT_HARNESS_FAILURE, status_text(st));
        say(o, &v, "until");
        return OUT_HARNESS_FAILURE;
    }
    judge(block, o->id, o->checks, &v);
    if (o->pcm) {
        /* a lost record is never a truncation: a sink that overflowed is a failure of this host's setup */
        if (sinks[0].lost != 0u || sinks[1].lost != 0u) {
            set_verdict(&v, OUT_HARNESS_FAILURE, "sink_lost");
        }
        pcm_frames = res.machine_time / DUOSPOOL_PCM_MCLK_PER_FRAME;
        pcm_ok = sinks[1].first == 0u && sinks[1].lost == 0u && sinks[1].seq == sinks[1].count && sinks[1].bytes == (uint64_t)sinks[1].count * DUOSPOOL_PCM_FRAME_BYTES &&
                 (sinks[1].count >= pcm_frames ? (uint64_t)sinks[1].count - pcm_frames <= 1u : pcm_frames - (uint64_t)sinks[1].count <= 1u);
    }
    if (o->video) {
        video_ok = sinks[0].bytes <= VIDEO_CAPACITY && sinks[0].first == 0u && sinks[0].count != 0u && sinks[0].bytes != 0u &&
                   sinks[0].seq == (uint64_t)sinks[0].count + (uint64_t)sinks[0].lost && video_records(h->video, sinks[0].bytes, sinks[0].count);
        if (!video_ok) {
            set_verdict(&v, OUT_HARNESS_FAILURE, "video_structure");
        }
    }
    say(o, &v, "until");
    code = v.outcome;
    if (o->evidence) {
        st = duospool_digest(br.machine, digest);
        if (st != DUOSPOOL_OK) {
            printf("outcome=harness_failure fixture=%s id=%u checks=%u pass=0 fail=0 stop=until reason=%s " LABEL "\n", o->fixture, o->id, o->checks, status_text(st));
            return OUT_HARNESS_FAILURE;
        }
        hex32(digest, hex);
        printf("machine_time=%llu digest=%s " LABEL "\n", (unsigned long long)res.machine_time, hex);
    }
    if (o->pcm) {
        printf("pcm structure=%s grid_mclk=%u " LABEL "\n", pcm_ok ? "ok" : "bad", (unsigned)DUOSPOOL_PCM_MCLK_PER_FRAME);
        if (!pcm_ok && code == OUT_PASS) {
            code = OUT_GUEST_FAILURE;
        }
    }
    if (o->video) {
        printf("video structure=%s count=%u lost=%u seq=%llu bytes=%llu first=%llu capacity=%u " LABEL "\n", video_ok ? "ok" : "bad", sinks[0].count, sinks[0].lost,
               (unsigned long long)sinks[0].seq, (unsigned long long)sinks[0].bytes, (unsigned long long)sinks[0].first, (unsigned)VIDEO_CAPACITY);
    }
    return code;
}

int main(int argc, char **argv)
{
    struct options o;
    struct host h;
    int code;

    memset(&h, 0, sizeof h);
    if (!parse_options(argc, argv, &o)) {
        fprintf(stderr, "usage: consumer --rom FILE --fixture NAME --id N --checks N --until N [--evidence] [--pcm | --video | --io-proof MODE]\n");
        return OUT_HARNESS_FAILURE;
    }
    code = o.io_proof != NULL ? io_proof(&o, &h) : consume(&o, &h);
    host_free(&h);
    return code;
}
