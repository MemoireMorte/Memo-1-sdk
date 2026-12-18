#!/usr/bin/env python3
# Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
# SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
# See LICENSE (with the linking exception) and COPYING in the sdk folder.
"""Compiles every complete C program in the guides (docs/GUIDE.md and docs/GUIDE.fr.md: the
```c blocks that start with #include <memo1.h>), and checks that the first program of each guide
has the same code as examples/first.c (comments and spacing are ignored, so the French guide
can have French comments). The guides must never show code that does not build.

    python3 tests/guide_check.py
"""
import re, subprocess, sys, tempfile
from pathlib import Path

SDK = Path(__file__).resolve().parent.parent


def code_only(src):
    """Source without comments, with all whitespace runs squeezed: what the compiler sees."""
    src = re.sub(r"/\*.*?\*/", " ", src, flags=re.S)
    src = re.sub(r"//[^\n]*", " ", src)
    return re.sub(r"\s+", " ", src).strip()


first = (SDK / "examples" / "first.c").read_text()
reference = code_only(first[first.index("#include <memo1.h>"):])
status = 0
for guide in ("GUIDE.md", "GUIDE.fr.md"):
    path = SDK / "docs" / guide
    if not path.exists():
        print(f"{guide}: MISSING")
        status = 1
        continue
    blocks = [b for b in re.findall(r"```c\n(.*?)```", path.read_text(), re.S)
              if b.lstrip().startswith("#include <memo1.h>")]
    with tempfile.TemporaryDirectory() as d:
        for i, code in enumerate(blocks, 1):
            src = Path(d) / f"guide{i}.c"
            src.write_text(code)
            r = subprocess.run([sys.executable, SDK / "tools" / "build.py", src, "--only", "cart"],
                               capture_output=True, text=True)
            print(f"{guide} block {i}: {'ok' if r.returncode == 0 else 'FAIL'}")
            if r.returncode:
                print(r.stdout + r.stderr)
                status = 1
    if not blocks or code_only(blocks[0]) != reference:
        print(f"FAIL: the first program in {guide} differs from examples/first.c")
        status = 1
    else:
        print(f"{guide}: first program matches examples/first.c")
sys.exit(status)
