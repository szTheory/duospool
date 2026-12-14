# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# pcm-compare.awk - the closed first-difference and weak/garbled decision table of scripts/pcm-diff (plan 26-01, grown by 26-02; AUD-01, AUD-02).
# in : four files in order, plus -v first_diff=<none|frame=N mclk=N side=L|R a=N b=N> and -v events_same=yes|no:
#        FILE 1  the side-a DSPA decoder output (its METRIC and WINDOW rows are re-emitted as PCM_METRIC and PCM_WINDOW)
#        FILE 2  the side-b DSPA decoder output (its METRIC rows feed the table; its WINDOW rows are re-emitted as PCM_WINDOW)
#        FILE 3  the side-a DSPE decoder output (its EVENT rows, EFFECTS row and EVENTS count)
#        FILE 4  the side-b DSPE decoder output (its EVENT rows, EFFECTS row and EVENTS count)
# out: stdout, PCM_* observation lines, each ending evidence=none:
#        PCM_METRIC side=.. scale=.. .. evidence=none          one per side-a METRIC row (u32 peak/dc/clip/crossings/diffmag, s16 rms)
#        PCM_WINDOW side=.. index=.. rms=.. evidence=none      both sides' per-window RMS (plan 26-02)
#        PCM_EFFECTS side=.. dda=.. wave_store=.. idx_reset=.. lfo_reset=.. no_target=.. unmodelled=.. evidence=none   both sides (plan 26-02)
#        PCM_EVENTS a=<n> b=<n> same=yes|no evidence=none      the DSPE event counts and their normalized equality
#        PCM_EVENT_DIFF first=.. a_reg=.. .. b_reg=.. .. evidence=none   the first differing normalized event, when they differ (plan 26-02)
#        PCM_FIRST_DIFF frame=.. mclk=.. side=.. a=.. b=.. evidence=none   the first differing DSPA frame (absolute machine time (first+frame)*192)
#        PCM_SAME first_diff=none evidence=none                the two DSPA streams are byte-identical
#        PCM_CLASS <weak|garbled|none> reason=<level|rms|clipping|events|discontinuity|period|dc|none> evidence=none   exactly one, the classifier
# The table is closed and ordered (CONTEXT: weak is lower peak/RMS with an unchanged event stream and no added clipping or discontinuity; garbled
# is clipping, an event anomaly, a discontinuity, a period change or a DC baseline shift). `a` is the failing candidate, `b` the working reference.
# The garbled signals are checked in the fixed order clipping, events, discontinuity, period, dc; the first that fires is the reason. A channel that
# is silent where the reference is audible is total loss on that channel, the maximal level defect: that channel's discontinuity/period/dc
# comparison is skipped so an all-zero stream is never misread as a period or discontinuity change, while the other (audible) channel's checks still
# run. The event stream is checked before the silence fallback; if any channel is silent and no garbled signal fired the class is weak reason=level.
# Only when no garbled signal fires does the weak check run (level, then rms, the same 10% relation), and only when neither does the class become none. The table divides nothing and compares no
# decimals: every relation is an exact integer cross-multiplication. POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a
# 64-bit value; stamps stay strings.
BEGIN {
  file = 0
  eva = 0
  evb = 0
  evan = 0
  evbn = 0
  a_eff_dda = 0
  a_eff_wave_store = 0
  a_eff_idx_reset = 0
  a_eff_lfo_reset = 0
  a_eff_no_target = 0
  a_eff_unmodelled = 0
  b_eff_dda = 0
  b_eff_wave_store = 0
  b_eff_idx_reset = 0
  b_eff_lfo_reset = 0
  b_eff_no_target = 0
  b_eff_unmodelled = 0
}
FNR == 1 {
  file++
}
{
  if (file == 1 || file == 2) {
    if ($1 == "METRIC") {
      s = field("side")
      sc = field("scale")
      if (sc == "u32") {
        if (file == 1) {
          a_peak[s] = field("peak") + 0
          a_dc[s] = field("dc") + 0
          a_clip[s] = field("clip") + 0
          a_cross[s] = field("crossings") + 0
          a_dm[s] = field("diffmag") + 0
        } else {
          b_peak[s] = field("peak") + 0
          b_dc[s] = field("dc") + 0
          b_clip[s] = field("clip") + 0
          b_cross[s] = field("crossings") + 0
          b_dm[s] = field("diffmag") + 0
        }
      } else if (sc == "s16") {
        if (file == 1) a_rms[s] = field("rms") + 0
        else b_rms[s] = field("rms") + 0
      }
      # the report keeps the Plan 01 vocabulary: the side-a metric family is printed, the side-b metrics feed the table
      if (file == 1) print "PCM_" $0 " evidence=none"
    } else if ($1 == "WINDOW") {
      print "PCM_" $0 " evidence=none"
    }
  } else if (file == 3 || file == 4) {
    if ($1 == "EVENT") {
      i = field("i") + 0
      if (file == 3) {
        a_ev[i] = field("reg") " " field("value") " " field("chan") " " field("effect") " " field("widx") " " field("post")
        a_reg[i] = field("reg")
        a_val[i] = field("value")
        a_eff[i] = field("effect")
        evan = i + 1
      } else {
        b_ev[i] = field("reg") " " field("value") " " field("chan") " " field("effect") " " field("widx") " " field("post")
        b_reg[i] = field("reg")
        b_val[i] = field("value")
        b_eff[i] = field("effect")
        evbn = i + 1
      }
    } else if ($1 == "EVENTS") {
      if (file == 3) eva = field("n") + 0
      else evb = field("n") + 0
    } else if ($1 == "EFFECTS") {
      if (file == 3) {
        a_eff_dda = field("dda") + 0
        a_eff_wave_store = field("wave_store") + 0
        a_eff_idx_reset = field("idx_reset") + 0
        a_eff_lfo_reset = field("lfo_reset") + 0
        a_eff_no_target = field("no_target") + 0
        a_eff_unmodelled = field("unmodelled") + 0
      } else {
        b_eff_dda = field("dda") + 0
        b_eff_wave_store = field("wave_store") + 0
        b_eff_idx_reset = field("idx_reset") + 0
        b_eff_lfo_reset = field("lfo_reset") + 0
        b_eff_no_target = field("no_target") + 0
        b_eff_unmodelled = field("unmodelled") + 0
      }
      print "PCM_" $0 " evidence=none"
    }
  }
}
END {
  # the events signal: the normalized event streams differ, or any per-side effect count differs
  ev_diff = (events_same == "no")
  if (a_eff_dda != b_eff_dda || a_eff_wave_store != b_eff_wave_store || a_eff_idx_reset != b_eff_idx_reset || a_eff_lfo_reset != b_eff_lfo_reset || a_eff_no_target != b_eff_no_target || a_eff_unmodelled != b_eff_unmodelled) {
    ev_diff = 1
  }

  printf "PCM_EVENTS a=%.0f b=%.0f same=%s evidence=none\n", eva, evb, events_same

  if (ev_diff) {
    maxe = (evan > evbn) ? evan : evbn
    first = -1
    for (i = 0; i < maxe; i++) {
      if (i >= evan || i >= evbn || a_ev[i] != b_ev[i]) {
        first = i
        break
      }
    }
    if (first >= 0) {
      if (first < evan && first < evbn) {
        printf "PCM_EVENT_DIFF first=%.0f a_reg=%s a_value=%s a_effect=%s b_reg=%s b_value=%s b_effect=%s evidence=none\n", first, a_reg[first], a_val[first], a_eff[first], b_reg[first], b_val[first], b_eff[first]
      } else if (first >= evan) {
        printf "PCM_EVENT_DIFF first=%.0f a_reg=absent a_value=absent a_effect=absent b_reg=%s b_value=%s b_effect=%s evidence=none\n", first, b_reg[first], b_val[first], b_eff[first]
      } else {
        printf "PCM_EVENT_DIFF first=%.0f a_reg=%s a_value=%s a_effect=%s b_reg=absent b_value=absent b_effect=absent evidence=none\n", first, a_reg[first], a_val[first], a_eff[first]
      }
    }
  }

  if (first_diff == "none" || first_diff == "") {
    print "PCM_SAME first_diff=none evidence=none"
  } else {
    print "PCM_FIRST_DIFF " first_diff " evidence=none"
  }

  # total audio loss on a channel: a channel that is silent where the reference is audible is the maximal level defect, so its own comparisons
  # are skipped and it never yields a spurious period or discontinuity reading of an all-zero stream. The guard is per channel, so a dead channel
  # never masks a real waveform defect on the audible channel. An event-stream anomaly still wins: the events signal is checked first, and
  # silent_loss is only consulted once no garbled signal has fired.
  silent_l = (a_peak["L"] + 0 == 0 && b_peak["L"] + 0 > 0)
  silent_r = (a_peak["R"] + 0 == 0 && b_peak["R"] + 0 > 0)
  silent_loss = (silent_l || silent_r)

  # the closed garbled table, in the fixed order; the first signal that fires is the reason
  reason = ""
  if (a_clip["L"] > b_clip["L"] || a_clip["R"] > b_clip["R"]) reason = "clipping"
  if (reason == "" && ev_diff) reason = "events"
  if (reason == "") {
    if ((!silent_l && a_dm["L"] * 100 > b_dm["L"] * 150) || (!silent_r && a_dm["R"] * 100 > b_dm["R"] * 150)) reason = "discontinuity"
    if (reason == "" && ((!silent_l && a_cross["L"] != b_cross["L"]) || (!silent_r && a_cross["R"] != b_cross["R"]))) reason = "period"
    if (reason == "" && !silent_l && a_peak["L"] > 0 && b_peak["L"] > 0 && abs(a_dc["L"] * b_peak["L"] - b_dc["L"] * a_peak["L"]) * 20 > a_peak["L"] * b_peak["L"]) reason = "dc"
    if (reason == "" && !silent_r && a_peak["R"] > 0 && b_peak["R"] > 0 && abs(a_dc["R"] * b_peak["R"] - b_dc["R"] * a_peak["R"]) * 20 > a_peak["R"] * b_peak["R"]) reason = "dc"
  }

  if (reason != "") {
    print "PCM_CLASS garbled reason=" reason " evidence=none"
  } else {
    # no garbled signal: total loss is weak level; otherwise weak when a lower peak (then lower RMS) meets the 10% relation
    weak = ""
    if (silent_loss) weak = "level"
    if (weak == "" && a_peak["L"] > 0 && b_peak["L"] > 0 && a_peak["L"] * 100 <= b_peak["L"] * 90) weak = "level"
    if (weak == "" && a_peak["R"] > 0 && b_peak["R"] > 0 && a_peak["R"] * 100 <= b_peak["R"] * 90) weak = "level"
    if (weak == "") {
      if (a_rms["L"] > 0 && b_rms["L"] > 0 && a_rms["L"] * 100 <= b_rms["L"] * 90) weak = "rms"
      if (weak == "" && a_rms["R"] > 0 && b_rms["R"] > 0 && a_rms["R"] * 100 <= b_rms["R"] * 90) weak = "rms"
    }
    if (weak != "") {
      print "PCM_CLASS weak reason=" weak " evidence=none"
    } else {
      print "PCM_CLASS none reason=none evidence=none"
    }
  }
}
# field(key): the value of key=value on the current record, or ""
function field(key,   i, kv) {
  for (i = 2; i <= NF; i++) {
    split($i, kv, "=")
    if (kv[1] == key) return kv[2]
  }
  return ""
}
# abs(x): the integer magnitude (awk has no built-in abs)
function abs(x) {
  return (x < 0) ? -x : x
}
