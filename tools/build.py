#!/usr/bin/env python3
# Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
# SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
# See LICENSE (with the linking exception) and COPYING in the sdk folder.
"""Build a Memo-1 C program (Windows, Linux, macOS).

    python tools/build.py examples/hello.c            cartridge + tape WAV
    python tools/build.py examples/snake.c --size 4k  4 KB cartridge
    python tools/build.py main.c other.c helper.s -o mygame

Needs cc65 in the PATH, or CC65_HOME pointing at its folder.
"""
import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

SDK = Path(__file__).resolve().parent.parent
BUILD = SDK / "build"
RAM_START = "0400"


def tool(name):
    home = os.environ.get("CC65_HOME")
    if home:
        for candidate in (Path(home) / "bin" / name, Path(home) / "bin" / f"{name}.exe"):
            if candidate.exists():
                return str(candidate)
    found = shutil.which(name)
    if not found:
        sys.exit(f"{name} not found: install cc65 (https://cc65.github.io) "
                 "and add its bin folder to PATH, or set CC65_HOME")
    return found


def cc65_data_dir():
    """Folder holding cc65's asminc/, include/ and lib/. Installs differ (distribution
    packages, a zip unpacked somewhere, CC65_HOME): look in the usual places."""
    candidates = []
    if os.environ.get("CC65_HOME"):
        candidates.append(Path(os.environ["CC65_HOME"]))
    for name in ("ca65", "cc65", "ld65"):
        found = shutil.which(name)
        if found:
            real = Path(found).resolve()
            candidates += [real.parent.parent, real.parent.parent / "share" / "cc65"]
    candidates += [d / "share" / "cc65" for d in list(candidates)]
    candidates += [Path("/usr/share/cc65"), Path("/usr/local/share/cc65"),
                   Path("/opt/cc65"), Path.home() / "cc65"]
    # a prefix of its own, like /usr/local/cc65/share/cc65 or /opt/cc65-2.19/share/cc65
    for root in ("/usr/local", "/opt", str(Path.home())):
        candidates += sorted(Path(root).glob("*/share/cc65"))
        candidates += sorted(Path(root).glob("*/share/cc65*"))
    for d in candidates:
        if (d / "asminc" / "zeropage.inc").exists():
            return d
    sys.exit("cannot find cc65's asminc/zeropage.inc. Find it with:\n"
             "    find / -name zeropage.inc 2>/dev/null\n"
             "then set CC65_HOME to the folder that contains asminc/, include/ and lib/ "
             "(for /usr/share/cc65/asminc/zeropage.inc that is /usr/share/cc65)")


CC65_DIR = None


def compat_include():
    """cc65 older than 2.19 has no stdint.h: then (and only then) use ours."""
    if (CC65_DIR / "include" / "stdint.h").exists():
        return []
    return ["-I", SDK / "include" / "compat"]


def run(*args):
    result = subprocess.run([str(a) for a in args])
    if result.returncode:
        sys.exit(result.returncode)


def stack_symbol_flags():
    """cc65 > 2.19 calls its stack pointer c_sp instead of sp."""
    probe = BUILD / "probe.c"
    probe.write_text("void f(char a, char b) { (void)a; (void)b; }\n")
    asm = BUILD / "probe.s"
    run(tool("cc65"), "-t", "none", "-o", asm, probe)
    return ["-D", "HAS_C_SP"] if "c_sp" in asm.read_text() else []


def compile_one(source):
    source = Path(source)
    # bridge.c and bridge.s must not both become bridge.o
    obj = BUILD / f"{source.stem}.{source.suffix[1:]}.o"
    if source.suffix == ".c":
        asm = BUILD / f"{source.stem}.c.s"
        run(tool("cc65"), "-t", "none", "--cpu", "65C02", "-Oirs",
            "-I", SDK / "include", *compat_include(), "-I", CC65_DIR / "include", "-o", asm, source)
        run(tool("ca65"), "--cpu", "65C02", "-I", CC65_DIR / "asminc", "-o", obj, asm)
    else:
        flags = stack_symbol_flags() if source.name == "crt0.s" else []
        run(tool("ca65"), "--cpu", "65C02", "-I", CC65_DIR / "asminc", *flags, "-o", obj, source)
    return obj


def fix_menu_name(path, data):
    """The boot menu prints the first 8 bytes of a cartridge as its name. The compiler
    pads a short name with 0 bytes, which would be sent to the Minitel: pad with
    spaces instead, and refuse anything the menu could not show. (A name longer than 8
    characters never gets here: it does not fit in MENUNAME, see cfg/memo1-cart.cfg.)"""
    if data[:8] == b"\xff" * 8:                  # the fill value: nothing was linked there
        sys.exit('no menu name: add MEMO1_PROGRAM("NAME") to one of the source files')
    name = bytes(0x20 if b == 0 else b for b in data[:8])
    if any(not 0x20 <= b < 0x7F for b in name):
        sys.exit(f"menu name {data[:8]!r} must be plain ASCII, 8 characters at most")
    path.write_bytes(name + data[8:])
    return name + data[8:]


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("sources", nargs="+")
    parser.add_argument("-o", "--name", help="output name (default: first source)")
    parser.add_argument("--size", choices=["8k", "4k"], default="8k", help="cartridge size")
    parser.add_argument("--only", choices=["cart", "ram"], help="build one target only")
    args = parser.parse_args()
    name = args.name or Path(args.sources[0]).stem
    BUILD.mkdir(exist_ok=True)
    global CC65_DIR
    CC65_DIR = cc65_data_dir()

    crt0 = compile_one(SDK / "lib" / "crt0.s")
    lib = BUILD / "memo1.lib"
    lib.unlink(missing_ok=True)
    run(tool("ar65"), "a", lib, *[compile_one(s) for s in
                            sorted((SDK / "lib").glob("*.c")) +
                            [s for s in sorted((SDK / "lib").glob("*.s")) if s.name != "crt0.s"]])
    objects = [compile_one(s) for s in args.sources]

    for target in ([args.only] if args.only else ["cart", "ram"]):
        out = BUILD / f"{name}.{target}.bin"
        extra = ["-D", "__CARTSIZE__=$1000"] if target == "cart" and args.size == "4k" else []
        run(tool("ld65"), "-C", SDK / "cfg" / f"memo1-{target}.cfg", *extra,
            "--lib-path", CC65_DIR / "lib", "-o", out, "-m", BUILD / f"{name}.{target}.map",
            "-Ln", BUILD / f"{name}.{target}.lbl",
            # ld65 reads each library once, in order. printf() in none.lib needs write()
            # and read() from ours, which needs none.lib in turn: list both twice.
            # Ours goes first, because none.lib has a joy_read() too. (--start-group
            # would say this better, but ld65 crashes when a program uses nothing from lib.)
            crt0, *objects, lib, "none.lib", lib, "none.lib")
        data = out.read_bytes()
        if target == "cart":
            data = fix_menu_name(out, data)
            used = len(data.rstrip(b"\xff"))
            print(f"cartridge : {out.name}  {used}/{len(data)} bytes used")
        else:
            print(f"RAM       : {out.name}  {len(data)} bytes, load at ${RAM_START}")
            encoder = SDK.parent / "bin2memo1.py"
            if encoder.exists():
                run(sys.executable, encoder, "--bin", out, "--start", RAM_START,
                    "--out", BUILD / f"{name}.wav")
            else:
                print("            no WAV: ../bin2memo1.py not found (update your clone)")


if __name__ == "__main__":
    main()
