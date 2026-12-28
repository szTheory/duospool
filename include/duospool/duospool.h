/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * duospool.h - the public C header of DuoSpool, an emulator core for the NEC PC Engine / TurboGrafx-16.
 *
 * STATUS: provisional, 0.x. Any commit may break this header, the library behind it and the layout of every struct here; nothing in it is frozen
 * (record 0003, no freeze). It is hand-written. The independent consumer under consumer/ is the first proof of its shape, and a shape change after that
 * proof is allowed. The compatibility check is exact: the macro DUOSPOOL_ABI_VERSION and the function duospool_abi_version must be equal, never ordered.
 * Pin: api/duospool.api holds the sha256 of this file and the same version number. A header edit needs a new pin and a version bump in the same commit;
 * a new pin without a bump is a human review item that no tool checks.
 *
 * EVIDENCE: everything this library shows is tier E0, repeatability. Two runs of the same content, profile, input and bound give the same bytes. That is
 * not a statement about accuracy, compatibility or any hardware.
 *
 * THREADS: one thread at a time per machine. Distinct machines on distinct threads are safe, because the library has no writable global. Calls are not
 * reentrant on one machine. The library never calls back into the host, never reads the clock, a file or the environment, and never allocates: the host
 * owns every byte, including the machine memory (duospool_machine_size and duospool_machine_align give the requirement) and every sink buffer.
 *
 * PLATFORM: a 64-bit host with 8-byte pointers and a 64-bit size_t is assumed. The library build asserts the size and the offsets of every struct below.
 *
 * STATUS WORDS: every function that can refuse returns a uint32_t. 0 is DUOSPOOL_OK. Anything else is (domain << 16) | code. The domains LOAD, RUN, INPUT
 * and SNAPSHOT are named by duospool_refusal_name; MODEL and STIM are reserved numbers that no function here returns. Compare names, not numbers.
 * A refused call writes nothing into the machine, the sinks, the result or the event arrays. A refused capture or restore of a checkpoint writes nothing into
 * machine, out, host_out or result. The one documented exception is the result of duospool_boot, which carries the status and the field index of the refusal
 * and a NULL machine.
 *
 * STRINGS: every const char pointer is a NUL-terminated string that the host keeps valid for the call. The library copies none of them.
 */
#ifndef DUOSPOOL_H
#define DUOSPOOL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUOSPOOL_ABI_VERSION 4u

#if defined(__GNUC__) || defined(__clang__)
#define DUOSPOOL_API extern __attribute__((visibility("default")))
#else
#define DUOSPOOL_API extern
#endif

/* ---- status words ---- */
#define DUOSPOOL_OK 0u
#define DUOSPOOL_DOMAIN_LOAD 1u     /* duospool_boot */
#define DUOSPOOL_DOMAIN_RUN 2u      /* duospool_run, duospool_peek_ram and duospool_digest */
#define DUOSPOOL_DOMAIN_INPUT 3u    /* duospool_input_push */
#define DUOSPOOL_DOMAIN_MODEL 4u    /* reserved, never returned */
#define DUOSPOOL_DOMAIN_STIM 5u     /* reserved, never returned */
#define DUOSPOOL_DOMAIN_SNAPSHOT 6u /* duospool_snapshot and duospool_restore */
#define DUOSPOOL_STATUS_DOMAIN(status) (((uint32_t)(status)) >> 16)
#define DUOSPOOL_STATUS_CODE(status) (((uint32_t)(status)) & 0xffffu)
#define DUOSPOOL_STATUS_MAKE(domain, code) ((((uint32_t)(domain)) << 16) | (((uint32_t)(code)) & 0xffffu))

/* ---- constants of the requests ---- */
#define DUOSPOOL_NO_FIELD 0xffffffffu /* the field_index of a boot result that names no profile field */
#define DUOSPOOL_BYTE_ORDER_UNDECLARED 0u
#define DUOSPOOL_BYTE_ORDER_PCE 1u
#define DUOSPOOL_BYTE_ORDER_TG16 2u
#define DUOSPOOL_HEADER_UNDECLARED 0u
#define DUOSPOOL_HEADER_NONE 1u
#define DUOSPOOL_HEADER_COPIER_512 2u
#define DUOSPOOL_RAM_BYTES 8192u /* the work RAM that duospool_peek_ram reads */
#define DUOSPOOL_DIGEST_BYTES 32u
#define DUOSPOOL_RUN_UNTIL 1u /* the only reason a successful run reports: the machine time reached the bound */
#define DUOSPOOL_SNAPSHOT_HOST_MAX 8192u /* the most bytes of its own that a host may store in a checkpoint */

/*
 * Sinks. A sink is host memory that one run fills with whole records. Three kinds exist.
 * PSG: one 24-byte record per write to a PSG register, in the DSPE layout. PCM: one 8-byte frame (left, then right, each a little-endian u32) for every 192
 * master clocks of machine time, sample s at the instant s * 192. VIDEO: a provisional DSVR v1 stream of byte-encoded line records, without a file header.
 * Each video record has a 64-byte little-endian header; its u16 record size is at offset 16, active_w is at offset 24, and its version byte is at offset 35.
 * The payload is u16 index[active_w], then u16 colour[active_w], followed by zero padding; its length is 4 * active_w rounded up to 8 bytes. The record size
 * is 64 plus that payload length. These video fields and the public format remain provisional.
 * The data pointer is 8-byte aligned (DUOSPOOL_SINK_ALIGN). Capacity is measured in records for PSG, frames for PCM, and bytes for VIDEO. After a successful
 * run the counters hold: count (records or frames stored), lost (whole records or frames dropped because the buffer was full), seq (offered, count + lost),
 * bytes (stored bytes) and first (the index of the first PCM sample of this run, the ceiling of the start time over 192, and 0 for PSG and VIDEO). Video
 * storage contains records only, with no file header. The same kind may appear at most once in one run.
 */
#define DUOSPOOL_SINK_PSG 1u
#define DUOSPOOL_SINK_PCM 2u
#define DUOSPOOL_SINK_VIDEO 4u
#define DUOSPOOL_SINK_ALIGN 8u
#define DUOSPOOL_PSG_RECORD_BYTES 24u
#define DUOSPOOL_PCM_FRAME_BYTES 8u
#define DUOSPOOL_PCM_MCLK_PER_FRAME 192u

/* ---- types ---- */

/* the machine: opaque. Its memory is the host's: boot it into duospool_machine_size bytes aligned to duospool_machine_align */
typedef struct duospool_machine duospool_machine;

/* a profile field bound by name, for example name "lines_per_frame" and value "262": the names are those of the profile record, not constants here */
typedef struct duospool_binding {
    const char *name;
    const char *value;
} duospool_binding;

/*
 * The boot request. struct_size is sizeof of this struct and both reserved words are 0, or the boot is refused as a bad request. bindings holds
 * binding_count pairs. mapper is a name such as "plain" or NULL for undeclared. byte_order and header are the DUOSPOOL_ constants above: the content is
 * never guessed. powerup_seed counts only when has_seed is nonzero.
 */
typedef struct duospool_boot_request {
    uint32_t struct_size;
    uint32_t reserved;
    const char *profile_id;
    uint32_t profile_rev;
    uint32_t binding_count;
    const duospool_binding *bindings;
    const char *mapper;
    uint32_t byte_order;
    uint32_t header;
    const uint8_t *content;
    size_t length;
    uint64_t powerup_seed;
    uint32_t has_seed;
    uint32_t reserved2;
} duospool_boot_request;

/* the boot result: the status again, the profile field that a refusal names (or DUOSPOOL_NO_FIELD) and the machine, NULL after a refusal */
typedef struct duospool_boot_result {
    uint32_t status;
    uint32_t field_index;
    duospool_machine *machine;
} duospool_boot_result;

/* one change of the pad on a port (1-based; the profile populates port 1) from machine time at, in master clocks. mask is an absolute level; zero releases the pad. Bits are I, II, SELECT, RUN, UP, RIGHT, DOWN, LEFT from bit 0 to 7, 1 = pressed. */
typedef struct duospool_input_event {
    uint64_t at;
    uint32_t port;
    uint32_t mask;
} duospool_input_event;

/* one sink of a run: struct_size and reserved as in the requests, then the kind, capacity in records/frames for PSG/PCM or bytes for VIDEO, the data and counters */
typedef struct duospool_sink {
    uint32_t struct_size;
    uint32_t reserved;
    uint32_t kind;
    uint32_t capacity;
    void *data;
    uint32_t count;
    uint32_t lost;
    uint64_t seq;
    uint64_t bytes;
    uint64_t first;
} duospool_sink;

/* the run request: until_mclk is an absolute machine time in master clocks (the OSC1 clock of the machine), never a budget; at most two sinks, at most one of each kind */
typedef struct duospool_run_request {
    uint32_t struct_size;
    uint32_t reserved;
    uint64_t until_mclk;
    uint32_t sink_count;
    uint32_t reserved2;
    duospool_sink *sinks;
} duospool_run_request;

/* the run result: reason is DUOSPOOL_RUN_UNTIL, reserved is 0, machine_time the end time (an instruction in flight is finished, so it may pass the bound), overshoot the part past the bound, steps the instructions taken by this call */
typedef struct duospool_run_result {
    uint32_t reason;
    uint32_t reserved;
    uint64_t machine_time;
    uint64_t overshoot;
    uint64_t steps;
} duospool_run_result;

/* what a committed restore reports: the machine time of the checkpoint, the pad mask held on port 1 and the number of input events still queued */
typedef struct duospool_restore_result {
    uint64_t machine_time;
    uint32_t held_mask;
    uint32_t pending_inputs;
} duospool_restore_result;

/* ---- functions: exactly twelve (api/duospool.api lists them) ---- */

/* the version of this header, equal to DUOSPOOL_ABI_VERSION when header and library match */
DUOSPOOL_API uint32_t duospool_abi_version(void);
/* the size and the alignment of the memory one machine needs */
DUOSPOOL_API size_t duospool_machine_size(void);
DUOSPOOL_API size_t duospool_machine_align(void);
/* boot a machine in the host memory (memory, memory_size), or refuse: a short, misaligned, NULL or overlapping block, or a request that does not declare everything. A refusal never writes the block */
DUOSPOOL_API uint32_t duospool_boot(void *memory, size_t memory_size, const duospool_boot_request *request, duospool_boot_result *result);
/* merge up to 1024 pending events, ordered by (at, port), at or after the latest returned machine_time. A zero mask releases a pad; duplicate pending keys and earlier times are refused. Empty batches are no-ops. Each accepted run folds events at or before its returned machine_time into held levels and frees their slots. */
DUOSPOOL_API uint32_t duospool_input_push(duospool_machine *machine, const duospool_input_event *events, uint32_t count);
/* run in whole instructions to the absolute bound until_mclk, filling the sinks of the request; result.machine_time is authoritative for subsequent input timestamps. run(N) and then run(M) equals run(M) from the start */
DUOSPOOL_API uint32_t duospool_run(duospool_machine *machine, const duospool_run_request *request, duospool_run_result *result);
/* read length bytes of the 8 KiB work RAM from offset into out, with no bus side effect: how a host reads a guest-progress block */
DUOSPOOL_API uint32_t duospool_peek_ram(const duospool_machine *machine, uint32_t offset, uint8_t *out, uint32_t length);
/* the SHA-256 of the canonical machine state into out, E0 repeatability evidence only */
DUOSPOOL_API uint32_t duospool_digest(const duospool_machine *machine, uint8_t out[32]);
/* the stable text of a status such as "load.too_short" or "snapshot.truncated", or NULL for 0, an unknown code or a reserved domain */
DUOSPOOL_API const char *duospool_refusal_name(uint32_t status);

/*
 * Checkpoints. A checkpoint holds the whole state of one machine and up to DUOSPOOL_SNAPSHOT_HOST_MAX bytes of the host's own, which the library does not read.
 * host and host_out may be NULL only when host_bytes is 0. No buffer of a call may overlap the machine block or another buffer of that call.
 * A refused capture or restore writes nothing into machine, out, host_out or result.
 * Host bytes arrive only together with a committed restore: a host that must inspect them before it gives up its running machine restores into a second booted
 * machine and then swaps. Restore needs the stored host byte count.
 * Restore is bound: the target must have been booted with the same profile, content and boot-only settings as the source, the power-up seed included.
 * Queued input events and held pad levels are part of the state: they are restored and reported in result. A file from an untrusted source can therefore
 * hold buttons down or schedule pad input, so such a host restores into a spare machine and checks held_mask and pending_inputs before it uses that
 * machine. Held levels come from the checkpoint and no function clears the queue, so after any restore, of the host's own file too, a host pushes its
 * current pad level.
 * A checkpoint is bound to its format, the behaviour epoch, the serializer version, the profile (the console included) and the content, but not to the build
 * or the target that wrote it: a host that needs that stores its own identity in the host bytes and checks it. The SHA-256 at the end of a checkpoint detects
 * damage only; it is not authentication.
 */
/* the exact size of a checkpoint with host_bytes host bytes, known before any capture, or 0 when host_bytes is above DUOSPOOL_SNAPSHOT_HOST_MAX */
DUOSPOOL_API size_t duospool_snapshot_size(uint32_t host_bytes);
/* capture the machine and host_bytes bytes of host into out, which holds capacity bytes; on success exactly duospool_snapshot_size(host_bytes) bytes are written. The machine does not change */
DUOSPOOL_API uint32_t duospool_snapshot(const duospool_machine *machine, const uint8_t *host, uint32_t host_bytes, uint8_t *out, size_t capacity);
/* put the checkpoint of length bytes back into a booted machine, copy its host bytes into host_out and report in result (required) */
DUOSPOOL_API uint32_t duospool_restore(duospool_machine *machine, const uint8_t *data, size_t length, uint8_t *host_out, uint32_t host_bytes, duospool_restore_result *result);

#ifdef __cplusplus
}
#endif

#endif
