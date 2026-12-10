/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * fitcheck.c - placeholder created by plan 15-01 Task 2 so the libfuturo_fitcheck target links against the adapter; the full
 * one-frame adapter-versus-direct comparison is the 15-01 Task 3 tracer. This placeholder only reports its usage and exits 2.
 */
#include <stdio.h>

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    fprintf(stderr, "usage: libfuturo_fitcheck --rom PATH [--frames N]\n");
    return 2;
}
