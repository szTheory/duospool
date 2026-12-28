; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; probe.s - the planted controls of scripts/sweep-library (quick task 261217-swp): one source, one image per rung of the ladder. It is assembled by ca65 in the gate and never committed as a binary.
; No define paints nothing and makes no sound (rung admitted). PAINT writes a non-black backdrop (video), TWOCOL alternates two backdrop colours inside the frame (non-uniform), SOUND keys on one PSG channel (audio),
; INPUT reads the pad and changes the backdrop while a button is held (responds). WAKE (with INPUT) keys the channel on only at the first held button: silent without input, audio under the press script. UNMOD does 3 reads and 2 writes of the empty hardware windows, 5 reads and 4 writes of an unmapped bank and 1 write to the HuCard.
; Phase 56 adds one define per observation boundary and its negative twin: VDC programs the geometry and enables the background without painting (vdc_programmed true, first_scene false), VDC_NO_VDW omits the VDW and VCR writes, SCENE paints the 256-dot two-colour scene, NARROW (with SCENE) makes the active width 8 dots, ONEDOT (with SCENE) paints one dot, FLASHTHENBLACK (with SCENE) shows one wide frame and then black, PALETTEONLY writes one VCE entry and no VDC register, CHONZEROBAL leaves channel 0 on with zero volume and zero balance, SILENTCORRECT enables channel 0 with an all-zero wave, and NEVEREND spins to the machine-time bound. Every new block is .ifdef-guarded, so the existing define sets keep their bytes.
; The project writes every byte: no HuC, PCEAS, emulator or cc65 library code. The register use is that of the fixtures (psg.inc, vce.inc, vdc.inc, bg.inc, pad_2btn.s); nothing here is a statement about hardware.
        .setcpu "huc6280"

        .include "vce.inc"
        .include "psg.inc"
        .include "vdc.inc"
        .include "bg.inc"

PAD = $1000                     ; the I/O window with MPR0 = $FF
COLOUR_A = $01FF
COLOUR_B = $0038
KEYED = $2200                   ; work RAM, WAKE only
SCENE_LEFT = $2201              ; work RAM, SCENE only: the remaining frames of the hold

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

; NEVEREND: an unconditional loop after the reset setup, with no VDC and no PSG write, so the run
; reaches the machine-time bound: bounded_deterministic is true even though the guest finishes nothing
.ifdef NEVEREND
neverspin:
        bra neverspin
.endif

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

; CHONZEROBAL: channel 0 is nominally on (chON set, a non-zero frequency, a non-zero main balance),
; but its volume bits are zero and its channel balance is zero, so audio_enabled is false on the
; volume and the balance clauses while the main-balance clause is true
.ifdef CHONZEROBAL
        PSG_SELECT 0
        PSG_WRITE PSG_R1, $FF
        PSG_WRITE PSG_R2, $00
        PSG_WRITE PSG_R3, $01
        PSG_WRITE PSG_R5, $00
        PSG_WRITE PSG_R4, $80
.endif

; SILENTCORRECT: channel 0 enabled by every clause (non-zero main balance, non-zero volume, non-zero
; channel balance, a non-zero frequency) with an all-zero wave, so audio_enabled is true and
; pcm_varies is false by construction: the peak-to-peak level is zero
.ifdef SILENTCORRECT
        PSG_SELECT 0
        PSG_WRITE PSG_R1, $FF
        PSG_WRITE PSG_R5, $FF
        PSG_WRITE PSG_R2, $00
        PSG_WRITE PSG_R3, $01
        PSG_WRITE PSG_R4, $9F
        ldx #$00
scwave: lda #$00
        sta a:PSG_R6
        inx
        cpx #$20
        bne scwave
.endif

; VDC: the geometry programmed and the background enabled with the BAT left at zero, so the
; background is transparent: vdc_programmed is true and first_scene is false
.ifdef VDC
        BG_REGS_256
        VDC_REG BG_R_CR, BG_CR_BG
.endif

; VDC_NO_VDW: the same geometry without the VDW and VCR writes, so the VDW/VCR clause of
; vdc_programmed is false while the HSR/HDR and the CR clauses are true
.ifdef VDC_NO_VDW
        VDC_REG BG_R_VPR, $0F02
        VDC_REG BG_R_HSR, $0202
        VDC_REG BG_R_HDR, $031F
        VDC_REG BG_R_MWR, $0000
        VDC_REG BG_R_BXR, $0000
        VDC_REG BG_R_CR, BG_CR_BG
        VDC_REG BG_R_BYR, $0000
.endif

; PALETTEONLY: one VCE palette entry and no VDC register write at all: a palette write is not a scene
.ifdef PALETTEONLY
        VCE_CTA $101
        VCE_LO <COLOUR_A
        VCE_HI >COLOUR_A
.endif

; SCENE: the 256-wide scene. BG_REGS_256 ends with CR = BG_CR_BURST (and a BYR write), so CR is
; written again with BB set: without that write the frames stay burst frames and first_scene is
; false. The tile at code $040 has rows of pixel 1 and rows of pixel 2 and the palette entries 1
; and 2 are distinct, so every frame has at least eight non-black dots and two colours. The scene
; is held for thirty frames before the main loop. NARROW, ONEDOT and FLASHTHENBLACK change only
; their own part of this setup.
.ifdef SCENE
        csh                             ; the high speed, the speed BG_FRAME counts at
        BG_REGS_256
.ifdef NARROW
        VDC_REG BG_R_HDR, $0300         ; HDE 3, HDW 0: active_w 8 dots
.endif
        VCE_CTA 1                       ; the two tile colours
        VCE_LO <COLOUR_A
        VCE_HI >COLOUR_A
        VCE_CTA 2
        VCE_LO <COLOUR_B
        VCE_HI >COLOUR_B
        VDC_REG BG_R_MAWR, $0400        ; code $040 * 16 words
        VDC_SEL BG_R_VWR
        ldx #4
scene_row: st1 #$FF                     ; plane 0 set: pixel 1 across the row
        st2 #$00
        st1 #$00                        ; plane 1 set: pixel 2 across the row
        st2 #$FF
        dex
        bne scene_row
        ldx #8
scene_zero: st1 #$00                    ; planes 2 and 3 clear: the colours are palette entries 1 and 2
        st2 #$00
        dex
        bne scene_zero
.ifdef ONEDOT
        VDC_REG BG_R_MAWR, $0410        ; code $041 * 16 words
        VDC_SEL BG_R_VWR
        st1 #$01                        ; one dot: plane 0, row 0, leftmost pixel
        st2 #$00
        ldx #15
onedot_zero: st1 #$00
        st2 #$00
        dex
        bne onedot_zero
        BG_FILL_BAT $0000               ; the BAT is transparent everywhere
        VDC_REG BG_R_MAWR, 0
        VDC_SEL BG_R_VWR
        VDC_DATA $0041                  ; bank 0, code $041: exactly one dot in the frame
.else
        BG_FILL_BAT $0040               ; bank 0, code $040 everywhere
.endif
        VDC_REG BG_R_CR, BG_CR_BG       ; BB set: the background is drawn
.ifdef FLASHTHENBLACK
        BG_FRAME                        ; one wide frame
        BG_FILL_BAT $0000               ; then the BAT is transparent again: the rest of the run is black
.else
        lda #30
        sta a:SCENE_LEFT
scene_hold: BG_FRAME
        dec a:SCENE_LEFT
        bne scene_hold
.endif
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
