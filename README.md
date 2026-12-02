# Pacman_PCC

Tato hra je zjednodušenou verzí Pacmana, jak bylo požadováno v zadání. Hra běží na 3 vláknech (vstup, herní logika, vykreslování) bez externích knihoven v konzoli Linuxu nebo macOS.

## Stažení

Hotové binárky pro Linux (x86_64) a macOS (Apple Silicon i Intel) jsou přiložené ke každému vydání na stránce [Releases](https://github.com/DanoneClassic/Pacman/releases).

Na macOS je po stažení přes prohlížeč potřeba zrušit karanténu, jinak systém nepodepsaný program nespustí:

```bash
xattr -d com.apple.quarantine pacman_pcc
```

## Sestavení

Je potřeba překladač s podporou C++17 a CMake 3.16 nebo novější.

```bash
cmake -S pacman -B build
```

```bash
cmake --build build
```

## Start

```bash
./build/pacman_pcc
```

Hrací pole má 80×13 znaků, takže stačí běžná velikost konzole 80×24. Terminál musí umět UTF-8 a barvy ANSI.

## Instrukce

Nejprve budete vyzváni k zadání počtu bodů, které je potřeba sesbírat, a počtu nepřátel (obojí 1–10), poté se hra spustí.

Stejně jako v původní hře je potřeba posbírat všechny body. Když se hráč dotkne nepřítele, prohrává.

| Symbol | Význam |
|---|---|
| `●` žlutý | hráč |
| `▲` červený | nepřítel |
| `•` bílý | bod |
| `██` modrý | zeď |

Ovládání hry je pomocí kláves
- `w` nahoru
- `a` vlevo
- `s` dolů
- `d` doprava

Hráč pokračuje ve zvoleném směru, dokud nenarazí na zeď. Klávesa `q` (nebo Ctrl-C) hru ukončí.

## Testování

Pravidla hry a generátor úrovní mají automatické testy:

```bash
ctest --test-dir build --output-on-failure
```

Úrovně i rozmístění nepřátel se generují náhodně. Nepřátelé procházejí chodbami a na křižovatkách volí směr náhodně.

- Pro rychlé vyzkoušení výhry doporučuji nastavit minimální počet nepřátel a minimální počet bodů.
- Pro prohru naopak maximální počet nepřátel.

## Struktura projektu

```
pacman/
  src/core/   pravidla hry a generátor úrovní (bez I/O a vláken)
  src/io/     terminál a vykreslování
  src/app/    tři vlákna hry a jejich synchronizace
  tests/      testy jádra
```
