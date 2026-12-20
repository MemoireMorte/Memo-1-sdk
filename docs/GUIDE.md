# Writing Memo-1 programs in C

*(Version française : [GUIDE.fr.md](GUIDE.fr.md))*

This guide takes you from nothing to a program running on a Memo-1, then explains
what the library gives you and where the limits are. You do not need to know 6502
assembly to follow it.

> Status: the Minitel console, keys, joystick, sound and `delay_ms` were checked on
> a real Memo-1 and a real Minitel 1B, built with a recent cc65 snapshot. Windows
> and cc65 2.18 have never been tried.

## 1. What you need

| Thing | Notes |
|---|---|
| **cc65** | the C compiler for 6502 chips. Version 2.19 or a recent snapshot is best. <https://cc65.github.io> |
| **Python 3.8+** | runs the build script |
| **This repository** | keep the `sdk` folder where it is: the tape step uses `../bin2memo1.py` |
| `pip install py65` | optional: an emulator, to test without hardware |
| a way to run the result | a ROM programmer for an 8 KB cartridge, or an audio cable to the tape input |

Install cc65:

* **Ubuntu / Debian / WSL**: `sudo apt install cc65`. Some releases ship an older
  cc65 (2.18) that has no `stdint.h`: the SDK then supplies a replacement
  automatically, but that case has never been run. A recent snapshot built from
  source (<https://github.com/cc65/cc65>) is what the author uses.
* **macOS**: `brew install cc65`
* **Windows**: download the snapshot zip from cc65.github.io, unzip it, and add its
  `bin` folder to `PATH`.

If cc65 lives somewhere unusual, tell the build script where. The folder to give
is the one that contains `asminc/`, `include/` and `lib/`. **Export** the
variable, or it is invisible to the script:

```bash
export CC65_HOME=/usr/local/cc65/share/cc65
```

## 2. Your first program

`examples/first.c`:

```c
#include <memo1.h>

MEMO1_PROGRAM("FIRST")          /* the name the boot menu shows, 8 characters at most */

int main(void)
{
    mt_init();                           /* clear the screen, hide the cursor      */
    mt_gotoxy(15, 10);                   /* column 15, row 10 (columns 1-40, rows 1-24) */
    mt_puts("Hello, Memo-1!");
    mt_gotoxy(4, 12);
    mt_puts("Press a key to go back to the menu");
    mt_getkey();                         /* wait for a key */
    return 0;                            /* back to the boot menu */
}
```

`MEMO1_PROGRAM` is required. It writes the 8 characters the boot menu prints next to
`4-`. Shorter names are padded with spaces. `main` returning reboots into the menu.

Build it (Linux, macOS, WSL):

```bash
cd sdk
python3 tools/build.py examples/first.c
```

On Windows: `build examples\first.c`.

You get two programs in `build/`:

| File | What it is |
|---|---|
| `first.cart.bin` | 8 KB image for a cartridge at `$A000` |
| `first.ram.bin`, `first.wav` | the same program loaded to RAM at `$0400`, and a tape recording of it |

`--only cart` or `--only ram` builds just one. `--size 4k` builds a 4 KB cartridge,
for use together with the tape extension (see section 6).

## 3. Test it without the hardware

```bash
pip install py65
python3 tests/emu.py build/first.cart.bin build/first.cart.lbl --keys x --keys-at _mt_getkey
```

This prints the exact bytes your program sends to the Minitel, and `finished: True`
if the program returned to the menu. The emulator is a 65C02 with 32 KB of RAM, the
serial port, the keyboard buffer, idle joysticks, and a VIA timer that is always
expired (so delays return at once). It does **not** play sound or show what the
Minitel would draw. `tests/snake_test.py` shows how to script keys and joystick
from Python to play a whole game.

## 4. Run it on the Memo-1

**Cartridge**: write `first.cart.bin` to an 8 KB ROM and fit it in the cartridge
slot. The boot menu shows `4- FIRST`. Press 4.

**Tape**: the Memo-1 reads KCS audio. At 300 baud a 1.5 KB program takes about a
minute, so a 4 KB program takes several. Use the cartridge for anything big.

1. Connect the audio output of your computer or phone to the cassette input.
2. At the boot menu press **3** (Binary tape), then **L** (Load).
3. Play `build/first.wav`. Wait for `Loaded.`
4. Press **R** to run it.

(Procedure from `kcs_tools.md`. RAM programs load at `$0400`, which is where
`first.ram.bin` starts, and the default entry point is the start address.)

## 5. What the library gives you

All of it is declared in `include/memo1.h`.

### Text and keys

| Call | Does |
|---|---|
| `mt_init()` | flush keys, clear screen, hide the cursor. **Call it first**: a cartridge and a tape program start from different screen states |
| `mt_puts(s)`, `mt_putc(c)` | print; `'\n'` becomes CR LF |
| `mt_putu(n)` | print an unsigned number, no `printf` needed |
| `mt_putraw(b)` | send one byte exactly as is |
| `mt_gotoxy(x, y)` | move the cursor, x = 1..40, y = 1..24 |
| `mt_cls()`, `mt_clear_eol()` | clear the screen; blank to the end of the row |
| `mt_rep(c, n)` | `n` copies of `c`, sent as 3 bytes |
| `mt_cursor(on)` | show or hide the cursor |
| `mt_kbhit()` | non zero if a key is waiting |
| `mt_getkey()` | wait for a key; decodes the Minitel special keys |
| `mt_getraw()` | wait for a raw byte, no decoding |
| `mt_flush()` | forget everything typed so far |
| `mt_readline(buf, size)` | line input with echo and CORRECTION |

`mt_getkey` returns plain ASCII for letters and digits, and these values for the
other keys (all checked on a real Minitel 1B):

| Constant | Value | Key |
|---|---|---|
| `MT_KEY_ENVOI` .. `MT_KEY_SUITE` | `0x81`..`0x88` | ENVOI, RETOUR, REPETITION, GUIDE, ANNULATION, SOMMAIRE, CORRECTION, SUITE |
| `MT_KEY_CONNEXION` | `0x99` | Connexion/Fin |
| `MT_KEY_UP/DOWN/RIGHT/LEFT` | `0x91 0x92 0x93 0x94` | arrows, after `mt_extended_keyboard(1)` |

### Screen attributes

`mt_color(c)` (`MT_BLACK`..`MT_WHITE`, shown as greys on a monochrome Minitel),
`mt_blink(on)`, `mt_double_size(on)` (from row 2 down), `mt_graphics(on)` with
`mt_putblocks(bits)` for 2x3 block graphics, `mt_lowercase(on)`,
`mt_scroll(on)`, `mt_extended_keyboard(on)`. The last three change the Minitel's
mode and make the library wait 300 ms for its answer. Do not call them in a loop.

`<stdio.h>` also works: `printf`, `puts` and `getchar` go through the Minitel.
`printf` costs about 2 KB.

### Joystick, sound, time

```c
#include <memo1.h>

MEMO1_PROGRAM("BEEPER")

int main(void)
{
    mt_init();
    for (;;) {
        uint8_t joy = joy_read(0);              /* a set bit means PRESSED */
        if (joy & JOY_FIRE)  tone_on(NOTE_LA);  /* 440 Hz, keeps playing   */
        else                 tone_off();
        if (joy == (JOY_FIRE | JOY_UP)) break;  /* fire + up: back to the menu */
        delay_ms(20);
    }
    return 0;
}
```

* `joy_read(port)`, port 0 or 1: `JOY_UP`, `JOY_DOWN`, `JOY_LEFT`, `JOY_RIGHT`, `JOY_FIRE`.
* `tone_on(period)` plays a square wave on the buzzer. `NOTE_DO`..`NOTE_SI` are the
  same values as BASIC's `TONE`: octave 3, 261 Hz to 494 Hz. A phone microphone will
  not read the same pitch as a scope across the buzzer: a piezo buzzer resonates near
  4 kHz and exaggerates a high harmonic.
* `delay_ms(n)` is cycle exact: 1000 cycles per millisecond at 1 MHz (60 s measured
  as 60.0 s on hardware). The wait runs on VIA timer 2, so it does not disturb tones.
* `mt_entropy` counts while you wait for keys: `srand(mt_entropy)` after a
  "press a key" screen gives a different game every time.

## 6. Where things are, and what is off limits

| Address | What | For your program |
|---|---|---|
| `$0000-$0001` | keyboard buffer pointers | **do not touch** |
| `$0002-$00FF` | zero page | the compiler uses it (about 26 bytes); the rest is free for asm |
| `$0100-$01FF` | the CPU stack (256 bytes) | see "recursion" below |
| `$0200-$03FF` | monitor line buffer, tape scratch, keyboard buffer | **do not touch** |
| `$0400-$7BFF` | RAM: your code (tape builds), data, the heap | about 30 KB |
| `$7C00-$7FFF` | the C stack (1 KB, grows down) | size set by `__STACKSIZE__` in `cfg/memo1-*.cfg` |
| `$8000-$800F` | VIA: joysticks, buzzer, timers | use the library |
| `$9000-$9003` | ACIA, the serial link to the Minitel | use the library |
| `$A000-$AFFF` | cartridge (first 4 KB) | |
| `$B000-$BFFF` | cartridge (last 4 KB) **or** the tape extension | |

An 8 KB cartridge covers `$A000-$BFFF`. The tape extension needs `$B000`, so with
both fitted use `--size 4k`.

### Limits worth knowing

* **Speed on the wire.** The Minitel link is 4800 baud: **480 characters per
  second**. Redrawing the whole 40x24 screen takes 2 seconds. Redraw only what
  changed, like `examples/snake.c`.
* **40 columns.** A string that reaches past column 40 wraps to the next row.
* **Recursion.** C needs a second stack. Return addresses use the CPU's 256 byte
  stack, so recursion deeper than about 100 calls corrupts memory. Use loops.
* **Speed of the code.** The compiled code is correct but slow: the same
  tape-timing routine takes 1747 cycles in C against 417 in hand written assembly.
  Anything with a hard timing requirement goes in assembly. `examples/asm_bridge/`
  shows how to call assembly from C, including a cycle exact one.
* **Hardware registers.** Declare anything the hardware changes `volatile`, as
  `memo1.h` does.

## 7. Under the hood, in short

When the boot menu starts a cartridge it jumps to `$A008` (the 8 bytes before are
the name). That is `lib/crt0.s`: the "C runtime zero", the code that runs before
`main`:

1. clear the decimal flag, which firmware code may have left set
2. set up the C stack pointer, `$8000`
3. set up the VIA for the joysticks and the buzzer
4. clear BSS (variables with no initial value) and copy DATA (variables with one)
   from the cartridge into RAM, then prepare the heap for `malloc`
5. flush the keyboard, then call `main`

When `main` returns, `crt0` resets the machine through the reset vector.

The cc65 compiler only has the three registers A, X and Y, so it keeps a
software stack for C variables and call arguments. The last argument travels in
A and X; earlier arguments are pushed. `lib/crt0.s` and `examples/asm_bridge/`
are short enough to read, and the comments explain every line.

## 8. When something goes wrong

| Message | Cause and fix |
|---|---|
| `Include file 'stdint.h' not found` | cc65 older than 2.19, or its folder was not found. Use `tools/build.py`, which finds cc65's folders and supplies a `stdint.h` when needed. |
| `Cannot open include file 'zeropage.inc'` | the compiler cannot find its own files. Set `CC65_HOME` (with `export`), see section 1. |
| `Unresolved external '_write'` | you linked by hand. End the `ld65` command with `memo1.lib none.lib memo1.lib none.lib`, as `build.py` does. |
| `Segment 'HEADER' overflows memory area` | the name in `MEMO1_PROGRAM` is longer than 8 characters. |
| `Duplicate external identifier` | two source files define the same name. |
| `no WAV: ../bin2memo1.py not found` | the SDK was moved out of the Memo-1 repository. The `.bin` files are still built. |
| a link error mentioning `sp` or `c_sp` | newer cc65 snapshots renamed the C stack pointer. `build.py` detects this and assembles with `-D HAS_C_SP`; this is the path used on the author's Memo-1. If you assemble `lib/crt0.s` by hand, add `-D HAS_C_SP` for those snapshots. |
| text lands in the wrong place | a string that reaches past column 40 wraps to the next row; check your `mt_gotoxy` columns. Start the program with `mt_init()`. |

## 9. License

GPL v3 or later with the GNU Classpath linking exception: programs you build with
this SDK can be under any license, including closed source. Modifications to the
SDK itself stay free. See `LICENSE` and `COPYING`. This covers the `sdk` folder, not
the firmware.
