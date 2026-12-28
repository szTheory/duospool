# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# baseline-ladder.awk - the pure classifier of the Phase 56 baseline ladder (plan 56-01; BASE-01, BASE-02).
# in : the one record of scripts/baseline-observe on stdin or ARGV[1], one fact per line, every line a
#        TOKEN key=value ... evidence=none
#      line. The token is one of
#        BASELINE  the one header row; the keys below are required and must be well shaped
#        BIND      name=<binding> value=<value>; the seven bindings, exactly once each
#        OBS       name=<observation> value=<value>; the six observations, exactly once each
#        DESC      name=<descriptor> ...; informational, never judged, only name is required
#        DIGEST    name=<artifact> sha256=<hex|none>; video, pcm, psg, trace or state, at most once each
#      The BASELINE keys are format, ladder_version, source_rev (40 lowercase hex), epoch (a uint, or none for a
#      refused or error run), profile (ID:REV with exactly one colon), console (tg16 or pce), build_id (a token, or
#      none for a refused or error run), script_sha256 (64 lowercase hex or none), bound_mclk (a uint), stop, outcome
#      and reason (non-empty for a refused or error run).
# out: on stdout when every line is well shaped, every required row is present exactly once and the observation values
#      are in their closed sets:
#        LADDER format=1 ladder_version=1 evidence=none
#        LADDER_OBS name=<observation> value=<value> evidence=none       the six, in the declared order
#                                                                        admitted vdc_programmed first_scene responds
#                                                                        audio_enabled bounded_deterministic
#        LADDER_HEADLINE value=<headline> evidence=none
#        LADDER_COMPLETE evidence=none
#      on a missing row, a duplicate, an unknown name, a non-uint number, a malformed or unknown token, or an
#      observation outside its closed set, the single line
#        HARNESS_ERROR <reason>
#      on stderr and exit 2, with nothing on stdout; with no BASELINE row the reason is
#        the ladder emitted no observations
# The outcome layer is the closed and exclusive enum bounded | refused | error. The six observations are independent
# booleans whose closed values are 0, 1 and, for responds only, unknown. The headline is the first gap in the declared
# order
#   refused | error | bounded_deterministic | admitted | vdc_programmed | first_scene | responds | audio_enabled
# and is never a rank, a percentage or a count. Every report prints every observation. An unmapped or malformed line is
# a harness error, never a silent default.
#
# The declared defaults live here so a later change is a recorded baseline change: active width 256, a 30-frame window,
# 8 non-black dots, 2 colours, and a 0.25 s PCM bucket with 20 changes or a peak-to-peak of 64.
#
# POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value, and no clock, filesystem
# or environment access.
BEGIN {
  FS = " "
  nbase = 0
  split("io_1000_d6_value io_1000_d7_value lines_per_frame psg_tick_divisor powerup_policy content_byte_order content_copier_header", bind_names, " ")
  for (i = 1; i <= 7; i++) bind_seen[bind_names[i]] = 0
  split("admitted vdc_programmed first_scene responds audio_enabled bounded_deterministic", obs_names, " ")
  for (i = 1; i <= 6; i++) obs_seen[obs_names[i]] = 0
  split("video pcm psg trace state", dig_names, " ")
  for (i = 1; i <= 5; i++) dig_seen[dig_names[i]] = 0
}

# kvfill NF: split the record's key=value tokens into kv, one '=' per token split at its first occurrence; 0 when a
# token has no '=' or an empty key, or repeats a key on the same line
function kvfill(nf,  i, p, k) {
  split("", kv)
  for (i = 2; i <= nf; i++) {
    p = index($i, "=")
    if (p < 2) return 0
    k = substr($i, 1, p - 1)
    if (k in kv) return 0
    kv[k] = substr($i, p + 1)
  }
  return 1
}

function fail(msg) { print "HARNESS_ERROR " msg > "/dev/stderr"; exit 2 }
function is_uint(s) { return s ~ /^[0-9]+$/ }
function is_hex40(s) { return length(s) == 40 && s ~ /^[0-9a-f]+$/ }
function is_hex64(s) { return length(s) == 64 && s ~ /^[0-9a-f]+$/ }
function is_token(s) { return s != "" && s !~ /[^A-Za-z0-9._:-]/ }

NF == 0 { next }

$1 == "BASELINE" {
  if (nbase > 0) { fail("the ladder met a duplicate BASELINE row") }
  if (!kvfill(NF)) { fail("the ladder met a malformed BASELINE row") }
  for (k in kv) bkv[k] = kv[k]
  nbase = 1
  next
}

$1 == "BIND" {
  if (!kvfill(NF) || !("name" in kv) || !("value" in kv) || kv["value"] == "") { fail("the ladder met a malformed BIND row") }
  n = kv["name"]
  if (!(n in bind_seen)) { fail("the ladder met an unknown BIND name") }
  if (bind_seen[n]) { fail("the ladder met a duplicate BIND row") }
  bind_seen[n] = 1
  bind_val[n] = kv["value"]
  next
}

$1 == "OBS" {
  if (!kvfill(NF) || !("name" in kv) || !("value" in kv)) { fail("the ladder met a malformed OBS row") }
  n = kv["name"]
  if (!(n in obs_seen)) { fail("the ladder met an unknown OBS name") }
  if (obs_seen[n]) { fail("the ladder met a duplicate OBS row") }
  v = kv["value"]
  if (n == "responds") {
    if (v != "0" && v != "1" && v != "unknown") { fail("the ladder met an unknown responds value") }
    if (v == "1" && kv["prefix_equal"] == "0") { fail("the ladder met a response that is not prefix-equal") }
  } else if (v != "0" && v != "1") {
    fail("the ladder met an observation value outside 0|1")
  }
  obs_seen[n] = 1
  obs_val[n] = v
  next
}

$1 == "DESC" {
  if (!kvfill(NF) || !("name" in kv) || kv["name"] == "") { fail("the ladder met a malformed DESC row") }
  next
}

$1 == "DIGEST" {
  if (!kvfill(NF) || !("name" in kv) || !("sha256" in kv)) { fail("the ladder met a malformed DIGEST row") }
  n = kv["name"]
  if (!(n in dig_seen)) { fail("the ladder met an unknown DIGEST name") }
  if (dig_seen[n]) { fail("the ladder met a duplicate DIGEST row") }
  if (kv["sha256"] != "none" && !is_hex64(kv["sha256"])) { fail("the ladder met a malformed DIGEST sha256") }
  dig_seen[n] = 1
  next
}

{
  fail("the ladder met an unmapped line")
}

END {
  if (nbase < 1) {
    print "HARNESS_ERROR the ladder emitted no observations" > "/dev/stderr"
    exit 2
  }
  if (bkv["format"] != "1") { fail("the ladder met an unsupported record format") }
  if (bkv["ladder_version"] != "1") { fail("the ladder met an unsupported ladder version") }
  oc = bkv["outcome"]
  if (oc != "bounded" && oc != "refused" && oc != "error") { fail("the ladder met an unknown outcome") }
  if (!is_hex40(bkv["source_rev"])) { fail("the ladder met a malformed source_rev") }
  if (bkv["reason"] == "") { fail("the ladder met a missing reason") }
  if (bkv["epoch"] == "none") {
    if (oc == "bounded") { fail("the ladder met a bounded record without an epoch") }
  } else if (!is_uint(bkv["epoch"])) {
    fail("the ladder met a malformed epoch")
  }
  np = split(bkv["profile"], pp, ":")
  if (np != 2 || pp[1] == "" || pp[2] == "") { fail("the ladder met a malformed profile") }
  if (bkv["console"] != "tg16" && bkv["console"] != "pce") { fail("the ladder met an unknown console") }
  if (bkv["build_id"] == "none") {
    if (oc == "bounded") { fail("the ladder met a bounded record without a build_id") }
  } else if (!is_token(bkv["build_id"])) {
    fail("the ladder met a malformed build_id")
  }
  if (bkv["script_sha256"] != "none" && !is_hex64(bkv["script_sha256"])) { fail("the ladder met a malformed script_sha256") }
  if (!is_uint(bkv["bound_mclk"])) { fail("the ladder met a malformed bound_mclk") }
  if (bkv["stop"] == "") { fail("the ladder met a missing stop") }
  for (i = 1; i <= 7; i++) {
    if (!bind_seen[bind_names[i]]) { fail("the ladder met a missing BIND row") }
  }
  for (i = 1; i <= 6; i++) {
    if (!obs_seen[obs_names[i]]) { fail("the ladder met a missing OBS row") }
  }

  # the headline is the first gap in the declared order; stop=until is not completion, so a bounded record that did not
  # stop at the bound is error(verdict)
  headline = "none"
  if (oc == "refused") {
    headline = "refused(" bkv["reason"] ")"
  } else if (oc == "error") {
    headline = "error(" bkv["reason"] ")"
  } else if (bkv["stop"] != "until") {
    headline = "error(verdict)"
  } else {
    split("bounded_deterministic admitted vdc_programmed first_scene responds audio_enabled", horder, " ")
    for (i = 1; i <= 6; i++) {
      if (obs_val[horder[i]] != "1") { headline = horder[i]; break }
    }
  }

  print "LADDER format=1 ladder_version=1 evidence=none"
  for (i = 1; i <= 6; i++) printf "LADDER_OBS name=%s value=%s evidence=none\n", obs_names[i], obs_val[obs_names[i]]
  printf "LADDER_HEADLINE value=%s evidence=none\n", headline
  print "LADDER_COMPLETE evidence=none"
}
