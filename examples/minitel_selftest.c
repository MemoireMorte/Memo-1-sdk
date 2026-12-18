/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/*
 * minitel_selftest.c - shows every Minitel feature the library uses.
 *
 * Run it on a real Memo-1 and look at the screen: each section says what you should
 * see. It was checked on a real Minitel 1B; other models may differ (colours show
 * as grey levels on a monochrome one, for example). Finish with the keys test: it
 * prints the code of every key you press, which is how the key table of the
 * library was verified. ENVOI quits.
 *
 * Why it exists: a Minitel is a terminal with its own commands, and the library
 * does not check what it answers. Looking at the screen is the real test.
 */
#include <memo1.h>

MEMO1_PROGRAM("MT TEST ")

/* Eight colours. On a monochrome Minitel they are eight grey levels. */
static void colors(void)
{
    uint8_t c;
    mt_gotoxy(1, 3);
    mt_puts("colours (greys on a mono Minitel):");
    mt_gotoxy(1, 4);
    for (c = 0; c < 8; ++c) {
        mt_color(c);                    /* MT_BLACK (0) .. MT_WHITE (7) */
        mt_putraw(' ');
        mt_putc('0' + c);               /* the digit shows which colour is which */
        mt_putraw(' ');
    }
    mt_color(MT_WHITE);                 /* put the default back */
}

/* Character attributes: they stay on until switched off. */
static void attributes(void)
{
    mt_gotoxy(1, 6);
    mt_puts("blink: ");
    mt_blink(1); mt_puts("BLINKING"); mt_blink(0);
    mt_gotoxy(1, 8);
    mt_puts("double size below, 2 rows tall:");
    mt_gotoxy(1, 10);                   /* double size needs the row above: start from row 2 */
    mt_double_size(1); mt_puts("BIG"); mt_double_size(0);
}

/* Semi graphics: in this mode each character cell is a 2x3 block of "pixels", and
 * mt_putblocks() takes a number whose 6 low bits say which pixels are lit:
 *
 *        bit 0  bit 1
 *        bit 2  bit 3        so 0x3F = all six, 0x15 = left column,
 *        bit 4  bit 5        0x2A = right column, 0x03 = top row.
 */
static void graphics(void)
{
    mt_gotoxy(1, 13);
    mt_puts("semi graphics, should be 4 blocks:");
    mt_gotoxy(1, 14);
    mt_graphics(1);                     /* switch to the block character set */
    mt_putblocks(0x3F);                 /* all six pixels: full block          */
    mt_putblocks(0x15);                 /* left column                         */
    mt_putblocks(0x2A);                 /* right column                        */
    mt_putblocks(0x03);                 /* top row                             */
    mt_graphics(0);                     /* back to normal text */
}

/* Two commands that save bytes on the slow serial link. */
static void repeat(void)
{
    mt_gotoxy(1, 16);
    mt_puts("REP: 20 dashes on the next row");
    mt_gotoxy(1, 17);
    mt_rep('-', 20);                    /* sends '-' and a repeat code: 3 bytes, not 20 */
    mt_gotoxy(1, 18);
    mt_puts("CAN: next row should be just abc");
    mt_gotoxy(1, 19);
    mt_puts("abcdefghijkl");
    mt_gotoxy(4, 19);                   /* put the cursor after the 'c'... */
    mt_clear_eol();                     /* ...and blank the rest of the row */
}

/* Print the code mt_getkey() returns for each key. Letters give their ASCII code;
 * the function keys give MT_KEY_* codes from 0x81; the arrows 0x91..0x94. */
static void keys(void)
{
    uint8_t k;
    mt_gotoxy(1, 21);
    mt_puts("press keys, ENVOI quits:");
    for (;;) {
        k = mt_getkey();
        mt_gotoxy(1, 22);
        mt_puts("last key: 0x");
        /* Print k as two hex digits by indexing into a string: k >> 4 is the high
         * nibble (0..15), k & 15 the low one. No printf needed. */
        mt_putraw("0123456789ABCDEF"[k >> 4]);
        mt_putraw("0123456789ABCDEF"[k & 15]);
        mt_puts("   ");                 /* blank leftovers of a longer earlier line */
        if (k == MT_KEY_ENVOI) break;
    }
}

int main(void)
{
    mt_init();
    mt_lowercase(1);                    /* slow (300 ms): the library waits for the answer */
    mt_extended_keyboard(1);            /* arrows send ESC [ A..D instead of nothing */
    mt_cls();
    mt_gotoxy(1, 1);
    mt_puts("Memo-1 Minitel self test");
    colors();
    attributes();
    graphics();
    repeat();
    keys();
    return 0;
}
