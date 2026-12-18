/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/*
 * stdint.h - fixed-width types for old cc65 (2.18 and earlier have no stdint.h).
 * Found first because tools/build.py passes -I sdk/include. cc65 types are:
 * char 8 bits, int and short 16 bits, long 32 bits.
 */
#ifndef MEMO1_STDINT_H
#define MEMO1_STDINT_H

typedef signed char        int8_t;
typedef unsigned char      uint8_t;
typedef short              int16_t;
typedef unsigned short     uint16_t;
typedef long               int32_t;
typedef unsigned long      uint32_t;
typedef int                intptr_t;
typedef unsigned int       uintptr_t;

#endif
