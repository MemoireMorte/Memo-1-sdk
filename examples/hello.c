/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/*
 * hello.c - ask for a name and greet the user, using the standard C library.
 *
 * What it shows:
 *   - mt_readline(): line input with echo and the CORRECTION key
 *   - printf(), which works because lib/stdio.c connects it to the Minitel
 *
 * Cost: printf pulls in about 2 KB of code. The mt_* calls are much smaller, so
 * use them when space matters (an 8 KB cartridge fills up faster than you think).
 */
#include <stdio.h>
#include <memo1.h>

MEMO1_PROGRAM("HELLO C")                /* 7 characters: the 8th becomes a space */

int main(void)
{
    /* "static" puts the buffer in ordinary RAM instead of on the C stack, which
     * is only 1 KB and shared by every function call. */
    static char name[20];

    mt_cls();

    /* Lets the keyboard type lower case letters. This is a command to the Minitel
     * itself, and the library waits 300 ms for its answer: call it once at the
     * start, never in a loop. */
    mt_lowercase(1);

    mt_puts("Hello from C on the Memo-1!\n\n");     /* '\n' is sent as CR LF */
    mt_puts("What is your name? ");

    mt_cursor(1);                       /* show the cursor while the user types */
    mt_readline(name, sizeof name);     /* echoes keys; ENVOI or Return ends the line */
    mt_cursor(0);

    printf("\n\nNice to meet you, %s.\n", name);   /* printf costs ~2 KB */
    mt_puts("\nPress a key to reboot.");
    mt_getkey();
    return 0;                                      /* back to the menu */
}
