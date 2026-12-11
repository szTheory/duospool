# Planning is private

DuoSpool's GSD planning artifacts live in a **separate private repository** and
are mounted at `.planning/` in this checkout. The public repository carries this
pointer and the published evidence, not the planning tree.

- Private planning repo: `https://github.com/szTheory/duospool-planning` (private)
- Public evidence: `docs/evidence/` (safe to publish; cited by the ledger)
- Owner-local data: `.local/` (gitignored; never committed)

## Why

`.planning/` accumulates owner-specific material over time: library and ROM
inventory, private paths, logs, test results, and notes about owned games. The
public repository should contain only code, tests, and evidence we deliberately
publish. `.planning/` is gitignored here and tracked only in the private repo.

## Setup

Once per checkout:

```sh
sh scripts/planning-bootstrap
```

This clones `szTheory/duospool-planning` into `.planning/` (requires access to
the private repo). If `.planning/` already exists as a checkout, it fetches and
fast-forwards instead.

## Committing planning changes

GSD's `commit_docs` policy sees that `.planning/` is gitignored and **skips**
planning commits in the public repository. That is intentional: planning commits
go to the private repo.

```sh
sh scripts/planning-sync "docs(phase-NN): ..."
```

`planning-sync` stages everything under `.planning/`, commits it (if anything
changed), and pushes to the private repo's current branch.

Optional automation: one command installs two git hooks in this checkout — no
Claude Code dependency, no agent tokens.

```sh
sh scripts/planning-install-hook
```

- `pre-commit` — commits and pushes planning before each public commit.
- `pre-push` — does the same before each public push (backstop).

Both are best-effort: a missing private checkout or an offline remote is
ignored and never blocks a commit or push. Git does not share hooks between
clones, so re-run the installer on each machine. If a GSD session makes only
planning changes and no public commit or push, run `scripts/planning-sync` once
at the end.

## Rules

- **Never** put owner-specific data (library inventory, ROM lists, machine
  paths, logs, private notes, game screenshots) in a tracked public file.
- Put it in `.planning/` (private) or `.local/` (gitignored, never committed).
- A public claim that cites evidence must cite a file in `docs/evidence/`, not a
  `.planning/` path.
- `.planning/` is ignored by the public repo. Do not `git add -f` it.
- Run GSD from the public repo root, not from inside `.planning/`.
- `workflow.use_worktrees` stays `false` unless the worktree setup is changed to
  make the private `.planning/` checkout visible to executor worktrees.
- **Do not run `git clean -fdx` in the public checkout** — it would delete the
  ignored `.planning/` private checkout. Clean build artifacts selectively.
- Public evidence is a deliberate copy. When a planning evidence doc changes and
  a public claim cites it, update `docs/evidence/` and the ledger together.
- The hooks are local to a clone; install them once with
  `sh scripts/planning-install-hook`.

## CI

No CI job reads `.planning/`. The fast gate (`sh scripts/check`) and the staged
workflow run from a public clone without the private repo. The one gate stage
that used to read an archived planning file now reads
`docs/evidence/v1.1/08-ELIGIBILITY.md`.

## History caveat

This migration stops **future** planning commits from entering the public repo.
It does **not** remove `.planning/` blobs from the public repository's existing
git history; those remain retrievable until a history rewrite, which is a
separate owner decision. The audit allowlist (`.gitleaksignore`,
`scripts/audit-history.allow`) still names those historical paths.
