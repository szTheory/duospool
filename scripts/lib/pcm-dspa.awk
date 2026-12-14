# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# pcm-dspa.awk - the DSPA v1 reader of scripts/pcm-diff (plan 26-01; AUD-01, AUD-02, T-26-01).
# in : `od -An -v -tu1 DIR/pcm.dspa` on stdin (the 33-byte on-disk header then 8-byte u32 L/R frames).
# out: stdout, one record per line:
#        HDR sample_mclk=<n> first=<n> frames=<n>
#        METRIC side=L scale=u32 peak=<n> dc=<n> clip=<n> crossings=<n> diffmag=<n>
#        METRIC side=R scale=u32 peak=<n> dc=<n> clip=<n> crossings=<n> diffmag=<n>
#        METRIC side=L scale=s16 rms=<n>
#        METRIC side=R scale=s16 rms=<n>
#        WINDOW side=L index=<n> rms=<n>   one per 1-second window and one for the final partial window (plan 26-02)
#        WINDOW side=R index=<n> rms=<n>
#        END frames=<n>
#        BAD dspa_header | BAD dspa_framing   a refusal; the driver prints PCM_REFUSED and exits 2
# The on-disk header is NOT the in-memory sink header: "duospool-pcm" (0-11), NUL (12), u32 version 1 (13), u32 sample_mclk (17), u16 2 (21-22),
# u8 1 (23), u8 0 (24), u64 first frame (25-32). A frame is u32 L then u32 R, little-endian, unsigned. The stream is read in one pass: the header is
# validated before any frame arithmetic, and a trailing partial frame is a framing refusal, never read past EOF. POSIX/BWK awk only: no hex literals,
# no interval expressions, no printf %d on a 64-bit value; the u64 first frame stays exact below 2^53 and is printed with %.0f.
BEGIN {
  n = 0
  phase = 0
  nf = 0
  bad = 0
  clip_level = 6094848
  # one second of the adapter's declared sample_rate (hosts/libretro/libretro.c:509), rounded from the 192-mclk grid
  window_samples = 111862
}
{
  for (i = 1; i <= NF; i++) {
    b[n] = $i + 0
    n++
    if (phase == 0 && n == 33) {
      hdr = ""
      for (j = 0; j < 12; j++) hdr = hdr sprintf("%c", b[j])
      if (hdr != "duospool-pcm" || b[12] != 0 || le32(13) != 1 || b[21] + 256 * b[22] != 2 || b[23] != 1 || b[24] != 0) {
        printf "BAD dspa_header\n"  # rule-dspa-header
        bad = 1
        exit 2
      }
      sample_mclk = le32(17)
      first = le64(25)
      phase = 1
      n = 0
    } else if (phase == 1 && n == 8) {
      nf++
      L[nf] = le32(0)
      R[nf] = le32(4)
      n = 0
    }
  }
}
END {
  if (bad) exit 2
  if (phase == 0) {
    printf "BAD dspa_header\n"  # rule-dspa-header-short
    exit 2
  }
  if (n != 0) {
    printf "BAD dspa_framing\n"  # rule-dspa-framing
    exit 2
  }
  printf "HDR sample_mclk=%.0f first=%.0f frames=%.0f\n", sample_mclk, first, nf
  metric("L", L)
  metric("R", R)
  printf "METRIC side=L scale=s16 rms=%.0f\n", rms_of(L)
  printf "METRIC side=R scale=s16 rms=%.0f\n", rms_of(R)
  windows("L", L)
  windows("R", R)
  printf "END frames=%.0f\n", nf
}
# le32(o): the little-endian u32 at byte offset o of the current buffer
function le32(o) {
  return b[o] + 256 * b[o + 1] + 65536 * b[o + 2] + 16777216 * b[o + 3]
}
# le64(o): the little-endian u64 at byte offset o, exact below 2^53 (machine time stays a string)
function le64(o) {
  return b[o] + 256 * b[o + 1] + 65536 * b[o + 2] + 16777216 * b[o + 3] + 4294967296 * b[o + 4] + 1099511627776 * b[o + 5] + 281474976710656 * b[o + 6] + 72057594037927936 * b[o + 7]
}
# metric(side, x): the u32 metrics of one side; peak is the maximum sample, dc the integer mean sum/N, clip the count at full scale,
# crossings the rising crossings by the 2x >= min+max predicate of tests/conformance/audiokinds.c, diffmag the sum of |x[i]-x[i-1]|
function metric(side, x,   i, d, sum, peak, clip, lo, hi, cr, dm, dc) {
  sum = 0
  peak = 0
  clip = 0
  dm = 0
  lo = 0
  hi = 0
  for (i = 1; i <= nf; i++) {
    if (i == 1 || x[i] < lo) lo = x[i]
    if (i == 1 || x[i] > hi) hi = x[i]
    sum += x[i]
    if (x[i] > peak) peak = x[i]
    if (x[i] == clip_level) clip++
    if (i > 1) {
      d = x[i] - x[i - 1]
      if (d < 0) d = -d
      dm += d
    }
  }
  cr = 0
  for (i = 2; i <= nf; i++) {
    if (2 * x[i] >= lo + hi && 2 * x[i - 1] < lo + hi) cr++
  }
  dc = (nf > 0) ? int(sum / nf) : 0
  printf "METRIC side=%s scale=u32 peak=%.0f dc=%.0f clip=%.0f crossings=%.0f diffmag=%.0f\n", side, peak, dc, clip, cr, dm
}
# rms_of(x): sqrt(sum(x_s16 * x_s16) / N) with x_s16 = (x * 32767) / 6094848; awk doubles lose precision on u32 squares, so print %.0f
function rms_of(x,   i, v, s) {
  s = 0
  for (i = 1; i <= nf; i++) {
    v = (x[i] * 32767) / clip_level
    s += v * v
  }
  if (nf == 0) return 0
  return sqrt(s / nf)
}
# windows(side, x): one WINDOW row per 1-second window and one for the final partial window, each on the s16-mapped domain; a non-empty
# stream always yields at least one row (the last partial window), so the report always carries the WINDOW family for a real capture
function windows(side, x,   start, i, cnt, s, v, w) {
  if (nf == 0) return
  w = 0
  start = 1
  while (start <= nf) {
    cnt = 0
    s = 0
    for (i = start; i <= nf && i < start + window_samples; i++) {
      v = (x[i] * 32767) / clip_level
      s += v * v
      cnt++
    }
    printf "WINDOW side=%s index=%.0f rms=%.0f\n", side, w, (cnt > 0) ? sqrt(s / cnt) : 0
    w++
    start += window_samples
  }
}
