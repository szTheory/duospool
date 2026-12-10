# Sibling Emulator Lessons — DuoSpool Transfer Notes

**Gathered:** 2026-12-09
**Method:** four read-only surveys over 12 sibling projects in `~/projects`
(`nesturbator`, `superfriendo`, `schwaystation`, `gamebloke`, `glueyneo`,
`lynxplosion`, `cogmaster`, `muhtari`, `dreamblast`, `tendies64`,
`iamverysmartvision`, `chip8go`). Each takeaway is a hypothesis until reproduced
locally; the evidence column names the sibling artifact.
**Status:** advisory research; it does not override AGENTS.md or a decision record.

> **How to use this file.** The "Apply now" sections are concrete changes for the
> current or next phase. The "Future" sections are design constraints for v2
> (save states, broader evidence). The "Process" section is how to keep the gate
> honest. Nothing here is a support, compatibility, or accuracy claim.

---

## 1. Apply now — libretro core (Phase 14)

| # | Lesson | Evidence | Apply to DuoSpool |
|---|--------|----------|-------------------|
| L1 | Build the core as a `MODULE` with hidden default visibility and an explicit export list; `.dylib` on macOS; pin the vendored header by hash. | nesturbator `libretro/CMakeLists.txt`; superfriendo `-Wl,-exported_symbols_list`; schwaystation same | Export only the 25 `retro_*` symbols; keep test/fault-injection entry points out of the product module; hash-check `libretro.h` in the gate. |
| L2 | The audio batch callback returns **frames consumed**, not success. A frontend may accept zero, a partial batch, or claim more than offered. | superfriendo `xkq_libretro.c:359-434`; gamebloke `gbl_retro_audio_deliver` + `AUDIO_BATCH_ZERO/HALF/OVERCONSUME` tests | Use a bounded PCM queue; retire only the accepted prefix; retain the remainder; report a queue fault on over-acceptance; provide the single-sample fallback; never call the batch with zero frames. |
| L3 | Treat the video descriptor as untrusted; validate width/height/stride/format/byte-count; negotiate XRGB8888 at load and refuse if declined. | superfriendo `xkq_libretro.c:285-325,636` | Validate every frame; refuse rather than convert garbage; request XRGB8888 once at load. |
| L4 | Derive fps and sample rate from exact rationals owned by the core; emit `SET_GEOMETRY` when the visible area changes; update A/V timing only inside `retro_run`. | schwaystation `libretro.c:2070-2089,2270`; glueyneo `av_timing_update_pending` | PCE has 262/263-line frames; keep integer rationals; `max_width/max_height` for the widest/tallest raster; audio sample count from the true per-frame rate. |
| L5 | Treat every `retro_*` entry point as a total function: unknown environment command → 0; log writer installed before logging; refuse unsupported formats/devices by name; no-op when unloaded; guard a second load; never half-load or half-unload. | iamverysmartvision `ivs_libretro.c` (WR-02/WR-03/CR-03) | Test: load twice, run after unload, frontend refuses XRGB8888, no system directory. Log the exact refusal and leave the previous machine untouched. |
| L6 | Probe frontend readiness on the first `retro_run`, not in `retro_load_game`; a frontend may install callbacks late and may pause on focus loss. | superfriendo `docs/lessons.md:186-259` | Emit a first-run readiness marker; record effective config/focus in evidence; treat "no marker in one log" as inconclusive. |
| L7 | Make `.info` capabilities executable: every `"true"` claim maps to a named test; keep `savestate = "false"` until evidenced. | cogmaster `tests/libretro/tests.cmake:336-370`; schwaystation `.info` | Phase 14 claims no save states; the `.info` says so; each remaining `true` has a gate assertion. |
| L8 | Test the shipped module through a headless `dlopen` mock frontend, and load two copies in one process to catch hidden globals. | gamebloke `tests/libretro_frontend_test.c` (`run_interleaved`); superfriendo `mock_frontend.c` | The harness loads the exact artifact, calls only exported symbols, and includes a two-instance interleaved test. |
| L9 | Every gate check needs a planted negative control that proves the checker detects its own fault, with the exact reason token. | superfriendo `checks/libretro-contract.sh`; schwaystation `compat-controls.sh` | Each `libretro` marker has a mutation; each mutation asserts the exact `FAIL reason=`. |
| L10 | `set -e` is ignored inside a function whose status is tested (`if`, `!`, `||`); run steps bare and name the failing step in an EXIT trap. | lynxplosion `scripts/check.sh` | Keep `scripts/check` steps bare; print the step name on failure; add a control that a failing step fails the gate. |

---

## 2. Future — save states / snapshot design (v2)

| # | Lesson | Evidence | Apply to DuoSpool |
|---|--------|----------|-------------------|
| S1 | One field-list visitor drives SIZE, WRITE, VALIDATE, APPLY (and the determinism digest), so "what we serialize" and "what we hash" cannot drift. | muhtari `src/state.c` `state_walk`; cogmaster `src/state.h`/`state.c`; tendies64 `t64_state.c` | Define the PCE state schema as one visitor; `_Static_assert` size tripwires; never `memcpy` structs. |
| S2 | A versioned envelope: magic, schema/behaviour revision, core build id, profile/content digests, body length, per-section SHA-256, trailer; validate fully, then commit from zeroed state; refuse cross-build. | lynxplosion `core/snapshot.c`; tendies64 `t64_state.c`; muhtari `state_identity`; schwaystation `libretro.c:2336-2485` | Bind state to build/profile/HuCard; a refused restore leaves the machine bit-identical; no struct padding. |
| S3 | Validate reachable aggregate bounds across fields, not just per-field ranges, so a forged snapshot cannot encode impossible work. | lynxplosion `docs/snapshot-audio.md` (pulse-debt vs elapsed ticks) | Reject pending DMA/IRQ/timer combinations impossible for the elapsed machine time; fuzz forged blobs. |
| S4 | `retro_serialize_size` is exact and stable for the loaded content; reject any other length; return 0 when unloaded; label `deterministic`, not portable. | iamverysmartvision `ivs_libretro.c`; glueyneo `libretro_core.c`; nesturbator `libretro.c:359-400` | Compute size from the loaded profile; two different states must serialize to different bytes before the round trip counts. |
| S5 | A restore replaces the input timeline: clear adapter-cached pad words, queued input events and derived/observer audio state, then resample the frontend's buttons on the next frame. | iamverysmartvision `retro_unserialize` (WR-04); muhtari `LESSONS.md` (ASan abort after rewind) | Clear pad/multitap caches and the event queue; reset PSG/synth caches; test a held button across save/load. |
| S6 | Keep a field ledger for the machine struct: serialized, derived-on-restore, or excluded-with-reason; fail the gate on a new unclassified field. | tendies64 `scripts/check-state-field-use.py` + `state-field-rules.txt` | A gate check enumerates the machine struct and refuses a field with no row. |
| S7 | Test restore-then-continue against a fresh continuation, and prove the round-trip test can fail. | schwaystation; iamverysmartvision docs | Digest equality for restore-then-run vs uninterrupted; deliberately different states must differ. |
| S8 | Derived/observer state (audio filters, converted-frame caches) must be reset or invalidated on restore; a frame cache must carry the source state identity. | nesturbator `libretro.c:66-100`; muhtari | If a converted-frame cache exists, bind it to the state CRC/generation; black is the safe fallback. |

---

## 3. Future — determinism and evidence

| # | Lesson | Evidence | Apply to DuoSpool |
|---|--------|----------|-------------------|
| D1 | Prove determinism with cross-target hash lanes (native/wasm32, a no-float lane, big-endian if claimed) and a fixed lane count so a dropped lane fails. | cogmaster `docs/testing.md:74-104` | PCE is integer-only: add a `nofp` lane cheaply; compare raw video/audio digests across lanes. |
| D2 | Check the ABI: no writable data symbols, exported names equal the header. | cogmaster `abi.globals`/`abi.symbols` | Add to the package proof. |
| D3 | A zero exit does not prove every test ran: keep an exact executed-test inventory and fail on missing/extra/skipped tests. | cogmaster `docs/testing.md:144-191`; dreamblast `required-controls.json` | Adopt an inventory + JUnit-style "every selected test ran exactly once" check before the suite grows. |
| D4 | Bind each support claim to the exact inventory hash and fixture digest; a guest stop is never a pass. | lynxplosion `check-claims.sh`; gamebloke `docs/evidence-contract.md` | A claim goes stale when the inventory changes; GUEST_STOP is not PASS. |
| D5 | Timeouts must cite a run and be 2× the slowest completed sample, never a guess. | muhtari `LESSONS.md:88-111` | Record the run id and measurement beside each timeout. |
| D6 | Persist scratch evidence into the repo as produced; scratchpad-only proofs get lost. | superfriendo `docs/lessons.md:182-184` | Keep evidence under `build/gate/` or a tracked record, not only a temp dir. |

---

## 4. Future — fixtures, rights, provenance

| # | Lesson | Evidence | Apply to DuoSpool |
|---|--------|----------|-------------------|
| F1 | Generate fixtures at check time from in-repo source; require byte-identical regeneration before materializing. | superfriendo `docs/rights-guard.md:120-163` | Continue ca65/WLA-DX cross-assembly; hash the regenerated bytes. |
| F2 | A manifest records source repo + revision, build recipe/toolchain hashes, SHA-256/size, licence evidence, rights review, allowed distribution, and expected oracle kind. | tendies64 `fixtures/manifest.json`; iamverysmartvision `docs/RIGHTS.md` | Add the same columns to the fixture ledger; owner-only images live under an ignored `refs/` and never in CI. |
| F3 | A hash is repeatability evidence, not rights and not accuracy. | superfriendo rights guard | Already DuoSpool policy (AGENTS.md); keep it explicit in each new ledger row. |
| F4 | Scan for embedded firmware/ROM byte windows in the hygiene lane. | cogmaster `docs/testing.md:224-245` | Keep the rights/firmware scan in the gate. |

---

## 5. Future — host integration

| # | Lesson | Evidence | Apply to DuoSpool |
|---|--------|----------|-------------------|
| H1 | A thin POSIX terminal/libretro host is enough; none of the surveyed projects use SDL. The real frontend (RetroArch) is for small e2e evidence, not correctness. | gamebloke `frontends/terminal/main.c`; cogmaster `docs/hosted.md` | Keep host time, files, presentation and devices outside the core; a terminal host is the deterministic fallback. |
| H2 | Isolate config/save/state paths; RetroArch writes config despite `config_save_on_exit=false` and can pause on focus loss. | superfriendo `docs/lessons.md:220-259` | Use isolated `--config`/`XDG_CONFIG_HOME`/`TMPDIR`; treat options as preferences, not safety boundaries. |
| H3 | A real-frontend e2e surface should be small (≤300 lines), with screenshot equality, a pixel-flip control, and an `.srm` byte-equality round trip. | cogmaster `docs/hosted.md:5-45` | Use it for the optional RetroArch smoke; label what each layer proves. |
| H4 | Keep a rollback copy (size + SHA-256) before replacing a user-local core. | superfriendo `docs/lessons.md:261-274` | Document the rollback step for any local core install. |
| H5 | Do not claim audibility from callback consumption or a screenshot from a bitmap cache; label the evidence tier. | dreamblast `docs/verification.md`; muhtari | E0 repeatability/integration only, as the milestone says. |

---

## 6. Process notes

- **Sibling lessons are hypotheses.** Record source project, revision, and a local
  disposition (`adopted`, `rejected`, `deferred`) before relying on one.
- **Name refusal variables `reason`, not `token`** — secret scanners false-positive
  on the latter (superfriendo `docs/lessons.md:91-98`).
- **First-fault capture and an integer master timeline** beat wall-clock pacing and
  host-callback frequency (cogmaster `XFER-055`, `XFER-070`).
- **A gate that exists but never executes is the hazard**; a self-skipping test
  hides a broken host path (cogmaster `XFER-025`, `XFER-011`).
- **Keep controls narrow** — flip one byte against the real checker rather than
  rebuilding the world (superfriendo `docs/lessons.md:163-180`).

---

## 7. Concrete backlog proposed from this survey

1. **Phase 14 (now):** ensure the libretro plan's audio path handles the batch
   return value (zero/partial/over-accept), adds the single-sample fallback, and
   validates the video descriptor; add a two-instance `dlopen` isolation test and
   a `libretro` negative control per marker. (Most are already in the plan; verify
   at plan-check time.)
2. **Before v2 save states:** adopt the single state visitor, the versioned
   envelope with per-section hashes, the field ledger gate check, and the
   restore-resets-derived-state rule.
3. **Evidence hardening:** add a `nofp` determinism lane, an executed-test
   inventory, and claim-to-inventory binding.
4. **Fixtures:** extend the ledger with the manifest columns in F2 and keep the
   firmware byte-window scan.
5. **Host:** add a thin POSIX terminal host as the deterministic fallback; keep
   RetroArch as a small optional smoke.

These are candidates for `ROLLING-ROADMAP.md`; none is a commitment until it earns
a roadmap slot.
