# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# sweep-classify.awk - the closed first-divergence class of one swept title (plan 27-01; SWEEP-01).
# in : the assembled sweep rows on stdin or ARGV[1], one tab-separated row per line:
#        TITLE     label role size layer kind frames_nonblack nonblack_max
#        NOTSTAGED label
#      (the driver assembles these from the --summary VIDEO_WINDOW metrics and the single PAIR_DIVERGENCE row of
#       scripts/diagnose-black; a control title carries layer=none kind=-)
# out: the SWEEP report on stdout when every row maps to a closed class:
#        SWEEP format=1 evidence=none
#        SWEEP_TITLE title=<label> role=<role> class=<class> frames_nonblack=<n> nonblack_max=<n> evidence=none
#        SWEEP_NOT_STAGED title=<label> evidence=none
#        SWEEP_COMPLETE evidence=none
#      on a row below the floor, the single line
#        HARNESS_ERROR the sweep emitted no observations
#      on an unmapped layer/kind, the single line
#        HARNESS_ERROR the sweep classifier met an unmapped layer/kind
#      on a malformed row, the single line
#        HARNESS_ERROR the sweep classifier met a malformed row
#      each on stderr and exit 2, with nothing on stdout.
# The class is a closed enum mirroring every PAIR_DIVERGENCE the fixed decision order of scripts/lib/pair-compare.awk can emit
# (first_display, write_ledger, insn_window, mapper_content, video_record, display_record, none); an unmapped pair is a harness
# error, never a silent class. Every row is labelled evidence=none and makes no accuracy, compatibility or root-cause claim.
# POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value.
BEGIN {
  FS = "\t"
  ntitle = 0
  nnot = 0
  err = ""
}

# classify LAYER KIND: the one closed class of a first divergence, or the empty string when the pair is unmapped
function classify(layer, kind) {
  if (layer == "video_vdc" && kind == "first_display") return "first_display"
  if (layer == "vdc_vce" && kind == "write_ledger") return "write_ledger"
  if (layer == "cpu_irq_timing" && kind == "insn_window") return "insn_window"
  if (layer == "mapper_content" && kind == "content_hash") return "mapper_content"
  if (layer == "video" && kind == "record") return "video_record"
  if (layer == "video" && kind == "display_record") return "display_record"
  if (layer == "none" && kind == "-") return "none"
  return ""
}

NF == 0 { next }

$1 == "TITLE" {
  if (NF != 8) { err = "the sweep classifier met a malformed row"; exit 2 }
  label = $2
  role = $3
  layer = $5
  kind = $6
  fnb = $7
  nmax = $8
  if (label == "" || (role != "black" && role != "control") || fnb !~ /^[0-9]+$/ || nmax !~ /^[0-9]+$/) {
    err = "the sweep classifier met a malformed row"
    exit 2
  }
  cls = classify(layer, kind)
  if (cls == "") { err = "the sweep classifier met an unmapped layer/kind"; exit 2 }
  ntitle++
  titles[ntitle] = sprintf("SWEEP_TITLE title=%s role=%s class=%s frames_nonblack=%s nonblack_max=%s evidence=none", label, role, cls, fnb, nmax)
  next
}

$1 == "NOTSTAGED" {
  if (NF != 2 || $2 == "") { err = "the sweep classifier met a malformed row"; exit 2 }
  nnot++
  nots[nnot] = sprintf("SWEEP_NOT_STAGED title=%s evidence=none", $2)
  next
}

{
  err = "the sweep classifier met a malformed row"
  exit 2
}

END {
  if (err != "") {
    print "HARNESS_ERROR " err > "/dev/stderr"
    exit 2
  }
  if (ntitle < 1) {
    print "HARNESS_ERROR the sweep emitted no observations" > "/dev/stderr"
    exit 2
  }
  print "SWEEP format=1 evidence=none"
  for (i = 1; i <= ntitle; i++) print titles[i]
  for (i = 1; i <= nnot; i++) print nots[i]
  print "SWEEP_COMPLETE evidence=none"
}
