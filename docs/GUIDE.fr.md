# Écrire des programmes C pour le Memo-1

*(English version: [GUIDE.md](GUIDE.md))*

Ce guide vous mène de zéro à un programme qui tourne sur un Memo-1, puis explique
ce que la bibliothèque offre et où sont les limites. Vous n'avez pas besoin de
connaître l'assembleur 6502 pour le suivre.

> État : la console Minitel, les touches, le joystick, le son et `delay_ms` ont été
> vérifiés sur un vrai Memo-1 et un vrai Minitel 1B, avec un cc65 récent (snapshot).
> Windows et cc65 2.18 n'ont jamais été essayés.

## 1. Ce qu'il vous faut

| Élément | Remarques |
|---|---|
| **cc65** | le compilateur C pour les processeurs 6502. La version 2.19 ou un snapshot récent est préférable. <https://cc65.github.io> |
| **Python 3.8+** | exécute le script de construction |
| **Ce dépôt** | laissez le dossier `sdk` à sa place : l'étape cassette utilise `../bin2memo1.py` |
| `pip install py65` | facultatif : un émulateur, pour tester sans matériel |
| un moyen d'utiliser le résultat | un programmateur de ROM pour une cartouche de 8 Ko, ou un câble audio vers l'entrée cassette |

Installer cc65 :

* **Ubuntu / Debian / WSL** : `sudo apt install cc65`. Certaines versions fournissent
  un cc65 ancien (2.18) sans `stdint.h` : le SDK fournit alors un remplaçant
  automatiquement, mais ce cas n'a jamais été exécuté. Un snapshot récent compilé
  depuis les sources (<https://github.com/cc65/cc65>) est ce qu'utilise l'auteur.
* **macOS** : `brew install cc65`
* **Windows** : téléchargez le zip du snapshot sur cc65.github.io, décompressez-le,
  et ajoutez son dossier `bin` au `PATH`.

Si cc65 est installé à un endroit inhabituel, indiquez-le au script de construction.
Le dossier à donner est celui qui contient `asminc/`, `include/` et `lib/`.
**Exportez** la variable, sinon le script ne la voit pas :

```bash
export CC65_HOME=/usr/local/cc65/share/cc65
```

## 2. Votre premier programme

`examples/first.c` :

```c
#include <memo1.h>

MEMO1_PROGRAM("FIRST")          /* le nom affiché par le menu de démarrage, 8 caractères au plus */

int main(void)
{
    mt_init();                           /* efface l'écran, cache le curseur       */
    mt_gotoxy(15, 10);                   /* colonne 15, ligne 10 (colonnes 1-40, lignes 1-24) */
    mt_puts("Hello, Memo-1!");
    mt_gotoxy(4, 12);
    mt_puts("Press a key to go back to the menu");
    mt_getkey();                         /* attend une touche */
    return 0;                            /* retour au menu de démarrage */
}
```

`MEMO1_PROGRAM` est obligatoire. Il écrit les 8 caractères que le menu de démarrage
affiche à côté de `4-`. Les noms plus courts sont complétés par des espaces. Quand
`main` se termine, la machine redémarre sur le menu.

Construisez-le (Linux, macOS, WSL) :

```bash
cd sdk
python3 tools/build.py examples/first.c
```

Sous Windows : `build examples\first.c`.

Vous obtenez deux programmes dans `build/` :

| Fichier | Ce que c'est |
|---|---|
| `first.cart.bin` | image de 8 Ko pour une cartouche à `$A000` |
| `first.ram.bin`, `first.wav` | le même programme chargé en RAM à `$0400`, et son enregistrement sur cassette |

`--only cart` ou `--only ram` ne construit que l'un des deux. `--size 4k` construit
une cartouche de 4 Ko, à utiliser avec l'extension cassette (voir section 6).

## 3. Le tester sans le matériel

```bash
pip install py65
python3 tests/emu.py build/first.cart.bin build/first.cart.lbl --keys x --keys-at _mt_getkey
```

Cela affiche les octets exacts que votre programme envoie au Minitel, et
`finished: True` si le programme est revenu au menu. L'émulateur est un 65C02 avec
32 Ko de RAM, le port série, le tampon clavier, des joysticks au repos, et un
timer du VIA toujours expiré (les délais reviennent donc immédiatement). Il ne
joue **pas** de son et ne montre pas ce que le Minitel afficherait.
`tests/snake_test.py` montre comment piloter touches et joystick depuis Python pour
jouer toute une partie.

## 4. L'exécuter sur le Memo-1

**Cartouche** : écrivez `first.cart.bin` dans une ROM de 8 Ko et placez-la dans le
logement de cartouche. Le menu affiche `4- FIRST`. Appuyez sur 4.

**Cassette** : le Memo-1 lit de l'audio KCS. À 300 bauds, un programme de 1,5 Ko
prend environ une minute, donc un programme de 4 Ko en prend plusieurs. Utilisez la
cartouche pour tout ce qui est gros.

1. Reliez la sortie audio de votre ordinateur ou téléphone à l'entrée cassette.
2. Au menu de démarrage, appuyez sur **3** (Binary tape), puis **L** (Load).
3. Lancez la lecture de `build/first.wav`. Attendez `Loaded.`
4. Appuyez sur **R** pour l'exécuter.

(Procédure tirée de `kcs_tools.md`. Les programmes en RAM se chargent à `$0400`,
où commence `first.ram.bin`, et le point d'entrée par défaut est l'adresse de début.)

## 5. Ce que la bibliothèque offre

Tout est déclaré dans `include/memo1.h`.

### Texte et touches

| Appel | Effet |
|---|---|
| `mt_init()` | vide les touches, efface l'écran, cache le curseur. **À appeler en premier** : une cartouche et un programme cassette partent d'états d'écran différents |
| `mt_puts(s)`, `mt_putc(c)` | affichent ; `'\n'` devient CR LF |
| `mt_putu(n)` | affiche un nombre non signé, sans `printf` |
| `mt_putraw(b)` | envoie un octet tel quel |
| `mt_gotoxy(x, y)` | déplace le curseur, x = 1..40, y = 1..24 |
| `mt_cls()`, `mt_clear_eol()` | efface l'écran ; efface jusqu'à la fin de la ligne |
| `mt_rep(c, n)` | `n` copies de `c`, envoyées en 3 octets |
| `mt_cursor(on)` | montre ou cache le curseur |
| `mt_kbhit()` | non nul si une touche attend |
| `mt_getkey()` | attend une touche ; décode les touches spéciales du Minitel |
| `mt_getraw()` | attend un octet brut, sans décodage |
| `mt_flush()` | oublie tout ce qui a été tapé jusque-là |
| `mt_readline(buf, size)` | saisie d'une ligne avec écho et CORRECTION |

`mt_getkey` renvoie de l'ASCII pour les lettres et chiffres, et ces valeurs pour
les autres touches (toutes vérifiées sur un vrai Minitel 1B) :

| Constante | Valeur | Touche |
|---|---|---|
| `MT_KEY_ENVOI` .. `MT_KEY_SUITE` | `0x81`..`0x88` | ENVOI, RETOUR, REPETITION, GUIDE, ANNULATION, SOMMAIRE, CORRECTION, SUITE |
| `MT_KEY_CONNEXION` | `0x99` | Connexion/Fin |
| `MT_KEY_UP/DOWN/RIGHT/LEFT` | `0x91 0x92 0x93 0x94` | flèches, après `mt_extended_keyboard(1)` |

### Attributs d'écran

`mt_color(c)` (`MT_BLACK`..`MT_WHITE`, rendus en gris sur un Minitel monochrome),
`mt_blink(on)`, `mt_double_size(on)` (à partir de la ligne 2), `mt_graphics(on)` avec
`mt_putblocks(bits)` pour les graphiques en blocs 2x3, `mt_lowercase(on)`,
`mt_scroll(on)`, `mt_extended_keyboard(on)`. Les trois dernières changent le mode
du Minitel et font attendre 300 ms sa réponse à la bibliothèque. Ne les appelez
pas dans une boucle.

`<stdio.h>` fonctionne aussi : `printf`, `puts` et `getchar` passent par le Minitel.
`printf` coûte environ 2 Ko.

### Joystick, son, temps

```c
#include <memo1.h>

MEMO1_PROGRAM("BEEPER")

int main(void)
{
    mt_init();
    for (;;) {
        uint8_t joy = joy_read(0);              /* un bit à 1 signifie APPUYÉ */
        if (joy & JOY_FIRE)  tone_on(NOTE_LA);  /* 440 Hz, continue de sonner */
        else                 tone_off();
        if (joy == (JOY_FIRE | JOY_UP)) break;  /* tir + haut : retour au menu */
        delay_ms(20);
    }
    return 0;
}
```

* `joy_read(port)`, port 0 ou 1 : `JOY_UP`, `JOY_DOWN`, `JOY_LEFT`, `JOY_RIGHT`, `JOY_FIRE`.
* `tone_on(période)` joue un signal carré sur le buzzer. `NOTE_DO`..`NOTE_SI` ont les
  mêmes valeurs que le `TONE` du BASIC : octave 3, de 261 Hz à 494 Hz. Le micro d'un
  téléphone ne lira pas la même hauteur qu'un oscilloscope sur le buzzer : un buzzer
  piézo résonne vers 4 kHz et exagère une harmonique élevée.
* `delay_ms(n)` est exact au cycle : 1000 cycles par milliseconde à 1 MHz (60 s
  mesurées à 60,0 s sur le matériel). L'attente utilise le timer 2 du VIA, elle ne
  perturbe donc pas les sons.
* `mt_entropy` compte pendant que vous attendez une touche : `srand(mt_entropy)`
  après un écran « appuyez sur une touche » donne une partie différente à chaque fois.

## 6. Où sont les choses, et ce qui est interdit

| Adresse | Quoi | Pour votre programme |
|---|---|---|
| `$0000-$0001` | pointeurs du tampon clavier | **ne pas toucher** |
| `$0002-$00FF` | page zéro | le compilateur l'utilise (environ 26 octets) ; le reste est libre pour l'assembleur |
| `$0100-$01FF` | la pile du processeur (256 octets) | voir « récursion » plus bas |
| `$0200-$03FF` | tampon de ligne du moniteur, zone de travail cassette, tampon clavier | **ne pas toucher** |
| `$0400-$7BFF` | RAM : votre code (versions cassette), données, tas | environ 30 Ko |
| `$7C00-$7FFF` | la pile C (1 Ko, croît vers le bas) | taille fixée par `__STACKSIZE__` dans `cfg/memo1-*.cfg` |
| `$8000-$800F` | VIA : joysticks, buzzer, timers | utilisez la bibliothèque |
| `$9000-$9003` | ACIA, la liaison série vers le Minitel | utilisez la bibliothèque |
| `$A000-$AFFF` | cartouche (premiers 4 Ko) | |
| `$B000-$BFFF` | cartouche (derniers 4 Ko) **ou** l'extension cassette | |

Une cartouche de 8 Ko couvre `$A000-$BFFF`. L'extension cassette a besoin de
`$B000` : si les deux sont montées, utilisez `--size 4k`.

### Limites à connaître

* **Débit sur la liaison.** Le lien Minitel est à 4800 bauds : **480 caractères par
  seconde**. Redessiner tout l'écran 40x24 prend 2 secondes. Ne redessinez que ce
  qui a changé, comme `examples/snake.c`.
* **40 colonnes.** Une chaîne qui dépasse la colonne 40 passe à la ligne suivante.
* **Récursion.** Le C a besoin d'une seconde pile. Les adresses de retour utilisent
  la pile de 256 octets du processeur : une récursion de plus d'environ 100 appels
  corrompt la mémoire. Utilisez des boucles.
* **Vitesse du code.** Le code compilé est correct mais lent : la même routine de
  timing cassette prend 1747 cycles en C contre 417 en assembleur écrit à la main.
  Tout ce qui a une contrainte de temps stricte se fait en assembleur.
  `examples/asm_bridge/` montre comment appeler de l'assembleur depuis le C, y
  compris une routine exacte au cycle.
* **Registres matériels.** Déclarez `volatile` tout ce que le matériel modifie,
  comme le fait `memo1.h`.

## 7. Sous le capot, en bref

Quand le menu de démarrage lance une cartouche, il saute à `$A008` (les 8 octets
précédents sont le nom). C'est `lib/crt0.s` : le « C runtime zéro », le code qui
s'exécute avant `main` :

1. met à zéro le drapeau décimal, que le code du firmware a pu laisser actif
2. installe le pointeur de pile C, `$8000`
3. configure le VIA pour les joysticks et le buzzer
4. met à zéro le BSS (variables sans valeur initiale) et copie le DATA (variables
   avec valeur initiale) de la cartouche vers la RAM, puis prépare le tas pour `malloc`
5. vide le clavier, puis appelle `main`

Quand `main` se termine, `crt0` réinitialise la machine par le vecteur de reset.

Le compilateur cc65 ne dispose que des trois registres A, X et Y : il garde donc
une pile logicielle pour les variables C et les arguments d'appel. Le dernier
argument voyage dans A et X ; les précédents sont empilés. `lib/crt0.s` et
`examples/asm_bridge/` sont assez courts pour être lus, et leurs commentaires
expliquent chaque ligne.

## 8. Quand quelque chose ne va pas

| Message | Cause et remède |
|---|---|
| `Include file 'stdint.h' not found` | cc65 plus ancien que 2.19, ou son dossier n'a pas été trouvé. Utilisez `tools/build.py`, qui trouve les dossiers de cc65 et fournit un `stdint.h` si besoin. |
| `Cannot open include file 'zeropage.inc'` | le compilateur ne trouve pas ses propres fichiers. Définissez `CC65_HOME` (avec `export`), voir section 1. |
| `Unresolved external '_write'` | vous avez lié à la main. Terminez la commande `ld65` par `memo1.lib none.lib memo1.lib none.lib`, comme le fait `build.py`. |
| `Segment 'HEADER' overflows memory area` | le nom dans `MEMO1_PROGRAM` dépasse 8 caractères. |
| `Duplicate external identifier` | deux fichiers source définissent le même nom. |
| `no WAV: ../bin2memo1.py not found` | le SDK a été sorti du dépôt Memo-1. Les fichiers `.bin` sont quand même construits. |
| une erreur d'édition de liens mentionnant `sp` ou `c_sp` | les snapshots récents de cc65 ont renommé le pointeur de pile C. `build.py` le détecte et assemble avec `-D HAS_C_SP` ; c'est le chemin utilisé sur le Memo-1 de l'auteur. Si vous assemblez `lib/crt0.s` à la main, ajoutez `-D HAS_C_SP` pour ces snapshots. |
| le texte s'affiche au mauvais endroit | une chaîne qui dépasse la colonne 40 passe à la ligne suivante ; vérifiez vos colonnes dans `mt_gotoxy`. Commencez le programme par `mt_init()`. |

## 9. Licence

GPL v3 ou ultérieure avec l'exception de liaison GNU Classpath : les programmes que
vous construisez avec ce SDK peuvent avoir n'importe quelle licence, y compris
propriétaire. Les modifications du SDK lui-même restent libres. Voir `LICENSE` et
`COPYING`. Cela couvre le dossier `sdk`, pas le firmware.
