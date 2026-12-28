# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# reference-diff-lint.awk - the no-percentage, no-match-rate, closed-vocabulary linter
# of the E4 reference differential report (plan 60-01, task 3; DIFF-04, T-60-05).
# It reads the final report text on stdin or ARGV[1] and prints one
#   REFDIFF_<CODE> line=<n>
# line per violation, then exits 1; a clean report exits 0. The orchestrator runs it
# over the assembled report before printing it, so a report that would violate a rule
# is a harness error, never printed.
#
# Rejected on every line: a percent sign (REFDIFF_PERCENTAGE), the literal phrase
# "match rate" case-insensitive (REFDIFF_MATCH_RATE), a token containing '/' except the
# single recorder value token ffv1/pcm_s16le/matroska (REFDIFF_PATH), a REFDIFF_CLASS
# whose class token is outside the closed vocabulary (REFDIFF_CLASS_TOKEN), and a
# withheld claim word pass|fixed|accurate|compatible|boots as a whole word
# case-insensitive (REFDIFF_CLAIM_WORD, the same list aggregate-lint.awk uses).
#
# The 64-hex rule (REFDIFF_HASH) is exempt on a line beginning `REFDIFF_BINARY ` and
# only there: those two binary SHA-256 values are the audit identity, kept under .local/
# and never copied into a public note, so the exemption is explicit and narrow.
#
# POSIX/BWK awk only: no interval expressions. The 64-hex rule tests length(tok) == 64
# and tok ~ /^[0-9A-Fa-f]+$/.
BEGIN {
  FS = " "
  nline = 0
  bad = 0
  split("pass fixed accurate compatible boots", claim_words, " ")
  split("none mapper_512k mapper_768k mapper_above_file console_value frame_length " \
        "audio_rate_synthesis recorded_geometry hires_blind_spot input_mapping " \
        "header_handling unlisted", vocab, " ")
  for (i = 1; i <= 12; i++) closed[vocab[i]] = 1
}

{
  nline++
  line = $0
  low = tolower(line)

  if (index(line, "%") > 0) {
    print "REFDIFF_PERCENTAGE line=" nline
    bad = 1
  }

  if (index(low, "match rate") > 0) {
    print "REFDIFF_MATCH_RATE line=" nline
    bad = 1
  }

  for (i = 1; i <= 5; i++) {
    if (low ~ ("(^|[^a-z])" claim_words[i] "([^a-z]|$)")) {
      print "REFDIFF_CLAIM_WORD line=" nline " word=" claim_words[i]
      bad = 1
    }
  }

  is_binary = (index(line, "REFDIFF_BINARY ") == 1)
  nt = split(line, toks, " ")
  for (i = 1; i <= nt; i++) {
    tok = toks[i]
    # the path rule is defined against this report's grammar: the one recorder value
    # token legitimately carries slashes; no other token does
    if (index(tok, "/") > 0) {
      val = tok
      if (index(tok, "=") > 0) val = substr(tok, index(tok, "=") + 1)
      if (val != "ffv1/pcm_s16le/matroska") {
        print "REFDIFF_PATH line=" nline
        bad = 1
      }
    }
    if (!is_binary) {
      if (length(tok) == 64 && tok ~ /^[0-9A-Fa-f]+$/) {
        print "REFDIFF_HASH line=" nline
        bad = 1
      }
      if (index(tok, "=") > 0) {
        val = substr(tok, index(tok, "=") + 1)
        if (length(val) == 64 && val ~ /^[0-9A-Fa-f]+$/) {
          print "REFDIFF_HASH line=" nline
          bad = 1
        }
      }
    }
    if (line ~ /^REFDIFF_CLASS / && index(tok, "class=") == 1) {
      ctoken = substr(tok, 7)
      if (!(ctoken in closed)) {
        print "REFDIFF_CLASS_TOKEN line=" nline
        bad = 1
      }
    }
  }
}

END {
  if (bad) exit 1
  exit 0
}
