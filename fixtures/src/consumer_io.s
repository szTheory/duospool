; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; consumer_io.s - a project-authored input, video, and PCM fixture for the
; installed consumer proof. Built by ca65/ld65 in ignored build scratch; no
; external startup, library, firmware, or game content.
;
; Independent video expectation, written from these source values before any
; captured output is inspected: BG_REGS_256 programs HSR=$0202/HDR=$031F, which
; gives active_x=24 and active_w=256 dots from H7-10/H7-13. The BAT is bank 0,
; code $040 throughout; all 16 words of that tile are $FFFF, so its pixels are
; index 15 under the plane interpretation in assumed LED-VID-0010. Palette
; entry 15 is P(15)=(91*15+17)&511=358=$0166. Pixel/plane interpretation and
; line timing/selection remain assumptions (LED-VID-0010 and LED-VID-0001,
; LED-VID-0003, LED-VID-0004). The consumer chooses an active-background record
; from metadata and readiness, never from the index or color under judgment.
;
; The raw pad expectations FF (released), FE (I), FD (II), and F7 (RUN) assume
; the project scan model LED-IO-0002 and the consumer's fixed d6=d7=1 bindings;
; CDBIOS-p28 supplies only the logical button-mask layout, not the wire scan.
; The outcome and direction-byte interpretation below are fixture-model
; assumptions, not hardware qualification. The native proof independently
; expects logical mask 1 to scan as I-only (outcome $11), another nonzero mask
; to scan as other (outcome $12), and release after a held state as $13.
        .setcpu "huc6280"

DSV_ID = 30
DSV_CHECKS = 1

        .include "startup.inc"
        .include "verdict.inc"
        .include "check.inc"
        .include "psg.inc"
        .include "vce.inc"
        .include "vdc.inc"
        .include "bg.inc"

        CHECK_TABLE DSV_CHECKS
        LIT 1, $FF

SL3 = $08                         ; TAM bit for MPR3
PAD = $7000                       ; I/O window when MPR3 = $FF
PAD_READ = $2410                  ; work-RAM offset $0410, complete raw byte
PAD_RESULT = $2411                ; work-RAM offset $0411, guest-authored outcome
PAD_DIRECTIONS = $2412            ; work-RAM offset $0412, full SEL=1 raw byte
PAD_BUTTON_NIBBLE = $2413         ; private fixture scratch, button nibble

OUTCOME_NEUTRAL = $10
OUTCOME_I_ONLY = $11
OUTCOME_OTHER = $12
OUTCOME_RELEASED = $13

; WAIT9 and PADRD follow the project-owned pad_2btn fixture: latch write,
; ten CPU cycles, then a complete port-K read (LED-IO-0002 model).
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

fixture_main:
        lda #$FF
        tam #$01                        ; MPR0 maps VDC/VCE hardware window
        lda #$FF
        tam #SL3                        ; MPR3 maps the port-K/port-O window
        csh

        BG_REGS_256
        stz a:VCE_CR                    ; VCE contents 00: master/4 per H6-3
        VCE_CTA 15
        VCE_LO $66
        VCE_HI $01                      ; entry 15 = $0166

        BG_FILL_BAT $0040               ; bank 0, character $040 everywhere
        VDC_REG BG_R_MAWR, $0400        ; character $040 begins at VRAM word $0400
        VDC_SEL BG_R_VWR
        .repeat 16
        VDC_DATA $FFFF                  ; all four planes set: solid index 15
        .endrepeat
        VDC_REG BG_R_CR, BG_CR_BG       ; static background enabled

        lda #OUTCOME_NEUTRAL
        sta a:PAD_RESULT
        PADRD $01                       ; initial full SEL direction observation
        sta a:PAD_DIRECTIONS

; One low-volume software cue: channel 0, F=$0100, 16 zero and 16 $1F wave
; levels, equal left/right balance. The register interpretation is documented
; in consumer_io.checks; period and gain remain emulator-model assumptions.
        PSG_SELECT 0
        PSG_WRITE PSG_R4, $40           ; DDA upload mode and wave-index reset
        PSG_WRITE PSG_R4, $00
        .repeat 16
        PSG_WRITE PSG_R6, $00
        .endrepeat
        .repeat 16
        PSG_WRITE PSG_R6, $1F
        .endrepeat
        PSG_WRITE PSG_R2, $00           ; F low byte
        PSG_WRITE PSG_R3, $01           ; F=$0100, model period 256 * 192 mclk
        PSG_WRITE PSG_R1, $DD           ; main left/right attenuation fields = 13
        PSG_WRITE PSG_R5, $DD           ; channel left/right attenuation fields = 13
        PSG_WRITE PSG_R4, $9D           ; channel on, DDA off, level field $1D

        PADRD $00                       ; released buttons, SEL=CLR=0
        sta a:PAD_READ
        lda a:PAD_READ
        CHECK_LIT 1                     ; ASSUMED:LED-IO-0002 neutral raw byte $FF
        jsr dsv_seal                    ; one complete readiness block

poll_pad:
        PADRD $00                       ; buttons, SEL=CLR=0
        sta a:PAD_READ
        and #$0F
        sta a:PAD_BUTTON_NIBBLE
        PADRD $01                       ; directions, SEL=1 and CLR=0
        sta a:PAD_DIRECTIONS            ; preserve the complete raw byte
        and #$0F
        cmp #$0F
        bne state_other                 ; any direction makes the mask nonzero
        lda a:PAD_BUTTON_NIBBLE
        cmp #$0F
        beq state_released              ; neither group has a pressed bit
        cmp #$0E
        beq state_i_only                ; active-low D0 only: public mask I

state_other:
        lda #OUTCOME_OTHER
        bra update_state
state_i_only:
        lda #OUTCOME_I_ONLY
        bra update_state
state_released:
        lda a:PAD_RESULT
        cmp #OUTCOME_NEUTRAL
        beq poll_pad                    ; initial no-input remains $10
        cmp #OUTCOME_RELEASED
        beq poll_pad                    ; keep the release result until next press
        lda #OUTCOME_RELEASED

update_state:
        cmp a:PAD_RESULT
        beq poll_pad
        sta a:PAD_RESULT
        cmp #OUTCOME_I_ONLY
        beq palette_i_only
        cmp #OUTCOME_OTHER
        beq palette_other
        ; A release after any held state: palette entry 15 = $01C0.
        VCE_CTA 15
        VCE_LO $C0
        VCE_HI $01
        jmp poll_pad
palette_i_only:
        ; Button I alone: palette entry 15 = $0038.
        VCE_CTA 15
        VCE_LO $38
        VCE_HI $00
        jmp poll_pad
palette_other:
        ; Any different nonzero mask: palette entry 15 = $0007.
        VCE_CTA 15
        VCE_LO $07
        VCE_HI $00
        jmp poll_pad
