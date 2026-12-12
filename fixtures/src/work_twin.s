; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; work_twin.s - the working half of the v1.7 twin pair (plan 21-03; D-11, D-12, D-13, D-15, REPRO-03, REPRO-04). It is assembled by ca65 in the gate and never committed as a binary.
; It writes HSR $0202 (HDS = 2) and HDR $031F (HDW = 31), so the active window is active_x = (2 + 1) * 8 = 24 dots from the line origin and active_w = (31 + 1) * 8 = 256 dots wide; and it
; writes VCE palette entry $100 (256) = $1FF by the procedure of H6-5. CR stays 0 (BB = SB = 0), so the frame is a burst frame and every active dot is the blank index 256 (D-157), with the
; colour of entry $100 = 511. The frame is the 263-line binding of D-11.
; The first display line of a frame is line 2: VDS = 0 gives VDS + 2 = 2 lines before the display and VDW = 0 gives one display line; VCR = 0 is skipped and VSW = 1 line follows, so the
; display lines recur every four lines (LED-VID-0005). The guest writes land only after startup.inc's 256-iteration reset loop (tens of thousands of master clocks), so the headless frame 0
; line 2 record is the 8-wide power-on default for both twins (D-15); the writes first appear on a later frame 0 display line, and the frame 1 line 2 record carries them.
; Sequence: map the hardware page, write HSR and HDR, write entry $100 = $1FF (H6-5), hold two frames (HOLD 19, 84), re-select entry $100, read the low byte and bit 8 back (MAN H6-5), then rts.
; Nothing here is read from a DuoSpool run. No HuC, PCEAS, emulator or cc65 library code.
        .setcpu "huc6280"

DSV_ID = 32
DSV_CHECKS = 2

        .include "startup.inc"
        .include "verdict.inc"
        .include "check.inc"
        .include "vce.inc"
        .include "vdc.inc"

        CHECK_TABLE DSV_CHECKS
        LIT 1, $FF                      ; MAN:H6-5 entry $100 low byte = $1FF & $FF = $FF
        LIT 2, $01                      ; MAN:H6-5 entry $100 bit 8 = 1 ($1FF >= 256)

; HOLD n, m: the counted delay of fixtures/src/vce_dot.s (0BSD, project-owned): 1,542 * n + 6 * m + 2 CPU cycles. Clobbers X and Y.
        .macro HOLD n, m
        .local outer, inner, rem
        ldy #(n)
outer:  ldx #0
inner:  dex
        bne inner
        dey
        bne outer
        ldx #(m)
rem:    dex
        bne rem
        .endmacro

; FRAME: one frame of delay, HOLD 19, 84 (29,804 cycles; about one 263-line frame at the power-up low speed)
        .macro FRAME
        HOLD 19, 84
        .endmacro

fixture_main:
        lda #$FF
        tam #$01                        ; MPR0 = $FF: logical $0000-$1FFF is the hardware page
        VDC_REG 10, $0202               ; HSR: HSW = 2, HDS = 2
        VDC_REG 11, $031F               ; HDR: HDW = 31, HDE = 3
        VCE_CTA $0100                   ; palette entry $100
        lda #$FF
        sta a:VCE_CTW_LO                ; data low byte = $FF
        lda #$01
        sta a:VCE_CTW_HI                ; data bit 8 = 1: entry $1FF
        FRAME
        FRAME                           ; run past frame 1 line 2 before sealing
        VCE_CTA $0100
        lda a:VCE_CTW_LO
        CHECK_LIT 1                     ; check 1 MAN:H6-5 entry $100 low byte reads $FF
        lda a:VCE_CTW_HI
        and #$01
        CHECK_LIT 2                     ; check 2 MAN:H6-5 entry $100 bit 8 reads 1
        rts
