#!/bin/sh
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# run-cli.sh - a second-language check over the INSTALLED headless runner bin/duospool-run (plan 06-06; D-259, D-261). It is a cheap POSIX sh script, not the independent consumer:
# the consumer proper is main.c, a C host of the public header. This script runs the installed runner on one fixture image, checks that every expected artifact file exists and is not empty,
# and prints the outcome from the exit code of the runner and from its manifest. E0 repeatability only: no statement about hardware, game support or the quality of the emulation.
# usage: run-cli.sh PREFIX ROM ID CHECKS OUTDIR [--until N] [--suppress NAME]
#   PREFIX    the install prefix (bin/duospool-run under it)     ROM  the fixture image     ID and CHECKS  the DSV1 request (decimal)     OUTDIR  the artifact directory, which must not exist
#   --until   the absolute machine-time bound in master clocks (default 4000000, the bound of the ds_proto fixture)
#   --suppress NAME  after the run remove one artifact (progress, time, video, psg, pcm or identity) and ask  duospool-run --verify  about the directory: the outcome must be missing_artifact
# stdout: outcome=NAME artifacts=N [missing=FILE] evidence=E0-repeatability-only
# exit  : the ordinal of the outcome (0 pass, 1 guest_failure, 2 timeout, 3 harness_failure, 4 skip, 5 cancelled, 6 missing_artifact), the same numbers as duospool-run
set -eu
LC_ALL=C; export LC_ALL

label="evidence=E0-repeatability-only"

say_harness() {
  echo "outcome=harness_failure artifacts=0 reason=$1 $label"
  exit 3
}

[ $# -ge 5 ] || say_harness usage
prefix=$1
rom=$2
id=$3
checks=$4
outdir=$5
shift 5
until_mclk=4000000
suppress=""
while [ $# -gt 0 ]; do
  case $1 in
    --until) [ $# -ge 2 ] || say_harness usage; until_mclk=$2; shift 2 ;;
    --suppress) [ $# -ge 2 ] || say_harness usage; suppress=$2; shift 2 ;;
    *) say_harness usage ;;
  esac
done
for num in "$id" "$checks" "$until_mclk"; do
  case $num in '' | *[!0-9]*) say_harness usage ;; esac
done
bin=$prefix/bin/duospool-run
[ -x "$bin" ] || say_harness runner_missing
[ -f "$rom" ] || say_harness rom_missing
[ ! -e "$outdir" ] || say_harness out_exists

suppress_file=""
case $suppress in
  '') ;;
  progress) suppress_file=progress.tsv ;;
  time) suppress_file=time.txt ;;
  video) suppress_file=video.dsvr ;;
  psg) suppress_file=psg.dspe ;;
  pcm) suppress_file=pcm.dspa ;;
  identity) suppress_file=identity.record ;;
  *) say_harness usage ;;
esac

# the common request: the profile of the fixtures, the seven default bindings and a DSV1 verdict
if run_out=$("$bin" --rom "$rom" --profile pce-hucard-2btn:1 --mapper plain --byte-order pce --header none \
  --bind io_1000_d6_value=1 --bind io_1000_d7_value=1 --bind lines_per_frame=262 --bind psg_tick_divisor=6 \
  --bind content_byte_order=pce --bind content_copier_header=refuse --bind powerup_policy=zero \
  --until-mclk "$until_mclk" --verdict "dsv1:$id:$checks" --expect progress,time,video,psg,pcm --out "$outdir"); then rc=0; else rc=$?; fi
case $run_out in *"$label") ;; *) say_harness label_missing ;; esac

name_of() {
  case $1 in
    0) echo pass ;;
    1) echo guest_failure ;;
    2) echo timeout ;;
    3) echo harness_failure ;;
    4) echo skip ;;
    5) echo cancelled ;;
    6) echo missing_artifact ;;
    *) echo harness_failure ;;
  esac
}

if [ -n "$suppress_file" ]; then
  [ -f "$outdir/$suppress_file" ] || say_harness suppress_absent
  rm -f "$outdir/$suppress_file"
  if "$bin" --verify "$outdir" > /dev/null 2>&1; then rc=0; else rc=$?; fi
fi

# every expected artifact file exists and is not empty
n=0
missing=""
for f in progress.tsv time.txt video.dsvr psg.dspe pcm.dspa identity.record run.manifest; do
  if [ -s "$outdir/$f" ]; then
    n=$((n + 1))
  else
    missing=$f
  fi
done
name=$(name_of "$rc")
if [ -n "$missing" ]; then
  # an absent or empty artifact is missing_artifact whatever the runner said, except that a harness failure or a cancelled run keeps its higher rank
  case $name in
    harness_failure | cancelled) ;;
    *) name=missing_artifact; rc=6 ;;
  esac
  echo "outcome=$name artifacts=$n missing=$missing $label"
  exit "$rc"
fi
if [ -z "$suppress_file" ]; then
  recorded=$(sed -n 's/^outcome = "\([a-z_]*\)"$/\1/p' "$outdir/run.manifest" | sed -n '1p')
  if [ "$recorded" != "$name" ]; then say_harness manifest_outcome_differs; fi
fi
echo "outcome=$name artifacts=$n $label"
exit "$rc"
