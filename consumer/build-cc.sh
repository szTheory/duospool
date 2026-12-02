#!/bin/sh
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# build-cc.sh - build the independent consumer against an INSTALLED DuoSpool package with the C compiler and pkg-config (plan 06-06; D-259, D-260). A copyable example.
# usage: sh build-cc.sh OUTPUT
# The compiler flags come from the installed duospool.pc (pkgconf first, pkg-config second, through PKG_CONFIG_PATH or PKG_CONFIG_LIBDIR of the caller); the only repository-independent inputs are
# main.c next to this script and the installed header and archive. The strict flags stay on: -std=c11 -pedantic -Wall -Wextra -Wconversion -Werror, and no -fwrapv.
# OUTPUT.d receives the dependency file of the compile (-MD -MF), so that the caller can check which files were read. The compiler is  cc  unless CC is set.
# exit  : 0 built | 1 the compile or the link failed | 2 a tool or the package is missing, or a usage error
set -eu
LC_ALL=C; export LC_ALL

case $0 in
  */*) here=${0%/*} ;;
  *) here=. ;;
esac
here=$(cd "$here" && pwd)

[ $# -eq 1 ] && [ -n "$1" ] || { echo "usage: build-cc.sh OUTPUT" >&2; exit 2; }
out=$1

if command -v pkgconf > /dev/null 2>&1; then
  pc=pkgconf
elif command -v pkg-config > /dev/null 2>&1; then
  pc=pkg-config
else
  echo "build-cc: neither pkgconf nor pkg-config is installed" >&2
  exit 2
fi
"$pc" --exists duospool || { echo "build-cc: $pc does not find the package duospool (is PKG_CONFIG_PATH or PKG_CONFIG_LIBDIR set to its pkgconfig directory?)" >&2; exit 2; }
cflags=$("$pc" --cflags duospool)
libs=$("$pc" --libs --static duospool)

# the flag words are split on purpose
# shellcheck disable=SC2086
"${CC:-cc}" -std=c11 -pedantic -Wall -Wextra -Wconversion -Werror -MD -MF "$out.d" $cflags "$here/main.c" -o "$out" $libs
