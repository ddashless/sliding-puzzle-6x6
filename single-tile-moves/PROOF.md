# The 6x6 sliding puzzle needs at most 368 moves

The search below was run in full, and a second set of programs repeated it in full, see [Separate recheck](#separate-recheck). The published 5x5 bound of 182 was not checked here. Nobody outside has reviewed this, and it is not in Lean.

## Conventions

Cells are numbered row by row from 0. "Tile 7" means the tile whose place is cell 7. The solved position has the empty cell in the bottom right corner. The colour of a cell is (row + column) mod 2, and that corner is even on every square board.

Every move changes the colour of the empty cell. So the number of moves in any solution is even if the empty cell starts on an even cell, and odd otherwise. A bound of T (even) for all positions therefore gives T-1 when the empty cell is on an odd cell. Each stage below uses this: its search starts from every possible final place of the empty cell, with the number of moves that the later stages may still need from there.

## Joining two stages

Solve a set S1 of tiles first, then a set S2, then the smaller square that is left.

1. A complete breadth-first search gives d1, the exact number of moves to finish S1, for every placement of the S1 tiles and the empty cell.
2. A second one gives D2, the exact worst total for S2 and everything after it, for every placement of the S2 tiles and the empty cell with S1 solved.
3. Adding the two maxima gives a bound, but a poor one. Take a target T below that sum. For every S1 state, follow one shortest way to finish S1. It carries every placement of the S2 tiles to a known S2 state. If d1 + D2 is at most T, that position is settled. Otherwise it is a *bad combination*.
4. Only S1 states with d1 + max D2 > T can have bad combinations. All of those states were gone through, and all their bad combinations were listed.
5. Each bad combination was then given another way to finish S1, not always a shortest one, for which its length plus D2 is at most T.

When every bad combination has such a way, T is a bound for every position. The other ways are found by a random search. That does not weaken the proof: a way that was found is a solution length by itself, and a combination without one is counted as open. The proof needs the two tables to be right and the list to be complete.

## The search

S1 is tiles 0, 1, 2, 6, 12. S2 is tiles 3, 4, 5, 18, 24, 30. A 5x5 puzzle is left, which takes at most 182 moves (181 from an odd cell).

| | |
|---|---|
| S1 states, all visited | 1,402,410,240, maximum 96 |
| S2 states, all visited | 13,253,058,000, maximum total 294 |
| Sum of the maxima | 390 |
| Target | 368 |
| S1 states that can have bad combinations (d1 at least 75) | 35,841,399 |
| Bad combinations | 66,872,854,734 |
| Left open by the main run | 15,116,175 |
| Left open after the longer searches | 0 |

- First-stage positions at 74 or less cannot fail, because 74 + 294 = 368. (The count includes one extra move when the empty cell ends on an odd cell.) All 35,841,399 positions at 75 or more were run, in slices that join without gaps (`logs/six-368.log`).
- 66,872,854,734 combinations failed with the first path. All but 15,116,175 got another path within 368 in the main run, which was set to give up early.
- Those were solved in eight rounds, alternating between the split above and a second one of the same tiles: 0, 1, 2, 3, 6 first, then 4, 5, 12, 18, 24, 30. Any split may be used for a single position, because each one gives a complete solution. Left open after each round: 1,163,060, 58,621, 6,380, 370, 176, 7, 3, 0 (`logs/redo368/`).
- Round 1 read 15,131,865 lines, slightly more than 15,116,175. The main run was cut off twice by a time limit in the middle of a slice. Both slices were run again from their start, and the lines of the unfinished attempts stayed in as extras. Two half-written last lines, both from the repeated slices, were removed.

The full list of 15 million open combinations (870 MB) was not kept, so the link between the main run and round 1 rests on the logged counts. The lists after each round are included.

## Separate recheck

The programs in `recheck/` were written separately, in the same project and with the same AI system, so this is not an outside review. No code, proof or method notes of the first set were read. For the 368, their author was given only that number. From earlier work at 370 they already knew the claim, the tile lists and the memory size, and the project's notes had shown them the results, the titles of the general methods, and how far a run at 368 had got. They also take the 182 as given.

The second set splits the tiles in another way: 0, 4, 5, 24, 30 first, then 1, 2, 3, 6, 12, 18.

| | |
|---|---|
| First-stage positions, all visited | 1,402,410,240, maximum total 386 |
| Second-stage positions, all visited | 13,253,058,000, maximum total 281 |
| First-stage positions whose total can pass 368 | 3,313,330 |
| Totals 369 to 378, 20 parts | 3,296,762 positions, 0 left (`recheck/logs/6x6-368/chunks.log`) |
| Totals 379 to 386, 40 parts | 16,568 positions, 0 left (`recheck/logs/6x6-368/top.log`) |

In `top.log`, the count after `LEFT` is what the longer searches below it then cleared. The last line of each part gives the result.
On the 4x4 with five tiles, where every value is known, the program missed nothing and gave no value below the exact one (`recheck/logs/known4-368top.log`). In the last block of that log, two runs stop with "B list too short", as they should. They are not tests.

## Checks of the first program

- `t.cpp`, a separate program for single stages, agrees with three published maxima, two of them for the 7x7. Our figures count one extra move when the empty cell ends on an odd cell, so each can be up to 1 higher: 89 for the left column of the 6x6 (published 89), 84 for the tiles of cells 0 to 2 of the 7x7 (84), and 102 for cells 3 to 6 (101). The last one fits but is not an exact match. For the 3x3 it finds all 181,440 states and the known maximum of 31. See [logs/stage-checks.log](logs/stage-checks.log).
- `hist.cpp`, which uses the same code as `t.cpp`, counts the states at every distance ([logs/stage-histograms.log](logs/stage-histograms.log)). Its counts give the same size for the list of S1 states as `pair2.cpp`: 35,841,399.
- On the 4x4, `brute4.cpp`, which shares no code with `pair2.cpp`, finds the exact worst total for seven tiles in all 518,918,400 states. 5,773 states need more than 88. With target 88, `pair2` left every one of them open, under two different splits, and again when it was given only those states. So it never claimed a solution that does not exist. See [logs/check4x4.log](logs/check4x4.log). It also left many solvable states open there. That is a weakness of the random search on a small board, not an error.
- `check_logs.py` confirms that the slices in the main log follow each other without a gap up to the end of the list, that the open counts add up, that the counts of the longer searches follow each other, and that the last one left nothing.

## Running it again

The programs need a processor with AVX2 and BMI2, and about 13 GB of memory.

```
g++ -O3 -march=native -fopenmp search/pair2.cpp -o pair2
```

About 7 hours on 4 cores. `sh search/run6b.sh 368 0`, again from the last finished slice until 35841399. Then all open files through `search/redo368.sh` with the second split (`0,1,2,3,6/4,5,12,18,24,30`) and 2000 tries, in parts of 2 million lines, then `search/rounds.sh` and `search/tail.sh`.

The second set, in `recheck/`: `chain.py` and `stage2.cpp` make the tables, `cut.py` shortens their lists, `full368.sh` runs the 20 parts with `join368.cpp` (built with `-DKK=128`), and `hard368.sh` the 40 parts with `join368top.cpp` (built with `-DKK=128`, and with `-DKK=12` for parts a1 to a19). The tables are not saved. The scripts keep their tables in a folder `tmp`, with a subfolder `tmp/c`, next to them, and expect the built programs there.

The random search depends on its settings and on the number of cores, so the numbers of open combinations in between can differ. The number of bad combinations can also differ, because it depends on which shortest way is followed. The numbers of states and the maxima must be the same.

The tests:

```
g++ -O3 -march=native -fopenmp search/t.cpp -o t && ./t
g++ -O3 -march=native -fopenmp search/hist.cpp -o hist && ./hist 6 - 0,1,2,6,12
g++ -O3 search/brute4.cpp -o brute4 && ./brute4 88
KEEP=5 MAXW=200 NP=1000 OPEN=o4.txt ./pair2 4 - 32 88 0 0 0,1,2,3/4,8,12
python3 search/cmp4.py o4.txt
```
