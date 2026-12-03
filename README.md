# CHIP-8 Emulator

Émulateur **CHIP-8** (COSMAC VIP) écrit en **C** avec **SDL2**.

Il reproduit le fonctionnement complet de la machine virtuelle CHIP-8 : processeur (35 opcodes), mémoire de 4 Ko, écran monochrome 64×32, clavier hexadécimal 16 touches, timers à 60 Hz, son (bip 440 Hz) et quirks originaux.

---

## Prérequis

- `gcc` et `make`
- **SDL2** :
  - Ubuntu / Debian : `sudo apt install libsdl2-dev`
  - Fedora : `sudo dnf install SDL2-devel`
  - Arch Linux : `sudo pacman -S sdl2`

---

## Téléchargement et compilation

```bash
git clone https://github.com/MoUst4ki-tech/CHIP-8.git
cd CHIP-8
make
```

Commandes `Makefile` disponibles :
- `make` : compile l'émulateur (`./chip8`)
- `make clean` : supprime les fichiers `.o`
- `make fclean` : supprime les `.o` et l'exécutable
- `make tests run` : lance des tests unitaires sur le projet
- `make re` : recompile entièrement le projet

---

## Utilisation

Lance une ROM CHIP-8 (`.ch8`) en passant son chemin en argument :

```bash
./chip8 roms/jeu/Tetris.ch8
```

Exemples avec les ROMs de test incluses (provenant de [Timendus/chip8-test-suite](https://github.com/Timendus/chip8-test-suite/releases)) :
```bash
./chip8 roms/test/3-corax+.ch8
./chip8 roms/test/5-quirks.ch8
./chip8 roms/test/7-beep.ch8
```

---

## Contrôles

Le clavier CHIP-8 (16 touches `0` à `F`) est mappé par position physique (fonctionne sur QWERTY et AZERTY) :

| Clavier CHIP-8 | QWERTY | AZERTY |
|---|---|---|
| `1` `2` `3` `C` | `1` `2` `3` `4` | `1` `2` `3` `4` |
| `4` `5` `6` `D` | `Q` `W` `E` `R` | `A` `Z` `E` `R` |
| `7` `8` `9` `E` | `A` `S` `D` `F` | `Q` `S` `D` `F` |
| `A` `0` `B` `F` | `Z` `X` `C` `V` | `W` `X` `C` `V` |

- `Échap` (`ESC`) : quitter l'émulateur
