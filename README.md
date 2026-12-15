# Torres v3 New Tech

New Tech keeps the original v3 neural weights and adds parallel search, AVX2 evaluation, pawn correction history, ProbCut and adaptive time management. The tested engine reports its internal build number **4.2** over UCI. In the app, select **Torres v3 New Tech**. The original **Torres v3** remains available separately.

[Download the Windows engine](https://github.com/onufry444/torres-engine/releases/download/v3-new-tech/Torres-4.2-AVX2.exe) · [Get the GUI and Windows setup instructions](https://github.com/onufry444/torres-app/tree/v3-new-tech)

## Build and run

Use a C++17 compiler with thread support. Build on the target machine to use its CPU features.

```sh
g++ -O3 -march=native -std=c++17 -pthread uci.cpp -o torres
g++ -O3 -march=native -std=c++17 regression.cpp -o regression
./regression
```

Load the engine in a UCI GUI. Set `Threads` to 1–8 (default 1). Fixed-node searches and depth limits below 4 use one thread. Reported nodes cover the principal worker only. For a custom Windows build with the app, name the executable `Torres-4.2-AVX2.exe` and place it beside `torres_gui.py`.

## Why the Windows helper is needed

Opening `torres-app.html` runs the embedded single-threaded WebAssembly engine. The browser sandbox prevents a local HTML page from starting a Windows executable directly. This particular WebAssembly build has no shared-memory worker pool. Browsers can support parallel WebAssembly with a different build and server configuration.

`Play Torres.bat` starts a small Python server on the loopback interface (127.0.0.1). The browser sends positions and settings to that server. It launches the native Torres executable and passes the thread count through UCI. The engine does the search on your CPU. Keep the console open while playing. A desktop UCI chess GUI can launch the executable directly without the helper.

## Choosing a thread count

Start with **2 threads**. Try 4 or 8 if you have spare CPU cores. The setting applies to each player separately. Lazy SMP workers search variations in parallel and share a transposition table. They can repeat work, compete for memory bandwidth and spend time coordinating access to the table. Extra threads can also reduce CPU boost speed. More threads do not guarantee stronger play.

Over 240 ultra-fast games against Stockfish 19, 8 threads scored best overall (73.3%), just ahead of 4 (72.5%). Against the 2900 setting, 4 threads scored 57.5% and 8 scored 52.5%. That gap is one point in 20 games. The sample is too small to establish which configuration is stronger. Stockfish settings are not a measured Elo rating for Torres.

[Full results and method](https://github.com/onufry444/torres-engine/blob/v3-new-tech/benchmark/RESULTS.md) · [240 games in PGN](https://github.com/onufry444/torres-engine/blob/v3-new-tech/benchmark/games.pgn)

## Version history

The files `CURRENT`, `history.json` and `elo.svg` track the earlier numbered releases. New Tech uses the v3 network. The Stockfish benchmark is separate from historical self-play Elo estimates.

![Previous Torres versions](elo.svg)
