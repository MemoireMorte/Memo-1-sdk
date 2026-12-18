/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/*
 * memo1.h - C support library for the Memo-1 (W65C02S @ 1 MHz, Minitel 1B)
 */
#ifndef MEMO1_H
#define MEMO1_H

#include <stdint.h>

/* ------------------------------------------------------------------ hardware */
#define MEMO1_REG(addr)  (*(volatile uint8_t *)(addr))

#define VIA_PORTB   MEMO1_REG(0x8000)   /* joystick 1 (bits 0-4), speaker (bit 7) */
#define VIA_PORTA   MEMO1_REG(0x8001)   /* joystick 0 (bits 0-4) */
#define VIA_DDRB    MEMO1_REG(0x8002)
#define VIA_DDRA    MEMO1_REG(0x8003)
#define VIA_T1CL    MEMO1_REG(0x8004)
#define VIA_T1CH    MEMO1_REG(0x8005)
#define VIA_T2CL    MEMO1_REG(0x8008)
#define VIA_T2CH    MEMO1_REG(0x8009)
#define VIA_ACR     MEMO1_REG(0x800B)
#define VIA_IFR     MEMO1_REG(0x800D)

#define ACIA_DATA   MEMO1_REG(0x9000)
#define ACIA_STATUS MEMO1_REG(0x9001)

/* ------------------------------------------------------------------- program */

/* Every program starts with this line. The name (8 characters max) is what
 * the boot menu shows for a cartridge; tools/build.py pads a shorter name with
 * spaces and refuses anything that is not plain ASCII (the menu treats a first
 * byte of $A0 as "no cartridge"). RAM builds ignore the name. */
#define MEMO1_PROGRAM(name)                                   \
    _Pragma("rodata-name (push, \"HEADER\")")                 \
    const char memo1_name[8] = name;                          \
    _Pragma("rodata-name (pop)")

/* Leave the program and reboot to the Memo-1 menu (same as RESET). */
void memo1_exit(void);

/* ------------------------------------------------------------------- console */
void    mt_putraw(uint8_t c);          /* one byte to the Minitel, untouched   */
void    mt_putc(char c);               /* like mt_putraw, '\n' becomes CR LF   */
void    mt_puts(const char *s);        /* string, no newline added             */
void    mt_putu(uint16_t value);       /* unsigned decimal, no printf needed   */

uint8_t mt_kbhit(void);                /* non zero if a byte is waiting        */
uint8_t mt_getraw(void);               /* wait for one byte, no echo           */
uint8_t mt_getkey(void);               /* wait for a key, decodes special keys */
void    mt_flush(void);                /* drop everything received             */
/* Line input with echo and correction. size includes the final 0. */
uint8_t mt_readline(char *buffer, uint8_t size);

/* values returned by mt_getkey() for the Minitel function keys and arrows
 * (all confirmed on a real Minitel 1B, December 2026) */
#define MT_KEY_ENVOI       0x81
#define MT_KEY_RETOUR      0x82
#define MT_KEY_REPETITION  0x83
#define MT_KEY_GUIDE       0x84
#define MT_KEY_ANNULATION  0x85
#define MT_KEY_SOMMAIRE    0x86
#define MT_KEY_CORRECTION  0x87
#define MT_KEY_SUITE       0x88
#define MT_KEY_CONNEXION   0x99        /* Connexion/Fin, sent as SEP 'Y'       */
#define MT_KEY_UP          0x91        /* arrows need mt_extended_keyboard(1)  */
#define MT_KEY_DOWN        0x92
#define MT_KEY_RIGHT       0x93
#define MT_KEY_LEFT        0x94

/* -------------------------------------------------------------------- screen */
/* 40 columns x 24 rows, both starting at 1.
 * The serial line carries 480 characters per second (4800 baud, 10 bits each):
 * a whole screen takes 2 seconds, so redraw only what changed. */
void mt_cls(void);
void mt_gotoxy(uint8_t x, uint8_t y);  /* x 1-40, y 1-24                       */
void mt_cursor(uint8_t on);
void mt_init(void);                    /* drop pending keys, clear the screen, cursor
                                          off. Call it first: the cartridge and the
                                          tape paths leave the terminal differently */
void mt_clear_eol(void);               /* blank from the cursor to the end of the row */
void mt_rep(char c, uint8_t count);    /* count copies of c using 3 bytes, 1..64      */
/* every string must fit in 40 columns: text past the edge wraps to the next row */
void mt_scroll(uint8_t on);            /* 1 = roll mode, 0 = page mode         */
void mt_lowercase(uint8_t on);
void mt_extended_keyboard(uint8_t on);

/* Attributes (videotex mode). Colours show as grey levels on most Minitels. */
void mt_color(uint8_t color);          /* 0..7, see below                      */
void mt_blink(uint8_t on);
void mt_double_size(uint8_t on);       /* use from row 2 downwards             */

#define MT_BLACK   0
#define MT_RED     1
#define MT_GREEN   2
#define MT_YELLOW  3
#define MT_BLUE    4
#define MT_MAGENTA 5
#define MT_CYAN    6
#define MT_WHITE   7

/* Semi graphics: each character cell is a 2x3 block of "pixels".
 * bits: 0 1 / 2 3 / 4 5   (top left is bit 0) */
void mt_graphics(uint8_t on);
void mt_putblocks(uint8_t pattern6);   /* only meaningful in graphics mode     */

/* ------------------------------------------------------------------ joystick */
#define JOY_UP    0x01
#define JOY_DOWN  0x02
#define JOY_LEFT  0x04
#define JOY_RIGHT 0x08
#define JOY_FIRE  0x10

/* port 0 or 1. A set bit means PRESSED (BASIC's JOY() is the inverse). */
uint8_t joy_read(uint8_t port);

/* --------------------------------------------------------------- sound, time */
/* period values for tone_on(), same table as BASIC's TONE */
#define NOTE_DO   1911
#define NOTE_DOS  1808
#define NOTE_RE   1702
#define NOTE_RES  1607
#define NOTE_MI   1517
#define NOTE_FA   1432
#define NOTE_FAS  1350
#define NOTE_SOL  1275
#define NOTE_SOLS 1203
#define NOTE_LA   1136
#define NOTE_LAS  1073
#define NOTE_SI   1010

void tone_on(uint16_t period);         /* square wave, keeps playing           */
void tone_off(void);
void delay_ms(uint16_t ms);            /* uses VIA timer 2                     */

/* A counter that runs while waiting for keys: a cheap seed for srand(). */
extern uint16_t mt_entropy;

#endif
