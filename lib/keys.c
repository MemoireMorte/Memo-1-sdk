/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/* keys.c - special keys and line input. */
#include <memo1.h>

#define SEP 0x13    /* prefix of the Minitel function keys */
#define ESC 0x1B

uint8_t mt_getkey(void)
{
    uint8_t c = mt_getraw();

    if (c == SEP) {                         /* SEP 'A'..'H' */
        c = mt_getraw();
        return (uint8_t)(c - 'A' + MT_KEY_ENVOI);
    }
    if (c == ESC) {                         /* ESC [ 'A'..'D' */
        delay_ms(10);
        if (!mt_kbhit()) return ESC;
        c = mt_getraw();
        if (c != '[') return c;
        c = mt_getraw();
        return (uint8_t)(c - 'A' + MT_KEY_UP);
    }
    return c;
}

uint8_t mt_readline(char *buffer, uint8_t size)
{
    uint8_t length = 0;
    uint8_t key;

    for (;;) {
        key = mt_getkey();
        if (key == '\r' || key == MT_KEY_ENVOI) break;
        if (key == MT_KEY_CORRECTION || key == 0x08 || key == 0x7F) {
            if (length) {
                --length;
                mt_puts("\b \b");
            }
        } else if (key >= ' ' && key < 0x7F && length < size - 1) {
            buffer[length++] = key;
            mt_putraw(key);
        }
    }
    buffer[length] = 0;
    return length;
}
