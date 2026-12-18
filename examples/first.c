/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/*
 * first.c - your first Memo-1 program.
 *
 * It clears the Minitel screen, prints a message, waits for a key, and returns
 * to the boot menu. Read docs/GUIDE.md to build it and run it.
 *
 *   python3 tools/build.py examples/first.c
 */
#include <memo1.h>               /* the whole Memo-1 API: screen, keys, joystick, sound, time */

/* Every program starts with this line. It puts 8 characters in front of the code:
 * the boot menu prints them next to "4-" when this program is in the cartridge.
 * Shorter names are padded with spaces. Tape (RAM) builds simply ignore it. */
MEMO1_PROGRAM("FIRST")

int main(void)
{
    /* The Minitel keeps its screen from whatever ran before. mt_init() makes the
     * start predictable: it drops keys typed earlier, clears the screen and hides
     * the cursor. Call it first in every program. */
    mt_init();

    /* The screen is 40 columns by 24 rows, both counted from 1. */
    mt_gotoxy(15, 10);                   /* column 15, row 10 */
    mt_puts("Hello, Memo-1!");
    mt_gotoxy(10, 12);
    mt_puts("Press a key to go back to the menu");

    mt_getkey();                         /* wait here until a key is pressed */

    return 0;                            /* leaving main() reboots into the boot menu */
}
