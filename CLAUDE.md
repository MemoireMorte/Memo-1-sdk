# Memo-1 C SDK

C SDK (cc65) for the Memo-1, a homebrew W65C02S computer at 1 MHz with 32 KB of RAM
that uses a Minitel 1B as its terminal. One source builds two targets: a cartridge
(ROM at `$A000`) and a tape program (RAM at `$0400`, as a KCS WAV).

User documentation: `docs/GUIDE.md` (API, memory map, troubleshooting). The whole API
is in `include/memo1.h`. This file covers what you need to change the SDK safely.

## Commands

Run from `sdk/`. Needs cc65, Python 3.8+, and `pip install py65` for the emulator.

```bash
python3 tools/build.py examples/first.c              # cartridge + RAM + WAV, into build/
python3 tools/build.py main.c other.c helper.s -o mygame
#   --only cart|ram    one target       --size 4k    4 KB cartridge

# run in the emulator: prints the bytes sent to the Minitel, exit code 0 if main returned
python3 tests/emu.py build/first.cart.bin build/first.cart.lbl --keys x --keys-at _mt_getkey
python3 tests/emu.py build/first.ram.bin build/first.ram.lbl --base 0400 --entry 0400 --keys x --keys-at _mt_getkey
#   --time _label      cycles per call  --clean      start from the state the firmware leaves
```

Use `--keys-at _mt_getkey`: the default (`_main`) types the keys before `mt_init()`,
which flushes them. `--keys` accepts escapes such as `\r`, `\x13A` (ENVOI), `\x1b[A` (up).

Tests (there is no runner or CI; each exits non-zero on failure except the last one,
whose output you compare yourself):

```bash
python3 tests/run_minitel_test.py                # every Minitel code byte for byte, key decoding
python3 tests/delay_test.py                      # delay_ms = 1000 cycles/ms (--tune to retune)
python3 tests/snake_test.py 5 letters            # bot plays snake; also: arrows, joystick
python3 tests/guide_check.py                     # programs in both guides build, match first.c
python3 tools/build.py tests/startup_test.c --only cart && \
python3 tests/emu.py build/startup_test.cart.bin build/startup_test.cart.lbl
#   expect: RODATA 05 00 s7FF0 18 06             (with and without --clean)
```

Do not run builds or tests concurrently in the same tree (`delay_test.py` excepted):
every build recompiles the library into the shared `build/`. To parallelise, copy `sdk/`
elsewhere with `bin2memo1.py` in its parent folder.

| Changed | Run |
|---|---|
| `lib/screen.c`, `lib/console.c`, `lib/keys.c` | `run_minitel_test.py` (extend it for new codes), `snake_test.py` |
| `lib/crt0.s`, `cfg/*` | startup test, then `emu.py` on both a cart and a RAM build |
| `lib/delay.s` | `delay_test.py` |
| `examples/first.c`, either guide | `guide_check.py` |
| `tools/build.py` | all of them, plus `--size 4k` and `examples/asm_bridge/bridge.c` + `bridge.s` |

## Layout

- `lib/crt0.s`: startup and exit, shared by both targets. `lib/*.c`, `lib/delay.s`: drivers.
  Every `.c` and `.s` in `lib/` goes into `memo1.lib` automatically.
- `cfg/memo1-cart.cfg`, `cfg/memo1-ram.cfg`: ld65 configurations.
- `tools/build.py`: the only build path; `build.cmd` is its Windows wrapper.
- `tests/emu.py`: 65C02 emulator, also imported by the other tests.
- `include/compat/stdint.h`: used only when the installed cc65 has no `stdint.h`.
- `build/`: generated, git-ignored. Never edit it.

## Contract with the firmware

The firmware is in `../src` (`start_menu.s`, `bios.s`, `minitel.s`, `read_write.s`,
`kcs.s`, `defines_memo.s`). The SDK copies none of its code and calls no ROM routine; it
relies only on this:

- **Cartridge header**: `$A000-$A007` is the menu name, sent raw to the Minitel. The menu
  does `JMP $A008`, so `STARTUP` must land exactly there. A first byte of `$A0` means
  "no cartridge".
- **Tape**: loads at `$0400`, and the default entry point is the load address, so `STARTUP`
  must come first in RAM. `HEADER` is discarded.
- **Keyboard**: the ROM IRQ handler fills a 256 byte ring at `$0300`; `$00` is the read
  pointer, `$01` the write pointer. Interrupts must stay enabled for keys to arrive.
- **No user interrupts**: the IRQ vector is in ROM with no RAM hook, and the handler treats
  every IRQ as a received byte. Do not enable VIA interrupts; poll flags as `delay.s` does.
- **Exit**: `crt0` jumps through `($FFFC)`, so a full reset returns to the menu.
- **Entry state differs by path**: from the menu the cursor is off and the screen cleared;
  from tape the cursor is on and menu text remains. That is why `mt_init()` exists.

| Address | Use |
|---|---|
| `$00-$01` | keyboard pointers, off limits |
| `$02-$FF` | zero page: cc65 runtime (about 26 bytes), then free |
| `$0200-$03FF` | firmware scratch and keyboard ring, off limits |
| `$0400-$7BFF` | code (RAM build), DATA, BSS |
| `$7C00-$7FFF` | C stack, `__STACKSIZE__` = 1 KB, top `$8000` |
| `$8000` | VIA: PB0-4 joystick 1, PB7 buzzer; PA0-4 joystick 0; T1 = tone, T2 = `delay_ms` |
| `$9000` | ACIA (6551) to the Minitel, 4800 baud 7E1 |
| `$A000-$BFFF` | cartridge; the tape extension owns `$B000`, hence `--size 4k` |

## Writing code for this machine

- The Minitel link carries 480 characters/s; a full redraw takes 2 s. Redraw only changes.
- 40 columns x 24 rows, counted from 1. Text past column 40 wraps. The emulator does not
  flag this: check that column + length - 1 <= 40.
- `mt_scroll`, `mt_lowercase` and `mt_extended_keyboard` each block for 300 ms and drop
  pending keys. Arrow keys need `mt_extended_keyboard(1)`.
- `joy_read()`: a set bit means pressed (the inverse of BASIC's `JOY()`).
- Prefer `uint8_t`, `static` buffers over large locals, and `const` tables (they stay in
  ROM). `printf` costs about 2 KB; use `mt_puts` and `mt_putu`. Avoid deep recursion: the
  CPU stack is 256 bytes.
- Hard timing goes in assembly. cc65 passes the last argument in A/X and earlier ones on
  the C stack, which the callee pops. See `examples/asm_bridge/`.
- In assembly that uses the C stack pointer, newer cc65 calls it `c_sp`, older `sp`.
  `build.py` detects which and passes `-D HAS_C_SP`, but only when assembling `crt0.s`.

## Build traps

- `MEMO1_PROGRAM("NAME")` goes in exactly one source file, 8 characters at most. cc65 itself
  accepts a longer name; the link then fails with "Segment 'HEADER' overflows memory area".
  Keep the separate 8 byte `MENUNAME` area in `memo1-cart.cfg`: it is what catches this and
  what keeps `STARTUP` at `$A008`.
- `crt0.s` must call `initlib` after `copydata`: without it `malloc` always returns NULL.
- `memo1.lib` and `none.lib` depend on each other (`printf` needs our `write()`), so `build.py`
  lists both twice, ours first because `none.lib` has its own `joy_read`. Do not replace this
  with `--start-group`: ld65 crashes when a program uses nothing from `memo1.lib`.
- Objects are named after the file name only, so two sources with the same name in
  different folders overwrite each other.
- `delay_test.py` prints "Symbol 'sp' is deprecated" with recent cc65 snapshots: harmless.

## Known issues (reproduced 2026-12-19; remove each one when fixed)

- **Guide section 4 (tape) omits two keypresses**, according to `../src/read_write.s`: any
  key after "Press PLAY then any key", and Return at `Entry: $` after R. Not ENVOI there:
  it sends `$13 'A'`, and the `A` is taken as a hex digit.
- The `initlib` call in `crt0.s` and the `MENUNAME` area have run in the emulator only. README's
  hardware check of the startup code predates them.

## What the emulator cannot tell you

It does not model sound, what the Minitel displays, the real keyboard interrupt, or serial
timing (the transmitter is always ready). VIA timer 2 reads as always expired, so delays
return at once, unless a test passes `via_timer=True`. Label emulator results as such.

README's "What has been checked, and how" separates what ran on real hardware from what ran
only in the emulator. Never move an item to the hardware list without the author confirming
it. Not confirmed there: Windows, cc65 2.18, `--size 4k` on hardware, a tape program built
with the final build script, the Memo-2.

## Conventions

- **Docs are bilingual.** Any change to `docs/GUIDE.md` also goes into `docs/GUIDE.fr.md`,
  and `README.md` holds English and French in one file. The first program in each guide must
  match `examples/first.c` (comments may differ).
- Every source file starts with the copyright and
  `SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0` header.
  Do not copy firmware code into the SDK: `../src` has its own, different license.
- Public functions are `mt_*` (Minitel), `joy_*`, `tone_*`, `delay_ms`, `memo1_exit`.
  Hardware access belongs in `lib/`, so that a Memo-2 port needs new drivers, not new programs.
- Examples teach: they are heavily commented and say why, not only what.
- The tape step runs `../bin2memo1.py`. Without it the `.bin` files are still built.
- The parent `README.md` is out of date on the boot menu. In `start_menu.s`: 1 Wozmon,
  2 BASIC, 3 binary tape, 4 cartridge, A about, R BASIC warm start.
