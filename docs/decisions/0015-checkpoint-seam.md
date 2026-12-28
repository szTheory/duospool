---
status: proposed-default
blocks: publishing a provider release that writes checkpoint format 1
default-in-force: checkpoint format 1 and its bound restore, as implemented behind public ABI 4
research-ref: Phase 73 CONTEXT.md and RESEARCH.md
---

<!-- SPDX-License-Identifier: Apache-2.0 -->

# 0015: Machine checkpoint format and bound restore

## Context and gate

A C host had no way to save the state of a machine and put it back. Three public functions now do that over the core's existing state serializer. Once a build that writes checkpoints is published, saved files depend on the layout and on what a checkpoint is bound to, so both are written down before that. Publishing such a build is an owner decision. This record publishes nothing, and no verbatim owner statement covers these choices.

## Options considered

| Question | Chosen | Not chosen |
|----------|--------|------------|
| Envelope | A new envelope over the unchanged `ds_snapshot` stream | Reusing the libretro save-state envelope, which belongs to that adapter and carries its frame-loop state |
| Build and target identity | The host stores its own in the host bytes | Binding the core to a build id, which an unstamped build does not have |
| State that only boot sets | Restore is always bound | A public flag for an unbound restore, which would let a file set test stimuli and model selectors; restoring into a scratch machine and comparing, which needs a second machine inside the core |
| Reading the host bytes | Delivered only with a committed restore | A fourth function that reads them without restoring; it can be added later with another ABI version |

## Decision

### Layout, format 1

Every integer is little-endian and is written one byte at a time.

| Offset | Size | Content |
|--------|------|---------|
| 0 | 8 | magic `DSCKPT` and two NUL bytes |
| 8 | 4 | format, 1 |
| 12 | 4 | behaviour epoch |
| 16 | 4 | host byte count |
| 20 | 4 | total length |
| 24 | host | the host's own bytes, which the core does not read |
| 24 + host | stream | the `ds_snapshot` stream, unchanged |
| total - 32 | 32 | SHA-256 of every byte before it |

The total is 56 bytes plus the host bytes plus the stream. At serializer version 10 and behaviour epoch 6 the stream is 92,561 bytes, so a checkpoint is 92,617 bytes with no host bytes and 100,809 bytes with the maximum of 8192.

### Public surface, ABI 4

The header goes from nine functions to twelve: `duospool_snapshot_size`, `duospool_snapshot` and `duospool_restore`. It adds the struct `duospool_restore_result` (machine time, the pad mask held on port 1, the number of queued input events; 16 bytes) and `DUOSPOOL_SNAPSHOT_HOST_MAX` (8192). The status domain `SNAPSHOT`, reserved until now, is returned and named. The size is known before any capture. A capture or restore that is refused writes nothing into the machine, the output buffer, the host bytes or the result.

### What a checkpoint is bound to

The format, the behaviour epoch, the serializer version, the profile (the console included, because the profile hash covers every bound field value) and the content. It is **not** bound to the build or the target that wrote it. A plain C host gets no build binding. A host that needs one puts its identity into the host bytes and checks it.

### Bound restore

The target must have been booted with the same values for everything that only boot sets: the IRQ stimulus slots, `tma_zero`, `irq_i_sample`, `vd_irq_phase`, `rcr_origin`, the power-on policy, its seed flag and its seed. A checkpoint therefore restores only onto a machine booted with the same seed. The internal `ds_restore`, used by the conformance runner and the libretro core, does not make this comparison and is unchanged.

### Queued input and host bytes

Queued input events and held pad levels are not boot-only, so they are restored and reported in the result. No public function clears the queue, so a file from an untrusted source can schedule pad input. A held level is restored with or without queued events, so such a file can also hold buttons down with an empty queue. Such a host restores into a spare machine and checks `held_mask` and `pending_inputs` before it uses that machine.

A host's own file brings its held level back too: a host that pushes input only when its pad changes would keep the level of the capture until the next change. After any restore a host therefore pushes its current pad level. Events still queued apply after it, at their own times.

Host bytes are capped at 8192 and arrive only together with a committed restore. A restore must name the stored byte count. A host that must read them before it gives up its running machine restores into a second booted machine and then swaps.

### Seal

The SHA-256 detects damage only. It is not authentication, and anyone can recompute it. What protects the machine from a crafted file is the range check of every field and the bound restore.

### Refusal names

Five names are new. Numbers are never reused.

| Name | Number | Returned when |
|------|--------|---------------|
| `snapshot.damaged` | 15 | the SHA-256 at the end does not match the bytes before it |
| `snapshot.epoch` | 16 | the behaviour epoch of the checkpoint is not this library's |
| `snapshot.format` | 17 | the checkpoint format is not 1 |
| `snapshot.host_size` | 18 | the stored host byte count is above 8192 or above what the length leaves, or is not the caller's |
| `snapshot.boot_state` | 19 | a value that only boot sets differs from the target's |

The first failing check names the refusal, in this order: `argument`, `overlap`, `truncated`, `prefix`, `format`, the total length (`truncated` or `trailing`), the stored host count (`host_size`), `damaged`, `epoch`, the caller's host count (`host_size`), the stream length (`version`), then the checks of the stream itself, with `boot_state` among them. All of them run before anything is written.

### libretro save slots

The libretro core keeps its own `DSSTATE` save-state format and is unchanged. The two magics differ, so neither route accepts the other's file.

## Consequences and what is not decided here

- Changing the layout or the binding after publication breaks saved files, or needs a new format number.
- A change to the serializer version or the behaviour epoch makes earlier checkpoints refuse. There is no migration.
- A checkpoint holds guest memory and the power-on seed. One made from content that cannot be redistributed cannot be redistributed or committed either.
- Evidence is E0: a restored machine repeats what the source does. This is no statement about accuracy, compatibility or hardware.
- Not decided here: what a provider stores in its host bytes, fuzzing of restore and one negative control per boot-only comparison (one control covers the group today), and any publication.
