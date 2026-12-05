; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; consumer_io.s - a project-authored input and static-background fixture for the
; installed consumer proof (Phase 11, plan 11-06). Built by ca65/ld65 in ignored
; build scratch; no external startup, library, firmware, or game content.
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
; These bytes are fixture-specific model checks, not hardware qualification.
        .setcpu "huc6280"

DSV_ID = 30
DSV_CHECKS = 1

        .include "startup.inc"
        .include "verdict.inc"
        .include "check.inc"
        .include "vce.inc"
        .include "vdc.inc"
        .include "bg.inc"

        CHECK_TABLE DSV_CHECKS
        LIT 1, $FF

SL3 = $08                         ; TAM bit for MPR3
PAD = $7000                       ; I/O window when MPR3 = $FF
PAD_READ = $2410                  ; work-RAM offset $0410, complete raw byte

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

        PADRD $00                       ; released buttons, SEL=CLR=0
        sta a:PAD_READ
        lda a:PAD_READ
        CHECK_LIT 1                     ; ASSUMED:LED-IO-0002 neutral raw byte $FF
        jsr dsv_seal                    ; one complete readiness block

poll_pad:
        PADRD $00                       ; keep the full raw byte observable
        sta a:PAD_READ
        bra poll_pad                    ; host bounds every run; guest stays ready
