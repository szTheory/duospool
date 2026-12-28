# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# aggregate-lint.awk - the pure privacy linter of the counts-only public aggregate (plan 59-01, completed by
# plan 59-02; OWN-03; PITFALLS P9). It reads the aggregate on stdin or ARGV[1] and prints one
#   AGGREGATE_<CODE> line=<n> ...
# line per violation, then exits 1; a clean aggregate exits 0. The writer runs it before publish.
#
# Rejected: a line containing '/' (AGGREGATE_PATH), a token matching t[0-9]+ (AGGREGATE_TITLE_ID),
# a token of length 64 that is all hex (AGGREGATE_HASH), a header with min_group below the writer's
# floor of 2 (AGGREGATE_SHAPE), a GROUP row with titles < the header's min_group (AGGREGATE_SINGLETON),
# a withheld claim word pass|fixed|accurate|compatible|boots as a whole word case-insensitive
# (AGGREGATE_CLAIM_WORD), and any line outside the fixed grammar (AGGREGATE_SHAPE).
#
# The fixed grammar (plan 59-02) is the header, then outcome groups, observation groups with a value,
# the silent_without_input and other_console flag groups, then the completion line. A group row is
#   GROUP kind=<kind> name=<name> [value=<v>] titles=<n> evidence=none
# and the kind/name/value combinations below are the only ones accepted.
#
# POSIX/BWK awk only: no interval expressions. The 64-hex rule tests length(tok) == 64 and
# tok ~ /^[0-9A-Fa-f]+$/.
BEGIN {
  FS = " "
  nline = 0
  bad = 0
  header_seen = 0
  complete_seen = 0
  min_group = 0
  split("pass fixed accurate compatible boots", claim_words, " ")
}

# group_titles(line, n): the titles= value in LINE; returns n, or -1 when it is absent
function group_titles(line,   t) {
  if (line !~ /(^| )titles=[0-9]+( |$)/) return -1
  t = line
  sub(/^.* titles=/, "", t)
  sub(/ .*$/, "", t)
  return t + 0
}

# check_group(line, nline,   t): a group below min_group is a singleton leak (WR-06)
function check_group(line,   t) {
  t = group_titles(line)
  if (t >= 0 && t < min_group) { print "AGGREGATE_SINGLETON line=" nline; bad = 1 }
}

{
  nline++
  line = $0

  if (index(line, "/") > 0) {
    print "AGGREGATE_PATH line=" nline
    bad = 1
  }

  low = tolower(line)
  for (i = 1; i <= 5; i++) {
    if (low ~ ("(^|[^a-z])" claim_words[i] "([^a-z]|$)")) {
      print "AGGREGATE_CLAIM_WORD line=" nline " word=" claim_words[i]
      bad = 1
    }
  }

  nt = split(line, toks, " ")
  for (i = 1; i <= nt; i++) {
    tok = toks[i]
    if (tok ~ /(^|[^A-Za-z0-9_])t[0-9]+([^A-Za-z0-9_]|$)/) {
      print "AGGREGATE_TITLE_ID line=" nline
      bad = 1
    }
    if (length(tok) == 64 && tok ~ /^[0-9A-Fa-f]+$/) {
      print "AGGREGATE_HASH line=" nline
      bad = 1
    }
    if (index(tok, "=") > 0) {
      val = substr(tok, index(tok, "=") + 1)
      if (length(val) == 64 && val ~ /^[0-9A-Fa-f]+$/) {
        print "AGGREGATE_HASH line=" nline
        bad = 1
      }
    }
  }

  if (nline == 1) {
    if (line ~ /^LIBRARY_AGGREGATE format=1 min_group=[0-9]+ ladder_version=1 evidence=none$/) {
      header_seen = 1
      m = line
      sub(/^.* min_group=/, "", m)
      sub(/ .*$/, "", m)
      min_group = m + 0
      # the writer's floor is 2: a min_group below it would let the backstop publish a singleton (WR-05)
      if (min_group < 2) {
        print "AGGREGATE_SHAPE line=" nline
        bad = 1
      }
    } else {
      print "AGGREGATE_SHAPE line=" nline
      bad = 1
    }
    next
  }

  if (line ~ /^GROUP kind=outcome name=(refused|error|bounded_deterministic|admitted|vdc_programmed|first_scene|responds|audio_enabled|none) titles=[0-9]+ evidence=none$/) {
    check_group(line)
    next
  }

  if (line ~ /^GROUP kind=observation name=(admitted|vdc_programmed|first_scene|responds|audio_enabled|bounded_deterministic) value=(0|1|unknown) titles=[0-9]+ evidence=none$/) {
    check_group(line)
    next
  }

  if (line ~ /^GROUP kind=flag name=silent_without_input value=(0|1) titles=[0-9]+ evidence=none$/) {
    check_group(line)
    next
  }

  if (line ~ /^GROUP kind=flag name=other_console value=(advances|same) titles=[0-9]+ evidence=none$/) {
    check_group(line)
    next
  }

  if (line ~ /^LIBRARY_AGGREGATE_COMPLETE groups=[0-9]+ titles=[0-9]+ suppressed=[0-9]+ evidence=none$/) {
    if (complete_seen) {
      print "AGGREGATE_SHAPE line=" nline
      bad = 1
    }
    complete_seen = 1
    next
  }

  print "AGGREGATE_SHAPE line=" nline
  bad = 1
}

END {
  if (!header_seen) {
    print "AGGREGATE_SHAPE line=0"
    bad = 1
  }
  if (!complete_seen) {
    print "AGGREGATE_SHAPE line=" (nline + 1)
    bad = 1
  }
  if (bad) exit 1
  exit 0
}
