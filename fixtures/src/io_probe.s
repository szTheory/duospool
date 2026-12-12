; SPDX-License-Identifier: 0BSD
; SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
;
; io_probe.s - the authored $1000 bit-6 probe of the v1.7 no-core-defect finding (plan 25-01; FIX-02, phase 23/24).
; It is assembled by ca65 in the gate and never committed as a binary. It reproduces the mechanism Phase 23 recorded: the guest reads the
; $1000 I/O window with MPR0 = $FF, tests bit 6, and either programs the VDC/VCE (bit 6 clear) or maps MPR2 to the out-of-window bank $90,
; reads the unmapped constant and ends the set path (bit 6 set). The bound io_1000_d6_value (ASSUMED LED-IO-0001, open) chooses the path; the
; unmapped read is the constant of ASSUMED LED-CPU-0012; the palette entry $100 read-back follows the procedure of MAN H6-5.
; Nothing here is read from a DuoSpool run. No HuC, PCEAS, emulator or cc65 library or game content. E0, not a support claim.
        .setcpu "huc6280"

DSV_ID = 33
DSV_CHECKS = 4

        .include "startup.inc"
        .include "verdict.inc"
        .include "check.inc"
        .include "vce.inc"
        .include "vdc.inc"

        CHECK_TABLE DSV_CHECKS
        LIT 1, $00                      ; observe row 1: the masked bit-6 value
        LIT 2, $00                      ; observe row 2: the path marker
        LIT 3, $00                      ; observe row 3: the VCE entry $100 low-byte read-back
        LIT 4, $00                      ; observe row 4: the unmapped $4000 read

BIT6 = $2400                    ; the $1000 read with bit 6 masked out
PATH = $2401                    ; path marker: $01 bit 6 clear, $02 bit 6 set
VCEREAD = $2402                 ; the VCE entry $100 low byte read back, or $00 on the set path
UNMAP = $2403                   ; the read of logical $4000 while MPR2 = $90

fixture_main:
        lda #$FF
        tam #$01                        ; MPR0 = $FF: logical $0000-$1FFF is the hardware page
        lda a:$1000                     ; the $1000 I/O window read
        and #$40                        ; bit 6 only
        sta a:BIT6
        beq bit6_clear

; Bit 6 set: the alternate boot path. No VDC/VCE write at all; the path marker is $02 and the VCE scratch cell stays $00.
        lda #$02
        sta a:PATH
        stz a:VCEREAD
        bra probe_unmapped

bit6_clear:
; Bit 6 clear: program HSR $0202 and HDR $031F, then write VCE entry $100 = $1FF by H6-5 and read its low byte back.
        lda #$01
        sta a:PATH
        VDC_REG 10, $0202               ; HSR: HSW = 2, HDS = 2
        VDC_REG 11, $031F               ; HDR: HDW = 31, HDE = 3
        VCE_CTA $0100                   ; palette entry $100
        VCE_LO $FF
        VCE_HI $01                      ; entry $1FF
        VCE_CTA $0100
        lda a:VCE_CTW_LO
        sta a:VCEREAD

probe_unmapped:
; Both paths: map the out-of-window bank $90 at MPR2, read the unmapped constant at logical $4000, then restore MPR2 = $F9 so the DSV1 block
; at logical $5F00 is reachable again.
        lda #$90
        tam #$04                        ; MPR2 = $90 (bank $80 and above: unmapped)
        lda a:$4000
        sta a:UNMAP
        lda #$F9
        tam #$04                        ; MPR2 = $F9: work RAM, the verdict block at logical $5F00

        CHECK_OBSERVE 1, a:BIT6
        CHECK_OBSERVE 2, a:PATH
        CHECK_OBSERVE 3, a:VCEREAD
        CHECK_OBSERVE 4, a:UNMAP

        lda a:BIT6
        beq return_clear
; Bit 6 set: seal the block, keep MPR2 = $90 and end in a terminal spin. The plan's terminal jump to $4000 assumed the runner stops at
; the seal; the guest kind instead runs to until_mclk, so a jump into the unmapped $FF stream would march into the ROM reset code at
; $E000 and zero the verdict block. The spin keeps the set path terminal and safe; the mechanism itself is the read of $1000, the bit-6
; branch, the MPR2 = $90 mapping and the $4000 unmapped read, all judged by the four observe rows above.
        jsr dsv_seal
        lda #$90
        tam #$04                        ; MPR2 = $90
probe_spin:
        bra probe_spin

return_clear:
        rts                             ; startup.inc seals normally
