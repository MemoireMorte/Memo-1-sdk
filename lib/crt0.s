; Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
; SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
; See LICENSE (with the linking exception) and COPYING in the sdk folder.
; crt0.s - Memo-1 C startup code
;
; Runs between the firmware and main(). One file serves both targets:
;   cartridge : the boot menu does JMP $A008 (first byte of STARTUP)
;   RAM       : the tape loader does JMP to the load address ($0400)
;
; What the firmware guarantees on entry:
;   - interrupts enabled (the keyboard ring buffer is being filled)
;   - decimal flag clear
;   - serial port at 4800 baud 7E1, Minitel in page mode
; What it does NOT guarantee: the hardware stack pointer, the cursor and
; screen state (they differ between the cartridge and the tape path), and
; the contents of RAM.
;
; Every line below was tested by removing it.

        .setcpu "65C02"

        .export   _exit, _memo1_exit
        .export   __STARTUP__ : absolute = 1
        .import   _main, zerobss, copydata, initlib
        .import   __STACKTOP__

        .include  "zeropage.inc"

; cc65 snapshots after 2.19 call the C stack pointer c_sp instead of sp.
; tools/build.py detects which one your compiler uses.
.ifdef HAS_C_SP
        .define CSP c_sp
.else
        .define CSP sp
.endif

        .segment "STARTUP"

; 1. CPU state ------------------------------------------------------------
        cld                     ; binary arithmetic. Firmware leaves it clear;
                                ; with it set, every ADC/SBC is wrong (tested)
        ldx     #$FF
        txs                     ; hardware stack empty. Not needed for
                                ; correctness (tested), but makes the depth
                                ; budget the same on every entry path

; 2. C stack --------------------------------------------------------------
        lda     #<__STACKTOP__  ; software stack for arguments and locals,
        sta     CSP             ; grows downwards from the top of RAM.
        lda     #>__STACKTOP__  ; REQUIRED: without it the program crashes
        sta     CSP+1

; 3. Hardware the SDK assumes -----------------------------------------------
        lda     #%10000000      ; VIA port B: PB7 = speaker out,
        sta     $8002           ;             PB0-4 = joystick 1 in
        stz     $8003           ; VIA port A: all inputs (joystick 0)
        stz     $800B           ; timers free running off, speaker silent

; 4. C runtime -----------------------------------------------------------
        jsr     zerobss         ; BSS = 0 (RAM powers up as junk). REQUIRED
        jsr     copydata        ; DATA: ROM image -> RAM. REQUIRED for cartridge
                                ; (harmless copy onto itself in the RAM build)
        jsr     initlib         ; constructors of the cc65 library: without this
                                ; malloc() always returns NULL (tested). Needs the
                                ; C stack pointer, DATA and BSS set up above

; 5. Keyboard -------------------------------------------------------------
        lda     $00             ; READ_PTR
        sta     $01             ; WRITE_PTR = READ_PTR: forget old keystrokes.
                                ; An IRQ in between can only lose one key.

        jsr     _main

; Leaving the program ------------------------------------------------------
; Return from main() or call exit(): behave like the CPU does on RESET
; (interrupts off, decimal off), silence the speaker, then run the firmware's
; own reset code through the vector, which works on every firmware version.
_exit:
_memo1_exit:
        sei
        cld
        stz     $800B           ; stop the speaker timer
        stz     $8000           ; PB7 low so the speaker is not left biased
        jmp     ($FFFC)
