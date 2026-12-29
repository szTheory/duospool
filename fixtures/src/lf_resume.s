; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; lf_resume.s - a project-authored determinism and continuation fixture for the LibFuturo save-state proof. Built by ca65/ld65 in
; ignored build scratch; no external startup, library, firmware, or game content. It makes no hardware claim: it exists so that a
; session that is saved and resumed can be told apart from one that lost a piece of its state.
;
; Once per frame, after the VDC reports vertical blanking, it
;   - steps a 16-bit frame counter in work RAM;
;   - writes the counter as the 9-bit colour of palette entry 1 and its low byte to the background X scroll, so the picture changes
;     every frame and shows the count;
;   - reads the pad buttons and writes the pressed set into the green field of palette entry 0, so a press is visible;
;   - sets channel 0 (left only) to the period $0030 + (counter & $0F) + 16 * pressed, and channel 1 (right only) to
;     $0050 + (15 - (counter & $0F)). Both square waves have a half period shorter than the adapter's 63-tap audio filter history for
;     no press, Button I and Button II, so the audio on either side of a save point is never constant.
;
; The background is one tile whose left four dots are colour index 1 and whose right four are index 0, repeated over the whole plane.
        .setcpu "huc6280"

DSV_ID = 38
DSV_CHECKS = 1

        .include "startup.inc"
        .include "verdict.inc"
        .include "check.inc"
        .include "psg.inc"
        .include "vce.inc"
        .include "vdc.inc"
        .include "bg.inc"

        CHECK_TABLE DSV_CHECKS
        LIT 1, $20

SL3 = $08                         ; TAM bit for MPR3
PAD = $7000                       ; I/O window when MPR3 = $FF
CR_VD = $0008                     ; CR bit 3: the VD status flag is set at vertical blanking

FRAME_LO = $2430                  ; work RAM: the frame counter, low and high byte
FRAME_HI = $2431
PRESSED = $2432                   ; the pressed button nibble, active high
SCALED = $2433                    ; 16 * PRESSED
SEALED = $2434                    ; nonzero once the verdict block is sealed

; WAIT9 and PADRD are copied from consumer_io.s: latch write, ten CPU cycles, then a complete port-K read (LED-IO-0002 model).
        .macro WAIT9
        nop
        nop
        nop
        nop
        nop
        .endmacro

        .macro PADRD latch
        lda #(latch)
        sta a:PAD
        WAIT9
        lda a:PAD
        .endmacro

; SQUARE_ON: load the selected channel with 16 words of $00 and 16 of $1F, then turn it on at level 31
        .macro SQUARE_ON
        PSG_WRITE PSG_R4, $40           ; DDA upload mode and wave-index reset
        PSG_WRITE PSG_R4, $00
        .repeat 16
        PSG_WRITE PSG_R6, $00
        .endrepeat
        .repeat 16
        PSG_WRITE PSG_R6, $1F
        .endrepeat
        PSG_WRITE PSG_R4, $9F
        .endmacro

fixture_main:
        lda #$FF
        tam #$01                        ; MPR0 maps the VDC, VCE and PSG window
        lda #$FF
        tam #SL3                        ; MPR3 maps the port-K/port-O window
        csh

        BG_REGS_256
        stz a:VCE_CR
        BG_FILL_BAT $0040               ; bank 0, character $040 everywhere
        VDC_REG BG_R_MAWR, $0400        ; character $040 begins at VRAM word $0400
        VDC_SEL BG_R_VWR
        .repeat 8
        VDC_DATA $00F0                  ; planes 0 and 1: left four dots index 1, right four index 0
        .endrepeat
        .repeat 8
        VDC_DATA $0000                  ; planes 2 and 3
        .endrepeat

        PSG_WRITE PSG_R1, $FF
        PSG_SELECT 0
        PSG_WRITE PSG_R5, $F0           ; left only
        SQUARE_ON
        PSG_SELECT 1
        PSG_WRITE PSG_R5, $0F           ; right only
        SQUARE_ON

        stz a:FRAME_LO
        stz a:FRAME_HI
        stz a:SEALED
        VDC_REG BG_R_CR, BG_CR_BG | CR_VD

; one pass per frame: interrupts stay masked and there is no counted delay, only the VD status bit (reading the status clears it)
frame:
        lda a:VDC_AR
        and #$20
        beq frame
        ldx a:SEALED
        bne sealed
        CHECK_LIT 1                     ; A = $20: the loop observed VD
        jsr dsv_seal                    ; one complete readiness block
        inc a:SEALED
sealed:
        inc a:FRAME_LO
        bne counted
        inc a:FRAME_HI
counted:
        VCE_CTA 1                       ; entry 1: the counter
        lda a:FRAME_LO
        sta a:VCE_CTW_LO
        lda a:FRAME_HI
        and #$01
        sta a:VCE_CTW_HI
        VDC_SEL BG_R_BXR
        lda a:FRAME_LO
        sta a:VDC_LO
        stz a:VDC_HI

        PADRD $00                       ; buttons, SEL=CLR=0, active low
        eor #$0F
        and #$0F
        sta a:PRESSED

        VCE_CTA 0                       ; entry 0: PRESSED * $40, the green field
        lda a:PRESSED
        asl a
        asl a
        asl a
        asl a
        asl a
        asl a
        sta a:VCE_CTW_LO
        lda a:PRESSED
        lsr a
        lsr a
        and #$01
        sta a:VCE_CTW_HI

        lda a:PRESSED
        asl a
        asl a
        asl a
        asl a
        sta a:SCALED
        PSG_SELECT 0
        lda a:FRAME_LO
        and #$0F
        ora a:SCALED                    ; no common bits, so this is the sum
        clc
        adc #$30
        sta a:PSG_R2
        lda #$00
        adc #$00
        sta a:PSG_R3
        PSG_SELECT 1
        lda a:FRAME_LO
        and #$0F
        eor #$0F                        ; the inverted low four counter bits
        clc
        adc #$50
        sta a:PSG_R2
        stz a:PSG_R3
        jmp frame
