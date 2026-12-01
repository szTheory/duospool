# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# bench-rules.awk - stage 2: the rules for ONE benchmark record written by ds_bench (plan 06-08; D-273, D-274, T-06-27 to T-06-29). POSIX awk only, no regex intervals, no gawk or mawk extension.
# input : toml-subset.awk records (TAB separated), including its END sentinel.
# output: one TAB-separated record per line, tag in column 1:
#           V<TAB>CODE<TAB>line<TAB>detail     a violation
#           P<TAB>1                            the record was read (tallied by the wrapper; never a violation)
# codes : BENCH_LINT_SCHEMA      a table or a key missing, repeated, unknown or out of order; an unknown mode; a value out of its set; a verdict that does not follow from its workloads; a stage 1 error that is not an ASCII one
#         BENCH_LINT_ASCII       a byte outside printable ASCII and tab, or a line over 400 characters (stage 1), reported by the wrapper for a line of exactly 400 or more
#         BENCH_LINT_RATES_ON_FAIL  a failed workload whose result table carries a rate, a statistic or the samples
#         BENCH_LINT_CLAIM_WORD  a withheld claim word in any value (the same list as docs-check, whole words, case-insensitive)
#         BENCH_LINT_SAMPLES     a timed result whose sample count, or the number of raw samples, is not 15
#         BENCH_LINT_QUALITY     a quality outside ok, noisy and too_short, or one that does not follow from min_ns, median_ns and mad_ns
#         BENCH_LINT_MODE        a check record that carries timing (a result with more than timed = false)
#         BENCH_LINT_TIER        an evidence tier other than E0, or a claim text that is not the fixed change-detector text
#         BENCH_LINT_PATH        a value that holds a path of this host (/Users/, /home/, /private/, /tmp/, /var/, /root/)
# A clean record is shape and hygiene only. It says nothing about speed or accuracy: every number in it is a repeatability measurement on one host (evidence tier E0).
BEGIN {
  FS = "\t"
  nt = 0; sentinel = 0; nv = 0
  claim = "repeatability change detector; no hardware speed or accuracy claim"
  # the key sequences of the fixed tables (a workload table is checked by its suffix)
  seq["identity"] = "format_version tool mode evidence_tier claim judge pins verdict workloads"
  seq["build"] = "commit build_id preset compiler flags optimized"
  seq["host"] = "system machine cpu_model cpu_count"
  seq["protocol"] = "warmup_iterations sample_iterations clock too_short_ns noise_rule timer statistics metric"
  seq["input"] = "id rom rom_sha256 rom_bytes profile profile_rev power_up input_script until_mclk sinks video_capacity_bytes psg_capacity_records pcm_capacity_frames"
  seq["assert"] = "verdict failed iterations_checked run_reason machine_time steps dsv1_outcome dsv1_reason sink_lost sink_sha256 final_digest"
  seq["result_untimed"] = "timed"
  seq["result_timed"] = "timed quality sample_count min_ns median_ns mad_ns max_ns samples_ns mclk_per_s guest_steps_per_s"
  # the withheld claim words (ER-6, the list of docs-check), lower case
  claimre = "(^|[^a-z0-9_])(accurate|cycle-accurate|interrupt-accurate|pad-accurate|hardware-verified|compatible|supports tg-16|supports pc engine|boots|passes the cpu tests|renders correctly|displays correctly|plays games|band-limited|sounds correct|plays music|authentic sound)([^a-z0-9_]|$)"
}
function viol(code, line, detail) { nv++; vbuf[nv] = sprintf("V\t%s\t%s\t%s", code, line, detail) }
# a plain decimal of at most 15 digits, as a number (a larger one is out of range and gives -1)
function dec(v) { return (v ~ /^(0|[1-9][0-9]*)$/ && length(v) <= 15) ? v + 0 : -1 }
$1 == "END" { sentinel = 1; next }
$1 == "ERR" {
  if ($2 == "NON_ASCII_OR_CTRL" || $2 == "LINE_TOO_LONG") viol("BENCH_LINT_ASCII", $3, $2)
  else viol("BENCH_LINT_SCHEMA", $3, "stage 1 error " $2 " " $4)
  next
}
{
  t = $1; k = $2; v = $4; ln = $5
  if (t == "") { viol("BENCH_LINT_SCHEMA", ln, "root key " k " outside any table"); next }
  if (!(t in seen)) { seen[t] = ln; nt++; order[nt] = t }
  if (t in kseq) kseq[t] = kseq[t] " " k; else kseq[t] = k
  val[t, k] = v
  if (tolower(v) ~ claimre) viol("BENCH_LINT_CLAIM_WORD", ln, t "." k " holds a withheld claim word")   # rule-claim-word
  if (index(v, "/Users/") > 0 || index(v, "/home/") > 0 || index(v, "/private/") > 0 || index(v, "/tmp/") > 0 || index(v, "/var/") > 0 || index(v, "/root/") > 0) viol("BENCH_LINT_PATH", ln, t "." k " holds a path of this host")   # rule-path
}
function suffix_of(t, s,    n) { n = length(s); return length(t) > n && substr(t, length(t) - n + 1) == s }
function prefix_of(t, s) { return substr(t, 1, length(t) - length(s)) }
function has_key(t, k) { return (t SUBSEP k) in val }
END {
  if (!sentinel) viol("BENCH_LINT_SCHEMA", 0, "stage 1 printed no END line")
  if (!("identity" in seen)) {
    viol("BENCH_LINT_SCHEMA", 0, "no identity table")
  } else {
    mode = val["identity", "mode"]
    if (mode != "check" && mode != "measure" && mode != "test-clock") viol("BENCH_LINT_SCHEMA", seen["identity"], "mode is '" mode "', want check, measure or test-clock")
    if (val["identity", "evidence_tier"] != "E0" || val["identity", "claim"] != claim) viol("BENCH_LINT_TIER", seen["identity"], "evidence_tier is not E0 or the claim is not the fixed change-detector text")   # rule-tier
  }
  if (mode == "check" || mode == "measure" || mode == "test-clock") {
    # the fixed tables first, in order, then the workloads in groups of input, assert and result
    split((mode == "test-clock") ? "identity protocol" : "identity build host protocol", fixed, " ")
    nfixed = (mode == "test-clock") ? 2 : 4
    for (i = 1; i <= nfixed; i++) {
      if (order[i] != fixed[i]) { viol("BENCH_LINT_SCHEMA", 0, "table " i " is '" order[i] "', want '" fixed[i] "'"); break }
      if (kseq[fixed[i]] != seq[fixed[i]]) viol("BENCH_LINT_SCHEMA", seen[fixed[i]], fixed[i] " keys are '" kseq[fixed[i]] "', want '" seq[fixed[i]] "'")
    }
    nw = 0; anyfail = 0
    i = nfixed + 1
    while (i <= nt) {
      w = order[i]
      if (!suffix_of(w, "_input") || order[i + 1] != prefix_of(w, "_input") "_assert" || order[i + 2] != prefix_of(w, "_input") "_result") {
        viol("BENCH_LINT_SCHEMA", seen[w], "tables from '" w "' on are not input, assert and result of one workload")
        break
      }
      nw++
      base = prefix_of(w, "_input")
      ti = base "_input"; ta = base "_assert"; tr = base "_result"
      id = base; gsub(/_/, "-", id)
      if (kseq[ti] != seq["input"]) viol("BENCH_LINT_SCHEMA", seen[ti], ti " keys are '" kseq[ti] "', want '" seq["input"] "'")
      if (val[ti, "id"] != id) viol("BENCH_LINT_SCHEMA", seen[ti], ti ".id is '" val[ti, "id"] "', want '" id "'")
      if (kseq[ta] != seq["assert"]) viol("BENCH_LINT_SCHEMA", seen[ta], ta " keys are '" kseq[ta] "', want '" seq["assert"] "'")
      av = val[ta, "verdict"]
      if (av != "pass" && av != "fail") viol("BENCH_LINT_SCHEMA", seen[ta], ta ".verdict is not pass or fail")
      if ((av == "pass") != (val[ta, "failed"] == "")) viol("BENCH_LINT_SCHEMA", seen[ta], ta ".failed is empty only for a passing workload")
      if (av == "fail") anyfail = 1
      timed = (val[tr, "timed"] == "true")
      if (kseq[tr] != (timed ? seq["result_timed"] : seq["result_untimed"])) viol("BENCH_LINT_SCHEMA", seen[tr], tr " keys are '" kseq[tr] "', want the keys of a " (timed ? "timed" : "untimed") " result")
      if (val[tr, "timed"] != "true" && val[tr, "timed"] != "false") viol("BENCH_LINT_SCHEMA", seen[tr], tr ".timed is not true or false")
      if (av == "fail" && (timed || has_key(tr, "mclk_per_s") || has_key(tr, "guest_steps_per_s") || has_key(tr, "samples_ns") || has_key(tr, "median_ns"))) viol("BENCH_LINT_RATES_ON_FAIL", seen[tr], tr " carries rates or samples although the workload failed")   # rule-rates-on-fail
      if (mode == "check" && (kseq[tr] != "timed" || timed)) viol("BENCH_LINT_MODE", seen[tr], tr " carries timing in a check record")   # rule-mode-check
      if (mode != "check" && av == "pass" && !timed) viol("BENCH_LINT_SCHEMA", seen[tr], tr " is a passing workload of a " mode " record with no timing")
      if (timed) {
        if (val[tr, "sample_count"] != "15" || split(val[tr, "samples_ns"], smp, "\037") != 15) viol("BENCH_LINT_SAMPLES", seen[tr], tr " does not hold exactly 15 samples")   # rule-samples
        q = val[tr, "quality"]
        if (q != "ok" && q != "noisy" && q != "too_short") viol("BENCH_LINT_QUALITY", seen[tr], tr ".quality is not ok, noisy or too_short")   # rule-quality
        mn = dec(val[tr, "min_ns"]); md = dec(val[tr, "median_ns"]); ma = dec(val[tr, "mad_ns"])
        if ((q == "ok" || q == "noisy" || q == "too_short") && mn >= 0 && md >= 0 && ma >= 0 && length(val[tr, "median_ns"]) <= 13 && length(val[tr, "mad_ns"]) <= 13) {
          want = (mn < 5000000) ? "too_short" : (ma * 20 > md) ? "noisy" : "ok"
          if (q != want) viol("BENCH_LINT_QUALITY", seen[tr], tr ".quality is " q " but its statistics give " want)   # rule-quality-consistent
        }
      }
      i += 3
    }
    if (nw < 1) viol("BENCH_LINT_SCHEMA", 0, "the record holds no workload")
    if (val["identity", "workloads"] != nw "") viol("BENCH_LINT_SCHEMA", seen["identity"], "identity.workloads is not the number of workload groups (" nw ")")
    if (val["identity", "verdict"] != (anyfail ? "fail" : "pass")) viol("BENCH_LINT_SCHEMA", seen["identity"], "identity.verdict does not follow from the workloads")
    if (val["identity", "pins"] != ((mode == "test-clock") ? "not applied" : "applied")) viol("BENCH_LINT_SCHEMA", seen["identity"], "identity.pins does not match the mode")
  }
  for (i = 1; i <= nv; i++) print vbuf[i]
  print "P\t1"
}
