/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/* console.c - serial input/output. */
#include <memo1.h>

/* Keyboard ring buffer, filled by the firmware IRQ handler (src/bios.s) */
#define RX_READ     MEMO1_REG(0x0000)
#define RX_WRITE    MEMO1_REG(0x0001)
#define RX_BUFFER   ((volatile uint8_t *)0x0300)
#define TX_EMPTY    0x10

uint16_t mt_entropy;

void mt_putraw(uint8_t c)
{
    ACIA_DATA = c;
    while (!(ACIA_STATUS & TX_EMPTY)) { }
}

void mt_putc(char c)
{
    if (c == '\n') {
        mt_putraw('\r');
    }
    mt_putraw((uint8_t)c);
}

void mt_puts(const char *s)
{
    while (*s) {
        mt_putc(*s++);
    }
}

void mt_putu(uint16_t value)
{
    static char digits[5];
    uint8_t n = 0;

    do {
        digits[n++] = '0' + (uint8_t)(value % 10);
        value /= 10;
    } while (value);
    while (n) {
        mt_putraw(digits[--n]);
    }
}

uint8_t mt_kbhit(void)
{
    ++mt_entropy;
    return RX_READ != RX_WRITE;
}

uint8_t mt_getraw(void)
{
    uint8_t c;

    while (!mt_kbhit()) { }
    c = RX_BUFFER[RX_READ];
    ++RX_READ;
    return c;
}

void mt_flush(void)
{
    RX_WRITE = RX_READ;
}
