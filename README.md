# Memo-1 C SDK

*(Version française plus bas : [Français](#sdk-c-pour-le-memo-1))*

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

`snake.c` also runs on the real machine (also played by a bot in the emulator).

In the emulator only: `printf` and `readline`, the asm bridge, startup behaviour
from a hostile CPU state.

Builds but not run on hardware: `--size 4k`. Not confirmed: Windows (`build.cmd`), cc65
2.18, a RAM program loaded from tape with the final build script, the Memo-2.

Requirements: cc65 (2.19 or a recent snapshot), Python 3.8+. See the guide.


---

# SDK C pour le Memo-1

*(English version above: [English](#memo-1-c-sdk))*

Écrivez des programmes C pour le Memo-1 avec [cc65](https://cc65.github.io), sous
forme de cartouche de 8 Ko (`$A000`) ou de programme chargé depuis une cassette
(`$0400`). Les pilotes parlent directement au matériel : passer au Memo-2 demandera
d'écrire de nouveaux pilotes, pas de nouveaux programmes.

**Commencez par [docs/GUIDE.fr.md](docs/GUIDE.fr.md)** (français) ou [docs/GUIDE.md](docs/GUIDE.md) (English).

```bash
cd sdk
python3 tools/build.py examples/first.c        # Windows : build examples\first.c
```

Cela produit `build/first.cart.bin` (image de cartouche), `build/first.ram.bin` et
`build/first.wav` (cassette).

Licence : GPL v3 ou ultérieure plus une exception de liaison (l'exception GNU
Classpath) : les programmes construits avec le SDK peuvent avoir n'importe quelle
licence. Voir `LICENSE` et `COPYING`. Elle ne couvre que le dossier `sdk`, pas le
firmware.

## Contenu

| Chemin | Quoi |
|---|---|
| `docs/GUIDE.md`, `docs/GUIDE.fr.md` | le guide en anglais et en français : installation, premier programme, API, plan mémoire, dépannage |
| `include/memo1.h` | toute l'API |
| `lib/` | `crt0.s` (code de démarrage), console, touches, écran, stdio, matériel, `delay.s` |
| `cfg/` | configurations de l'éditeur de liens : cartouche et RAM |
| `tools/build.py`, `build.cmd` | le script de construction, et son enveloppe Windows |
| `examples/` | `first`, `hello`, `joytone`, `snake`, `minitel_selftest`, `timing_test`, `asm_bridge/` |
| `tests/` | un émulateur (`emu.py`, nécessite `pip install py65`) et les tests ci-dessous |

## Tests

```bash
pip install py65
python3 tests/run_minitel_test.py   # chaque code Minitel, octet par octet, et le décodage des touches
python3 tests/delay_test.py         # delay_ms vaut 1000 cycles par milliseconde
python3 tests/snake_test.py 5 letters   # un robot joue à snake (aussi : arrows, joystick)
python3 tests/guide_check.py        # tous les programmes des guides compilent
python3 tools/build.py tests/startup_test.c --only cart      # code de démarrage : DATA, BSS, pile C
python3 tests/emu.py build/startup_test.cart.bin build/startup_test.cart.lbl --clean   # attendu : RODATA 05 00 s7FF0 18 06
```

## Ce qui a été vérifié, et comment

Sur un vrai Memo-1 avec un vrai Minitel 1B : la sortie Minitel (couleurs,
clignotement, double taille, semi-graphique, répétition, effacement en fin de
ligne), toutes les touches de fonction et les flèches, les deux ports joystick, le
son (440 Hz à l'oscilloscope), `delay_ms` (60,0 s mesurées sur 60 s), le code de
démarrage construit avec un snapshot de cc65 qui utilise `c_sp`. `snake.c` tourne
aussi sur la vraie machine (et un robot y joue dans l'émulateur).

Dans l'émulateur seulement : `printf` et `readline`, le pont assembleur, le
comportement au démarrage depuis un état hostile du processeur.

Se construit mais n'a pas tourné sur le matériel : `--size 4k`. Non confirmés :
Windows (`build.cmd`), cc65 2.18, un programme RAM chargé depuis la cassette avec le
script de construction final, le Memo-2.

Prérequis : cc65 (2.19 ou un snapshot récent), Python 3.8+. Voir le guide.
