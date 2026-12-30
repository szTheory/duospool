# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# workflow-rules.awk - the restricted YAML line checker and the structural rules of scripts/workflow-check (CI-01, D-62).
# usage: awk -v needgate=0|1 -v staged=0|1 -v platforms=0|1 -f workflow-rules.awk WORKFLOW.yml   (staged=1 for a file named staged.yml, the weekly and manual fuzz and bench workflow, plan 06-09, D-270)
# This is not a YAML parser. It reads the small block-style subset that a workflow here may use and refuses everything else, so a
# construct it cannot see (a flow map, an anchor, a tag, a second document, a tab, a multi-line plain value) is WF_UNPARSABLE and
# the caller exits 2: a file the checker cannot read is never a pass. Accepted line shapes, all at two-space indents:
#   a blank line, a comment line, KEY: VALUE, KEY: (opens a block), - VALUE, - KEY: VALUE, - KEY: (opens a block inside a list item),
#   and the content of a block scalar (a key whose value is | or >, content lines indented deeper than the key).
# A value is a plain scalar (no ": " inside, no leading flow, anchor, tag or reserved indicator) or a quoted scalar closed on its line.
# A key is [A-Za-z_][A-Za-z0-9_.-]* and may not repeat inside one mapping. A list item sits two spaces under its key.
# Output records, one per line:  V TAB CODE TAB LINE TAB DETAIL   and a single last  E TAB LINES  (a run that prints no E line is dead).
# Codes owned here: WF_NO_PERMISSIONS WF_EXCESS_PERMISSION WF_UNPINNED_ACTION WF_UNEXPECTED_ACTION WF_FORBIDDEN_TRIGGER
#   WF_MISSING_FETCH_DEPTH WF_PERSIST_CREDENTIALS WF_SHELL WF_RUNNER WF_NO_GATE_STEP WF_EXPR_IN_RUN WF_UNTRUSTED_EXPR
#   WF_FORBIDDEN_KEY WF_CONCURRENCY WF_NO_CC65_STEP WF_NO_TIMEOUT WF_AGGREGATOR WF_FAST_PATH WF_COMPILERS WF_STAGED WF_PLATFORMS WF_UNPARSABLE.
# The expression rules read every ${{ }} on every line that is not a YAML comment (the content of a run block included, a shell comment
# in it too: the runner expands it before the shell sees the text). An expression inside a run value or run block is WF_EXPR_IN_RUN;
# an expression anywhere that is not on the allowlist is WF_UNTRUSTED_EXPR (D-62, T-02-38). Allowed: github.event.pull_request.base.sha,
# github.event.before (a commit name that scripts/change-class validates as lower-case hex before it believes it), github.event_name,
# github.workflow, github.ref, github.sha, and one of those compared with == to a quoted lowercase word.
# WF_FORBIDDEN_KEY: a secrets reference (the key secrets, or the text secrets. or secrets[ on any non-comment line), a self-hosted runner, a
# continue-on-error key, or a failure swallowed in a run block with || true or || : (the gate must be able to fail, D-62).
# WF_CONCURRENCY: the top-level concurrency block must carry group gate-${{ github.workflow }}-${{ github.ref }} and cancel-in-progress
# ${{ github.event_name == 'pull_request' }} exactly (a push to main is never cancelled by a later one).
# WF_NO_CC65_STEP: in every job that runs the gate command (a step whose run is, or whose run block holds a line, exactly sh scripts/check) a step
# before it must run an apt-get install command that names cc65 (the fixture assembler, D-60, D-62 amended); the preflight stage fails closed
# without it. A comment line in the run block does not count.
# Job shape (quick task 261112-ci-parallel-awk; gate.yml only unless noted): every job needs timeout-minutes, a whole number from 1 to 30, in gate.yml
# to 35 (WF_NO_TIMEOUT, every file), a runs-on (WF_RUNNER, every file), its own permissions block with contents: read (WF_NO_PERMISSIONS), and, unless it
# is the job gate, an actions/checkout step (WF_MISSING_FETCH_DEPTH) and a step that runs the gate command (WF_NO_GATE_STEP; with fastpath=1 the job
# compilers is exempt and WF_COMPILERS holds it instead).
# WF_AGGREGATOR: the job with the id gate is the required check. It must exist and be named gate (and no other job may be named gate); its needs list
# must be exactly the other jobs; its if must be exactly always(); a skipped or cancelled needed job reads as passing to a required check unless
# the job runs and fails on it. Each needed job needs an env entry set to the expression needs.JOB.result and a run block line that is exactly
# test "$VAR" = success for that entry (only the result success passes). Nothing else may run in that job: its run block may hold only those test
# lines and plain echo lines, it may not carry a one-line run value, and no step in it may carry an if key (each of those could end the job early).
# The expression needs.JOB.result is allowed in the job gate only.
# WF_FAST_PATH (fastpath=1 only; gate.yml, quick task 261215-dfp): the documentation fast path is wired and the full gate stays the default.
# Every job but gate needs a step named Classify change, with no if key, whose run block holds a line with both sh scripts/change-class and || class=full
# (a failed classifier is a full run), and that step comes before the step that runs the gate command. A step that runs exactly the gate command (a run that is, or
# a run block holding a line, exactly sh scripts/check) may carry no if key or exactly  env.GATE_DOCS_ONLY != 'true'  (so the full gate is the default, also
# when the variable is unset). A step that runs a --docs-only gate must carry exactly  env.GATE_DOCS_ONLY == 'true'  or sit directly under the shell line
# if [ "$GATE_DOCS_ONLY" = true ]; then . Every job but gate and compilers needs such a docs-only step. The rules apply when workflow-check reads the repository itself or a
# workflow that names change-class (the older mini-roots of tests/workflow predate the fast path and exercise other rules).
# WF_COMPILERS (fastpath=1 only; gate.yml): a job with the id compilers exists (the aggregator rules then require its result). It runs, as whole run lines,
# sh scripts/conformance-run run --preset gate-gcc and the same with gate-clang, each after a step that runs sh scripts/fixture-build, and each of those steps
# carries no if key or exactly  env.GATE_DOCS_ONLY != 'true'. WF_NO_CC65_STEP covers its fixture-build as it covers the gate command elsewhere.
# WF_STAGED (staged=1 only): the staged workflow runs from a schedule and a manual dispatch and nothing else, with no dispatch input and no matrix. A key directly under on
# that is neither schedule nor workflow_dispatch (the pull request and push triggers among them) or the scalar form of on, a key under workflow_dispatch (inputs), and a
# strategy or matrix key anywhere in the file are each one violation. A list item directly under on is outside the shape of the file and is WF_UNPARSABLE.
# WF_PLATFORMS (platforms=1 only, a file named platforms.yml; quick task 261217-0fv): the macOS and Windows workflow that scripts/platform-gate reads. Its jobs are
# both present, triggered by schedule and workflow_dispatch only (no dispatch input): platform-macos on macos-26 and platform-windows on windows-2025, named as their id (the only runners other than ubuntu-24.04 allowed anywhere, and the only file whose
# timeout may reach 60). No job-level if, needs, strategy or matrix. Each job has a step named Change check whose run is exactly the platform-changed line, and a step named
# Platform test with if exactly env.PLATFORM_RUN != 'false' whose run is exactly the allowed lines of that job (nothing more: no exit 0, no set +e). No other line may
# mention GITHUB_ENV or PLATFORM_RUN.
# Every rule is one self-contained statement ending in a tag comment (rule-NAME), so a selftest can delete the line and show the
# control that depends on it flip. Awk dialect: no regex intervals, no gensub, no length of an array (BWK, mawk and gawk all read it).

function viol(code, ln, detail) {
  printf "V\t%s\t%d\t%s\n", code, ln, detail
}

# bad: record WF_UNPARSABLE and stop reading; END still prints the E line
function bad(ln, why) {
  viol("WF_UNPARSABLE", ln, why)
  dead = 1
  exit 0
}

function trim(s) {
  sub(/^[ ]+/, "", s)
  sub(/[ ]+$/, "", s)
  return s
}

# plat_text: the platforms.yml rule that reads the text of a line: only the change check writes the run switch
function plat_text(s, ln) {
  if (platforms && (index(s, "GITHUB_ENV") > 0 || index(s, "PLATFORM_RUN") > 0) && s != "run: sh scripts/platform-changed \"$EVENT_NAME\" >> \"$GITHUB_ENV\"" && s != "if: env.PLATFORM_RUN != 'false'") viol("WF_PLATFORMS", ln, "only the Change check step may set the run switch")  # rule-platforms-envline
}

# clear_from: forget the open blocks and list items at indent k and deeper
function clear_from(k,   j) {
  for (j = k; j <= maxind; j += 2) {
    delete par[j]
    delete dsh[j]
  }
}

# expr_ok: an expression body this checker allows: an allowlisted context, or one compared with == to a quoted lowercase word
function expr_ok(e,   n) {
  if (e in allow) return 1
  if (jobid == "gate" && e ~ /^needs\.[A-Za-z_][A-Za-z0-9_-]*\.result$/) return 1
  n = index(e, " == ")
  if (n == 0) return 0
  return ((substr(e, 1, n - 1) in allow) && substr(e, n + 4) ~ /^'[a-z_]+'$/)
}

# scan_text: the forbidden-key rules that read the text of a line. inrun is 1 for a run value or run block content.
function scan_text(s, ln, inrun) {
  if (index(s, "secrets.") > 0 || index(s, "secrets[") > 0) viol("WF_FORBIDDEN_KEY", ln, "a secrets reference")  # rule-secrets
  if (index(s, "self-hosted") > 0) viol("WF_FORBIDDEN_KEY", ln, "a self-hosted runner")  # rule-self-hosted
  if (inrun && s ~ /\|\|[ ]*(true|:)([ ;]|$)/) viol("WF_FORBIDDEN_KEY", ln, "a failure swallowed with || true")  # rule-or-true
}

# scan_exprs: every ${{ }} on one line. inrun is 1 when the line is a run value or the content of a run block.
function scan_exprs(s, ln, inrun,   p, q, e) {
  while ((p = index(s, "${{")) > 0) {
    if (inrun) viol("WF_EXPR_IN_RUN", ln, "an expression inside a run block (pass it through env instead)")  # rule-expr-in-run
    s = substr(s, p + 3)
    q = index(s, "}}")
    if (q == 0) {
      viol("WF_UNTRUSTED_EXPR", ln, "expression not closed on its line")  # rule-untrusted-open
      return
    }
    e = trim(substr(s, 1, q - 1))
    s = substr(s, q + 2)
    if (index(e, "secrets") == 0 && !expr_ok(e)) viol("WF_UNTRUSTED_EXPR", ln, "expression is not on the allowlist: " e)  # rule-untrusted
  }
}

# check_scalar: a value this checker can read, else WF_UNPARSABLE
function check_scalar(v, ln,   c) {
  c = substr(v, 1, 1)
  if (c == "\"" || c == "'") {
    if (length(v) < 2 || substr(v, length(v), 1) != c) bad(ln, "quoted value not closed on its line")
    return
  }
  if (index("{[&*!%@`|>", c) > 0) bad(ln, "flow, anchor, tag, block or reserved indicator at the start of a value")
  if (substr(v, 1, 2) == "- ") bad(ln, "list entry inside a value")
  if (index(v, ": ") > 0 || substr(v, length(v), 1) == ":") bad(ln, "colon inside a plain value")
}

# check_uses: every uses value is exactly actions/checkout at a full 40-character lowercase hex commit
function check_uses(v, ln,   n, nm, ref) {
  n = index(v, "@")
  nm = (n > 0) ? substr(v, 1, n - 1) : v
  ref = (n > 0) ? substr(v, n + 1) : ""
  if (length(ref) != 40 || ref !~ /^[0-9a-f]+$/) viol("WF_UNPINNED_ACTION", ln, nm " is not pinned to a full commit SHA")  # rule-pin
  if (nm != "actions/checkout") viol("WF_UNEXPECTED_ACTION", ln, nm " is not on the action allowlist")  # rule-allowlist
}

# cc65_line: 1 when one run text line is an apt-get install command that names the package cc65: the trimmed line begins with apt-get install or sudo apt-get install (a shell comment, or echo apt-get install cc65, is not one: IN-03)
function cc65_line(s,   t) {
  t = trim(s)
  if (substr(t, 1, 1) == "#") return 0
  return (t ~ /^(sudo )?apt-get install[ ]/ && s ~ /(^|[ ])cc65([ ]|$)/)
}

# comp_mark: remember which of the commands of the job compilers one whole run line is
function comp_mark(t) {
  if (t == "sh scripts/fixture-build") sfix = 1
  if (t == "sh scripts/conformance-run run --preset gate-gcc") sgcc = 1
  if (t == "sh scripts/conformance-run run --preset gate-clang") sclang = 1
}

# agg_mark: remember the variable of a run block line that is exactly  test "$VAR" = success  (the length arithmetic: 7 characters before the name, 11 after it)
function agg_mark(t) {
  if (t ~ /^test "\$[A-Z][A-Z_]*" = success$/) amark[substr(t, 8, length(t) - 18)] = 1
}

# agg_line_ok: 1 when a run block line of the job gate is a test line of that exact shape or a plain echo line (no quote, backtick, semicolon, ampersand, pipe, parenthesis, backslash or redirection inside)
function agg_line_ok(t,   i) {
  if (t ~ /^test "\$[A-Z][A-Z_]*" = success$/) return 1
  if (substr(t, 1, 6) != "echo \"" || substr(t, length(t), 1) != "\"" || length(t) < 8) return 0
  t = substr(t, 7, length(t) - 7)
  for (i = 1; i <= length(t); i++) {
    if (index("\"`;&|()\\<>", substr(t, i, 1)) > 0) return 0
  }
  return 1
}

# agg_needs_ok: the needs list of the job gate is exactly the set of the other jobs (and there is at least one other job)
function agg_needs_ok(   id, n) {
  n = 0
  for (id in jid) {
    if (id == "gate") continue
    n++
    if (!(id in aneed)) return 0
  }
  for (id in aneed) {
    if (!(id in jid) || id == "gate") return 0
  }
  return n > 0
}

# agg_results_ok: every other job has an env entry set to its needs.JOB.result expression and a test line on that entry's variable
function agg_results_ok(   id, v, ok) {
  for (id in jid) {
    if (id == "gate") continue
    ok = 0
    for (v in aenv) {
      if (aenv[v] == id && (v in amark)) ok = 1
    }
    if (!ok) return 0
  }
  return 1
}

# job_end: the per-job rules, evaluated when the job closes (the last step of the job has already been closed)
function job_end() {
  if (jobid == "") return
  if (jtimeout !~ /^[0-9]+$/ || jtimeout + 0 < 1 || jtimeout + 0 > (platforms ? 60 : (needgate ? 35 : 30))) viol("WF_NO_TIMEOUT", jobline, "job " jobid " needs timeout-minutes, a whole number from 1 to " (platforms ? 60 : (needgate ? 35 : 30)))  # rule-timeout
  if (platforms && ((jobid != "platform-macos" && jobid != "platform-windows") || jname != jobid)) viol("WF_PLATFORMS", jobline, "a job must be platform-macos or platform-windows, named as its id")  # rule-platforms-jobid
  if (platforms && !jptest) viol("WF_PLATFORMS", jobline, "job " jobid " has no Platform test step")  # rule-platforms-teststep
  if (platforms && !jchange) viol("WF_PLATFORMS", jobline, "job " jobid " has no Change check step that runs the platform-changed line")  # rule-platforms-change
  if (!jruns) viol("WF_RUNNER", jobline, "job " jobid " has no runs-on")  # rule-runner-missing
  if (needgate && !jperm) viol("WF_NO_PERMISSIONS", jobline, "job " jobid " has no permissions block with contents: read")  # rule-job-perm
  if (needgate && jobid != "gate" && !jcheckout) viol("WF_MISSING_FETCH_DEPTH", jobline, "job " jobid " has no actions/checkout step: the gate needs the full history")  # rule-job-checkout
  if (needgate && jobid != "gate" && !(fastpath && jobid == "compilers") && !jcheck) viol("WF_NO_GATE_STEP", jobline, "job " jobid " runs no step with the gate command sh scripts/check")  # rule-job-gate
  if (needgate && (jcheck || jfix) && jcc65bad) viol("WF_NO_CC65_STEP", jobline, "job " jobid " runs the gate command or fixture-build with no apt-get install of cc65 before it")  # rule-cc65-step
  if (needgate && ((jobid == "gate" && jname != "gate") || (jobid != "gate" && jname == "gate"))) viol("WF_AGGREGATOR", jobline, "only the job gate may be named gate, and it must be")  # rule-agg-name
  if (fastpath && needgate && jobid != "gate" && !jclass) viol("WF_FAST_PATH", jobline, "job " jobid " has no Classify change step (no if key, sh scripts/change-class with || class=full)")  # rule-fastpath-job-classify
  if (fastpath && needgate && jobid != "gate" && jobid != "compilers" && !jdocs) viol("WF_FAST_PATH", jobline, "job " jobid " has no docs-only gate step")  # rule-fastpath-job-docs
  if (needgate && jobid == "gate" && jif != "always()") viol("WF_AGGREGATOR", jobline, "the job gate needs if: always() (a skipped job reads as passing)")  # rule-agg-if
  if (fastpath && needgate && jobid == "compilers" && !(jgcc && jclang)) viol("WF_COMPILERS", jobline, "job compilers must run sh scripts/conformance-run run with --preset gate-gcc and with --preset gate-clang")  # rule-comp-both
}

# plat_run_ok: the run of the Platform test step is exactly the lines of its job, as a one-line value or a literal block
function plat_run_ok(   t) {
  t = (srun == "|") ? sblock : srun
  if (jobid == "platform-macos") return t == "sh scripts/check\nsh scripts/check --stage native-production-build"
  return t == "sh scripts/platform-windows"
}

# step_end: the per-step rules, evaluated when the step closes
function step_end(   ischeckout) {
  if (!instep) return
  ischeckout = (index(suses, "actions/checkout@") == 1)
  if (ischeckout) jcheckout = 1
  if (ischeckout && sfd != "0") viol("WF_MISSING_FETCH_DEPTH", stepline, "the checkout step needs fetch-depth: 0 (the gate reads history)")  # rule-fetch-depth
  if (ischeckout && spc != "false") viol("WF_PERSIST_CREDENTIALS", stepline, "the checkout step needs persist-credentials: false")  # rule-persist
  if (sname == "Gate" && srun == "sh scripts/check") gatefound = 1  # rule-gate-found
  if (scheck || srun == "sh scripts/check") {
    jcheck = 1
    if (!jcc65seen) jcc65bad = 1
  }
  if (fastpath && needgate && jobid == "compilers" && sfix && !jcc65seen) jcc65bad = 1
  if (scc65) jcc65seen = 1
  if (platforms && sname == "Change check" && sif == "" && srun == "sh scripts/platform-changed \"$EVENT_NAME\" >> \"$GITHUB_ENV\"") jchange = 1
  if (platforms && sname == "Platform test") {
    jptest = 1
    if (sif != "env.PLATFORM_RUN != 'false'") viol("WF_PLATFORMS", stepline, "the Platform test step needs if: env.PLATFORM_RUN != 'false' and nothing else")  # rule-platforms-testif
    if (!plat_run_ok()) viol("WF_PLATFORMS", stepline, "the Platform test step of " jobid " may run exactly its allowed lines")  # rule-platforms-block
  }
  if (fastpath && needgate && jobid != "gate") {
    if (sname == "Classify change" && sif == "" && sclassrun) jclass = 1  # rule-fastpath-classify
    if ((scheck || srun == "sh scripts/check") && !jclass) viol("WF_FAST_PATH", stepline, "the gate command runs before a Classify change step that runs sh scripts/change-class with || class=full")  # rule-fastpath-order
    if ((scheck || srun == "sh scripts/check") && sif != "" && sif != "env.GATE_DOCS_ONLY != 'true'") viol("WF_FAST_PATH", stepline, "the full gate step may carry no if key or exactly env.GATE_DOCS_ONLY != 'true'")  # rule-fastpath-default
    if (sdocs && sif != "env.GATE_DOCS_ONLY == 'true'" && !sdocsguard) viol("WF_FAST_PATH", stepline, "a docs-only gate step needs if env.GATE_DOCS_ONLY == 'true' or the shell line if [ \"$GATE_DOCS_ONLY\" = true ]; then above it")  # rule-fastpath-guard
    if (sdocs) jdocs = 1
  }
  if (fastpath && needgate && jobid == "compilers") {
    if (sfix) jfix = 1
    if ((sgcc || sclang) && !jfix) viol("WF_COMPILERS", stepline, "a conformance run before the step that runs sh scripts/fixture-build")  # rule-comp-order
    if (sgcc) jgcc = 1
    if (sclang) jclang = 1
    if ((sfix || sgcc || sclang) && sif != "" && sif != "env.GATE_DOCS_ONLY != 'true'") viol("WF_COMPILERS", stepline, "a step of the job compilers may carry no if key or exactly env.GATE_DOCS_ONLY != 'true'")  # rule-comp-default
  }
}

BEGIN {
  FS = "\n"
  cr = sprintf("%c", 13)
  stepsk = -1
  stepind = -1
  jobid = ""
  maxind = 0
  nsc = 0
  cid[0] = 0
  allow["github.event.pull_request.base.sha"] = 1
  allow["github.event.before"] = 1
  allow["github.event_name"] = 1
  allow["github.workflow"] = 1
  allow["github.ref"] = 1
  allow["github.sha"] = 1
}

{
  ln = NR
  line = $0
  if (index(line, cr) > 0) bad(ln, "carriage return in the file")
  sub(/[ ]+$/, "", line)
  if (line == "") next
  match(line, /^[ ]*/)
  ind = RLENGTH
  text = substr(line, ind + 1)
  # the content of a block scalar is not read as structure
  if (bs) {
    if (ind > bsk) {
      if (instep && bskey == "run" && cc65_line(text)) scc65 = 1
      if (instep && bskey == "run") sblock = (sblock == "") ? text : sblock "\n" text
      plat_text(text, ln)
      if (instep && bskey == "run" && text == "sh scripts/check") scheck = 1
      if (instep && bskey == "run") comp_mark(text)
      if (instep && bskey == "run" && index(text, "sh scripts/change-class") > 0 && index(text, "|| class=full") > 0) sclassrun = 1
      if (instep && bskey == "run" && index(text, "scripts/check --docs-only") > 0) {
        sdocs = 1
        if (prevtext == "if [ \"$GATE_DOCS_ONLY\" = true ]; then") sdocsguard = 1
      }
      if (instep && bskey == "run" && substr(text, 1, 1) != "#") prevtext = text
      if (jobid == "gate" && bskey == "run") agg_mark(text)
      if (needgate && jobid == "gate" && bskey == "run" && !agg_line_ok(text)) viol("WF_AGGREGATOR", ln, "the job gate may run only test lines of the form test \"$VAR\" = success and plain echo lines")  # rule-agg-line
      scan_text(text, ln, bskey == "run")
      scan_exprs(text, ln, bskey == "run")
      next
    }
    bs = 0
  }
  if (substr(text, 1, 1) == "\t") bad(ln, "tab in indentation")
  if (substr(text, 1, 1) == "#") next
  plat_text(text, ln)
  if (ind % 2 != 0) bad(ln, "odd indentation")
  if (ind > maxind) maxind = ind

  # shape of the line
  isdash = 0
  rest = text
  if (substr(text, 1, 2) == "- ") {
    isdash = 1
    rest = substr(text, 3)
    if (substr(rest, 1, 1) == " ") bad(ln, "more than one space after a dash")
  } else if (text == "-") bad(ln, "empty list item")
  haskey = 0
  if (match(rest, /^[A-Za-z_][A-Za-z0-9_.-]*:/)) {
    nx = substr(rest, RLENGTH + 1, 1)
    if (nx == "" || nx == " ") {
      haskey = 1
      key = substr(rest, 1, RLENGTH - 1)
      val = trim(substr(rest, RLENGTH + 1))
    }
  }
  if (!haskey && !isdash) bad(ln, "not a comment, a key or a list item")
  if (!haskey) val = trim(rest)
  if (isdash && ind == 0) bad(ln, "list at the top level")
  ki = isdash ? ind + 2 : ind

  # place the line under its parent
  if (isdash) {
    if (!((ind - 2) in par)) bad(ln, "list item without a parent key")
  } else if (ind > 0) {
    if (!(((ind - 2) in par) || ((ind - 2) in dsh))) bad(ln, "key without a parent")
  }
  clear_from(ind)
  if (isdash) {
    dsh[ind] = 1
    cid[ind + 2] = ++nsc
  }

  # the value: an open block, a block scalar, or a scalar this checker can read
  vc = substr(val, 1, 1)
  if (vc != "\"" && vc != "'") {
    sub(/[ ]+#.*$/, "", val)
    if (substr(val, 1, 1) == "#") val = ""
  }
  kopen = 0
  if (val == "") {
    if (!haskey) bad(ln, "empty list item")
    kopen = 1
  } else if (val ~ /^[|>][-+0-9]*$/) {
    if (!haskey) bad(ln, "block scalar as a list item")
    bs = 1
    bsk = ki
    bskey = key
    prevtext = ""
  } else check_scalar(val, ln)

  # expressions on this line (a run value on one line is a run block for the expression rules)
  scan_text(text, ln, haskey && key == "run" && !kopen && !bs)
  scan_exprs(text, ln, haskey && key == "run" && !kopen && !bs)

  # leaving a permissions block or the steps list
  if (inperm && ind <= pind) inperm = 0
  if (instep && ind <= stepsk) {
    step_end()
    instep = 0
    stepsk = -1
    stepind = -1
  }
  if (isdash && ind == stepind) {
    step_end()
    instep = 1
    sname = ""
    srun = ""
    sblock = ""
    suses = ""
    sfd = ""
    spc = ""
    scc65 = 0
    scheck = 0
    sif = ""
    sclassrun = 0
    sdocs = 0
    sdocsguard = 0
    sfix = 0
    sgcc = 0
    sclang = 0
    stepline = ln
  }

  if (!haskey) {
    # a scalar list item
    if (inperm) viol("WF_EXCESS_PERMISSION", ln, "a list item inside a permissions block")  # rule-perm-scope
    if (top == "jobs" && jobid == "gate" && ind == 6 && ((ind - 2) in par) && par[ind - 2] == "needs") aneed[val] = 1
    if (top == "on" && (val == "pull_request_target" || val == "workflow_run")) viol("WF_FORBIDDEN_TRIGGER", ln, val " is a forbidden trigger")  # rule-trigger
    if ((staged || platforms) && top == "on" && ind == 2) bad(ln, "a list directly under on is outside the shape of a workflow with restricted triggers")
    next
  }

  # a key line
  dk = cid[ki] SUBSEP key
  if (dk in seen) bad(ln, "duplicate key " key)
  seen[dk] = 1
  if (kopen) {
    par[ki] = key
    cid[ki + 2] = ++nsc
  }
  if (ki == 0) top = key
  if (top == "jobs" && ki == 2 && kopen) {
    job_end()
    jobid = key
    jobline = ln
    jid[key] = 1
    if (key == "gate") havegate = 1
    jname = ""
    jif = ""
    jtimeout = ""
    jruns = 0
    jperm = 0
    jcheckout = 0
    jcheck = 0
    jcc65seen = 0
    jcc65bad = 0
    jclass = 0
    jdocs = 0
    jptest = 0
    jchange = 0
    jfix = 0
    jgcc = 0
    jclang = 0
    stepsk = -1
    stepind = -1
  }
  if (top == "jobs" && ki == 4 && jobid != "") {
    if (key == "name") jname = val
    if (key == "if") jif = val
    if (key == "timeout-minutes") jtimeout = val
    if (key == "runs-on") jruns = 1
  }
  if (top == "jobs" && inperm && key == "contents" && val == "read") jperm = 1
  if (jobid == "gate" && substr(val, 1, 10) == "${{ needs." && substr(val, length(val) - 9) == ".result }}") aenv[key] = substr(val, 11, length(val) - 20)
  if (needgate && jobid == "gate" && key == "if" && ki != 4) viol("WF_AGGREGATOR", ln, "no step of the job gate may carry an if key (it could skip the check)")  # rule-agg-step-if
  if (needgate && jobid == "gate" && key == "run" && !kopen && !bs) viol("WF_AGGREGATOR", ln, "the job gate may not carry a one-line run value")  # rule-agg-oneline

  # permissions: a top-level block exists and nothing grants more than contents: read
  if (inperm && (isdash || !(key == "contents" && val == "read"))) viol("WF_EXCESS_PERMISSION", ln, key ": " val " is more than contents: read")  # rule-perm-scope
  if (key == "permissions" && ki == 0) haveperm = 1
  if (key == "permissions" && kopen) {
    inperm = 1
    pind = ki
  }
  if (key == "permissions" && !kopen) viol("WF_EXCESS_PERMISSION", ln, "permissions given as a scalar value")  # rule-perm-scalar

  # triggers
  if (top == "on" && ki > 0 && (key == "pull_request_target" || key == "workflow_run")) viol("WF_FORBIDDEN_TRIGGER", ln, key " is a forbidden trigger")  # rule-trigger
  if (ki == 0 && key == "on" && (val == "pull_request_target" || val == "workflow_run")) viol("WF_FORBIDDEN_TRIGGER", ln, val " is a forbidden trigger")  # rule-trigger

  # the staged workflow: a schedule and a manual dispatch only, no dispatch input, no matrix (plan 06-09, D-270)
  if (staged && ((top == "on" && ki == 2 && key != "schedule" && key != "workflow_dispatch") || (ki == 0 && key == "on" && val != ""))) viol("WF_STAGED", ln, "the staged workflow may only be triggered by schedule and workflow_dispatch")  # rule-staged-trigger
  if (staged && top == "on" && ki == 4 && ((ki - 2) in par) && par[ki - 2] == "workflow_dispatch") viol("WF_STAGED", ln, "a dispatch input is not allowed in the staged workflow")  # rule-staged-inputs
  if (staged && (key == "strategy" || key == "matrix")) viol("WF_STAGED", ln, "a strategy or matrix is not allowed in the staged workflow")  # rule-staged-matrix

  # the platform workflow: a schedule and a manual dispatch only, no dispatch input, so that no pull request or push starts a macOS or Windows runner (quick task 261217-0fv)
  if (platforms && ((top == "on" && ki == 2 && key != "schedule" && key != "workflow_dispatch") || (ki == 0 && key == "on" && val != ""))) viol("WF_PLATFORMS", ln, "the platform workflow may only be triggered by schedule and workflow_dispatch")  # rule-platforms-triggers
  if (platforms && top == "on" && ki == 4 && ((ki - 2) in par) && par[ki - 2] == "workflow_dispatch") viol("WF_PLATFORMS", ln, "a dispatch input is not allowed in the platform workflow")  # rule-platforms-inputs

  # forbidden keys
  if (key == "secrets" || key == "continue-on-error") viol("WF_FORBIDDEN_KEY", ln, key " is a forbidden key")  # rule-forbidden-key

  # concurrency: the group and the cancel expression, exactly
  if (top == "concurrency" && ki == 2 && key == "group" && val == "gate-${{ github.workflow }}-${{ github.ref }}") cgroup = 1  # rule-concurrency-group
  if (top == "concurrency" && ki == 2 && key == "cancel-in-progress" && val == "${{ github.event_name == 'pull_request' }}") ccancel = 1  # rule-concurrency-cancel

  # shell and runner
  if (key == "shell" && val != "sh -eu {0}") viol("WF_SHELL", ln, "shell must be sh -eu {0}")  # rule-shell
  if (key == "shell" && val == "sh -eu {0}" && top == "defaults") shellok = 1
  if (!platforms && key == "runs-on" && val != "ubuntu-24.04") viol("WF_RUNNER", ln, "runs-on must be ubuntu-24.04")  # rule-runner
  if (platforms && key == "runs-on" && !(top == "jobs" && ((jobid == "platform-macos" && val == "macos-26") || (jobid == "platform-windows" && val == "windows-2025")))) viol("WF_PLATFORMS", ln, "platform-macos runs on macos-26 and platform-windows on windows-2025")  # rule-platforms-runner
  if (platforms && ((top == "jobs" && ki == 4 && (key == "if" || key == "needs")) || key == "strategy" || key == "matrix")) viol("WF_PLATFORMS", ln, "a platform job may carry no if, needs, strategy or matrix")  # rule-platforms-shape

  # actions
  if (key == "uses") check_uses(val, ln)

  # per-step facts, read when the step closes
  if (key == "steps" && kopen) {
    stepsk = ki
    stepind = ki + 2
  }
  if (instep && ki == stepind + 2 && key == "name") sname = val
  if (instep && ki == stepind + 2 && key == "run") srun = val
  if (instep && ki == stepind + 2 && key == "run") comp_mark(val)
  if (instep && ki == stepind + 2 && key == "if") sif = val
  if (instep && ki == stepind + 2 && key == "run" && index(val, "scripts/check --docs-only") > 0) sdocs = 1
  if (instep && ki == stepind + 2 && key == "run" && cc65_line(val)) scc65 = 1
  if (instep && ki == stepind + 2 && key == "uses") suses = val
  if (instep && key == "fetch-depth") sfd = val
  if (instep && key == "persist-credentials") spc = val
}

END {
  if (dead) {
    printf "E\t%d\n", NR
    exit 0
  }
  if (NR == 0) {
    viol("WF_UNPARSABLE", 0, "empty file")
    printf "E\t%d\n", NR
    exit 0
  }
  step_end()
  job_end()
  if (platforms && !(("platform-macos" in jid) && ("platform-windows" in jid))) viol("WF_PLATFORMS", 0, "both platform-macos and platform-windows must be present")  # rule-platforms-both
  if (!haveperm) viol("WF_NO_PERMISSIONS", 0, "no top-level permissions block")  # rule-perm-missing
  if (!shellok) viol("WF_SHELL", 0, "defaults.run.shell: sh -eu {0} is not set")  # rule-shell-missing
  if (!cgroup || !ccancel) viol("WF_CONCURRENCY", 0, "concurrency needs group gate-${{ github.workflow }}-${{ github.ref }} and cancel-in-progress ${{ github.event_name == 'pull_request' }}")  # rule-concurrency
  if (fastpath && needgate && !("compilers" in jid)) viol("WF_COMPILERS", 0, "no job with the id compilers, the gcc and clang conformance runs")  # rule-comp-job
  if (needgate && !havegate) viol("WF_AGGREGATOR", 0, "no job with the id gate (the required check)")  # rule-agg-missing
  if (needgate && havegate && !agg_needs_ok()) viol("WF_AGGREGATOR", 0, "the needs list of the job gate must be exactly the other jobs")  # rule-agg-needs
  if (needgate && havegate && !agg_results_ok()) viol("WF_AGGREGATOR", 0, "the job gate must test the result of every needed job with test \"$VAR\" = success")  # rule-agg-result
  if (needgate && !gatefound) viol("WF_NO_GATE_STEP", 0, "no step named Gate that runs exactly: sh scripts/check")  # rule-gate-step
  printf "E\t%d\n", NR
}
