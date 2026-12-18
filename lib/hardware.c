/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/* hardware.c - joystick, sound, time. */
#include <memo1.h>

uint8_t joy_read(uint8_t port)
{
    uint8_t bits = port ? VIA_PORTB : VIA_PORTA;
    return (uint8_t)(~bits) & 0x1F;       /* switches pull the line to ground */
}

void tone_on(uint16_t period)
{
    VIA_T1CL = (uint8_t)period;
    VIA_T1CH = (uint8_t)(period >> 8);    /* writing the high byte starts it */
    VIA_ACR = 0xC0;                       /* free running, output on PB7     */
}

void tone_off(void)
{
    VIA_ACR = 0;
}

/* delay_ms() is in delay.s: it must be cycle exact */
