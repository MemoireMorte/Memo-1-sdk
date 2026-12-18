#!/usr/bin/env python3
# Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
# SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
# See LICENSE (with the linking exception) and COPYING in the sdk folder.
"""Build tests/minitel_test.c and check, byte for byte, what the Minitel would receive."""
import subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import emu

sdk = Path(__file__).resolve().parent.parent
subprocess.run([sys.executable, sdk / "tools" / "build.py", sdk / "tests" / "minitel_test.c", "--only", "cart"], check=True)
img, lbl = sdk / "build" / "minitel_test.cart.bin", sdk / "build" / "minitel_test.cart.lbl"
labels = emu.read_labels(str(lbl))
keys = b"x\x13A\x1b[A"           # x, SEP A, ESC [ A
m = emu.Machine(str(img), keys=keys, keys_at=labels["_mt_getkey"])
assert m.run(), "program did not exit"
out = bytes(m.output)
parts = {}
cur = None
i = 0
while i < len(out):
    if out[i] == 0xF0:
        cur = chr(out[i + 1]); parts[cur] = bytearray(); i += 2
    else:
        parts[cur].append(out[i]); i += 1
expect = {
 'A': b"\x0c",
 'B': b"\x1f\x43\x45",
 'C': b"\x1b\x41",
 'D': b"\x1b\x48\x1b\x49",
 'E': b"\x1b\x4f\x1b\x4c",
 'F': b"\x0e\x35\x6a\x7f\x0f",
 'G': b"\x11\x14",
 'H': b"-\x12\x44\x18",
 'I': b"\r\n1234" + b"0",
 'J': b"\x0c\x14",
 'K': b"x\x81\x91",
}
bad = 0
for k, v in expect.items():
    got = bytes(parts.get(k, b""))
    ok = got == v
    bad += not ok
    print(("ok  " if ok else "FAIL"), k, got.hex(" "), "" if ok else f"expected {v.hex(' ')}")
sys.exit(1 if bad else 0)
