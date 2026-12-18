; Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
; SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
; See LICENSE (with the linking exception) and COPYING in the sdk folder.
;
; bridge.s - assembly routines called from bridge.c.
;
; Reading guide: ca65 syntax. A name starting with "_" is what C sees without the
; underscore. "@name:" is a label local to the routine above it. A ";" starts a
; comment. The numbers at the end of some lines are 65C02 clock cycles.

        .setcpu "65C02"                 ; allow the 65C02 extras (stz, bra, (zp) addressing)
        .export   _acia_put, _poke16, _sum8                 ; callable from C
        .export   _kcs_init, _kcs_half_1200, _kcs_level
        .import   popptr1               ; cc65 runtime: pop a 16 bit value from the C stack into ptr1
        .importzp ptr1, tmp1, tmp2      ; scratch bytes in zero page that the runtime lets us use

        .zeropage
kcs_state:      .res 1                  ; 1 byte in zero page: the linker picks which one,
                                        ; and zero page access is faster than absolute
        .code

; ---------------------------------------------------------------------------
; void __fastcall__ acia_put(uint8_t c)         c arrives in A
; Send one byte to the Minitel through the ACIA. The ACIA sends 4800 baud: a
; byte takes about 2 ms, so before sending we wait for the "transmitter empty"
; flag (bit 4 of the status register at $9001) instead of overwriting a byte
; that is still leaving.
; ---------------------------------------------------------------------------
_acia_put:
        sta     $9000                   ; hand the byte to the ACIA data register
@wait:  lda     $9001                   ; status register
        and     #$10                    ; bit 4 = transmitter ready for the next byte
        beq     @wait                   ; not yet: look again
        rts

; ---------------------------------------------------------------------------
; void poke16(uint16_t addr, uint8_t value)     value in A, addr on the C stack
; Write one byte at an address known only at run time.
; ---------------------------------------------------------------------------
_poke16:
        sta     tmp1                    ; keep value: popptr1 destroys A
        jsr     popptr1                 ; ptr1 = addr, and the C stack is clean again
        lda     tmp1                    ; (the callee must remove its own arguments)
        sta     (ptr1)                  ; 65C02 indirect store: *ptr1 = A
        rts

; ---------------------------------------------------------------------------
; uint16_t sum8(const uint8_t *p, uint8_t n)    n in A, p on the C stack
; Add n bytes. The result needs 16 bits (up to 255 * 255), so the high byte is
; counted in tmp2 each time the 8 bit addition carries. Returns A = low, X = high.
; ---------------------------------------------------------------------------
_sum8:
        sta     tmp1                    ; tmp1 = n, the count
        jsr     popptr1                 ; ptr1 = p
        stz     tmp2                    ; sum, high byte = 0
        lda     #0                      ; sum, low byte, kept in A
        ldy     #0                      ; index into the array
        ldx     tmp1                    ; X counts down from n
        beq     @done                   ; n = 0: nothing to add
@loop:  clc
        adc     (ptr1),y                ; A += p[y]; sets carry on overflow
        bcc     @nc
        inc     tmp2                    ; carry: the high byte grows by one
@nc:    iny                             ; next element
        dex                             ; one less to do
        bne     @loop
@done:  ldx     tmp2                    ; result: A = low byte (already), X = high byte
        rts

; ---------------------------------------------------------------------------
; Cycle exact signal: one half period of the 1200 Hz tape tone.
;
; The tape format (Kansas City Standard) needs a pulse of exactly 1/2400 s at 1 MHz:
; 417 cycles. Nothing may take a different time depending on the data, so every
; instruction here has a known cost. The total, as seen from C:
;   JSR in the caller (6) + toggle (24) + delay (381) + RTS (6) = 417 cycles
; ---------------------------------------------------------------------------
_kcs_init:
        stz     kcs_state               ; output starts low
        rts

kcs_toggle:                             ; cycles
        lda     kcs_state               ; 3   current level (0 or 1)
        eor     #$01                    ; 2   flip it
        sta     kcs_state               ; 3   remember it, because the port cannot be read back
        sta     $B000                   ; 4   write the new level to the KCS port, bit D0
        rts                             ; 6

_kcs_half_1200:
        jsr     kcs_toggle              ; 6 + 18   (the RTS above is part of the 18)
        ldx     #76                     ; 2        loop count: tuned to reach 417 cycles in total
@delay: dex                             ; 2        each turn costs 5 cycles (2 + 3)...
        bne     @delay                  ; 3 taken, 2 on exit   ...except the last, one less
        rts                             ; 6

_kcs_level:
        lda     kcs_state               ; the level we last wrote
        and     #$01
        ldx     #0                      ; return value is 16 bits: clear the high byte
        rts
