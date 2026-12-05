/* SPDX-License-Identifier: MIT OR Apache-2.0 */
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
 *   --io-proof  runs a fresh post-step input or source-literal video proof (correct, none, wrong, video); bounded to one fixture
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

#define ABI_PIN 3u /* the ABI number this source was written against: compared with the library and with the header macro before anything else (D-259) */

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
    return s != NULL && (strcmp(s, "correct") == 0 || strcmp(s, "none") == 0 || strcmp(s, "wrong") == 0 || strcmp(s, "video") == 0);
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
    uint8_t *psg;
    uint8_t *pcm;
    uint8_t *video;
};

static void host_free(struct host *h)
{
    free(h->rom);
    free(h->machine_memory);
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

    if (strcmp(o->io_proof, "video") == 0) {
        const uint8_t *background;
        uint32_t active_w;
        uint32_t active_x;
        uint16_t first_index;
        uint16_t first_color;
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
        video_ok = active_x == 24u && active_w == 256u && first_index == 15u && first_color == 0x0166u;
        printf("io-video fixture=consumer_io ready_mclk=%llu run_request=%llu run_returned=%llu overshoot=%llu frame_start=%llu frame=%u line=%u active_x=%u active_w=%u first_index=%u first_color=0x%04X count=%u lost=%u seq=%llu bytes=%llu capacity=%u structure=ok verdict=%s model=LED-VID-0010,LED-VID-0001,LED-VID-0003,LED-VID-0004 " LABEL "\n",
               (unsigned long long)ready_run.machine_time, (unsigned long long)video_end, (unsigned long long)proof_run.machine_time, (unsigned long long)proof_run.overshoot,
               (unsigned long long)frame_start, video_u32(background + 8u), (unsigned)video_u16(background + 12u), active_x, active_w, (unsigned)first_index, (unsigned)first_color,
               sink.count, sink.lost, (unsigned long long)sink.seq, (unsigned long long)sink.bytes, (unsigned)IO_VIDEO_CAPACITY, video_ok ? "ok" : "wrong_literal");
        if (video_ok) {
            printf("io-proof mode=video outcome=pass " LABEL "\n");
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
    if (IO_EVENT_OFFSET_MCLK > UINT64_MAX - event_at) {
        return io_failure(o->io_proof, OUT_HARNESS_FAILURE, "input_time_overflow");
    }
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
