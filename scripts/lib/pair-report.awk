# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# pair-report.awk - the structural report floor of scripts/diagnose-black (plan 22-03; TRACE-02).
# in : the assembled PAIR_* report on stdin (the driver writes every observation into one file and emits it through this stage).
# out: the report unchanged on stdout when the floor holds; on a report below the floor, the single line
#        HARNESS_ERROR the differ emitted no observations
#      on stderr and exit 2, with nothing on stdout.
# The floor is a structural minimum, not a verdict: at least 8 lines beginning PAIR, exactly one PAIR_DIVERGENCE line, and the last non-blank
# line exactly PAIR_COMPLETE evidence=none. A crafted or truncated report therefore turns red instead of reading as a pass.
# POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value.
BEGIN {
  npair = 0
  ndiv = 0
  nline = 0
  last = ""
}
{
  nline++
  line[nline] = $0
  if ($0 ~ /^PAIR/) npair++
  if ($0 ~ /^PAIR_DIVERGENCE /) ndiv++
  if ($0 != "") last = $0
}
END {
  if (npair < 8 || ndiv != 1 || last != "PAIR_COMPLETE evidence=none") {
    print "HARNESS_ERROR the differ emitted no observations" > "/dev/stderr"  # rule-report-floor
    exit 2
  }
  for (i = 1; i <= nline; i++) print line[i]
}
