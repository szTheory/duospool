# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# pair-compare.awk - the fixed first-divergence decision table of scripts/diagnose-black (plan 22-03; D-14, TRACE-01, T-22-02).
# in : TWO row files (side a then side b), each a concatenation of that side's LEDGER, INDEX, FRAME and VCHUNK rows plus one DISPLAY row
#      and one CPU row; -v content_diff=0|1 (1 when the two content sha256 values differ).
# out: stdout, PAIR_* observation lines, then exactly one DIVERGENCE row:
#        PAIR_SAME layer=vdc_vce kind=write_ledger count=<n> evidence=none          the normalized ledgers are equal
#        PAIR_DIFF layer=vdc_vce kind=write_ledger_count a=<n> b=<n> evidence=none  the ledgers differ
#        PAIR_SAME layer=video kind=records count=<n> evidence=none                  the DSVR record walks are identical
#        PAIR_DIFF layer=video kind=record frame=<f> line=<l> field=<f> a=<n> b=<n> evidence=none   one per differing field of the first differing record
#        PAIR_DIFF layer=video kind=display_record frame=<f> line=<l> a_active_x=.. a_active_w=.. a_rec_bytes=.. a_colour=.. b_active_x=.. b_active_w=.. b_rec_bytes=.. b_colour=.. evidence=none
#        PAIR_DIVERGENCE layer=<layer> kind=<kind> ... evidence=none                 exactly one, the classifier
#        DIVERGENCE<TAB>layer<TAB>kind<TAB>a_time<TAB>b_time                        internal to the driver, never printed
# The order is fixed (CONTEXT D-14): first display, then the write ledger, then (supporting) video diffs, then a CPU window with no earlier
# divergence, then mapper/content, then a video fallback, then none. The first differing display record is supporting evidence and never the
# classifier while an earlier rule fires (RESEARCH Pitfall 4); it becomes the classifier only when every earlier rule agrees and it is the
# sole remaining difference, so a video-only divergence is never reported as none.
# POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value; stamps stay strings.
BEGIN {
  side = 0
  acount = 0
  bcount = 0
  a_icount = 0
  b_icount = 0
  disp_a = ""
  disp_b = ""
  cpu_a = ""
  cpu_b = ""
  a_ct = ""
  a_cb = ""
  b_ct = ""
  b_cb = ""
  content_diff = content_diff + 0
}
FNR == 1 {
  side++
}
{
  if (side == 1) {
    if ($1 == "LEDGER") {
      s = $2 + 0
      areg[s] = $3
      aval[s] = $4
      atime[s] = $6
      acount++
    } else if ($1 == "INDEX") {
      i = a_icount
      a_rb[i] = $3
      a_frame[i] = $4
      a_line[i] = $5
      a_ax[i] = $6
      a_aw[i] = $7
      a_ak[i] = $8
      a_hsr[i] = $9
      a_hdr[i] = $10
      a_org[i] = $11
      a_col[i] = $12
      a_icount++
    } else if ($1 == "DISPLAY") {
      disp_a = $2
    } else if ($1 == "CPU") {
      cpu_a = $2
      a_ct = $3
      a_cb = $4
    }
  } else {
    if ($1 == "LEDGER") {
      s = $2 + 0
      breg[s] = $3
      bval[s] = $4
      btime[s] = $6
      bsel[s] = $7
      bcount++
    } else if ($1 == "INDEX") {
      i = b_icount
      b_rb[i] = $3
      b_frame[i] = $4
      b_line[i] = $5
      b_ax[i] = $6
      b_aw[i] = $7
      b_ak[i] = $8
      b_hsr[i] = $9
      b_hdr[i] = $10
      b_org[i] = $11
      b_col[i] = $12
      b_icount++
    } else if ($1 == "DISPLAY") {
      disp_b = $2
    } else if ($1 == "CPU") {
      cpu_b = $2
      b_ct = $3
      b_cb = $4
    }
  }
}
END {
  # rule 1: the FIRST_DISPLAY observation of the two --summary outputs (the driver writes one DISPLAY row, whose value is the result)
  disp_diff = (disp_a == "diff" || disp_b == "diff")

  # rule 2: the first differing (reg, value, seq) of the normalized write ledger
  maxn = (acount > bcount) ? acount : bcount
  led_div = 0
  led_seq = -1
  for (s = 0; s < maxn; s++) {
    if (s >= acount || s >= bcount || areg[s] != breg[s] || aval[s] != bval[s]) {
      led_div = 1
      led_seq = s
      break
    }
  }

  # rule 3 (supporting only): the first differing DSVR record of any kind, then of the display records
  maxi = (a_icount > b_icount) ? a_icount : b_icount
  rec_div = 0
  rec_i = -1
  for (i = 0; i < maxi; i++) {
    if (i >= a_icount || i >= b_icount || a_frame[i] != b_frame[i] || a_line[i] != b_line[i] || a_ax[i] != b_ax[i] || a_aw[i] != b_aw[i] || a_ak[i] != b_ak[i] || a_hsr[i] != b_hsr[i] || a_hdr[i] != b_hdr[i]) {
      rec_div = 1
      rec_i = i
      break
    }
  }
  ad = 0
  for (i = 0; i < a_icount; i++) {
    if (a_ak[i] != 65535) {
      a_disp[ad] = i
      ad++
    }
  }
  bd = 0
  for (i = 0; i < b_icount; i++) {
    if (b_ak[i] != 65535) {
      b_disp[bd] = i
      bd++
    }
  }
  maxd = (ad > bd) ? ad : bd
  disp_rec_div = 0
  dsel = -1
  for (d = 0; d < maxd; d++) {
    if (d >= ad || d >= bd) {
      disp_rec_div = 1
      dsel = d
      break
    }
    ai = a_disp[d]
    bi = b_disp[d]
    if (a_ax[ai] != b_ax[bi] || a_aw[ai] != b_aw[bi] || a_rb[ai] != b_rb[bi] || a_col[ai] != b_col[bi]) {
      disp_rec_div = 1
      dsel = d
      break
    }
  }

  cpu_diff = (cpu_a == "diff" || cpu_b == "diff")

  # supporting ledger observation
  if (led_div) {
    printf "PAIR_DIFF layer=vdc_vce kind=write_ledger_count a=%d b=%d evidence=none\n", acount, bcount
  } else {
    printf "PAIR_SAME layer=vdc_vce kind=write_ledger count=%d evidence=none\n", acount
  }

  # supporting video observations
  if (rec_div) {
    if (rec_i < a_icount && rec_i < b_icount) {
      emit_field(rec_i, "frame", a_frame[rec_i], b_frame[rec_i])
      emit_field(rec_i, "line", a_line[rec_i], b_line[rec_i])
      emit_field(rec_i, "active_x", a_ax[rec_i], b_ax[rec_i])
      emit_field(rec_i, "active_w", a_aw[rec_i], b_aw[rec_i])
      emit_field(rec_i, "active_k", a_ak[rec_i], b_ak[rec_i])
      emit_field(rec_i, "hsr", a_hsr[rec_i], b_hsr[rec_i])
      emit_field(rec_i, "hdr", a_hdr[rec_i], b_hdr[rec_i])
    } else {
      printf "PAIR_DIFF layer=video kind=records a=%d b=%d evidence=none\n", a_icount, b_icount
    }
  } else {
    printf "PAIR_SAME layer=video kind=records count=%d evidence=none\n", a_icount
  }
  if (disp_rec_div && dsel < ad && dsel < bd) {
    ai = a_disp[dsel]
    bi = b_disp[dsel]
    printf "PAIR_DIFF layer=video kind=display_record frame=%s line=%s a_active_x=%s a_active_w=%s a_rec_bytes=%s a_colour=%s b_active_x=%s b_active_w=%s b_rec_bytes=%s b_colour=%s evidence=none\n", a_frame[ai], a_line[ai], a_ax[ai], a_aw[ai], a_rb[ai], a_col[ai], b_ax[bi], b_aw[bi], b_rb[bi], b_col[bi]
  }

  # the classifier: exactly one PAIR_DIVERGENCE line, in the fixed order
  if (disp_diff) {
    printf "PAIR_DIVERGENCE layer=video_vdc kind=first_display evidence=none\n"
    printf "DIVERGENCE\tvideo_vdc\tfirst_display\t%s\t%s\n", first_display_origin(1), first_display_origin(2)
  } else if (led_div) {
    if (led_seq < acount && led_seq < bcount) {
      printf "PAIR_DIVERGENCE layer=vdc_vce kind=write_ledger a_seq=%d a_reg=%s a_value=%s a_time=%s b_seq=%d b_reg=%s b_value=%s b_sel=%s b_time=%s evidence=none\n", led_seq, areg[led_seq], aval[led_seq], atime[led_seq], led_seq, breg[led_seq], bval[led_seq], bsel[led_seq], btime[led_seq]
      printf "DIVERGENCE\tvdc_vce\twrite_ledger\t%s\t%s\n", atime[led_seq], btime[led_seq]
    } else if (led_seq >= acount) {
      printf "PAIR_DIVERGENCE layer=vdc_vce kind=write_ledger a_seq=%d a_reg=absent a_value=absent b_seq=%d b_reg=%s b_value=%s b_sel=%s b_time=%s evidence=none\n", led_seq, led_seq, breg[led_seq], bval[led_seq], bsel[led_seq], btime[led_seq]
      printf "DIVERGENCE\tvdc_vce\twrite_ledger\t-\t%s\n", btime[led_seq]
    } else {
      printf "PAIR_DIVERGENCE layer=vdc_vce kind=write_ledger a_seq=%d a_reg=%s a_value=%s a_time=%s b_seq=%d b_reg=absent b_value=absent evidence=none\n", led_seq, areg[led_seq], aval[led_seq], atime[led_seq], led_seq
      printf "DIVERGENCE\tvdc_vce\twrite_ledger\t%s\t-\n", atime[led_seq]
    }
  } else if (cpu_diff) {
    printf "PAIR_DIVERGENCE layer=cpu_irq_timing kind=insn_window evidence=none\n"
    printf "DIVERGENCE\tcpu_irq_timing\tinsn_window\t%s\t%s\n", cpu_time(a_ct), cpu_time(b_cb)
  } else if (content_diff) {
    printf "PAIR_DIVERGENCE layer=mapper_content kind=content_hash evidence=none\n"
    printf "DIVERGENCE\tmapper_content\tcontent_hash\t-\t-\n"
  } else if (rec_div || disp_rec_div) {
    if (rec_div) {
      printf "PAIR_DIVERGENCE layer=video kind=record evidence=none\n"
      printf "DIVERGENCE\tvideo\trecord\t-\t-\n"
    } else {
      printf "PAIR_DIVERGENCE layer=video kind=display_record evidence=none\n"
      printf "DIVERGENCE\tvideo\tdisplay_record\t-\t-\n"
    }
  } else {
    printf "PAIR_DIVERGENCE none evidence=none\n"
    printf "DIVERGENCE\tnone\t-\t-\t-\n"
  }
}
# emit_field(i, name, av, bv): one PAIR_DIFF line for a differing field of the first differing record
function emit_field(i, name, av, bv) {
  if (av != bv) {
    printf "PAIR_DIFF layer=video kind=record frame=%s line=%s field=%s a=%s b=%s evidence=none\n", a_frame[i], a_line[i], name, av, bv
  }
}
# first_display_origin(which): the origin of the first display record of side 1 (a) or 2 (b), or -
function first_display_origin(which,   i) {
  if (which == 1) {
    for (i = 0; i < a_icount; i++) if (a_ak[i] != 65535) return a_org[i]
  } else {
    for (i = 0; i < b_icount; i++) if (b_ak[i] != 65535) return b_org[i]
  }
  return "-"
}
# cpu_time(t): a CPU-row time field, or - when the row carried none
function cpu_time(t) {
  return (t == "") ? "-" : t
}
