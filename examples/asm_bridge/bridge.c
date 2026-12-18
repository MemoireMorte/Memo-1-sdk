/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/*
 * bridge.c - calling assembly routines from C (the C half; see bridge.s).
 *
 * Why mix the two? C is quick to write but about 4 times slower than assembly.
 * Most of a program does not need speed, and the few loops that do can be written
 * in assembly and called like ordinary functions. Here bridge.s provides:
 *
 *   acia_put   send one byte to the Minitel   (argument passed in a register)
 *   poke16     write a byte at any address    (two arguments)
 *   sum8       add up an array of bytes       (pointer in, 16 bit result out)
 *   kcs_*      a cycle exact 1200 Hz half period, as used for the tape signal
 *
 * Expected output on the Minitel:  42 0168 01
 *   0x42 = the byte poke16() wrote and C read back
 *   0x0168 = 10+20+30+200+100 = 360, computed by sum8()
 *   0x01 = the KCS output level after one toggle
 */
#include <stdint.h>
#include <memo1.h>
MEMO1_PROGRAM("BRIDGE  ")

/* Declarations of the assembly routines. The C compiler does not look inside
 * bridge.s: it only needs to know how to pass the arguments.
 *
 * cc65 calling convention in one paragraph: the LAST argument travels in the
 * registers (A = low byte, X = high byte); earlier arguments are pushed on the C
 * stack and the callee removes them. A 16 bit result comes back in A (low) and
 * X (high). A function's name is "_name" in assembly. __fastcall__ makes a
 * one-argument function take its argument in A/X too, so assembly and C agree. */
void     __fastcall__ acia_put(uint8_t c);              /* c in A */
void     poke16(uint16_t addr, uint8_t value);          /* value in A, addr on the C stack */
uint16_t sum8(const uint8_t *p, uint8_t n);             /* n in A, p on the C stack; returns A/X */
void     kcs_init(void);
void     kcs_half_1200(void);
uint8_t  kcs_level(void);

/* The array to add up. 10+20+30+200+100 = 360 = $0168, which does not fit in a
 * byte: that is why sum8() returns 16 bits. */
static const uint8_t data[] = { 10, 20, 30, 200, 100 };

/* Print a byte as two hex digits straight to the Minitel, through the assembly
 * routine (no printf, no mt_* needed). The digits come from a lookup string. */
static void hex8(uint8_t v)
{
    static const char d[] = "0123456789ABCDEF";
    acia_put(d[v >> 4]);                /* high nibble */
    acia_put(d[v & 15]);                /* low nibble */
}

/* The same job as _kcs_half_1200 in bridge.s, written in C, only to compare the
 * speed. Each line costs many cycles because cc65 works with 16 bit integers and
 * a software stack; the empty loop alone costs about 20 cycles per turn. Measured
 * on the emulator: 1747 cycles instead of 417, so C cannot make a 1200 Hz signal
 * in the tape loop but the assembly version can. */
void c_half_1200(void)
{
    static uint8_t state;
    uint8_t i;
    state ^= 1;                                     /* flip the output bit */
    *(volatile uint8_t *)0xB000 = state;            /* volatile: the write must really happen */
    for (i = 0; i < 76; ++i) { }                    /* waiting, one turn at a time */
}

int main(void)
{
    uint16_t s;

    /* 1. A routine with two arguments. */
    poke16(0x0500, 0x42);
    hex8(*(volatile uint8_t *)0x0500);  acia_put(' ');      /* read it back: "42" */

    /* 2. A routine that takes a pointer and returns 16 bits. */
    s = sum8(data, sizeof data);
    hex8(s >> 8); hex8((uint8_t)s);     acia_put(' ');      /* "0168" */

    /* 3. The cycle exact routine: toggle the output, then ask for its level. */
    kcs_init();
    kcs_half_1200();
    hex8(kcs_level());                                      /* "01" */

    c_half_1200();                      /* only so the emulator can time it */
    return 0;
}
