/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * duospool_run.h - the internal header of the headless runner duospool-run (plan 06-03; D-250 to D-257, D-277). Private to src/runner: main.c, artifact.c, dsv1.c and verify.c include it, and nothing else does.
 * The runner is a user binary and an in-tree consumer of the private core (it reads inst->ram8k in dsv1.c); it is not the independent installed-package consumer of the package plan. It links ds_core and ds_text only.
 * Evidence tier E0 (repeatability): every verdict it prints carries evidence=E0-repeatability-only and none of it is a claim about accuracy or hardware.
 *
 * The artifact set of one run is the fixed table below (D-253): the names are ASCII constants, never derived from input, and the manifest is written last. A manifest lists every artifact, the identity record included.
 */
#ifndef DUOSPOOL_RUN_H
#define DUOSPOOL_RUN_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds_core.h"
#include "ds_sha256.h"

/* ---- outcomes (outcomes.def, the one source; the exit code of the runner is the ordinal of the outcome) ---- */

enum ds_outcome {
#define DS_OUTCOME(n) DSR_##n,
#include "outcomes.def"
#undef DS_OUTCOME
    DSR_OUTCOME_COUNT
};

const char *ds_outcome_name(unsigned outcome);
/* the precedence of D-255: harness_failure above cancelled above missing_artifact above guest_failure above timeout above pass; skip is never produced here. Returns the outcome that wins */
unsigned ds_outcome_max(unsigned a, unsigned b);

/* ---- the DSV1 block (dsv1.c): 256 bytes of work RAM at offset 0x1F00, read as data and never trusted ---- */

#define DSR_DSV1_OFF 0x1F00u
#define DSR_DSV1_SIZE 0x100u
#define DSR_DSV1_MAX_CHECKS 96u

struct dsr_dsv1_view {
    int present;       /* the magic DSV1 is there */
    unsigned state;    /* byte 4 */
    unsigned progress; /* byte 0x0C */
    unsigned pass;     /* byte 9 */
    unsigned fail;     /* byte 0x0A */
    unsigned notrun;   /* byte 0x0B */
};

struct dsr_dsv1_verdict {
    unsigned outcome;   /* enum ds_outcome */
    const char *reason; /* a token without spaces */
};

void dsr_dsv1_view(const uint8_t blk[DSR_DSV1_SIZE], struct dsr_dsv1_view *v);
/* the verdict of a block against the request (id, checks): a second implementation of the rules of the conformance judge, not an independent oracle (the headless stage compares the two) */
void dsr_dsv1_judge(const uint8_t blk[DSR_DSV1_SIZE], unsigned want_id, unsigned want_checks, struct dsr_dsv1_verdict *out);
/* the stop callback of --stop-on-verdict: holds when the state byte is done with its complement valid */
int dsr_dsv1_done(const struct ds_instance *inst, void *ctx);

/* ---- artifacts (artifact.c) ---- */

enum dsr_art_id { ART_PROGRESS, ART_TIME, ART_VIDEO, ART_PSG, ART_PCM, ART_TRACE_INSN, ART_TRACE_DEV, ART_IDENTITY, ART_COUNT };

/* the --expect names: trace asks for both trace files; identity is always expected */
#define DSR_EXP_PROGRESS 1u
#define DSR_EXP_TIME 2u
#define DSR_EXP_VIDEO 4u
#define DSR_EXP_PSG 8u
#define DSR_EXP_PCM 16u
#define DSR_EXP_TRACE 32u
#define DSR_EXP_DEFAULT (DSR_EXP_PROGRESS | DSR_EXP_TIME | DSR_EXP_VIDEO | DSR_EXP_PSG | DSR_EXP_PCM)

#define DSR_PROGRESS_GRID 1048576u /* 2^20: the grid of the progress rows and the chunk of a run, a format constant recorded in the manifest */
#define DSR_PCM_SAMPLE_MCLK 192u

struct dsr_art {
    FILE *fp;
    struct ds_sha256 sha;
    uint64_t bytes;
    uint64_t records;
    uint64_t lost;
    int expected;
    int present; /* the file was written and closed */
    int open;
    char hex[2u * DS_SHA256_BYTES + 1u];
};

const char *dsr_art_file(unsigned id);  /* the fixed file name of an artifact */
const char *dsr_art_table(unsigned id); /* the manifest table name of an artifact, without brackets */

void dsr_art_init(struct dsr_art *a, int expected);
/* create DIR/NAME with the exclusive mode wbx; 0 on success */
int dsr_art_open(struct dsr_art *a, const char *dir, unsigned id);
int dsr_art_write(struct dsr_art *a, const void *p, size_t n);
/* close the file and fix its digest; safe on a never opened artifact; 0 on success */
int dsr_art_close(struct dsr_art *a);
/* the stream headers: DSPE (17 bytes), DSPA (33 bytes) and DSVR (19 bytes), written by this file's own small writer */
int dsr_art_put_psg_header(struct dsr_art *a);
int dsr_art_put_pcm_header(struct dsr_art *a, uint64_t first, uint32_t sample_mclk);
int dsr_art_put_video_header(struct dsr_art *a);

/* OUT must not exist (it is created) or must be an empty directory; never a link, never a file. NULL on success, otherwise a reason token */
const char *dsr_out_prepare(const char *dir);

/* ---- the request and the manifest ---- */

struct dsr_opts {
    const char *rom;
    const char *profile_id;
    char profile_buf[64]; /* the id cut from ID:REV, NUL terminated */
    uint32_t rev;
    const char *mapper;
    uint32_t byte_order; /* 0 undeclared, 1 pce, 2 tg16 */
    uint32_t header;     /* 0 undeclared, 1 none, 2 copier_512 */
    int count_unmod; /* --count-unmodelled: print the UNMODELLED line (261217-swp) */
    const char *bind[DS_FIELD_COUNT];
    const char *model_name[4];
    const char *model_value[4];
    char model_buf[4][48]; /* the model names cut from NAME=VALUE, NUL terminated */
    unsigned nmodel;
    int has_seed;
    uint64_t seed;
    const char *input;
    uint64_t until;
    int verdict_dsv1; /* 0 none */
    unsigned verdict_id;
    unsigned verdict_checks;
    unsigned expect;
    const char *out;
    int stop_on_verdict;
    uint64_t chunk;
    uint64_t max_bytes;
    uint64_t raise_after;
    int has_raise;
    uint64_t sink_cap;
    int has_sink_cap;
};

struct dsr_manifest {
    const struct dsr_opts *opts;
    unsigned abi_version;
    char content_hex[2u * DS_SHA256_BYTES + 1u];
    uint64_t content_len;
    char input_hex[2u * DS_SHA256_BYTES + 1u]; /* empty when no script */
    uint64_t input_events;
    const struct dsr_art *art; /* ART_COUNT entries */
    const char *outcome;
    const char *reason;
    const char *stop;
    const char *judged_by;
};

/* write DIR/run.manifest (exclusive mode); 0 on success. Canonical text, no path, pid, time or build id (D-255) */
int dsr_manifest_write(const char *dir, const struct dsr_manifest *m);

/* ---- the verify path (verify.c; plan 06-04, D-255): the one reader of a manifest, used by --verify and by the run itself after the manifest is written ---- */

#define DSR_MANIFEST_MAX 65536u /* the bounded read of run.manifest: more than this is harness_failure */

struct dsr_verify {
    unsigned outcome;    /* the final outcome: the higher precedence of the recorded outcome and the check of the directory */
    unsigned recorded;   /* the outcome the manifest records (harness_failure when it could not be read, missing_artifact when it is absent) */
    unsigned check;      /* pass, missing_artifact (an expected artifact absent, not present, short, long or with another sha256) or harness_failure (a lost count above zero) */
    const char *reason;  /* a token without spaces: as_recorded when the directory holds what the manifest says, otherwise the first finding of the highest rank */
};

/* read DIR/run.manifest and check every expected artifact by its fixed name; never fails, the result says what was found */
void dsr_verify_dir(const char *dir, struct dsr_verify *out);
/* duospool-run --verify DIR: prints the one line  VERIFY outcome=NAME evidence=E0-repeatability-only  (a reason line on standard error unless the outcome is pass) and returns the outcome ordinal, the exit code */
int dsr_verify_main(const char *dir);

/* ---- the summary path (summary.c; plan 21-01, D-01 to D-06): the post-hoc DSVR v1 reader, gated by dsr_verify_dir ---- */

/* duospool-run --summary DIR: prints line-oriented TAG key=value observations of DIR/video.dsvr (a first SUMMARY format line, then VIDEO_SOURCE, FIRST_RECORD, FIRST_DISPLAY, FIRST_WIDE, VIDEO_FIRST_NONBLACK,
 * the first 120 VIDEO_FRAME lines and one VIDEO_WINDOW line, then a closing SUMMARY complete line) and returns 0; an incomplete directory returns the verify outcome ordinal (6 missing_artifact or 3
 * harness_failure), an absent video.dsvr in a verify-complete directory returns 6 (reason dsvr_absent) and a malformed stream returns 3, all with a SUMMARY complete=no line and no observation */
int dsr_summary_main(const char *dir);

#endif
