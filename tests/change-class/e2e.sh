#!/bin/sh
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# e2e.sh - end-to-end controls for sh scripts/check --docs-only (quick task 261215-dfp). It clones the repository (history included, because the protocol-order stage
# reads it), overlays the current tracked and untracked files so the scratch copy holds exactly the scripts under test, commits that as the base, and then runs the real
# fast path on scratch changes. The real repository and the global git configuration are never written.
#   docs-pass-base a committed documentation edit passes through --base (the CI mode), ends on the exact line CHECK RESULT PASS (docs-only fast path), never prints
#                  the bare line CHECK RESULT PASS (the full-gate marker), names the classification and lists the skipped stages
#   docs-red-worktree a documentation edit that a static stage must reject (a withheld claim word in README.md) turns the working-tree fast path red, with its own FAIL line
#   code-refused   a documentation edit plus a code edit is refused (exit 1, nothing run, CHANGE_CLASS full) and never passes
#   empty-refused  a clean tree is refused (an empty diff is a full run)
# stdout: one line per case  DOCSONLY <case> PASS|FAIL
# exit  : 0 every case passed | 1 a case failed | 2 harness error
set -eu
LC_ALL=C; export LC_ALL
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
failed=0
ctl=DOCSONLY
out=""
rc=0
. "$here/../lib/gitfix.sh"

s="$work/s"
git clone -q "$root" "$s" 2> /dev/null || { echo "HARNESS_ERROR cannot clone $root" >&2; exit 2; }
(cd "$root" && git ls-files -co --exclude-standard | tar -cf - -T -) | tar -xf - -C "$s" || { echo "HARNESS_ERROR cannot overlay the tree" >&2; exit 2; }
g "$s" add -A
g "$s" commit -q --allow-empty -m overlay
base=$(g "$s" rev-parse HEAD)

# run_fp [ARGS...]: the fast path in the scratch copy; sets out and rc
run_fp() {
  if out=$(cd "$s" && sh scripts/check --docs-only "$@" 2>&1); then rc=0; else rc=$?; fi
}
last() { printf '%s\n' "$out" | tail -n 1; }
has_line() { printf '%s\n' "$out" | grep -qxF -- "$1"; }
has() { printf '%s\n' "$out" | grep -qF -- "$1"; }

printf '\nA scratch documentation line.\n' >> "$s/docs/ci-timings.md"
printf '\nA scratch documentation line.\n' >> "$s/AGENTS.md"
g "$s" add -A
g "$s" commit -q -m "docs edit"
run_fp --base "$base"
ok=0
if [ "$rc" -eq 0 ] && [ "$(last)" = "CHECK RESULT PASS (docs-only fast path)" ] && ! has_line "CHECK RESULT PASS" && has_line "CHANGE_CLASS docs-only" \
  && has "DOCS_ONLY_SKIPPED " && has "CHECK docs-claims PASS" && ! has "CHECK build PASS" && ! has "CHECK preflight "; then ok=1; fi
verdict docs-pass-base "$ok"
printf '\nThis emulator is cycle-accurate.\n' >> "$s/README.md"
run_fp
ok=0
if [ "$rc" -ne 0 ] && [ "$(last)" = "CHECK RESULT FAIL (docs-only fast path)" ] && has_line "CHANGE_CLASS docs-only" && has "CHECK docs-claims FAIL" && ! has_line "CHECK RESULT PASS"; then ok=1; fi
verdict docs-red-worktree "$ok"
g "$s" checkout -q -- README.md
printf '\n# a scratch code edit\n' >> "$s/scripts/preflight"
printf '\nA scratch documentation line.\n' >> "$s/PROVENANCE.md"
run_fp
ok=0
if [ "$rc" -ne 0 ] && has_line "CHANGE_CLASS full" && has "DOCS_ONLY_REFUSED" && ! has "CHECK RESULT PASS" && ! has "CHECK docs-claims"; then ok=1; fi
verdict code-refused "$ok"
g "$s" checkout -q -- scripts/preflight PROVENANCE.md
run_fp
ok=0
if [ "$rc" -ne 0 ] && has_line "CHANGE_CLASS full" && has "DOCS_ONLY_REFUSED" && ! has "CHECK RESULT PASS"; then ok=1; fi
verdict empty-refused "$ok"

[ "$failed" -eq 0 ] || exit 1
exit 0
