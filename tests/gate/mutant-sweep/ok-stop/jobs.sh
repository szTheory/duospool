# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
# Stop control: a job of the run, started by a shell that waits for it. The alarm of the gate stage must stop both.
sleep 60 &
echo "$!" > "$1.tmp"
mv "$1.tmp" "$1"
wait
