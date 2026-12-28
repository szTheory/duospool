# 768 KiB HuCard admission on the Deck

Evidence tier: E0, integration and repeatability only. An owner observation on one device with one
published build. It is not an accuracy, compatibility or support claim, and no ledger entry moves.

## What was run

- Core: the installed Deck module, which matches the published `v1.19-preview.3` module.
- Two owned 768 KiB plain HuCards that the core previously refused, run headless-equivalent on the
  device and observed directly.
- Both carts now load and render. The admission refusal is gone.
- No physical replay was needed for the admission fix.

## Measured

| Title | First non-black pixel | Audio | Notes |
|-------|----------------------|-------|-------|
| Title A | call 108 | nonzero PCM | Loaded and rendered |
| Title B | call 51 | silent while idle | Loaded and rendered |

Paired 480-call runs:

- Start pressed at call 281 changed Title B's picture at call 282 — one call of latency between the
  input and the visible response.
- The Start, Right and fire sequence produced nonzero PCM.

## What this shows

- The 768 KiB size class is admitted by the shipped module and reaches guest code.
- Boot and input response are bounded and observed: a first non-black pixel at a known call, and a
  visible response one call after the input.
- Title B's silence while idle is the guest's own behaviour, not a missing audio path: the same run
  produced nonzero PCM once the input sequence began.

## What this does not show

- It is E0 repeatability on one device with one build. It is not evidence of accuracy or
  compatibility, and it does not qualify any title.
- It says nothing about titles that were not run.
- It does not speak to the Title C level observation, which is tracked separately in
  `.planning/todos/pending/2026-12-17-psg-level-and-dc-vs-beetle.md` as an audio follow-up.

## Related

- `.planning/research/768k-hucard.md` — the mapping rule and the size-class reasoning.
- `docs/evidence/v1.19/preview-release.md` — the build this observation was made on.
