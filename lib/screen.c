/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/* screen.c - Minitel videotex control. */
#include <memo1.h>

#define ESC   0x1B
#define PRO2  0x3A
#define PRO3  0x3B
#define START 0x69
#define STOP  0x6A

void mt_cls(void)                 { mt_putraw(0x0C); }
void mt_cursor(uint8_t on)        { mt_putraw(on ? 0x11 : 0x14); }
void mt_graphics(uint8_t on)      { mt_putraw(on ? 0x0E : 0x0F); }

void mt_gotoxy(uint8_t x, uint8_t y)
{
    mt_putraw(0x1F);              /* US row column */
    mt_putraw(0x40 + y);
    mt_putraw(0x40 + x);
}

static void escape(uint8_t c)
{
    mt_putraw(ESC);
    mt_putraw(c);
}

void mt_color(uint8_t color)      { escape(0x40 + (color & 7)); }
void mt_blink(uint8_t on)         { escape(on ? 0x48 : 0x49); }
void mt_double_size(uint8_t on)   { escape(on ? 0x4F : 0x4C); }

void mt_putblocks(uint8_t p)
{
    /* G1 set: bits 0-4 stay, bit 5 of the pattern moves to bit 6 */
    mt_putraw(0x20 | (p & 0x1F) | ((p & 0x20) << 1));
}

/* Protocol commands: the Minitel needs time, then answers. Drop the answer. */
static void settle(void)
{
    delay_ms(300);
    mt_flush();
}

static void protocol2(uint8_t action, uint8_t what)
{
    escape(PRO2);
    mt_putraw(action);
    mt_putraw(what);
    settle();
}

void mt_scroll(uint8_t on)        { protocol2(on ? START : STOP, 0x43); }
void mt_lowercase(uint8_t on)     { protocol2(on ? START : STOP, 0x45); }

void mt_extended_keyboard(uint8_t on)
{
    escape(PRO3);
    mt_putraw(on ? START : STOP);
    mt_putraw(0x59);              /* keyboard */
    mt_putraw(0x41);              /* extended */
    settle();
}

/* The cartridge path leaves the cursor off and the screen cleared, the tape path
 * leaves the cursor on and the menu text on screen: make both the same. */
void mt_init(void)
{
    mt_flush();
    mt_cls();
    mt_cursor(0);
}

/* CAN: blanks the rest of the row (confirmed on a real Minitel) */
void mt_clear_eol(void)
{
    mt_putraw(0x18);
}

/* REP (0x12) followed by 0x40+n repeats the previous character n more times
 * (confirmed on a real Minitel) */
void mt_rep(char c, uint8_t count)
{
    if (!count) return;
    if (count > 64) count = 64;
    mt_putraw((uint8_t)c);
    if (count > 1) {
        mt_putraw(0x12);
        mt_putraw(0x40 + count - 1);
    }
}
