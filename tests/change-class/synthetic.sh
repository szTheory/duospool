#!/bin/sh
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# synthetic.sh - controls for scripts/change-class (quick task 261215-dfp: a fast path that cannot be forced red proves nothing).
# Every case builds a throwaway linked work tree of one seed repository under mktemp -d (removed by a trap) and classifies a change in it with --repo. The real
# repository and the global git configuration are never read or written. Four groups:
#   accept    documentation-only changes the allowlist names are docs-only
#   force     every other directory, a mixed change, a deletion, a rename, a mode or type change, an empty diff, an unreadable or rewritten base,
#             an unusual path, a clean or non-git tree and a usage error each print full
#   worktree  the no-argument mode (working tree against HEAD, untracked files included)
#   mutation  the live script is mutated in a scratch copy by scripts/control-mutate (the allowlist loosened, the empty-diff rule, the ancestor rule and the mode rule
#             removed) and the matching force control must turn red on the mutant: a control that cannot fail is broken
# stdout: one line per case  CHANGECLASS <case> PASS|FAIL
# exit  : 0 every case passed | 1 a case failed | 2 harness error
set -eu
LC_ALL=C; export LC_ALL
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
cc="$root/scripts/change-class"
[ -f "$cc" ] || { echo "HARNESS_NO_FILE $cc" >&2; exit 2; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
failed=0
ctl=CHANGECLASS
out=""
rc=0
. "$here/../lib/gitfix.sh"

# the seed: one file in every directory class the real tree has, plus the data and md files that must not read as documentation
seed="$work/seed"
mkdir -p "$seed"
g "$seed" init -q
(
  cd "$seed"
  mkdir -p docs/decisions docs/evidence/v1 docs/claim-inventory docs/integration/libfuturo scripts src/core include api hosts/libretro consumer \
    fixtures/lib tests/docs/ok profiles/p ledger/entries packaging .github/workflows .claude build
  for f in README.md AGENTS.md PLANNING.md PROVENANCE.md docs/ci-timings.md docs/decisions/0001-x.md docs/evidence/v1/note.md \
    docs/claim-inventory/inv.md docs/integration/report.md; do printf 'doc %s\n' "$f" > "$f"; done
  for f in scripts/check scripts/lib-x src/core/a.c include/a.h api/a.api hosts/libretro/libretro.c hosts/libretro/README.md consumer/main.c fixtures/lib/TOOLS.md \
    fixtures/m.toml tests/t.c tests/docs/ok/README.md profiles/p/r1.toml ledger/entries/e.toml ledger/README.md packaging/p.in .github/workflows/gate.yml \
    .github/pull_request_template.md .claude/CLAUDE.md docs/data.tsv docs/integration/libfuturo/MISMATCHES.tsv CMakeLists.txt CMakePresets.json \
    LICENSE-MIT LICENSE-APACHE LICENSE-0BSD scripts/run.sh; do printf 'x %s\n' "$f" > "$f"; done
  printf 'build/\n' > .gitignore
)
commit "$seed" seed
g "$seed" tag seed

# clone CASE: a linked work tree of the seed on its own branch, clean (cheaper than a clone: one object store); prints its path
clone() {
  c="$work/$1"
  g "$seed" worktree add -q -b "case-$1" "$c" seed > /dev/null 2>&1
  printf '%s\n' "$c"
}
# cls SCRIPT REPO [ARGS...]: run a classifier; sets out (stdout) and rc
cls() {
  s=$1
  r=$2
  shift 2
  if out=$(sh "$s" --repo "$r" "$@" 2>&1); then rc=0; else rc=$?; fi
}
# last_line: the one stdout line (stderr reasons come first in $out because of 2>&1 order, so take the last line)
verdict_is() {
  [ "$(printf '%s\n' "$out" | tail -n 1)" = "$1" ]
}
# range CASE WANT [SCRIPT]: classify HEAD~1..HEAD of clone CASE and expect WANT
range() {
  d="$work/$1"
  cls "${3:-$cc}" "$d" --base "$(g "$d" rev-parse HEAD~1)"
  ok=0
  if verdict_is "$2" && [ "$rc" -eq 0 ]; then ok=1; fi
  verdict "$1" "$ok"
}
# chg CASE: commit the working tree of clone CASE as one change
chg() {
  commit "$work/$1" "change $1"
}
# mk CASE: clone the seed and print the clone path (used as: d=$(mk name))
mk() {
  clone "$1"
}

# ---- accept ----
d=$(mk accept-readme); printf 'more\n' >> "$d/README.md"; chg accept-readme; range accept-readme docs-only
d=$(mk accept-agents); printf 'more\n' >> "$d/AGENTS.md"; chg accept-agents; range accept-agents docs-only
d=$(mk accept-provenance-planning); printf 'more\n' >> "$d/PROVENANCE.md"; printf 'more\n' >> "$d/PLANNING.md"; chg accept-provenance-planning; range accept-provenance-planning docs-only
d=$(mk accept-docs-tree)
for f in docs/ci-timings.md docs/decisions/0001-x.md docs/evidence/v1/note.md docs/claim-inventory/inv.md docs/integration/report.md; do printf 'more\n' >> "$d/$f"; done
printf 'new\n' > "$d/docs/decisions/0099-new.md"
chg accept-docs-tree; range accept-docs-tree docs-only
d=$(mk accept-new-doc); mkdir -p "$d/docs/evidence/v9"; printf 'new\n' > "$d/docs/evidence/v9/n.md"; chg accept-new-doc; range accept-new-doc docs-only

# ---- force: every non-documentation path forces full ----
for p in scripts/check src/core/a.c include/a.h api/a.api hosts/libretro/libretro.c hosts/libretro/README.md consumer/main.c fixtures/lib/TOOLS.md fixtures/m.toml \
  tests/t.c tests/docs/ok/README.md profiles/p/r1.toml ledger/entries/e.toml ledger/README.md packaging/p.in .github/workflows/gate.yml \
  .github/pull_request_template.md .claude/CLAUDE.md docs/data.tsv docs/integration/libfuturo/MISMATCHES.tsv CMakeLists.txt CMakePresets.json \
  LICENSE-MIT LICENSE-APACHE LICENSE-0BSD; do
  case_name="force-$(printf '%s' "$p" | tr '/.' '--')"
  d=$(mk "$case_name"); printf 'more\n' >> "$d/$p"; chg "$case_name"; range "$case_name" full
done
d=$(mk force-new-unknown-root-file); printf 'x\n' > "$d/NOTES.md"; chg force-new-unknown-root-file; range force-new-unknown-root-file full
d=$(mk force-new-unknown-dir); mkdir -p "$d/misc"; printf 'x\n' > "$d/misc/a.md"; chg force-new-unknown-dir; range force-new-unknown-dir full
d=$(mk force-mixed-docs-and-code); printf 'more\n' >> "$d/README.md"; printf 'more\n' >> "$d/src/core/a.c"; chg force-mixed-docs-and-code; range force-mixed-docs-and-code full
d=$(mk force-mixed-docs-and-script); printf 'more\n' >> "$d/docs/ci-timings.md"; printf 'more\n' >> "$d/scripts/check"; chg force-mixed-docs-and-script; range force-mixed-docs-and-script full
d=$(mk force-delete-code); rm "$d/src/core/a.c"; chg force-delete-code; range force-delete-code full
d=$(mk force-delete-doc); rm "$d/docs/ci-timings.md"; chg force-delete-doc; range force-delete-doc full
d=$(mk force-rename-code); g "$d" mv src/core/a.c src/core/b.c; chg force-rename-code; range force-rename-code full
d=$(mk force-rename-code-into-docs); g "$d" mv src/core/a.c docs/moved.md; chg force-rename-code-into-docs; range force-rename-code-into-docs full
d=$(mk force-rename-doc-out); g "$d" mv docs/ci-timings.md scripts/ci-timings.sh; chg force-rename-doc-out; range force-rename-doc-out full
d=$(mk force-exec-bit-doc); chmod +x "$d/README.md"; chg force-exec-bit-doc; range force-exec-bit-doc full
d=$(mk force-symlink-doc); ln -s ../scripts/check "$d/docs/link.md"; chg force-symlink-doc; range force-symlink-doc full
d=$(mk force-symlink-replaces-doc); rm "$d/docs/ci-timings.md"; ln -s ../scripts/check "$d/docs/ci-timings.md"; chg force-symlink-replaces-doc; range force-symlink-replaces-doc full
d=$(mk force-space-path); printf 'x\n' > "$d/docs/a b.md"; chg force-space-path; range force-space-path full
d=$(mk force-quoted-path); printf 'x\n' > "$d/docs/a\"b.md"; chg force-quoted-path; range force-quoted-path full
d=$(mk force-nonascii-path); printf 'x\n' > "$d/docs/$(printf 'caf\303\251').md"; chg force-nonascii-path; range force-nonascii-path full
d=$(mk force-newline-path); printf 'x\n' > "$d/docs/a
b.md"; chg force-newline-path; range force-newline-path full
d=$(mk force-glob-path); printf 'x\n' > "$d/docs/a*.md"; chg force-glob-path; range force-glob-path full
d=$(mk force-not-md-under-docs); printf 'x\n' > "$d/docs/new.txt"; chg force-not-md-under-docs; range force-not-md-under-docs full

# ---- force: an empty diff, an unreadable or rewritten base, a non-repository, a usage error ----
d=$(mk force-empty-diff); cls "$cc" "$d" --base "$(g "$d" rev-parse HEAD)"; ok=0; if verdict_is full && [ "$rc" -eq 0 ]; then ok=1; fi; verdict force-empty-diff "$ok"
d=$(mk force-base-zero); printf 'more\n' >> "$d/README.md"; chg force-base-zero
cls "$cc" "$d" --base 0000000000000000000000000000000000000000; ok=0; if verdict_is full; then ok=1; fi; verdict force-base-zero "$ok"
d=$(mk force-base-missing); printf 'more\n' >> "$d/README.md"; chg force-base-missing
cls "$cc" "$d" --base 1234567890123456789012345678901234567890; ok=0; if verdict_is full; then ok=1; fi; verdict force-base-missing "$ok"
d=$(mk force-base-short); printf 'more\n' >> "$d/README.md"; chg force-base-short
cls "$cc" "$d" --base "$(g "$d" rev-parse --short HEAD~1)"; ok=0; if verdict_is full; then ok=1; fi; verdict force-base-short "$ok"
d=$(mk force-base-name); printf 'more\n' >> "$d/README.md"; chg force-base-name
cls "$cc" "$d" --base HEAD~1; ok=0; if verdict_is full; then ok=1; fi; verdict force-base-name "$ok"
d=$(mk force-base-empty); printf 'more\n' >> "$d/README.md"; chg force-base-empty
cls "$cc" "$d" --base ''; ok=0; if verdict_is full && [ "$rc" -eq 0 ]; then ok=1; fi; verdict force-base-empty-is-worktree-mode-clean "$ok"
d=$(mk force-base-not-ancestor); printf 'more\n' >> "$d/README.md"; chg force-base-not-ancestor
g "$d" checkout -q -b other HEAD~1; printf 'side\n' >> "$d/AGENTS.md"; chg force-base-not-ancestor; other=$(g "$d" rev-parse HEAD)
g "$d" checkout -q -; cls "$cc" "$d" --base "$other"; ok=0; if verdict_is full; then ok=1; fi; verdict force-base-not-ancestor "$ok"
cls "$cc" "$work/does-not-exist" --base "$(g "$seed" rev-parse HEAD)"; ok=0; if verdict_is full && [ "$rc" -eq 0 ]; then ok=1; fi; verdict force-not-a-repository "$ok"
cls "$cc" "$work/does-not-exist"; ok=0; if verdict_is full && [ "$rc" -eq 0 ]; then ok=1; fi; verdict force-not-a-repository-worktree "$ok"
if out=$(sh "$cc" --bogus 2>&1); then rc=0; else rc=$?; fi; ok=0; if [ "$rc" -eq 2 ] && verdict_is full; then ok=1; fi; verdict force-usage-error "$ok"
if out=$(sh "$cc" --head HEAD~1 2>&1); then rc=0; else rc=$?; fi; ok=0; if [ "$rc" -eq 2 ] && verdict_is full; then ok=1; fi; verdict force-head-without-base "$ok"

# ---- worktree: no argument, working tree against HEAD ----
wt() { # wt CASE WANT: classify the working tree of clone CASE
  cls "$cc" "$work/$1"
  ok=0
  if verdict_is "$2" && [ "$rc" -eq 0 ]; then ok=1; fi
  verdict "worktree-$1" "$ok"
}
d=$(mk clean); wt clean full
d=$(mk doc-unstaged); printf 'more\n' >> "$d/README.md"; wt doc-unstaged docs-only
d=$(mk doc-staged); printf 'more\n' >> "$d/AGENTS.md"; g "$d" add AGENTS.md; wt doc-staged docs-only
d=$(mk doc-untracked); printf 'new\n' > "$d/docs/new.md"; wt doc-untracked docs-only
d=$(mk doc-ignored-extra); printf 'more\n' >> "$d/README.md"; mkdir -p "$d/build"; printf 'junk\n' > "$d/build/out.bin"; wt doc-ignored-extra docs-only
d=$(mk only-ignored); mkdir -p "$d/build"; printf 'junk\n' > "$d/build/out.bin"; wt only-ignored full
d=$(mk code-unstaged); printf 'more\n' >> "$d/src/core/a.c"; wt code-unstaged full
d=$(mk code-staged-doc-unstaged); printf 'more\n' >> "$d/src/core/a.c"; g "$d" add src/core/a.c; printf 'more\n' >> "$d/README.md"; wt code-staged-doc-unstaged full
d=$(mk untracked-script); printf 'more\n' >> "$d/README.md"; printf '#!/bin/sh\n' > "$d/scripts/new"; wt untracked-script full
d=$(mk deleted-doc); rm "$d/docs/ci-timings.md"; wt deleted-doc full
d=$(mk deleted-code); rm "$d/src/core/a.c"; wt deleted-code full

# ---- mutation: the force controls must turn red on a mutant of the live script ----
mut() { # mut NAME RULE: write the mutant to $work/mut-NAME/change-class (control-mutate exits 2 unless the anchor occurs once)
  mkdir -p "$work/mut-$1"
  if sh "$root/scripts/control-mutate" "$here/$2" "$work/mut-$1/change-class" --root "$root" > "$work/mut-$1/out" 2>&1; then :; else
    echo "HARNESS_ERROR control-mutate failed for $2"
    cat "$work/mut-$1/out"
    exit 2
  fi
  if cmp -s "$cc" "$work/mut-$1/change-class"; then
    echo "HARNESS_ERROR the mutant $1 equals the live script"
    exit 2
  fi
}
# red NAME CASE EXPECT-FULL: on the mutant, the control for CASE (a clone with a committed change) no longer reads full
mut_red() { # mut_red NAME CASE: the mutant must answer docs-only where the live script answers full
  d="$work/$2"
  cls "$cc" "$d" --base "$(g "$d" rev-parse HEAD~1)"
  live=$(printf '%s\n' "$out" | tail -n 1)
  cls "$work/mut-$1/change-class" "$d" --base "$(g "$d" rev-parse HEAD~1)"
  mutant=$(printf '%s\n' "$out" | tail -n 1)
  ok=0
  if [ "$live" = full ] && [ "$mutant" = docs-only ]; then ok=1; fi
  out="live=$live mutant=$mutant"
  rc=0
  verdict "mutation-$1" "$ok"
}
mut allowlist RULE-allowlist
mut_red allowlist force-scripts-check
mut empty-diff RULE-empty-diff
d="$work/force-empty-diff"
mutant_empty=$(sh "$work/mut-empty-diff/change-class" --repo "$d" --base "$(g "$d" rev-parse HEAD)" 2>&1 | tail -n 1)
live_empty=$(sh "$cc" --repo "$d" --base "$(g "$d" rev-parse HEAD)" 2>&1 | tail -n 1)
ok=0; if [ "$live_empty" = full ] && [ "$mutant_empty" = docs-only ]; then ok=1; fi
out="live=$live_empty mutant=$mutant_empty"; rc=0
verdict mutation-empty-diff "$ok"
mut ancestor RULE-ancestor
d="$work/force-base-not-ancestor"
other=$(g "$d" rev-parse other)
live_anc=$(sh "$cc" --repo "$d" --base "$other" 2>&1 | tail -n 1)
mutant_anc=$(sh "$work/mut-ancestor/change-class" --repo "$d" --base "$other" 2>&1 | tail -n 1)
ok=0; if [ "$live_anc" = full ] && [ "$mutant_anc" = docs-only ]; then ok=1; fi
out="live=$live_anc mutant=$mutant_anc"; rc=0
verdict mutation-ancestor "$ok"
mut mode RULE-mode
mut_red mode force-exec-bit-doc

[ "$failed" -eq 0 ] || exit 1
exit 0
