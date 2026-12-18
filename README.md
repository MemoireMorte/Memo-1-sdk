# Memo-1 C SDK

Write programs for the Memo-1 in C with [cc65](https://cc65.github.io), as an 8 KB
cartridge (`$A000`) or as a program loaded from tape (`$0400`). The drivers talk to
the hardware directly, so moving to the Memo-2 means writing new drivers, not new
programs.

**Start with [docs/GUIDE.md](docs/GUIDE.md)** (English) or **[docs/GUIDE.fr.md](docs/GUIDE.fr.md)** (français).

```bash
cd sdk
python3 tools/build.py examples/first.c        # Windows: build examples\first.c
```

This gives `build/first.cart.bin` (cartridge image), `build/first.ram.bin` and
`build/first.wav` (tape).

License: GPL v3 or later plus a linking exception (the GNU Classpath exception), so
programs built with the SDK can use any license. See `LICENSE` and `COPYING`. It
covers the `sdk` folder only, not the firmware.

## What is in here

| Path | What |
|---|---|
| `docs/GUIDE.md`, `docs/GUIDE.fr.md` | the guide in English and French: install, first program, API, memory map, troubleshooting |
| `include/memo1.h` | the whole API |
| `lib/` | `crt0.s` (startup code), console, keys, screen, stdio, hardware, `delay.s` |
| `cfg/` | linker configurations: cartridge and RAM |
| `tools/build.py`, `build.cmd` | the build script, and its Windows wrapper |
| `examples/` | `first`, `hello`, `joytone`, `snake`, `minitel_selftest`, `timing_test`, `asm_bridge/` |
| `tests/` | an emulator (`emu.py`, needs `pip install py65`) and the tests below |

## Tests

```bash
pip install py65
python3 tests/run_minitel_test.py   # every Minitel code, byte for byte, and key decoding
python3 tests/delay_test.py         # delay_ms is 1000 cycles per millisecond
python3 tests/snake_test.py 5 letters   # a bot plays snake (also: arrows, joystick)
python3 tests/guide_check.py        # every program in the guide compiles
python3 tools/build.py tests/startup_test.c --only cart      # startup code: DATA, BSS, C stack
python3 tests/emu.py build/startup_test.cart.bin build/startup_test.cart.lbl --clean   # expect: RODATA 05 00 s7FF0 18 06
```

## What has been checked, and how

On a real Memo-1 with a real Minitel 1B: Minitel output (colours, blink, double size,
semi-graphics, repeat, clear to end of row), all function keys and the arrows, both
joystick ports, sound (440 Hz on a scope), `delay_ms` (60.0 s measured over 60 s), the
startup code built with a cc65 snapshot that uses `c_sp`.

In the emulator only: `printf` and `readline`, `snake.c` (a bot plays it), the asm
bridge, startup behaviour from a hostile CPU state.

Builds but not run on hardware: `--size 4k`. Not confirmed: Windows (`build.cmd`), cc65 2.18, a RAM program loaded from
tape with the final build script, the Memo-2.

Requirements: cc65 (2.19 or a recent snapshot), Python 3.8+. See the guide.
