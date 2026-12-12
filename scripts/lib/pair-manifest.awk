# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# pair-manifest.awk - the manifest reader of scripts/diagnose-black (plan 22-01; D-14, TRACE-01, T-22-03).
# in : ONE run.manifest on the command line (the fixed machine-written text, at most 65536 bytes).
# out: stdout, one record per line, TAB separated:
#        MAN<TAB>table<TAB>key<TAB>value   a [table] header and one of its key = value rows, with one pair of surrounding double quotes stripped from the value
#        BAD<TAB>reason<TAB>detail         a refusal: the file is over 65536 bytes or holds a non-printable byte; the driver prints PAIR_REFUSED and exits 2
#        END<TAB>n                         the closing sentinel, n the number of MAN rows: a dead or emptied stage prints none
# The manifest is read as key/value text only: this stage never opens a path named inside it (T-22-03). POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value; sizes stay strings.
BEGIN {
  table = ""
  nman = 0
  bytes = 0
  bad = 0
}
{
  line = $0
  bytes += length(line) + 1
  if (line ~ /[^\t -~]/) {
    printf "BAD\tnon_printable\ta byte outside space to tilde and TAB\n"  # rule-manifest-non-printable
    bad = 1
    exit 2
  }
  if (line ~ /^\[[^]]*\]$/) {
    table = substr(line, 2, length(line) - 2)
    next
  }
  p = index(line, " = ")
  if (p > 0) {
    key = substr(line, 1, p - 1)
    val = substr(line, p + 3)
    if (length(val) >= 2 && substr(val, 1, 1) == "\"" && substr(val, length(val), 1) == "\"") {
      val = substr(val, 2, length(val) - 2)
    }
    printf "MAN\t%s\t%s\t%s\n", table, key, val
    nman++
  }
}
END {
  if (bad) exit 2
  if (bytes > 65536) {
    printf "BAD\ttoo_large\t%d bytes: the limit is 65536\n", bytes  # rule-manifest-too-large
    exit 2
  }
  printf "END\t%d\n", nman
}
