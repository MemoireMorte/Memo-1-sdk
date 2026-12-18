/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/*
 * timing_test.c - is delay_ms() accurate, and is the buzzer pitch right?
 *
 * Start a stopwatch at the first beep and stop it at the second one: it should
 * read 60.0 seconds. Then the buzzer plays an A (440 Hz) for 5 seconds so you can
 * check the pitch with a scope across the buzzer. A phone microphone will show a
 * higher value: a square wave also contains its odd harmonics, and a piezo buzzer
 * resonates near 4 kHz, so the 9th harmonic of 440 Hz (3960 Hz) dominates.
 *
 * Measured on the author's Memo-1: 60.0 s, and 440 Hz on a scope.
 */
#include <memo1.h>

MEMO1_PROGRAM("TIMING  ")

/* A short beep: the A note for 150 ms. */
static void beep(void)
{
    tone_on(NOTE_LA);
    delay_ms(150);
    tone_off();
}

int main(void)
{
    mt_init();
    mt_gotoxy(1, 2);
    mt_puts("Stopwatch: start at 1st beep,");
    mt_gotoxy(1, 3);
    mt_puts("stop at 2nd beep (expect 60.0 s)");
    delay_ms(2000);                     /* time to read the text and get ready */

    beep();
    /* delay_ms() takes an unsigned 16 bit number, at most 65535. The "u" tells the
     * compiler that 60000 is unsigned: without it 60000 does not fit in a signed
     * 16 bit int and the compiler warns "Constant is long". */
    delay_ms(60000u);
    beep();

    mt_gotoxy(1, 6);
    mt_puts("Now 440 Hz for a tuner app...");
    tone_on(NOTE_LA);
    delay_ms(5000);
    tone_off();
    mt_gotoxy(1, 8);
    mt_puts("Done. Press a key to reboot.");
    mt_getkey();
    return 0;
}
