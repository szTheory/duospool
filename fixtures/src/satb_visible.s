; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; Fresh zero-policy scene. The variants differ only in the DVSSR byte
; opcode. Both possible source addresses hold the same authored table.
        .setcpu "huc6280"

DSV_ID = 35
DSV_CHECKS = 1

        .include "startup.inc"
        .include "verdict.inc"
        .include "check.inc"
        .include "vce.inc"
        .include "vdc.inc"
        .include "vdma.inc"
        .include "bg.inc"
        .include "spr.inc"

        CHECK_TABLE DSV_CHECKS
        LIT 1, $20                       ; MAN:H7-4, guest progress through VD

SOURCE_LOW = $0010
SOURCE_HIGH = $1000
MARKER_CODE = $040
; At active line 80, the markers are dots 32..39 and 56..63. The BAT words at and
; beyond $0144 are past the low upload, which ends at $010F.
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
        SPR_ENTRY 144, 104, $100, 2       ; sprite 0: line 80, dot 72, index 289
        .repeat 62
        SPR_ENTRY 960, 960, 0, 0         ; outside the active window
        .endrepeat
        SPR_ENTRY 144, 72, $100, 3        ; sprite 63: line 80, dot 40, index 305
sat_table_end:
        .assert sat_table_end - sat_table = 512, error, "SAT must contain 256 words"
        .popseg

; Keep the exported image distinguishable by color as well as raw index.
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
        SET_COLOR 257, $1C0
        SET_COLOR 289, $1F8
        SET_COLOR 305, $1FF
        VDC_REG VR_DCR, 0                ; repeat and DS interrupt disabled
        VDMA_POKE MARKER_BAT, MARKER_CODE
        VDMA_POKE MARKER_BAT + 3, $1000 | MARKER_CODE
        SPR_UP MARKER_CODE * 16, marker_tile, 32
        SPR_UP SPR_PAT_AT, sprite_cell, 128
        SPR_UP SOURCE_LOW, sat_table, 512
        SPR_UP SOURCE_HIGH, sat_table, 512

        VDC_REG VR_CR, SPR_CR_BBSB | $0008
        .repeat 4
        BG_FRAME
        .endrepeat

        VDC_SEL VR_DVSSR
        .ifdef SATB_WRITE_LOW
        st1 #$10
        .else
        st2 #$10
        .endif

        .repeat 4
        BG_FRAME
        .endrepeat
        lda a:VDC_AR
        and #$20
        CHECK_LIT 1
        rts
