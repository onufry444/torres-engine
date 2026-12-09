# Torres

Silnik szachowy napisany w C++ (bitboardy, przeszukiwanie alfa-beta, sieć neuronowa NNUE), mówiący protokołem UCI.

![Siła Torresa](elo.svg)

## Budowa
```
g++ -O3 -march=native -std=c++17 uci.cpp -o torres
```

## Użycie
Uruchom `./torres` i podłącz go do dowolnego programu szachowego obsługującego UCI albo wpisz komendy ręcznie (`uci`, `position startpos`, `go movetime 1000`).

## Zawartość
- `engine.h`, `uci.cpp`: silnik.
- `net.h`, `net.json`: aktualna sieć. Starsze wersje są w `models/`.
- `history.json`, `elo.svg`: historia siły kolejnych wersji.
- `wasm.cpp`: wersja do przeglądarki.
