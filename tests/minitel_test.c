/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/* Emulator test: every Minitel code the library sends, and the key decoder.
 * Run: python3 tests/run_minitel_test.py */
#include <memo1.h>
MEMO1_PROGRAM("MTTEST  ")

static void mark(char c) { mt_putraw(0xF0); mt_putraw(c); }   /* section marker */

int main(void)
{
    uint8_t k;
    mark('A'); mt_cls();
    mark('B'); mt_gotoxy(5, 3);
    mark('C'); mt_color(MT_RED);
    mark('D'); mt_blink(1); mt_blink(0);
    mark('E'); mt_double_size(1); mt_double_size(0);
    mark('F'); mt_graphics(1); mt_putblocks(0x15); mt_putblocks(0x2A); mt_putblocks(0x3F); mt_graphics(0);
    mark('G'); mt_cursor(1); mt_cursor(0);
    mark('H'); mt_rep('-', 5); mt_clear_eol();
    mark('I'); mt_putc('\n'); mt_putu(1234); mt_putu(0);
    mark('J'); mt_init();
    mark('K');
    k = mt_getkey(); mt_putraw(k);      /* typed: 'x'            */
    k = mt_getkey(); mt_putraw(k);      /* typed: SEP 'A' ...    */
    k = mt_getkey(); mt_putraw(k);      /* typed: ESC [ A        */
    return 0;
}
