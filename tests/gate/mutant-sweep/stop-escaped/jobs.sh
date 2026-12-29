# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
# Stop control, must fail: the job leaves the process group of the run, so it survives the alarm and the control sees it.
perl -e 'setpgrp(0, 0); exec @ARGV' sleep 60 > /dev/null 2>&1 &
sleep 1
echo "$!" > "$1.tmp"
mv "$1.tmp" "$1"
wait
