/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/* stdio.c - lets printf(), puts(), getchar() talk to the Minitel. */
#include <memo1.h>
#include <unistd.h>

int __fastcall__ write(int fd, const void *buf, unsigned count)
{
    const char *p = buf;
    unsigned n = count;

    (void)fd;
    while (n) {
        mt_putc(*p++);
        --n;
    }
    return count;
}

/* cc65's stdio wants one line at a time */
int __fastcall__ read(int fd, void *buf, unsigned count)
{
    char *p = buf;
    unsigned n = 0;
    uint8_t c;

    (void)fd;
    while (n < count) {
        c = mt_getraw();
        if (c == '\r') c = '\n';
        mt_putc(c);
        p[n++] = c;
        if (c == '\n') break;
    }
    return n;
}
