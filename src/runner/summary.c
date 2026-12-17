/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * summary.c - the post-hoc DSVR v1 reader of the headless runner (plan 21-01; REPRO-01, D-01 to D-06). `duospool-run --summary DIR` re-reads a completed run through the same verify path as `--verify`
 * and then decodes DIR/video.dsvr into line-oriented TAG key=value observations: the first record, the first display record, the first wider-than-default record, the first non-black colour, the per-frame
 * non-black counts of the first 120 frames and one window line. It prints observations only, never a verdict word, and it never names the input directory or a wall-clock time.
 *
 * The directory is gated by dsr_verify_dir first: an absent or incomplete directory (an absent manifest, or an expected artifact that is absent, short, long or digest-mismatched) is missing_artifact
 * and exits 6; a malformed manifest or a recorded lost count is harness_failure and exits 3; a complete directory whose recorded outcome is pass, guest_failure, timeout or cancelled is decoded and
 * exits 0, because a black title is often a timeout and the summary is a reader, not a judge. A verify-complete directory whose run never requested video.dsvr has no stream to decode: an absent
 * video.dsvr is missing_artifact (6, reason dsvr_absent), never harness_failure, because the directory itself is intact. After the gate the DSVR bytes are untrusted: a malformed 19-byte file header, a record arithmetic that does
 * not match rec_bytes = 64 + ((4 * active_w + 7) & ~7), a record that overruns the file or a walk that does not end exactly at EOF is a refusal (exit 3) and no observation is printed. Evidence tier E0
 * (repeatability): a matching digest proves the same bytes were read back, never that they are right.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "duospool_run.h"

#define EVIDENCE "evidence=E0-repeatability-only"

/* The named power-on default active width (D-04): with HDR = 0 the VDC active window is (HDW + 1) * 8 = 8 dots (src/core/vid.c:146). */
#define SUMMARY_DEFAULT_ACTIVE_W 8u

/* The DSVR v1 layout (src/runner/artifact.c:150-158, src/core/vid.c:36-64, src/core/ds_obs.h:52-61). */
#define DSVR_FILE_HEADER_BYTES 19u
#define DSVR_REC_HEADER_BYTES 64u
#define DSVR_MAX_REC_BYTES 2792u /* DS_VID_MAX_REC_BYTES: 64 + ((4 * 682 + 7) & ~7) */
#define DSVR_MAX_DOTS 682u       /* DS_VID_MAX_DOTS: floor(1365 / 2) */
#define DSVR_VERSION 1u
#define DSVR_ACTIVE_K_NONE 0xFFFFu /* active_k on every line that is not a display line (src/core/vid.c:329) */

#define WINDOW_FRAMES 120u /* the window of per-frame observations and the VIDEO_WINDOW statistic */

static uint16_t le16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | (uint16_t)((uint16_t)p[1] << 8));
}

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

struct rec_view {
    uint32_t frame;
    uint32_t line;
    uint32_t frame_lines;
    uint32_t rec_bytes;
    uint32_t active_x;
    uint32_t active_w;
    uint32_t active_k;
    unsigned flags;
};

struct frame_agg {
    uint64_t records;
    uint64_t nonblack;
    uint32_t active_w_max;
    int present;
};

struct summary_out {
    uint64_t bytes;
    uint64_t records;
    struct rec_view first_record;
    int have_first_record;
    struct rec_view first_display;
    int have_first_display;
    struct rec_view first_wide;
    int have_first_wide;
    int have_first_nonblack;
    uint32_t first_nonblack_frame;
    uint32_t first_nonblack_line;
    uint32_t first_nonblack_colour;
    struct frame_agg frames[WINDOW_FRAMES];
    uint64_t frames_total;
    uint64_t frames_nonblack;
    int have_first_nonblack_frame;
    uint32_t first_nonblack_window_frame;
    uint64_t nonblack_max;
    uint64_t all_nonblack;   /* frames of the whole stream with a non-black dot */
    uint64_t all_nonuniform; /* frames whose display lines hold at least two colours */
};

/* finish one frame group: keep its per-frame aggregate for the window and fold it into the window statistics */
static void flush_frame(struct summary_out *out, uint32_t frame, uint64_t records, uint64_t nonblack, uint32_t active_w_max)
{
    if (frame < WINDOW_FRAMES) {
        out->frames[frame].present = 1;
        out->frames[frame].records = records;
        out->frames[frame].nonblack = nonblack;
        out->frames[frame].active_w_max = active_w_max;
        if (nonblack != 0u) {
            out->frames_nonblack++;
            if (!out->have_first_nonblack_frame) {
                out->have_first_nonblack_frame = 1;
                out->first_nonblack_window_frame = frame;
            }
        }
    }
}

/* decode DIR/video.dsvr; NULL on success, otherwise a fixed reason token. Never prints: the caller prints the observations only after a complete walk. */
static const char *decode_dsvr(const char *dir, struct summary_out *out)
{
    uint8_t rec[DSVR_MAX_REC_BYTES];
    uint8_t hdr[DSVR_FILE_HEADER_BYTES];
    char path[1100];
    FILE *fp;
    uint64_t bytes = DSVR_FILE_HEADER_BYTES;
    uint64_t records = 0u;
    uint64_t cur_records = 0u;
    uint64_t cur_nonblack = 0u;
    uint32_t cur_frame = 0u;
    uint32_t cur_active_w_max = 0u;
    int have_cur = 0;
    uint32_t cur_shade = 0u; /* the first display colour of the frame */
    int cur_has_shade = 0;
    int cur_varies = 0;
    int n;

    memset(out, 0, sizeof *out);
    if (strlen(dir) > 900u) {
        /* belt-and-braces: the only current caller, dsr_summary_main, runs dsr_verify_dir first, which already refuses a name this long (verify_bad_path); a future caller keeps the same bound */
        return "dsvr_path"; /* a longer name is refused, never cut (the same bound as verify.c measure()) */
    }
    n = snprintf(path, sizeof path, "%s/%.40s", dir, dsr_art_file(ART_VIDEO));
    if (n <= 0 || (size_t)n >= sizeof path) {
        return "dsvr_path";
    }
    fp = fopen(path, "rb");
    if (fp == NULL) {
        return "dsvr_absent"; /* a complete directory without a video stream: the artifact is missing, not the harness */
    }
    if (fread(hdr, 1u, sizeof hdr, fp) != sizeof hdr) {
        fclose(fp);
        return "dsvr_header";
    }
    if (memcmp(hdr, "duospool-video", 14u) != 0 || hdr[14] != 0u || le32(hdr + 15) != DSVR_VERSION) {
        fclose(fp);
        return "dsvr_header";
    }
    for (;;) {
        size_t got = fread(rec, 1u, DSVR_REC_HEADER_BYTES, fp);
        struct rec_view rv;
        uint32_t rec_bytes;
        uint32_t active_w;
        uint64_t rn = 0u;
        uint32_t first_colour = 0u;
        int has_colour = 0;
        uint32_t j;

        if (got == 0u) {
            if (ferror(fp)) {
                fclose(fp);
                return "dsvr_read";
            }
            break; /* a clean end at exactly EOF */
        }
        if (got != DSVR_REC_HEADER_BYTES) {
            fclose(fp);
            return "dsvr_record"; /* fewer than 64 bytes remain */
        }
        rec_bytes = (uint32_t)le16(rec + 16);
        active_w = (uint32_t)le16(rec + 24);
        if (rec_bytes < DSVR_REC_HEADER_BYTES || rec_bytes > DSVR_MAX_REC_BYTES || active_w > DSVR_MAX_DOTS || rec[35] != (uint8_t)DSVR_VERSION
            || rec_bytes != DSVR_REC_HEADER_BYTES + ((4u * active_w + 7u) & ~7u)) {
            fclose(fp);
            return "dsvr_record";
        }
        if (rec_bytes > DSVR_REC_HEADER_BYTES) {
            size_t plen = (size_t)(rec_bytes - DSVR_REC_HEADER_BYTES);

            if (fread(rec + DSVR_REC_HEADER_BYTES, 1u, plen, fp) != plen) {
                fclose(fp);
                return "dsvr_record"; /* the record overruns the file */
            }
        }
        rv.frame = le32(rec + 8);
        rv.line = (uint32_t)le16(rec + 12);
        rv.frame_lines = (uint32_t)le16(rec + 14);
        rv.rec_bytes = rec_bytes;
        rv.active_x = (uint32_t)le16(rec + 22);
        rv.active_w = active_w;
        rv.active_k = (uint32_t)le16(rec + 28);
        rv.flags = rec[31];
        for (j = 0u; j < active_w; j++) {
            uint32_t colour = (uint32_t)le16(rec + (size_t)(DSVR_REC_HEADER_BYTES + 2u * active_w + 2u * j));

            if (colour != 0u) {
                rn++;
                if (!has_colour) {
                    has_colour = 1;
                    first_colour = colour;
                }
            }
        }
        if (!have_cur || rv.frame != cur_frame) {
            if (have_cur) {
                flush_frame(out, cur_frame, cur_records, cur_nonblack, cur_active_w_max);
                out->all_nonblack += cur_nonblack != 0u ? 1u : 0u;
                out->all_nonuniform += cur_varies ? 1u : 0u;
            }
            cur_has_shade = 0;
            cur_varies = 0;
            cur_frame = rv.frame;
            cur_records = 0u;
            cur_nonblack = 0u;
            cur_active_w_max = 0u;
            have_cur = 1;
            out->frames_total++;
        }
        cur_records++;
        cur_nonblack += rn;
        if (rv.active_k != DSVR_ACTIVE_K_NONE) {
            for (j = 0u; j < active_w && !cur_varies; j++) {
                uint32_t colour = (uint32_t)le16(rec + (size_t)(DSVR_REC_HEADER_BYTES + 2u * active_w + 2u * j));

                if (!cur_has_shade) {
                    cur_has_shade = 1;
                    cur_shade = colour;
                } else if (colour != cur_shade) {
                    cur_varies = 1;
                }
            }
        }
        if (rv.active_w > cur_active_w_max) {
            cur_active_w_max = rv.active_w;
        }
        if (rv.frame < WINDOW_FRAMES && rn > out->nonblack_max) {
            out->nonblack_max = rn; /* the maximum, over the window's records, of that record's non-black count, never a per-frame sum */
        }
        if (!out->have_first_record) {
            out->first_record = rv;
            out->have_first_record = 1;
        }
        if (!out->have_first_display && rv.active_k != DSVR_ACTIVE_K_NONE) {
            out->first_display = rv;
            out->have_first_display = 1;
        }
        if (!out->have_first_wide && rv.active_w > SUMMARY_DEFAULT_ACTIVE_W) {
            out->first_wide = rv;
            out->have_first_wide = 1;
        }
        if (!out->have_first_nonblack && has_colour) {
            out->have_first_nonblack = 1;
            out->first_nonblack_frame = rv.frame;
            out->first_nonblack_line = rv.line;
            out->first_nonblack_colour = first_colour;
        }
        records++;
        bytes += rec_bytes;
    }
    if (have_cur) {
        flush_frame(out, cur_frame, cur_records, cur_nonblack, cur_active_w_max);
        out->all_nonblack += cur_nonblack != 0u ? 1u : 0u;
        out->all_nonuniform += cur_varies ? 1u : 0u;
    }
    out->bytes = bytes;
    out->records = records;
    return NULL;
}

static void print_rec(const char *tag, const struct rec_view *r)
{
    printf("%s frame=%u line=%u frame_lines=%u rec_bytes=%u active_x=%u active_w=%u active_k=%u flags=0x%02x\n", tag, (unsigned)r->frame, (unsigned)r->line, (unsigned)r->frame_lines,
           (unsigned)r->rec_bytes, (unsigned)r->active_x, (unsigned)r->active_w, (unsigned)r->active_k, (unsigned)r->flags);
}

int dsr_summary_main(const char *dir)
{
    struct dsr_verify v;
    struct summary_out out;
    const char *why;
    unsigned i;

    printf("SUMMARY format=1 " EVIDENCE "\n");
    dsr_verify_dir(dir, &v);
    if (v.outcome == (unsigned)DSR_missing_artifact || v.outcome == (unsigned)DSR_harness_failure) {
        printf("SUMMARY complete=no reason=%s " EVIDENCE "\n", v.reason);
        return (int)v.outcome;
    }
    why = decode_dsvr(dir, &out);
    if (why != NULL) {
        int absent = (strcmp(why, "dsvr_absent") == 0);

        printf("SUMMARY complete=no reason=%s " EVIDENCE "\n", why);
        /* an absent video.dsvr is an incomplete evidence set (6); every other decode refusal is a malformed stream (3) */
        return absent ? (int)DSR_missing_artifact : (int)DSR_harness_failure;
    }
    printf("VIDEO_SOURCE file=%s bytes=%llu records=%llu version=%u\n", dsr_art_file(ART_VIDEO), (unsigned long long)out.bytes, (unsigned long long)out.records, (unsigned)DSVR_VERSION);
    if (out.have_first_record) {
        print_rec("FIRST_RECORD", &out.first_record);
    } else {
        printf("FIRST_RECORD none\n");
    }
    if (out.have_first_display) {
        print_rec("FIRST_DISPLAY", &out.first_display);
    } else {
        printf("FIRST_DISPLAY none\n");
    }
    if (out.have_first_wide) {
        printf("FIRST_WIDE frame=%u line=%u active_x=%u active_w=%u rec_bytes=%u\n", (unsigned)out.first_wide.frame, (unsigned)out.first_wide.line, (unsigned)out.first_wide.active_x,
               (unsigned)out.first_wide.active_w, (unsigned)out.first_wide.rec_bytes);
    } else {
        printf("FIRST_WIDE none\n");
    }
    if (out.have_first_nonblack) {
        printf("VIDEO_FIRST_NONBLACK frame=%u line=%u colour=%u\n", (unsigned)out.first_nonblack_frame, (unsigned)out.first_nonblack_line, (unsigned)out.first_nonblack_colour);
    } else {
        printf("VIDEO_FIRST_NONBLACK none\n");
    }
    for (i = 0u; i < WINDOW_FRAMES; i++) {
        if (out.frames[i].present) {
            printf("VIDEO_FRAME frame=%u records=%llu nonblack=%llu active_w_max=%u\n", i, (unsigned long long)out.frames[i].records, (unsigned long long)out.frames[i].nonblack,
                   (unsigned)out.frames[i].active_w_max);
        }
    }
    printf("VIDEO_WINDOW frames=%u frames_total=%llu frames_nonblack=%llu first_nonblack_frame=", (unsigned)WINDOW_FRAMES, (unsigned long long)out.frames_total,
           (unsigned long long)out.frames_nonblack);
    if (out.have_first_nonblack_frame) {
        printf("%u", (unsigned)out.first_nonblack_window_frame);
    } else {
        printf("none");
    }
    printf(" nonblack_max=%llu\n", (unsigned long long)out.nonblack_max);
    printf("VIDEO_ALL frames=%llu frames_nonblack=%llu frames_nonuniform=%llu\n", (unsigned long long)out.frames_total, (unsigned long long)out.all_nonblack, (unsigned long long)out.all_nonuniform);
    printf("SUMMARY complete=yes reason=ok " EVIDENCE "\n");
    return 0;
}
