/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
#include <stdint.h>
#include <memo1.h>

MEMO1_PROGRAM("LESSON2")

uint8_t counter = 5;                 /* DATA   : has a starting value        */
uint8_t zeroed;                      /* BSS    : no value, must read as 0    */
const char msg[] = "RODATA ";        /* RODATA : never changes               */

static void out(uint8_t c) { ACIA_DATA = c; }

static void hex(uint8_t v)
{
    static const char digit[] = "0123456789ABCDEF";
    out(digit[v >> 4]);
    out(digit[v & 15]);
}

static uint8_t fact(uint8_t n)       /* recursion lives on the C stack */
{
    uint8_t here;                    /* a local: lives on the C stack */
    if (n < 2) {
        out('s'); hex((uint16_t)&here >> 8); hex((uint8_t)(uint16_t)&here); out(' ');
        return 1;
    }
    return n * fact(n - 1);
}

int main(void)
{
    const char *p = msg;
    while (*p) out(*p++);
    hex(counter);  out(' ');
    hex(zeroed);   out(' ');
    hex(fact(4));  out(' ');
    ++counter;                       /* DATA is writable */
    hex(counter);
    return 0;
}
