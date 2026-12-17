; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; probe.s - the planted controls of scripts/sweep-library (quick task 261217-swp): one source, one image per rung of the ladder. It is assembled by ca65 in the gate and never committed as a binary.
; No define paints nothing and makes no sound (rung admitted). PAINT writes a non-black backdrop (video), TWOCOL alternates two backdrop colours inside the frame (non-uniform), SOUND keys on one PSG channel (audio),
; INPUT reads the pad and changes the backdrop while a button is held (responds). WAKE (with INPUT) keys the channel on only at the first held button: silent without input, audio under the press script. UNMOD does 3 reads and 2 writes of the empty hardware windows, 5 reads and 4 writes of an unmapped bank and 1 write to the HuCard.
; The project writes every byte: no HuC, PCEAS, emulator or cc65 library code. The register use is that of the fixtures (psg.inc, vce.inc, pad_2btn.s); nothing here is a statement about hardware.
        .setcpu "huc6280"

        .include "vce.inc"
        .include "psg.inc"

PAD = $1000                     ; the I/O window with MPR0 = $FF
COLOUR_A = $01FF
COLOUR_B = $0038
KEYED = $2200                   ; work RAM, WAKE only

; BACKDROP v: entry $100, the colour the display shows while the VDC is off
        .macro BACKDROP v
        VCE_CTA $100
        VCE_LO <(v)
        VCE_HI >(v)
        .endmacro

        .segment "CODE"
reset:
        sei
        cld
        ldx #$FF
        txs
        lda #$FF                ; MPR0 = the hardware page
        tam #$01
        lda #$F8                ; MPR1 = work RAM (zero page and stack)
        tam #$02

.ifdef UNMOD
        lda #$80                ; MPR2 = an unmapped bank at logical $4000
        tam #$04
        lda a:$4000
        lda a:$4001
        lda a:$4002
        lda a:$4003
        lda a:$4004
        sta a:$4000
        sta a:$4001
        sta a:$4002
        sta a:$4003
        lda a:$1800
        lda a:$1801
        lda a:$1C00
        sta a:$1800
        sta a:$1C00
        sta a:$E000             ; MPR7 = bank 0 of the HuCard
.endif

; KEYON: channel 0 with a ramp wave
        .macro KEYON
        .local wave
        PSG_SELECT 0
        PSG_WRITE PSG_R1, $FF
        PSG_WRITE PSG_R5, $FF
        PSG_WRITE PSG_R4, $40   ; DDA 1 then 0: the wave index is 0
        PSG_WRITE PSG_R4, $00
        ldx #$00
wave:   txa
        sta a:PSG_R6
        inx
        cpx #$20
        bne wave
        PSG_WRITE PSG_R2, $00
        PSG_WRITE PSG_R3, $01
        PSG_WRITE PSG_R4, $9F
        .endmacro

.ifdef SOUND
        KEYON
.endif
.ifdef WAKE
        stz a:KEYED
.endif

main:
.ifdef PAINT
.ifdef INPUT
        stz a:PAD               ; SEL 0, CLR 0: the buttons
        nop
        nop
        nop
        nop
        nop
        lda a:PAD
        and #$0F
        cmp #$0F
        beq idle
        BACKDROP $0007
.ifdef WAKE
        lda a:KEYED
        bne keyed
        inc a:KEYED
        KEYON
keyed:
.endif
        bra painted
idle:
.endif
        BACKDROP COLOUR_A
painted:
.ifdef TWOCOL
        jsr wait
        BACKDROP COLOUR_B
        jsr wait
.endif
.endif
        jmp main

wait:   ldy #$02
outer:  ldx #$00
inner:  dex
        bne inner
        dey
        bne outer
        rts

nothing:
        rti

        .segment "VECTORS"
        .word nothing           ; IRQ2 and BRK
        .word nothing           ; IRQ1
        .word nothing           ; TIMER
        .word nothing           ; NMI
        .word reset             ; RESET
