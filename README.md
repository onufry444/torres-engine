# Torres

A chess engine written in C++ (bitboards, alpha-beta search, NNUE neural network), speaking the UCI protocol.

![Torres strength](elo.svg)

## Build
```
g++ -O3 -march=native -std=c++17 uci.cpp -o torres
```

## Usage
Run `./torres` and connect it to any chess GUI that supports UCI, or type the commands manually (`uci`, `position startpos`, `go movetime 1000`).

## Contents
- `engine.h`, `uci.cpp`: engine.
- `net.h`, `net.json`: current network. Older versions are in `models/`.
- `history.json`, `elo.svg`: strength history of successive versions.
- `wasm.cpp`: browser version.
