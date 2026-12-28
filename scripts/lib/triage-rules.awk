# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# triage-rules.awk - the pure closed-set classifier of the Phase 61 triage (plan 61-01; TRIAGE-01).
# in : ARGV[1] the private SWEEP_REPORT file of scripts/sweep-library, one tab-separated row per title, with
#        the header  # SWEEP_REPORT format=1 ...  and the fixed twelve columns
#          rung reason first_unmodelled other_console flags unmodelled file id bound_mclk
#          digest_video digest_pcm digest_psg
#      ARGV[2] a two-column size table,  id<TAB>member_size, one row per report id
#      -v probe=0|1, -v probe_id=<id> and -v probe_sig=<full unmodelled signature>: the wrapper sets all three
#        only after it has confirmed that a probe artifact names the row and its full signature, so this
#        classifier never assigns real_divergence on its own and a bare token cannot match several rows
#      -v detail=1: additionally print one  TRIAGE_ROW class=<c> id=<id>  line per row (the owner-local wrapper
#        sends these to --detail, never to the counts output)
#      -v lint=1: read the counts on stdin and check them instead (the privacy linter)
# out: on stdout, one line per non-empty class in the declared order, then the completion line
#        TRIAGE_CLASS class=<c> titles=<n> evidence=none
#        TRIAGE_CLASS class=definitional_rung_miss titles=<n> leads=<k> [lead=<token>] evidence=none
#        (leads is the number of unique lead signatures; lead is present only when leads is 1)
#        TRIAGE_CLASS_COMPLETE classes=<n> titles=<n> suppressed=<n> evidence=none
#      with -v lint=1 on stdin: one  TRIAGE_LINT <CODE> line=<n>  per violation, exit 1; a clean counts exits 0
#      on malformed input: the single line  HARNESS_ERROR <reason> line=<n>  on stderr and exit 2, nothing on stdout
#
# The closed set is the plan's: content_refused, definitional_rung_miss, harness_watchdog, real_divergence, plus
# pass for a title with no gap (a bounded row whose headline is none). Exactly one value is assigned per row.
# A refused/error row whose reason is load.empty is harness_watchdog when the archive member is non-empty (the
# content exists, so the loader received nothing) and content_refused when the member is zero bytes. Any other
# load.* reason is content_refused; a non-loader early exit is harness_watchdog. A bounded row that stops short of
# a rung is definitional_rung_miss. A lead is a full unmodelled signature that appears in exactly one report row;
# pass rows are report rows too, so a signature shared with a pass row is never a lead; leads=<k> reports how many
# exist and lead=<token> (the row's first_unmodelled) is emitted only when exactly one exists. real_divergence is assigned only when the
# wrapper confirmed a probe artifact that names the row id and its full unmodelled signature.
#
# The counts output carries no id, path, size-shaped number or 64-hex hash; the lint mode refuses each. suppressed is the
# count of pass rows (titles with no gap), so the failure classes and pass partition every row.
#
# POSIX/BWK awk only: no hex literals, no interval expressions, no clock, filesystem or environment access.
BEGIN {
  FS = "\t"
  nrows = 0
  header_seen = 0
  cols_seen = 0
  bad = 0
  failed = 0
  nline = 0
  complete_seen = 0
  leads = 0
  lead_token = ""
  probe = probe + 0
  probe_id = probe_id ""
  probe_sig = probe_sig ""
  lint = lint + 0
  detail = detail + 0
  split("content_refused definitional_rung_miss harness_watchdog real_divergence", class_order, " ")
  split("bounded_deterministic admitted vdc_programmed first_scene responds audio_enabled", bounded_names, " ")
  for (i = 1; i <= 6; i++) bounded[bounded_names[i]] = 1
  cols = "rung\treason\tfirst_unmodelled\tother_console\tflags\tunmodelled\tfile\tid\tbound_mclk\tdigest_video\tdigest_pcm\tdigest_psg"
}

function fail(msg) { failed = 1; print "HARNESS_ERROR " msg > "/dev/stderr"; exit 2 }
function fail_at(msg, n) { failed = 1; print "HARNESS_ERROR " msg " line=" n > "/dev/stderr"; exit 2 }
function is_uint(s) { return s ~ /^[0-9]+$/ }
function is_hex64(s) { return length(s) == 64 && s ~ /^[0-9a-f]+$/ }
function is_first(s) { return s != "" && s !~ /[^A-Za-z0-9._:@-]/ }

# has_hex64 S: 1 when S holds a run of 64 or more hex digits, so a hash embedded after '@' or '-' (a lead
# token such as name@<hash>) is found, not only a bare or '='-prefixed one.
function has_hex64(s,   n, i, c, run) {
  n = length(s)
  run = 0
  for (i = 1; i <= n; i++) {
    c = substr(s, i, 1)
    if (c ~ /^[0-9A-Fa-f]$/) { run++; if (run >= 64) return 1 } else run = 0
  }
  return 0
}

# privacy_checks LINE_NO LINE: the counts-only boundary. A path, an owner id, a size-shaped number or a
# 64-hex hash is a violation. The checks run on every line before the grammar, so a leaked value is named
# even when the line is also malformed.
function privacy_checks(n, line,   nt, toks, i, tok) {
  if (index(line, "/") > 0) { print "TRIAGE_LINT PATH line=" n; bad = 1 }
  if (line ~ /\.pce([^A-Za-z0-9_-]|$)/) { print "TRIAGE_LINT PATH line=" n; bad = 1 }
  nt = split(line, toks, " ")
  for (i = 1; i <= nt; i++) {
    tok = toks[i]
    if (tok ~ /(^|[^A-Za-z0-9_])[ts][0-9]+([^A-Za-z0-9_]|$)/) { print "TRIAGE_LINT ID line=" n; bad = 1 }
    if (has_hex64(tok)) { print "TRIAGE_LINT HASH line=" n; bad = 1 }  # RULE:privacy-hash
    # a size-shaped number is five or more digits (the counts never exceed four); a size= field is refused at any width
    if (tok ~ /(^|[^A-Za-z0-9_])size=/ || tok ~ /(^|[^A-Za-z0-9_])[0-9][0-9][0-9][0-9][0-9][0-9]*([^A-Za-z0-9_]|$)/) { print "TRIAGE_LINT SIZE line=" n; bad = 1 }  # RULE:privacy-size
  }
}

# row_class IDX: exactly one closed value for row IDX, or the empty string when no rule applies (a fail-closed
# error, never a silent default). Each rule is one line so a negative control can delete one and watch its own
# fixture row turn red.
function row_class(i,   sz) {
  if (rung[i] == "none") return "pass"  # RULE:pass
  sz = size[id[i]]
  if (rung[i] ~ /^(refused|error)\(/) {
    if (reason[i] == "load.empty" && sz > 0) return "harness_watchdog"  # RULE:load-empty-nonempty
    if (reason[i] == "load.empty" && sz == 0) return "content_refused"  # RULE:zero-byte
    if (reason[i] ~ /^load\./ && reason[i] != "load.empty") return "content_refused"  # RULE:other-load
    if (reason[i] !~ /^load\./) return "harness_watchdog"  # RULE:non-load
    return ""
  }
  if (probe == 1 && probe_id != "" && id[i] == probe_id && unmod[i] == probe_sig) return "real_divergence"  # RULE:real-divergence
  return "definitional_rung_miss"
}

# is_lead IDX: 1 when row IDX's full unmodelled signature appears in exactly one report row. The row count is
# collected over every row, pass rows included, so a signature shared with a pass row has a count of at least two
# and cannot lead; that single check enforces both uniqueness and the pass-row exclusion.
function is_lead(i) {
  if (sig_count[unmod[i]] != 1) return 0  # RULE:lead-unique
  return 1
}

# ---- lint mode: the counts-only grammar and the privacy rules ----

lint == 1 {
  nline++
  line = $0
  privacy_checks(nline, line)  # RULE:privacy
  if (line ~ /^TRIAGE_CLASS class=(content_refused|definitional_rung_miss|harness_watchdog|real_divergence) titles=[0-9]+( leads=[0-9]+)?( lead=[A-Za-z0-9._:@-]+)? evidence=none$/) {
    if (complete_seen) { print "TRIAGE_LINT SHAPE line=" nline; bad = 1 }
    next
  }
  if (line ~ /^TRIAGE_CLASS_COMPLETE classes=[0-9]+ titles=[0-9]+ suppressed=[0-9]+ evidence=none$/) {
    if (complete_seen) { print "TRIAGE_LINT SHAPE line=" nline; bad = 1 }
    complete_seen = 1
    next
  }
  print "TRIAGE_LINT SHAPE line=" nline
  bad = 1
  next
}

# ---- normal mode: the report, then the size table ----

FILENAME == ARGV[1] {
  if (FNR == 1) {
    if ($0 !~ /^# SWEEP_REPORT format=1 /) fail("the classifier met a report without the SWEEP_REPORT header")
    header_seen = 1
    next
  }
  if (FNR == 2) {
    if ($0 != cols) fail("the classifier met a report without the declared columns")
    cols_seen = 1
    next
  }
  if (NF != 12) fail_at("the classifier met a report row without twelve columns", FNR)
  if ($1 != "none" && $1 !~ /^(refused|error)\([A-Za-z0-9._:-]+\)$/ && !($1 in bounded)) fail_at("the classifier met an unknown rung", FNR)
  if ($2 !~ /^[A-Za-z0-9._:-]*$/) fail_at("the classifier met a malformed reason", FNR)
  if ($1 ~ /^(refused|error)\(/ && ($2 == "" || $2 == "none")) fail_at("the classifier met a refusal without a reason", FNR)
  if (!is_first($3)) fail_at("the classifier met a malformed first_unmodelled", FNR)
  if ($4 != "-" && $4 != "same" && $4 != "advances") fail_at("the classifier met an unknown other_console", FNR)
  if ($6 == "" || index($6, "/") > 0) fail_at("the classifier met a malformed unmodelled signature", FNR)
  if ($8 !~ /^[ts][0-9]+$/) fail_at("the classifier met a malformed id", FNR)
  if (!is_uint($9)) fail_at("the classifier met a non-uint bound_mclk", FNR)
  if ($10 != "none" && !is_hex64($10)) fail_at("the classifier met a malformed digest_video", FNR)
  if ($11 != "none" && !is_hex64($11)) fail_at("the classifier met a malformed digest_pcm", FNR)
  if ($12 != "none" && !is_hex64($12)) fail_at("the classifier met a malformed digest_psg", FNR)
  nrows++
  lineof[nrows] = FNR
  rung[nrows] = $1
  reason[nrows] = $2
  first[nrows] = $3
  unmod[nrows] = $6
  id[nrows] = $8
  next
}

FILENAME == ARGV[2] {
  if ($0 ~ /^#/ || NF == 0) next
  if (NF != 2) fail("the classifier met a size row without two columns")
  if ($1 !~ /^[ts][0-9]+$/) fail("the classifier met a size row with a malformed id")
  if (!is_uint($2)) fail("the classifier met a size row with a non-uint size")
  size[$1] = $2
  next
}

END {
  if (failed) exit 2
  if (lint == 1) {
    if (!complete_seen) { print "TRIAGE_LINT SHAPE line=" (nline + 1); bad = 1 }
    if (bad) exit 1
    exit 0
  }
  if (!header_seen || !cols_seen) fail("the classifier met no report")
  for (i = 1; i <= nrows; i++) {
    if (!(id[i] in size)) fail_at("the classifier met a row with no member size", lineof[i])
  }
  # the per-signature row count is collected first, so a lead is judged against every row, not only the rows
  # before it. Pass rows are counted too, so a signature shared with a pass row can never be a lead.
  for (i = 1; i <= nrows; i++) {
    sig_count[unmod[i]]++
  }
  for (i = 1; i <= nrows; i++) {
    c = row_class(i)
    if (c == "") fail_at("the classifier met an unclassified row", lineof[i])
    cnt[c]++
    # only a rung miss is a lead; a row the probe confirmed is real_divergence, never a lead
    if (c == "definitional_rung_miss" && is_lead(i)) { leads++; lead_token = first[i] }  # RULE:lead
    if (detail == 1) print "TRIAGE_ROW class=" c " id=" id[i]
  }
  classes = 0
  total = 0
  for (k = 1; k <= 4; k++) {
    c = class_order[k]
    if (cnt[c] > 0) {
      classes++
      total += cnt[c]
      s = "TRIAGE_CLASS class=" c " titles=" cnt[c]
      if (c == "definitional_rung_miss" && leads > 0) {
        s = s " leads=" leads
        if (leads == 1) s = s " lead=" lead_token
      }
      print s " evidence=none"
    }
  }
  printf "TRIAGE_CLASS_COMPLETE classes=%d titles=%d suppressed=%d evidence=none\n", classes, total, cnt["pass"] + 0
}
