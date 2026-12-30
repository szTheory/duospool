/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * replay_main.c - ds_fuzz_replay, the engine-free regression driver of the fuzz fast path (plan 06-07; D-267, D-268, D-269). TEST CODE, built in every preset and run in the fast gate under the sanitize preset (ASan and
 * UBSan), so a saved crash input replays on Apple clang as well as on Linux without any fuzz engine.
 *   ds_fuzz_replay [--plant NAME] TARGET PATH...     replay every input: TARGET is loader, script or checkpoint (only where the LibFuturo adapter has a target tag), a PATH is a file, "-" (raw bytes from stdin) or a directory (walked in name order, dot files skipped)
 *   ds_fuzz_replay --hex FILE                        print a binary file as lowercase hex lines of 64 digits (the last line may be shorter)
 *   ds_fuzz_replay --unhex FILE                      decode a hex text file to raw bytes on stdout
 * A file whose name ends in .hex is hex text, every other file is raw bytes. A hex file holds lines of at most 64 lowercase hex digits (an even count per line) and comment lines that start with '#' (the 0BSD SPDX
 * header is such a comment); every byte is ASCII, an empty line, a carriage return, an odd digit count, a character that is not a hex digit, a line of more than 64 digits, a file over the text budget and more than
 * 4096 decoded bytes are refused with exit 2 and no REPLAY line. This reader is untrusted-input code (T-06-24): it is bounded and never crashes on a hostile file.
 * stdout: one line per input  REPLAY TARGET PATH BYTES outcome=refusal|accepted|script-ok  with the path as given and BYTES the decoded length, then boot=NAME (loader), parse=NAME push=NAME (script) or nothing (checkpoint). The line is flushed
 * before the next input, so a crash loses none of the lines before it. stderr: REPLAYING PATH before each input (the name of a file that crashes the process) and the invariant text of a failure.
 * exit  : 0 every input held its invariants | 1 an invariant failed (the file name is printed, the process ends) or a sanitizer report ends it with its own non-zero status or a signal | 2 a harness error: a bad
 *         usage, an unknown target, an unreadable path, a refused hex file, an input over the cap, an unknown plant, or a set that replays nothing
 * The plants (--plant trap|heap|shift) are selected only by that flag and live in plant.c. Evidence tier E0: a replay shows that a saved input no longer crashes the build, nothing about accuracy.
 */
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "fuzz.h"
#include "target_checkpoint.h"

#define HEX_TEXT_MAX 74752u /* 64 KiB of comment budget, 8192 digits and 128 line feeds for 4096 decoded bytes, and room */
#define HEX_LINE_DIGITS 64u
#define MAX_NAMES 4096u
#define MAX_PATH_BYTES 1024u
#define MAX_DEPTH 3

static unsigned char rawbuf[HEX_TEXT_MAX + 1u];
static uint8_t decoded[DS_FUZZ_INPUT_CAP];

static int hex_digit(unsigned char c)
{
    if (c >= (unsigned char)'0' && c <= (unsigned char)'9') {
        return (int)c - (int)'0';
    }
    if (c >= (unsigned char)'a' && c <= (unsigned char)'f') {
        return (int)c - (int)'a' + 10;
    }
    return -1;
}

/* decode the hex text t of n bytes into decoded[]; returns NULL and sets *got, or the reason and the 1-based line in *bad_line */
static const char *hex_decode(const unsigned char *t, size_t n, size_t *got, size_t *bad_line)
{
    size_t pos = 0u;
    size_t nout = 0u;
    size_t line = 1u;

    while (pos < n) {
        const size_t start = pos;
        size_t len;
        size_t i;

        while (pos < n && t[pos] != (unsigned char)'\n') {
            pos++;
        }
        len = pos - start;
        *bad_line = line;
        if (len == 0u) {
            return "an empty line";
        }
        for (i = 0u; i < len; i++) {
            if (t[start + i] < 0x20u || t[start + i] > 0x7Eu) {
                return "a byte that is not printable ASCII (a carriage return, a tab, a NUL or a byte above 0x7E)";
            }
        }
        if (t[start] != (unsigned char)'#') {
            if (len > HEX_LINE_DIGITS) {
                return "a line of more than 64 digits";
            }
            if ((len % 2u) != 0u) {
                return "an odd number of digits on a line";
            }
            if (nout + len / 2u > DS_FUZZ_INPUT_CAP) {
                return "more than 4096 decoded bytes";
            }
            for (i = 0u; i < len; i += 2u) {
                const int hi = hex_digit(t[start + i]);
                const int lo = hex_digit(t[start + i + 1u]);

                if (hi < 0 || lo < 0) {
                    return "a character that is not a lowercase hex digit";
                }
                decoded[nout] = (uint8_t)(hi * 16 + lo);
                nout++;
            }
        }
        pos++;
        line++;
    }
    *got = nout;
    return NULL;
}

/* read a file ("-" is stdin) of at most cap bytes into rawbuf; 1 on success, 0 when it cannot be read, -1 when it is longer than cap */
static int read_input(const char *path, size_t cap, size_t *len)
{
    FILE *f = strcmp(path, "-") == 0 ? stdin : fopen(path, "rb");
    size_t got;

    if (f == NULL) {
        return 0;
    }
    got = fread(rawbuf, 1u, cap + 1u, f);
    if (f != stdin) {
        fclose(f);
    }
    if (got > cap) {
        return -1;
    }
    *len = got;
    return 1;
}

static int has_hex_suffix(const char *path)
{
    const size_t n = strlen(path);

    return n >= 4u && strcmp(path + n - 4u, ".hex") == 0;
}

/* load one input as bytes into buf/len: raw files into rawbuf (at most 4096 bytes), hex files decoded into decoded[]; returns 0 or the exit status 2 after a message */
static int load_bytes(const char *path, const uint8_t **buf, size_t *len)
{
    size_t n = 0u;
    size_t bad_line = 0u;
    const char *why;
    int r;

    if (has_hex_suffix(path)) {
        r = read_input(path, HEX_TEXT_MAX, &n);
        if (r == 0) {
            fprintf(stderr, "HARNESS_ERROR cannot read %.200s\n", path);
            return 2;
        }
        if (r < 0) {
            fprintf(stderr, "HEX_REFUSED %.200s: the text is over the budget of %u bytes\n", path, HEX_TEXT_MAX);
            return 2;
        }
        why = hex_decode(rawbuf, n, len, &bad_line);
        if (why != NULL) {
            fprintf(stderr, "HEX_REFUSED %.200s: %s (line %lu)\n", path, why, (unsigned long)bad_line);
            return 2;
        }
        *buf = decoded;
        return 0;
    }
    r = read_input(path, DS_FUZZ_INPUT_CAP, &n);
    if (r == 0) {
        fprintf(stderr, "HARNESS_ERROR cannot read %.200s\n", path);
        return 2;
    }
    if (r < 0) {
        fprintf(stderr, "HARNESS_ERROR %.200s is over the input cap of %u bytes\n", path, DS_FUZZ_INPUT_CAP);
        return 2;
    }
    *buf = rawbuf;
    *len = n;
    return 0;
}

static const char *outcome_name(enum ds_fuzz_outcome o)
{
    switch (o) {
    case DS_FUZZ_OUT_REFUSAL:
        return "refusal";
    case DS_FUZZ_OUT_ACCEPTED:
        return "accepted";
    case DS_FUZZ_OUT_SCRIPT_OK:
        return "script-ok";
    default:
        return "none";
    }
}

static unsigned long replayed;

/* the checkpoint target exists only where the LibFuturo adapter has a target tag (CMakeLists.txt) */
#ifdef DS_FUZZ_HAS_CHECKPOINT
static int start_checkpoint(void) { return ds_fuzz_checkpoint_start(); }

/* the checkpoint target keeps its own counts; the outcome of this exec is the count that moved */
static int replay_checkpoint(const uint8_t *buf, size_t len)
{
    const unsigned long accepted = ds_fuzz_checkpoint_counts.accepted;
    const int rc = ds_fuzz_checkpoint(buf, len);

    ds_fuzz_last.outcome = ds_fuzz_checkpoint_counts.accepted != accepted ? DS_FUZZ_OUT_ACCEPTED : DS_FUZZ_OUT_REFUSAL;
    return rc;
}
#else
static int start_checkpoint(void)
{
    fprintf(stderr, "HARNESS_ERROR this build has no checkpoint target: the LibFuturo adapter has no target tag here\n");
    return 1;
}

static int replay_checkpoint(const uint8_t *buf, size_t len)
{
    (void)buf;
    (void)len;
    return 1; /* not reached: start_checkpoint refuses first */
}
#endif

/* replay one path (a file, "-" or a directory); returns 0, 1 (an invariant failed) or 2 (a harness error) */
static int replay_path(const char *target, const char *path, int depth)
{
    struct stat sb;
    const uint8_t *buf = NULL;
    size_t len = 0u;
    int rc;

    if (strcmp(path, "-") != 0) {
        if (stat(path, &sb) != 0) {
            fprintf(stderr, "HARNESS_ERROR cannot read %.200s\n", path);
            return 2;
        }
        if (S_ISDIR(sb.st_mode)) {
            DIR *dir;
            struct dirent *ent;
            char **names;
            size_t nnames = 0u;
            size_t i;

            if (depth >= MAX_DEPTH) {
                fprintf(stderr, "HARNESS_ERROR %.200s is nested deeper than %d directories\n", path, MAX_DEPTH);
                return 2;
            }
            dir = opendir(path);
            if (dir == NULL) {
                fprintf(stderr, "HARNESS_ERROR cannot open the directory %.200s\n", path);
                return 2;
            }
            names = (char **)malloc((size_t)MAX_NAMES * sizeof names[0]);
            if (names == NULL) {
                closedir(dir);
                return 2;
            }
            rc = 0;
            while ((ent = readdir(dir)) != NULL) {
                const size_t nl = strlen(ent->d_name);

                if (ent->d_name[0] == '.') {
                    continue;
                }
                if (nnames >= MAX_NAMES || nl + strlen(path) + 2u > MAX_PATH_BYTES) {
                    fprintf(stderr, "HARNESS_ERROR %.200s holds too many or too long names\n", path);
                    rc = 2;
                    break;
                }
                names[nnames] = (char *)malloc(nl + 1u);
                if (names[nnames] == NULL) {
                    rc = 2;
                    break;
                }
                memcpy(names[nnames], ent->d_name, nl + 1u);
                nnames++;
            }
            closedir(dir);
            if (rc == 0 && nnames > 1u) {
                /* the name order: an insertion sort over a bounded list (no comparator callback, one fewer thing to get wrong) */
                for (i = 1u; i < nnames; i++) {
                    char *key = names[i];
                    size_t j = i;

                    while (j > 0u && strcmp(names[j - 1u], key) > 0) {
                        names[j] = names[j - 1u];
                        j--;
                    }
                    names[j] = key;
                }
            }
            for (i = 0u; rc == 0 && i < nnames; i++) {
                char child[MAX_PATH_BYTES];

                snprintf(child, sizeof child, "%s/%s", path, names[i]);
                rc = replay_path(target, child, depth + 1);
            }
            for (i = 0u; i < nnames; i++) {
                free(names[i]);
            }
            free(names);
            return rc;
        }
        if (!S_ISREG(sb.st_mode)) {
            fprintf(stderr, "HARNESS_ERROR %.200s is neither a file nor a directory\n", path);
            return 2;
        }
    }
    rc = load_bytes(path, &buf, &len);
    if (rc != 0) {
        return rc;
    }
    fprintf(stderr, "REPLAYING %.200s\n", path);
    fflush(stderr);
    if (strcmp(target, "loader") == 0) {
        rc = ds_fuzz_loader(buf, len);
    } else if (strcmp(target, "script") == 0) {
        rc = ds_fuzz_script(buf, len);
    } else {
        rc = replay_checkpoint(buf, len);
    }
    if (rc != 0) {
        fprintf(stderr, "INVARIANT_FILE %.200s\n", path);
        return 1;
    }
    if (strcmp(target, "loader") == 0) {
        printf("REPLAY loader %s %lu outcome=%s boot=%s\n", path, (unsigned long)len, outcome_name(ds_fuzz_last.outcome), ds_fuzz_last.boot);
    } else if (strcmp(target, "checkpoint") == 0) {
        printf("REPLAY checkpoint %s %lu outcome=%s\n", path, (unsigned long)len, outcome_name(ds_fuzz_last.outcome));
    } else {
        printf("REPLAY script %s %lu outcome=%s parse=%s push=%s\n", path, (unsigned long)len, outcome_name(ds_fuzz_last.outcome), ds_fuzz_last.parse, ds_fuzz_last.push);
    }
    fflush(stdout);
    replayed++;
    return 0;
}

/* --hex FILE: a binary file as hex lines */
static int cmd_hex(const char *path)
{
    size_t n = 0u;
    size_t i;
    int r = read_input(path, DS_FUZZ_INPUT_CAP, &n);

    if (r == 0) {
        fprintf(stderr, "HARNESS_ERROR cannot read %.200s\n", path);
        return 2;
    }
    if (r < 0) {
        fprintf(stderr, "HARNESS_ERROR %.200s is over the input cap of %u bytes\n", path, DS_FUZZ_INPUT_CAP);
        return 2;
    }
    for (i = 0u; i < n; i++) {
        printf("%02x", (unsigned)rawbuf[i]);
        if ((i + 1u) % (HEX_LINE_DIGITS / 2u) == 0u || i + 1u == n) {
            putchar('\n');
        }
    }
    return 0;
}

/* --unhex FILE: a hex text file as raw bytes */
static int cmd_unhex(const char *path)
{
    const uint8_t *buf = NULL;
    size_t len = 0u;
    int rc;

    if (!has_hex_suffix(path)) {
        fprintf(stderr, "HARNESS_ERROR --unhex reads a file whose name ends in .hex: %.200s\n", path);
        return 2;
    }
    rc = load_bytes(path, &buf, &len);
    if (rc != 0) {
        return rc;
    }
    if (len != 0u && fwrite(buf, 1u, len, stdout) != len) {
        fprintf(stderr, "HARNESS_ERROR cannot write the decoded bytes\n");
        return 2;
    }
    return 0;
}

int main(int argc, char **argv)
{
    int i = 1;
    const char *target;
    int rc = 0;

    if (i < argc && strcmp(argv[i], "--plant") == 0 && i + 1 < argc) {
        if (ds_fuzz_plant_select(argv[i + 1]) != 0) {
            fprintf(stderr, "HARNESS_ERROR unknown plant '%.40s': trap, heap or shift\n", argv[i + 1]);
            return 2;
        }
        i += 2;
    } else if (i < argc && strncmp(argv[i], "--plant=", 8u) == 0) {
        if (ds_fuzz_plant_select(argv[i] + 8) != 0) {
            fprintf(stderr, "HARNESS_ERROR unknown plant '%.40s': trap, heap or shift\n", argv[i] + 8);
            return 2;
        }
        i++;
    }
    if (argc - i == 2 && strcmp(argv[i], "--hex") == 0) {
        return cmd_hex(argv[i + 1]);
    }
    if (argc - i == 2 && strcmp(argv[i], "--unhex") == 0) {
        return cmd_unhex(argv[i + 1]);
    }
    if (argc - i < 1) {
        fprintf(stderr, "usage: ds_fuzz_replay [--plant trap|heap|shift] loader|script|checkpoint PATH... | --hex FILE | --unhex FILE\n");
        return 2;
    }
    target = argv[i++];
    if (strcmp(target, "loader") != 0 && strcmp(target, "script") != 0 && strcmp(target, "checkpoint") != 0) {
        fprintf(stderr, "HARNESS_ERROR unknown target '%.40s': loader, script or checkpoint\n", target);
        return 2;
    }
    if (strcmp(target, "checkpoint") == 0 && start_checkpoint() != 0) {
        return 2;
    }
    for (; i < argc && rc == 0; i++) {
        rc = replay_path(target, argv[i], 0);
    }
    if (rc == 0 && replayed == 0u) {
        fprintf(stderr, "HARNESS_ERROR the replay set is empty: no input was replayed\n");
        return 2;
    }
    return rc;
}
