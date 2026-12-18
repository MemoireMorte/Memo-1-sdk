/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/*
 * joytone.c - joystick, sound and screen attributes.
 *
 * Move an @ around the screen with a joystick. Hold FIRE while moving sideways and
 * the buzzer plays a note that depends on the column, so sweeping across the screen
 * plays the scale again and again. FIRE + UP together quits.
 *
 * What it shows:
 *   - joy_read(): which switches are closed (a set bit means pressed)
 *   - tone_on() / tone_off(): the buzzer, driven by VIA timer 1
 *   - delay_ms(): a cycle exact pause, which sets the speed of the game
 *   - redrawing only what changed, because the Minitel link is slow
 */
#include <memo1.h>

MEMO1_PROGRAM("JOYTONE")

/* The seven notes of the C major scale, octave 3 (261 Hz to 494 Hz). "const" keeps
 * the table in the cartridge instead of copying it into RAM at start. */
static const uint16_t scale[] = {
    NOTE_DO, NOTE_RE, NOTE_MI, NOTE_FA, NOTE_SOL, NOTE_LA, NOTE_SI
};

int main(void)
{
    /* Position of the @ (x = column 1..40, y = row 1..24) and the joystick state. */
    uint8_t x = 20, y = 12, joy, old_x, old_y;

    mt_cls();
    mt_gotoxy(12, 2);
    mt_double_size(1);                  /* attributes stay on until switched off: the */
    mt_puts("JOYTONE");                 /* title is twice as big (and 2 rows tall)... */
    mt_double_size(0);                  /* ...and everything after it is normal again */
    mt_gotoxy(1, 24);
    mt_puts("Move: joystick 0   Quit: FIRE+UP");

    for (;;) {
        /* One byte, five switches: JOY_UP, JOY_DOWN, JOY_LEFT, JOY_RIGHT, JOY_FIRE.
         * Port 0 here; use joy_read(1) for the other connector. */
        joy = joy_read(0);

        /* Comparing the whole byte means "FIRE and UP, and nothing else". */
        if (joy == (JOY_FIRE | JOY_UP)) break;

        old_x = x;
        old_y = y;
        if ((joy & JOY_LEFT)  && x > 1)  --x;      /* stay inside the screen */
        if ((joy & JOY_RIGHT) && x < 40) ++x;
        if ((joy & JOY_UP)    && y > 4)  --y;      /* the rows above 4 are kept for the title */
        if ((joy & JOY_DOWN)  && y < 22) ++y;      /* row 24 holds the help line */

        /* tone_on() starts a square wave that keeps playing by itself, with no
         * further work for the CPU. It plays until tone_off(). */
        if (joy & JOY_FIRE) tone_on(scale[x % 7]);
        else                tone_off();

        /* The Minitel link carries 480 characters per second: redrawing the whole
         * screen every step would take two seconds. Erase the old @ and draw the
         * new one: about 8 bytes, 17 ms. */
        mt_gotoxy(old_x, old_y);
        mt_putraw(' ');
        mt_gotoxy(x, y);
        mt_putraw('@');

        delay_ms(80);                   /* the game speed: about 10 moves per second, counting the redraw */
    }
    tone_off();                         /* never leave the buzzer running on exit */
    return 0;
}
