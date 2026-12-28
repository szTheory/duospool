; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; psg_levels.s - the PSG level-sweep fixture (v1.21 follow-up; E4 triage aid). It is assembled by
; ca65 in the gate and never committed as a binary.
; Purpose: one channel across seven attenuation levels, then three channel combinations, each held
; for a fixed number of frames, so an off-Deck comparison can measure where two cores' PSG levels
; first diverge. It judges nothing itself: the runner's DSPA stream is the evidence, and no DSV
; verdict depends on the sound.
; Sequence after the startup reset loop: map the hardware page, program channel 0 (wave index 0,
; the 0..31 ramp, F = $100, LMAL = RMAL = F), then key it on at AL 31, 24, 16, 8, 4, 2 and 1 for
; 30 frames each. Key off. Then key on channel 0 and 1 at AL 16 for 30 frames, channel 0..2 at
; AL 16 for 30 frames, and channel 0..5 at AL 16 for 30 frames, each channel at F = $100 + 32c.
; Key all off and return. The segment boundaries are 30 frames, so a capture can be cut on them.
; Nothing here is read from a DuoSpool run. No HuC, PCEAS, emulator or cc65 library code.
        .setcpu "huc6280"

DSV_ID = 90
DSV_CHECKS = 1

        .include "startup.inc"
        .include "verdict.inc"
        .include "check.inc"
        .include "psg.inc"

        CHECK_TABLE DSV_CHECKS
        LIT 1, $9F                      ; GUEST: the first level byte is AL 31, chON set

SEG = $20                       ; frames remaining in the current segment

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

; FRAMES: A = the number of frames to wait; preserves A, clobbers X and Y
FRAMES:
        sta SEG
fr_loop:
        FRAME
        dec SEG
        bne fr_loop
        rts

        .pushseg
        .segment "RODATA"
ramp_tab:                       ; the 0..31 ramp, a full-period waveform
        .byte $00, $01, $02, $03, $04, $05, $06, $07, $08, $09, $0A, $0B, $0C, $0D, $0E, $0F
        .byte $10, $11, $12, $13, $14, $15, $16, $17, $18, $19, $1A, $1B, $1C, $1D, $1E, $1F
levels:                         ; R4 values: chON set, DDA clear, AL = 31, 24, 16, 8, 4, 2, 1
        .byte $9F, $98, $90, $88, $84, $82, $81
        .popseg

fixture_main:
        lda #$FF
        tam #$01                        ; MPR0 = $FF: logical $0000-$1FFF is the hardware page

        ; program every channel's waveform and frequency once; only the key-ons change later
        ldx #0
chan_setup:
        txa
        sta a:PSG_R0
        PSG_WRITE PSG_R4, $40           ; wave index 0
        PSG_WRITE PSG_R4, $00
        txa
        asl a
        asl a
        asl a
        asl a
        asl a                           ; F = $100 + 32 * channel
        ora #$00
        sta a:PSG_R2
        lda #$01
        sta a:PSG_R3
        PSG_WRITE PSG_R1, $FF           ; LMAL = RMAL = F
        PSG_WRITE PSG_R5, $FF           ; LAL = RAL = F (the channel balance powers up muted)
        ldy #0
tab_up:
        lda ramp_tab,y
        sta a:PSG_R6
        iny
        cpy #32
        bne tab_up
        inx
        cpx #6
        bne chan_setup

        ; one channel across the seven levels, 30 frames each
        ldx #0
level_loop:
        PSG_SELECT 0
        lda levels,x
        sta a:PSG_R4
        txa
        pha                             ; FRAMES clobbers X; keep the level index
        lda #30
        jsr FRAMES
        pla
        tax
        inx
        cpx #7
        bne level_loop
        PSG_SELECT 0
        PSG_WRITE PSG_R4, $00           ; key channel 0 off

        ; channel combinations at AL 16: 0+1, 0..2, 0..5, 30 frames each
        lda #$90
        sta a:PSG_R4                    ; channel 0 on
        PSG_SELECT 1
        lda #$90
        sta a:PSG_R4                    ; channel 1 on
        lda #30
        jsr FRAMES
        PSG_SELECT 2
        lda #$90
        sta a:PSG_R4
        lda #30
        jsr FRAMES
        ldx #3
combo_loop:
        txa
        sta a:PSG_R0
        lda #$90
        sta a:PSG_R4
        inx
        cpx #6
        bne combo_loop
        lda #30
        jsr FRAMES

        ; key every channel off
        ldx #0
off_loop:
        txa
        sta a:PSG_R0
        stz a:PSG_R4
        inx
        cpx #6
        bne off_loop

        lda levels                       ; GUEST: the first level byte is AL 31, chON set
        CHECK_LIT 1
        rts
