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
- `make` : compile l'émulateur (`./chip8`, fichiers objets générés dans `.o/`)
- `make clean` : supprime le dossier `.o/` et les fichiers de couverture
- `make fclean` : supprime le dossier `.o/`, les fichiers de couverture et les exécutables
- `make test` (ou `make tests` / `make tests_run`) : lance tous les tests unitaires, CLI et ROMs de test, et affiche la couverture `gcovr`
- `make test_roms` : teste automatiquement les 7 ROMs de `roms/test/` et tous leurs sous-cas (`1-chip8-logo`, `2-ibm-logo`, `3-corax+` 25 opcodes, `4-flags` 47 cas, `5-quirks` 6 quirks CHIP-8, `6-keypad` modes `EX9E`/`EXA1`/`FX0A` sur les 16 touches, `7-beep` SOS et manuel)
- `make re` : recompile entièrement le projet

---

## Utilisation

Lance une ROM CHIP-8 (`.ch8`) en passant son chemin en argument :

```bash
./chip8 roms/jeu/Tetris.ch8
```

### Interface graphique (`--gui`)

Lance **CHIP-8 Studio** (sélecteur de ROMs, écran CHIP-8, clavier virtuel cliquable, panneau de contrôle Play/Pause/Step/Reset/Vitesse/Son/5 thèmes, registres CPU `V0`–`VF`, `PC`, `I`, `SP`, timers, pile d'appels et désassembleur temps réel — 100 % SDL2 pur, sans dépendance supplémentaire)(interface graphique faite ai car la big flemme sa mere) :

```bash
./chip8 --gui                        # ouvre le sélecteur de ROMs
./chip8 --gui roms/jeu/Tetris.ch8    # ouvre directement une ROM dans le studio
```

Raccourcis clavier en mode `--gui` :
- `Espace` : Play / Pause
- `N` ou `F5` : Pas-à-pas (`Step`, 1 instruction)
- `Retour arrière` ou `F2` : Reset de la ROM
- `T` : Changer de thème (`Classic`, `Amber`, `Matrix`, `GameBoy`, `Cyber`)
- `M` : Couper / activer le son
- `+` / `-` (ou flèches `Haut` / `Bas`) : Ajuster la vitesse d'exécution
- `Échap` : Quitter

### Décompilateur (`-d`)

Affiche le pseudo-code d'une ROM CHIP-8 avec séparation automatique du code et des données/sprites (analyse du flot d'exécution, labels `sub_XXX:` / `loc_XXX:`, rendu visuel 8 bits des sprites) :

```bash
./chip8 -d roms/test/2-ibm-logo.ch8
```

Exemples avec les ROMs de test incluses (provenant de [Timendus/chip8-test-suite](https://github.com/Timendus/chip8-test-suite/releases)) :
```bash
make test_roms              # vérifie automatiquement les 7 ROMs de roms/test/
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
