# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# pcm-report.awk - the structural report floor of scripts/pcm-diff (plan 26-01, tightened by 26-02; AUD-02, T-26-04).
# in : the assembled PCM_* report on stdin (the driver writes every observation into one file and emits it through this stage).
# out: the report unchanged on stdout when the floor holds; on a report below the floor, the single line
#        HARNESS_ERROR the differ emitted no observations
#      on stderr and exit 2, with nothing on stdout.
# The floor is a structural minimum, not a verdict: at least one PCM line, exactly one PCM_CLASS line, one first-diff row (PCM_FIRST_DIFF or
# PCM_SAME first_diff=), a PCM_METRIC side=L, a PCM_METRIC side=R, a PCM_METRIC scale=s16, a PCM_EVENTS row, a PCM_EFFECTS row, a WINDOW side=
# row (plan 26-02 adds the last two families), and the last non-blank line exactly PCM_COMPLETE evidence=none. A crafted or truncated report
# therefore turns red instead of reading as a pass.
# POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value.
BEGIN {
  npcm = 0
  nclass = 0
  nfirst = 0
  nl = 0
  nL = 0
  nR = 0
  ns16 = 0
  nev = 0
  neff = 0
  nwin = 0
  last = ""
}
{
  nl++
  line[nl] = $0
  if ($0 ~ /^PCM/) npcm++
  if ($0 ~ /^PCM_CLASS /) nclass++
  if ($0 ~ /^PCM_FIRST_DIFF / || $0 ~ /^PCM_SAME first_diff=/) nfirst++
  if ($0 ~ /^PCM_METRIC side=L /) nL++
  if ($0 ~ /^PCM_METRIC side=R /) nR++
  if ($0 ~ /^PCM_METRIC / && $0 ~ /scale=s16/) ns16++
  if ($0 ~ /^PCM_EVENTS /) nev++
  if ($0 ~ /^PCM_EFFECTS /) neff++
  if ($0 ~ /WINDOW side=/) nwin++
  if ($0 != "") last = $0
}
END {
  if (npcm < 1 || nclass != 1 || nfirst < 1 || nL < 1 || nR < 1 || ns16 < 1 || nev < 1 || neff < 1 || nwin < 1 || last != "PCM_COMPLETE evidence=none") {
    print "HARNESS_ERROR the differ emitted no observations" > "/dev/stderr"  # rule-report-floor
    exit 2
  }
  for (i = 1; i <= nl; i++) print line[i]
}
