; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; Matched guest paths for H7-12(b). The variant changes only the DVSSR port opcode.
; Each possible source address holds a different authored pattern so a copy
; from either address is observable. The runner judges SATB after the guest seal.
        .setcpu "huc6280"

DSV_ID = 34
DSV_CHECKS = 1

        .include "startup.inc"
        .include "verdict.inc"
        .include "check.inc"
        .include "vdc.inc"
        .include "vdma.inc"

        CHECK_TABLE DSV_CHECKS
        LIT 1, $20              ; MAN:H7-4 vertical blank flag (VD, bit 5)

SOURCE_LOW = $0010
SOURCE_HIGH = $1000

        .pushseg
        .segment "RODATA"
source_high_words:
        .repeat 256, i
        .word ($1234 + $00F7 * i) & $FFFF
        .endrepeat
source_low_words:
        .repeat 256, i
        .word ($A5A5 + $00F1 * i) & $FFFF
        .endrepeat
        .popseg

fixture_main:
        lda #$FF
        tam #$01
        csh
        VDC_REG VR_CR, $0000
        VDC_REG VR_DCR, $0000   ; repeat and DS interrupt disabled
        VDC_REG VR_MAWR, SOURCE_LOW
        VDC_SEL VR_VWR
        tia source_low_words, VDC_LO, 512
        VDC_REG VR_MAWR, SOURCE_HIGH
        VDC_SEL VR_VWR
        tia source_high_words, VDC_LO, 512
        VDC_REG 12, $0F02      ; same vertical setup as vdc_satb
        VDC_REG 13, 239
        VDC_REG 14, 4
        VDC_REG 10, $0200
        VDC_REG 11, $001F
        VDC_REG VR_CR, $0008   ; only the VD flag is enabled

        VDC_SEL VR_DVSSR
        .ifdef SATB_WRITE_LOW
        st1 #$10
        .else
        st2 #$10
        .endif

        ; The first bounded wait is a warm-up; acknowledge any VD it observed.
        ; The second wait is the shared guest milestone checked by DSV1.
        VDMA_WAIT_VD
        lda a:VDC_AR
        VDMA_WAIT_VD
        lda a:VDC_AR
        and #$20
        CHECK_LIT 1
        rts
