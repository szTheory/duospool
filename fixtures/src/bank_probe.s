; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; bank_probe.s - the bootable bank-read probe of the plain mapper's first bank above the file (plan 60-02; DIFF-05; ASSUMED:LED-LOAD-0003,
; LED-LOAD-0006, LED-LOAD-0008). It is assembled by ca65 in the gate and never committed as a binary.
; The existing banksig cases read every bank through ds_mapper_read, which is DuoSpool only, and the plain_128k/plain_768k images are not bootable
; programs. This probe reads the bank through the CPU and the MPR: the guest maps MPR0 to the hardware page, maps the first bank above the file
; into MPR3 and reads logical $6000. ROMBANKS selects the image and its literal by conditional assembly: 16 banks (128 KiB) maps bank $10 and
; expects $78, 32 banks (256 KiB) maps bank $20 and expects $78 (both are file bank 0, whose first byte is the SEI $78 of the reset code under
; the 128K and 256K mirror rules), and 96 banks (768 KiB) maps bank $60 and expects $40 (file bank $40, whose tag byte is $40 under the 768K rule).
; The read byte is one observe-only DSV1 row, so the case supplies the expected byte. The same byte is painted as a visible field: VCE entry 0 is
; $1FF (white) when the byte equals the expected file byte and $000 (black) otherwise, the BAT is filled with the solid pixel-0 tile code $043 and
; the background is drawn for six frames. One image therefore reads the same in a DuoSpool capture and in the pinned Beetle capture (plan 60-04),
; where the flat copy above the file size returns $FF and the field is black. Nothing here is read from a DuoSpool run.
; No HuC, PCEAS, emulator or cc65 library or game content.
        .setcpu "huc6280"

DSV_ID = 37
DSV_CHECKS = 1

        .include "startup.inc"
        .include "verdict.inc"
        .include "check.inc"
        .include "vce.inc"
        .include "vdc.inc"
        .include "bg.inc"

SL3 = $08                       ; the TAM operand of MPR3 (logical $6000-$7FFF)
BANK_BYTE = $2403               ; the byte read through the bank under test, clear of SCRATCH, SCRATCH2 and GEXP

; The bank under test is the first bank above the file and its expected byte is the file bank that bank resolves to under the image size's rule:
;   128 KiB (16 banks):  bank $10 is file bank 0 (b mod 16), whose first byte is the SEI $78 of the reset code.
;   256 KiB (32 banks):  bank $20 is file bank 0 (b mod 32), whose first byte is $78.
;   768 KiB (96 banks):  bank $60 is file bank $40 + ($60 and $1F) = $40, whose tag byte is $40.
        .if ROMBANKS = 16
BANK_TEST = $10
EXPECT_BYTE = $78
        .elseif ROMBANKS = 32
BANK_TEST = $20
EXPECT_BYTE = $78
        .elseif ROMBANKS = 96
BANK_TEST = $60
EXPECT_BYTE = $40
        .else
        .error "bank_probe.s: no literals for this ROMBANKS (16, 32 and 96 are the three images)"
        .endif

        CHECK_TABLE DSV_CHECKS
        LIT 1, $00              ; an observe row (the case supplies the observed byte)

; MAP mask, bank: write one mapping register (A is clobbered)
        .macro MAP mask, bank
        lda #(bank)
        tam #(mask)
        .endmacro

; the tagged banks: file bank k = 1 to ROMBANKS - 1 holds k in its first byte and k xor $A5 in its last byte, $FF between (bank 0 is the code and the literal table)
        .segment "BANKS"
        .repeat ROMBANKS - 1, bk
        .byte (bk + 1)
        .res $1FFE, $FF
        .byte ((bk + 1) ^ $A5)
        .endrepeat
        .segment "CODE"

fixture_main:
        lda #$FF
        tam #$01                        ; MPR0 = $FF: logical $0000-$1FFF is the hardware page
        csh                             ; the high speed: 3 master clocks per CPU cycle (BG_FRAME)
        MAP SL3, BANK_TEST              ; MPR3 = the first bank above the file
        lda a:$6000                     ; the first byte of that bank, through the CPU and the MPR
        sta a:BANK_BYTE
        CHECK_OBSERVE 1, a:BANK_BYTE    ; check 1: the case supplies the expected byte (observe=1:VALUE)

; the solid field: white when the byte equals the expected file byte, black otherwise
        stz a:VCE_CR                    ; VCE CR $00: dot clock divider 4 (MAN H6-3)
        lda a:BANK_BYTE
        cmp #EXPECT_BYTE
        bne paint_black
        VCE_CTA 0
        VCE_LO $FF
        VCE_HI $01                      ; entry 0 = $1FF (white)
        bra paint_ready
paint_black:
        VCE_CTA 0
        VCE_LO $00
        VCE_HI $00                      ; entry 0 = $000 (black)
paint_ready:
        BG_REGS_256                     ; the 256-wide background setup, MWR 0 (a 32 x 32 BAT), CR burst
        VDC_REG BG_R_MAWR, $0430        ; code $043 * 16 words: the solid pixel-0 tile
        VDC_SEL BG_R_VWR
        ldx #16
tile_loop:
        st1 #$00
        st2 #$00                        ; one word of pixel 0, the MAWR steps after the high byte
        dex
        bne tile_loop
        BG_FILL_BAT $0043               ; every BAT word is bank 0, code $043: the whole field takes VCE entry 0
        VDC_REG BG_R_CR, BG_CR_BG       ; BB set: the background is drawn from the next frame
        BG_FRAME
        BG_FRAME
        BG_FRAME
        BG_FRAME
        BG_FRAME
        BG_FRAME
        jsr dsv_seal                    ; the block is sealed; the runner judges it from raw RAM
        sei
probe_spin:
        bra probe_spin                  ; terminal spin (the io_probe.s set-path pattern)
