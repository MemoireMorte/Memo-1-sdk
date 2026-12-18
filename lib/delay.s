; Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
; SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
; See LICENSE (with the linking exception) and COPYING in the sdk folder.
; delay.s - delay_ms(): busy wait with VIA timer 2, exactly 1000 cycles per millisecond
;
; Timer 2 is a one-shot counter: writing T2C-H starts it, bit 5 of IFR tells when it
; ran out. The loop does its bookkeeping while the timer counts, so the code around the
; wait costs only the few cycles between "flag seen" and "timer restarted". Those are
; counted below and tuned (T2_COUNT, then padding) to make one pass 1000 cycles at 1 MHz.
; tests/delay_test.py checks it in the emulator, which models the timer.
;
; C: void delay_ms(uint16_t ms);   argument in A (low) / X (high)

        .include  "zeropage.inc"

        .export   _delay_ms

VIA_T2CL = $8008
VIA_T2CH = $8009
VIA_IFR  = $800D

; TUNED by tests/delay_test.py --tune (it can override them with ca65 -D)
.ifndef T2_COUNT
T2_COUNT = 959
.endif
.ifndef PAD
PAD = 3
.endif

_delay_ms:
        sta     ptr1
        stx     ptr1+1
        ora     ptr1+1
        beq     @done
@next:
        lda     #<T2_COUNT
        sta     VIA_T2CL
        lda     #>T2_COUNT
        sta     VIA_T2CH        ; timer running
        lda     ptr1            ; --ms while the timer counts
        bne     @lo
        dec     ptr1+1
@lo:    dec     ptr1
@wait:  lda     VIA_IFR
        and     #$20
        beq     @wait
        .repeat PAD
        nop
        .endrepeat
        lda     ptr1
        ora     ptr1+1
        bne     @next
@done:  rts
