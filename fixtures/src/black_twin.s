; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; black_twin.s - the failing half of the v1.7 twin pair (plan 21-03; D-11, D-12, D-13, D-15, REPRO-03, REPRO-04). It is assembled by ca65 in the gate and never committed as a binary.
; It writes VCE palette entry $100 (256) = 0 by the procedure of H6-5 and no VDC register at all, so the power-on VDC registers stay zero: HSR = HDR = 0 give active_x = (0 + 1) * 8 = 8 and
; active_w = (0 + 1) * 8 = 8 dots, and CR = 0 keeps BB = SB = 0, a burst frame, so every active dot is the blank index 256 (D-157). The frame is the 263-line binding of D-11.
; The first display line of a frame is line 2: VDS = 0 gives VDS + 2 = 2 lines before the display and VDW = 0 gives one display line; VCR = 0 is skipped and VSW = 1 line follows, so the
; display lines recur every four lines (LED-VID-0005). The guest writes land only after startup.inc's 256-iteration reset loop (tens of thousands of master clocks), so the headless frame 0
; line 2 record is the 8-wide power-on default for both twins (D-15); the frame 1 line 2 record carries the writes.
; Sequence: map the hardware page, select entry $100, write 0 and 0 (H6-5), hold two frames (HOLD 19, 84), re-select entry $100, read the low byte and bit 8 back (MAN H6-5), then rts.
; Nothing here is read from a DuoSpool run. No HuC, PCEAS, emulator or cc65 library code.
        .setcpu "huc6280"

DSV_ID = 31
DSV_CHECKS = 2

        .include "startup.inc"
        .include "verdict.inc"
        .include "check.inc"
        .include "vce.inc"
        .include "vdc.inc"

        CHECK_TABLE DSV_CHECKS
        LIT 1, $00                      ; MAN:H6-5 entry $100 low byte = 0
        LIT 2, $00                      ; MAN:H6-5 entry $100 bit 8 = 0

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
        VCE_CTA $0100                   ; palette entry $100
        stz a:VCE_CTW_LO                ; data low byte = 0
        stz a:VCE_CTW_HI                ; data bit 8 = 0
        FRAME
        FRAME                           ; run past frame 1 line 2 before sealing
        VCE_CTA $0100
        lda a:VCE_CTW_LO
        CHECK_LIT 1                     ; check 1 MAN:H6-5 entry $100 low byte reads $00
        lda a:VCE_CTW_HI
        and #$01
        CHECK_LIT 2                     ; check 2 MAN:H6-5 entry $100 bit 8 reads 0
        rts
