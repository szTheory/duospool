# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# pcm-compare.awk - the first-difference decision table of scripts/pcm-diff (plan 26-01; AUD-01, AUD-02).
# in : three files in order, plus -v first_diff=<none|frame=N mclk=N side=L|R a=N b=N> and -v events_same=yes|no:
#        FILE 1  the side-a DSPA decoder output (its METRIC rows are re-emitted as PCM_METRIC)
#        FILE 2  the side-a DSPE decoder output (its EVENTS row gives the a count)
#        FILE 3  the side-b DSPE decoder output (its EVENTS row gives the b count)
# out: stdout, PCM_* observation lines, each ending evidence=none:
#        PCM_METRIC side=.. scale=.. .. evidence=none          one per side-a METRIC row (u32 peak/dc/clip/crossings/diffmag, s16 rms)
#        PCM_FIRST_DIFF frame=.. mclk=.. side=.. a=.. b=.. evidence=none   the first differing DSPA frame (absolute machine time (first+frame)*192)
#        PCM_SAME first_diff=none evidence=none                the two DSPA streams are byte-identical
#        PCM_EVENTS a=<n> b=<n> same=yes|no evidence=none      the DSPE event counts and their normalized equality
#        PCM_CLASS none evidence=none                          exactly one class: none when the streams and events agree; unclassified otherwise
# The weak/garbled table is plan 02's; this plan needs only the equal-case classifier so the tracer report is complete and the floor holds for a
# divergence too. POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value; stamps stay strings.
BEGIN {
  file = 0
  eva = 0
  evb = 0
}
FNR == 1 {
  file++
}
{
  if (file == 1) {
    if ($1 == "METRIC") {
      print "PCM_" $0 " evidence=none"
    }
  } else if (file == 2) {
    if ($1 == "EVENTS") {
      for (i = 2; i <= NF; i++) {
        split($i, kv, "=")
        if (kv[1] == "n") eva = kv[2]
      }
    }
  } else if (file == 3) {
    if ($1 == "EVENTS") {
      for (i = 2; i <= NF; i++) {
        split($i, kv, "=")
        if (kv[1] == "n") evb = kv[2]
      }
    }
  }
}
END {
  if (first_diff == "none" || first_diff == "") {
    print "PCM_SAME first_diff=none evidence=none"
  } else {
    print "PCM_FIRST_DIFF " first_diff " evidence=none"
  }
  printf "PCM_EVENTS a=%.0f b=%.0f same=%s evidence=none\n", eva, evb, events_same
  if (first_diff == "none" && events_same == "yes") {
    print "PCM_CLASS none evidence=none"
  } else {
    print "PCM_CLASS unclassified evidence=none"
  }
}
