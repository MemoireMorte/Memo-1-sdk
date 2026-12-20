#!/usr/bin/env python3
# Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
# SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
# See LICENSE (with the linking exception) and COPYING in the sdk folder.
# emu.py - tiny Memo-1 emulator for testing SDK programs without hardware.
#
# What it models: a 65C02, 32 KB of RAM (powers up full of junk), the ROM or cartridge
# image from $A000 (writes ignored), the ACIA transmit side (every byte written to
# $9000 is captured, and the transmitter is always ready), and two parts of the VIA:
#   - the joystick ports: nothing pressed, unless a test sets Machine.joy
#   - timer 2, used by delay_ms(): always expired, so delays return at once, unless
#     a test passes via_timer=True, which makes it count cycles
# It does NOT model the rest of the VIA (timer 1, so no sound), the keyboard interrupt
# (keys are put straight into the firmware's buffer), or the Minitel, so it cannot test
# timing against real hardware, only instruction counts and cycle counts.
#
# Cycle counts: py65 charges the 65C02 BRA instruction 2 cycles instead of 3;
# step() corrects that. Still NOT modelled: the extra cycle when an indexed
# read (LDA abs,X / (zp),Y ...) crosses a page. A routine that avoids those,
# like the KCS half period, is counted exactly; others are a close estimate.
#
#   python3 emu.py game.bin game.lbl                run a cartridge
#   python3 emu.py game.bin game.lbl --time _kcs_half_1200
#   python3 emu.py game.ram.bin game.ram.lbl --base 0400 --entry 0400
#
# "Hostile" start (default): decimal flag set, hardware stack pointer at $05.
# A program that works from here does not depend on what ran before it.
# Use --clean for the state the firmware really leaves.
#
# Needs: pip install py65

import argparse
import re
import sys

from py65.devices.mpu65c02 import MPU
from py65.memory import ObservableMemory

FAKE_RESET = 0xF400          # where $FFFC points: reaching it means "program exited"
BRANCHES = {0x10, 0x30, 0x50, 0x70, 0x90, 0xB0, 0xD0, 0xF0, 0x80}


def read_labels(path):
    labels = {}
    for line in open(path):
        m = re.match(r'al ([0-9A-Fa-f]+) \.(\S+)', line)
        if m:
            labels[m.group(2)] = int(m.group(1), 16)
    return labels


class Machine:
    def __init__(self, image, base=0xA000, entry=0xA008, hostile=True, keys=b'', keys_at=None,
                 via_timer=False):
        self.data = bytearray([0xAA]) * 0x8000 + bytearray(0x8000)   # RAM = junk
        blob = open(image, 'rb').read()
        self.data[base:base + len(blob)] = blob
        self.data[0xFFFC], self.data[0xFFFD] = FAKE_RESET & 255, FAKE_RESET >> 8
        mem = ObservableMemory(subject=self.data)
        self.output = bytearray()
        self.port_writes = []                                  # $B000, the KCS port
        mem.subscribe_to_read([0x9001], lambda a: 0x10)        # ACIA: transmitter empty
        # VIA timer 2. Default: always expired (programs never wait). With via_timer=True
        # it counts: writing $8009 starts it, the flag shows N+2 cycles later (the 65C22
        # sets it at N+1.5; +-1 cycle of uncertainty = 0.0001 s per delay_ms step).
        self.via_timer, self.t2_low, self.t2_n, self.t2_start, self.t2_starts = via_timer, 0, 0, 0, []
        self._t = 0
        # Joystick ports: switches pull a line to ground, so nothing pressed reads $FF.
        # Tests set joy[0] / joy[1] (port A $8001, port B $8000).
        self.joy = [0xFF, 0xFF]
        mem.subscribe_to_read([0x8001], lambda a: self.joy[0])
        mem.subscribe_to_read([0x8000], lambda a: self.joy[1])
        self.hooks = {}          # address -> function(machine), called when pc reaches it
        mem.subscribe_to_read([0x800D], self._ifr)
        mem.subscribe_to_write([0x8008], lambda a, v: setattr(self, 't2_low', v))
        mem.subscribe_to_write([0x8009], self._t2_start)
        mem.subscribe_to_write([0x9000], lambda a, v: self.output.append(v))
        mem.subscribe_to_write([0xB000], lambda a, v: self.port_writes.append(v))
        mem.subscribe_to_write(range(0xA000, 0x10000), lambda a, v: self.data[a])  # ROM
        self.mpu = MPU(memory=mem, pc=entry)
        if hostile:
            self.mpu.sp = 0x05
            self.mpu.p |= self.mpu.DECIMAL
        self.keys, self.keys_at = bytes(keys), keys_at   # typed when pc reaches keys_at
        self.cycles = 0          # corrected count (see step)
        self.raw_cycles = 0      # what py65 reports on its own

    def _ifr(self, addr):
        if not self.via_timer:
            return 0x20
        # every VIA access we care about is a 4 cycle absolute instruction
        return 0x20 if (self._t + 4) - self.t2_start >= self.t2_n + 2 else 0x00

    def _t2_start(self, addr, value):
        self.t2_n = (value << 8) | self.t2_low
        self.t2_start = self._t + 4
        self.t2_starts.append(self.t2_start)

    def step(self):
        """Run one instruction. py65 may charge a taken branch as 2 cycles; the
        65C02 takes 3 (4 when the branch crosses a page), so we fix that here."""
        mpu, pc0 = self.mpu, self.mpu.pc
        self._t = self.cycles
        op, before = self.data[pc0], mpu.processorCycles
        mpu.step()
        spent = mpu.processorCycles - before
        self.raw_cycles += spent
        if op in BRANCHES:
            taken = op == 0x80 or mpu.pc != ((pc0 + 2) & 0xFFFF)
            if taken and spent == 2:
                spent += 1
                if (mpu.pc & 0xFF00) != ((pc0 + 2) & 0xFF00):
                    spent += 1
        self.cycles += spent
        return spent

    def type_keys(self, keys):
        """Put bytes in the firmware's keyboard ring buffer, like the IRQ handler does."""
        for b in keys:
            w = self.data[1]                      # WRITE_PTR
            self.data[0x300 + w] = b
            self.data[1] = (w + 1) & 0xFF

    def run(self, max_steps=3_000_000):
        for _ in range(max_steps):
            if self.mpu.pc == FAKE_RESET:
                return True
            if self.hooks and self.mpu.pc in self.hooks:
                self.hooks[self.mpu.pc](self)
            if self.keys and self.mpu.pc == self.keys_at:
                self.type_keys(self.keys)
                self.keys = b''
            self.step()
        return False


def time_call(image, labels, name, **kw):
    """Cycles from a JSR to `name` until it returns, JSR included."""
    m = Machine(image, **kw)
    started = False
    for _ in range(3_000_000):
        if not started and m.mpu.pc == labels[name]:
            sp = m.mpu.sp
            ret = ((m.data[0x100 + ((sp + 2) & 255)] << 8) | m.data[0x100 + ((sp + 1) & 255)]) + 1
            started, m.cycles, m.raw_cycles = True, 0, 0
        elif started and m.mpu.pc == ret:
            return m.cycles + 6, m.raw_cycles + 6          # + the caller's JSR
        m.step()
    raise SystemExit(f"{name} never returned")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('image')
    ap.add_argument('labels')
    ap.add_argument('--base', default='A000', help='where the image is loaded (hex)')
    ap.add_argument('--entry', default='A008', help='first instruction (hex)')
    ap.add_argument('--clean', action='store_true', help='start like the firmware leaves the CPU')
    ap.add_argument('--time', action='append', default=[], metavar='LABEL', help='time a called routine')
    ap.add_argument('--keys', default='', help='keystrokes to type, with \\r \\x13A style escapes')
    ap.add_argument('--keys-at', default='_main', metavar='LABEL', help='type them when this label is reached')
    a = ap.parse_args()
    kw = dict(base=int(a.base, 16), entry=int(a.entry, 16), hostile=not a.clean)
    labels = read_labels(a.labels)

    typed = dict(keys=a.keys.encode('latin1').decode('unicode_escape').encode('latin1'),
                 keys_at=labels.get(a.keys_at))
    m = Machine(a.image, **kw, **typed)
    finished = m.run()
    print(f"output  : {m.output.decode('latin1')!r}")
    print(f"finished: {finished}   cycles: {m.cycles} (py65 alone says {m.raw_cycles})")
    if m.port_writes:
        print(f"KCS port: {[hex(v) for v in m.port_writes[:8]]}")
    for name in a.time:
        c, raw = time_call(a.image, labels, name, **kw)
        print(f"{name}: {c} cycles per call (py65 alone says {raw})")
    return 0 if finished else 1


if __name__ == '__main__':
    sys.exit(main())
