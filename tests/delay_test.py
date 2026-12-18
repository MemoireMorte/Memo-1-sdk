#!/usr/bin/env python3
# Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
# SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
# See LICENSE (with the linking exception) and COPYING in the sdk folder.
"""delay_ms() must take 1000 cycles per millisecond (1 MHz). The emulator models VIA
timer 2, so this measures the real loop, cycle by cycle.

    python3 tests/delay_test.py          check the values in lib/delay.s
    python3 tests/delay_test.py --tune   search T2_COUNT and PAD, print the best
"""
import importlib.util, subprocess, sys, tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
SDK = HERE.parent
sys.path.insert(0, str(HERE))
import emu

spec = importlib.util.spec_from_file_location("build", SDK / "tools" / "build.py")
build = importlib.util.module_from_spec(spec)
spec.loader.exec_module(build)
build.CC65_DIR = build.cc65_data_dir()

HARNESS = """
        .segment "HEADER"
        .byte "DLTEST  "
        .segment "CODE"
        .import _delay_ms
        .export _main
_main:  lda #<MS
        ldx #>MS
        jsr _delay_ms
        rts
"""


def measure(defines, tmp, ms=20):
    """Period (cycles) between two timer starts, and the number of starts for 20 ms."""
    ca65, ld65 = build.tool("ca65"), build.tool("ld65")
    inc = ["-I", str(build.CC65_DIR / "asminc")]
    (tmp / "h.s").write_text(f"MS = {ms}\n" + HARNESS)
    subprocess.run([ca65, "--cpu", "65C02", "-o", tmp / "crt0.o", *inc, SDK / "lib" / "crt0.s"], check=True)
    subprocess.run([ca65, "--cpu", "65C02", "-o", tmp / "h.o", tmp / "h.s"], check=True)
    subprocess.run([ca65, "--cpu", "65C02", "-o", tmp / "d.o", *inc, *defines, SDK / "lib" / "delay.s"], check=True)
    subprocess.run([ld65, "-C", SDK / "cfg" / "memo1-cart.cfg", "--lib-path", build.CC65_DIR / "lib",
                    "-Ln", tmp / "x.lbl", "-o", tmp / "x.bin", tmp / "crt0.o", tmp / "h.o", tmp / "d.o", "none.lib"],
                   check=True)
    m = emu.Machine(str(tmp / "x.bin"), via_timer=True)
    assert m.run(), "did not finish"
    s = m.t2_starts
    gaps = [b - a for a, b in zip(s, s[1:])]
    return gaps, len(s)


def current(tmp):
    gaps, n = measure([], tmp)
    return gaps, n


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as d:
        tmp = Path(d)
        if "--tune" in sys.argv:
            best = None
            for count in range(930, 1000):
                gaps, n = measure(["-D", f"T2_COUNT={count}"], tmp)
                period = max(set(gaps), key=gaps.count)
                # largest period not above 1000: padding only adds cycles
                if period <= 1000 and (best is None or period > best[0]):
                    best = (period, count)
            period, count = best
            missing = 1000 - period
            print(f"T2_COUNT={count} gives {period} cycles; padding needed: {missing}")
            print("pad with NOPs (2 cycles each)" if missing % 2 == 0 else "odd padding needed: edit delay.s by hand")
            sys.exit(0)
        status = 0
        for ms in (1, 2, 20, 300):             # 300 crosses a 256 boundary (the borrow path)
            gaps, n = measure([], tmp, ms)
            # Every pass is 1000 cycles, except the one where the low byte of the counter
            # borrows (once per 256 ms): the longer bookkeeping shifts the poll phase and
            # that pass is 995. Accept exactly that, and require a mean within 0.01 %.
            mean = sum(gaps) / len(gaps) if gaps else 1000
            bad = [g for g in gaps if g not in (1000, 995)] + ([] if abs(mean - 1000) < 0.1 else ["mean"])
            print(f"delay_ms({ms}): {n} timer starts, gaps {sorted(set(gaps))}, mean {mean:.3f}",
                  "ok" if not bad else "FAIL")
            status |= bool(bad)
        sys.exit(status)
