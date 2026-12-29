/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * fuzz.h - the two fuzz targets of the fast path (plan 06-07; D-265 to D-269, D-279, D-281) and what they share. TEST CODE: nothing here is part of the library or of src/core and src/api.
 * A target is a plain function over bytes: the libFuzzer shim (libfuzzer_main.c, the staged job) and the replay driver (replay_main.c, the fast gate) call the same two functions.
 *   ds_fuzz_loader  the HuCard loader through the PUBLIC header only (duospool_boot, duospool_run): a 12-byte structure header plus code, see target_loader.c
 *   ds_fuzz_script  the .dsin parser (ds_script_parse of src/runner) and then duospool_input_push over its events, see target_script.c
 * Both return 0 when every invariant held and 1 when one failed (the reason is printed on stderr as INVARIANT target: text); a crash or a sanitizer report is the other way a target fails. An input over
 * DS_FUZZ_INPUT_CAP bytes is cut, never refused, so every exec is defined. A NULL data pointer at size 0 is replaced by a valid one. Evidence tier E0: a target shows a defect only by crashing or by
 * breaking a stated invariant; a quiet run proves nothing about accuracy.
 * The plants (plant.c) are bugs of the harness, never of the product: each is reached only after an explicit selection (--plant NAME on the replay driver and on the libFuzzer shim, never an environment
 * variable), by a 4-byte magic compared as one 32-bit value and by a condition read from the answer of the core (a boot accepted at one size class). They exist to prove the pipeline is alive.
 */
#ifndef DS_FUZZ_H
#define DS_FUZZ_H

#include <stddef.h>
#include <stdint.h>

/* the longest input a target sees: 4096 bytes (D-266); the 12-byte header of the loader leaves 4084 for code */
#define DS_FUZZ_INPUT_CAP 4096u

/* what the last exec of a target did, for the REPLAY line of the driver: outcome refusal (a boot or a parse was refused), accepted (a boot was accepted) or script-ok (a script parsed); the names are
 * static strings of the library or the parser, or the literal "none" for a step that was not taken */
enum ds_fuzz_outcome { DS_FUZZ_OUT_NONE = 0, DS_FUZZ_OUT_REFUSAL = 1, DS_FUZZ_OUT_ACCEPTED = 2, DS_FUZZ_OUT_SCRIPT_OK = 3 };

struct ds_fuzz_info {
    enum ds_fuzz_outcome outcome;
    const char *boot;  /* loader: "ok" or the refusal name of duospool_boot */
    const char *parse; /* script: "ok" or the error name of ds_script_parse */
    const char *push;  /* script: "ok", the refusal name of duospool_input_push, or "none" when the parse was refused */
};

extern struct ds_fuzz_info ds_fuzz_last;

int ds_fuzz_loader(const uint8_t *d, size_t n);
int ds_fuzz_script(const uint8_t *d, size_t n);
/* the save-state load path (target_state.c, target_state.h). Its input is a whole state file, far above DS_FUZZ_INPUT_CAP */
int ds_fuzz_state(const uint8_t *d, size_t n);
/* the restore of the LibFuturo provider (target_checkpoint.c, target_checkpoint.h). Its input is a patch list over a state made at run time */
int ds_fuzz_checkpoint(const uint8_t *d, size_t n);

/* an invariant failed: print INVARIANT TARGET: WHAT on stderr and return 1 (the value a target returns) */
int ds_fuzz_fail(const char *target, const char *what);

/* the plants: select one by name (trap, heap, shift; "none" clears), 0 on success and -1 for an unknown name; a target calls ds_fuzz_plant_check once per exec after it has seen the answer of the core */
int ds_fuzz_plant_select(const char *name);
void ds_fuzz_plant_check(const uint8_t *d, size_t n, int boot_ok, size_t image_len);

#endif
