# Lunar Lander

Prosta terminalowa gra/symulacja ladowania na Ksiezycu napisana w C z uzyciem biblioteki curses.

## Kompilacja

```sh
cc ./lander.c -lm -lcurses -o lander
```

## Uruchomienie

```sh
./lander
```

Terminal powinien miec co najmniej 80 kolumn i 50 wierszy oraz obslugiwac kolory.

## Sterowanie

- `1`-`9` ustawiaja ciag od 10% do 90%.
- `0` ustawia ciag na 0%.
- `=` ustawia ciag na 100%.
- `+` zwieksza ciag o 1%.
- `-` zmniejsza ciag o 1%.
- `q` konczy program.

## Udane ladowanie

Udane ladowanie to przyziemienie z predkoscia < 1m/s.

(C)L.Skrzypczak 2026 (slk@data.pl)
