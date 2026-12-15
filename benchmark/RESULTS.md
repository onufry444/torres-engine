# Torres v3 New Tech | Stockfish 19 benchmark

Native Torres 4.2 AVX2, unchanged v3 weights. Stockfish 19 played on one thread with UCI_LimitStrength enabled and UCI_Elo as indicated. Both engines used 32 MiB hash. Each cell shows wins/draws/losses and points percentage for Torres.

Ten openings per cell, colors reversed, 2 seconds per side plus 20 ms per move. The runner allows 50 ms for clock overruns per move, resets negative time to zero before increment, claims available draws and scores unfinished games at ply 400 as draws. One game ran at a time.

| Threads | SF 2500 | SF 2700 | SF 2900 | Overall |
|---:|---:|---:|---:|---:|
| 1 | 19/0/1 (95.0%) | 8/7/5 (57.5%) | 6/6/8 (45.0%) | 33/13/14 (65.8%) |
| 2 | 18/1/1 (92.5%) | 12/7/1 (77.5%) | 7/4/9 (45.0%) | 37/12/11 (71.7%) |
| 4 | 19/1/0 (97.5%) | 10/5/5 (62.5%) | 9/5/6 (57.5%) | 38/11/11 (72.5%) |
| 8 | 16/3/1 (87.5%) | 14/4/2 (80.0%) | 6/9/5 (52.5%) | 36/16/8 (73.3%) |

## Score differences across the same openings

- 2 threads vs 1 thread scored +5.8 percentage points relative to baseline (approximate 95% interval -6.7 to +16.7).
- 4 threads vs 1 thread scored +6.7 percentage points relative to baseline (approximate 95% interval -7.5 to +20.8).
- 8 threads vs 1 thread scored +7.5 percentage points relative to baseline (approximate 95% interval -3.3 to +19.2).

Intervals use 20,000 paired bootstrap resamples of the ten openings. Small samples and ultra-fast play limit generalization. These scores are not an Elo rating. See games.pgn for all 240 games.
