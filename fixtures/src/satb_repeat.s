; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; Fresh zero-policy scene. The base image and repeat-off variant differ only
; in the DCR bit-4 immediate written after the initial SATB copy.
        .setcpu "huc6280"

DSV_ID = 36
DSV_CHECKS = 2

        .ifndef SATB_REPEAT
SATB_REPEAT = $10
        .endif

        .include "startup.inc"
        .include "verdict.inc"
        .include "check.inc"
        .include "vce.inc"
        .include "vdc.inc"
        .include "vdma.inc"
        .include "bg.inc"
        .include "spr.inc"

        CHECK_TABLE DSV_CHECKS
        LIT 1, $03                       ; authored source byte before the rewrite
        LIT 2, $04                       ; authored source byte after the rewrite

MARKER_CODE = $040
MARKER_BAT = 10 * 32 + 4

        .pushseg
        .segment "RODATA"
marker_tile:
        .repeat 16
        .word $FFFF                      ; solid background pixel 15
        .endrepeat
sprite_cell:
        SPR_CELL 1                       ; SG0 set, SG1..SG3 clear
sat_table:
        SPR_ENTRY 144, 104, $100, 2      ; sprite 0: line 80, dot 72, index 289
        .repeat 62
        SPR_ENTRY 960, 960, 0, 0         ; outside the active window
        .endrepeat
        SPR_ENTRY 144, 72, $100, 3       ; sprite 63: line 80, dot 40, index 305
sat_table_end:
        .assert sat_table_end - sat_table = 512, error, "SAT must contain 256 words"
        .popseg

        .macro SET_COLOR idx, color
        VCE_CTA idx
        VCE_LO <color
        VCE_HI >color
        .endmacro

fixture_main:
        lda #$FF
        tam #$01
        csh
        BG_REGS_256
        stz a:VCE_CR                    ; dot divider 4
        SET_COLOR 15, $038
        SET_COLOR 31, $007
        SET_COLOR 289, $1F8
        SET_COLOR 305, $1FF
        SET_COLOR 321, $038
        VDC_REG VR_DCR, 0               ; repeat and DS interrupt disabled
        VDMA_POKE MARKER_BAT, MARKER_CODE
        VDMA_POKE MARKER_BAT + 3, $1000 | MARKER_CODE
        SPR_UP MARKER_CODE * 16, marker_tile, 32
        SPR_UP SPR_PAT_AT, sprite_cell, 128
        SPR_UP SPR_SATB_SRC, sat_table, 512

        VDC_REG VR_CR, SPR_CR_BBSB | $0008
        SPR_SATB_GO                    ; the only DVSSR high-byte trigger
        .repeat 4
        BG_FRAME
        .endrepeat

        VDMA_PEEK $10FF                ; the source attribute is still palette 3
        CHECK_LIT 1
        VDC_REG VR_DCR, SATB_REPEAT    ; the sole variant immediate: $10 or $00
        VDMA_POKE $10FF, $0004         ; change only sprite 63's palette nibble
        VDMA_PEEK $10FF
        CHECK_LIT 2

        .repeat 4
        BG_FRAME
        .endrepeat
        jmp dsv_finish
