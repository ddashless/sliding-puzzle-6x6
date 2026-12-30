# The 6x6 sliding puzzle needs at most 366 moves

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

When every bad combination has such a way, T is a bound for every position. The other ways are found by random tries and by a search that keeps only the most promising positions at each step (a *beam search*). Neither is complete. That does not weaken the proof: a way that was found is a solution length by itself, and a combination without one is counted as open. The proof needs the two tables to be right and the list to be complete.

## The search

S1 is tiles 0, 1, 2, 6, 12. S2 is tiles 3, 4, 5, 18, 24, 30. A 5x5 puzzle is left, which takes at most 182 moves (181 from an odd cell).

The search first aims at 364, one step lower than the bound. It nearly gets there: 157 combinations stay open. These are then solved within 366.

| | |
|---|---|
| S1 states, all visited | 1,402,410,240, maximum 96 |
| S2 states, all visited | 13,253,058,000, maximum total 294 |
| Sum of the maxima | 390 |
| S1 states that can have bad combinations at 364 (d1 at least 71) | 96,352,673 |
| The same, one of each pair of mirror images | 48,178,351 |
| Left open at 364 by the main run | 543,877 |
| Left open at 364 after the longer searches | 157 |
| Of these, left open at 366 | 0 |

- S1 states at 70 or less cannot fail, because 70 + 294 = 364. (The count includes one extra move when the empty cell ends on an odd cell.)
- S1 and the solved position are both symmetric about the diagonal, so a state and its mirror image need the same number of moves. Only one of the two was run. All 48,178,351 were run, in slices that join without gaps (`logs/six-main-364.log`).
- For every bad combination, up to 300 ways to finish S1 were tried by looking up the table. A combination that was still bad got a search of its own, over all 11 tiles: random tries, then beam searches that keep 30 and then 300 positions at each step. A solution found for one combination was also tried on the others with the same S1 state. Every solution counts only after it has been replayed and its total read from the exact table.
- The open combinations then went through six rounds of wider beam searches. These alternate between the split above and a second one of the same tiles: 0, 1, 2, 3, 6 first, then 4, 5, 12, 18, 24, 30. Any split may be used for a single position, because each one gives a complete solution. Left open after each round: 32,138, 3,521, 719, 405, 180, 157 (`logs/leftovers-364/`).
- At 366 the second split closed 151 of the 157, and the first split the other 6 (`logs/leftovers-364/six-366-last157.log`).
- The main run was stopped by a time limit three times. The unfinished slice was run again from its start each time, so its open combinations can be in the files twice. Double lines count once, and a last line that was cut off was dropped.

So 364 moves are enough unless the 11 outer tiles and the empty cell form one of the 157 patterns in `logs/leftovers-364/w7.txt`, or the mirror image of one. We do not know whether 364 is enough for those. **This sharper statement comes from the first set of programs only.** The recheck below covers the 366.

## Separate recheck

The programs in `recheck/` were written separately, in the same project and with the same AI system, so this is not an outside review. For the 366, their author was given only that number, and did not read the method or the programs of the first set. From earlier work at higher targets they already knew the tile lists and the memory size, and the project's notes had shown them the titles of the general methods. They also take the 182 as given.

The second set splits the tiles in another way: 0, 4, 5, 24, 30 first, then 1, 2, 3, 6, 12, 18.

| | |
|---|---|
| First-stage positions, all visited | 1,402,410,240, maximum total 386 |
| Second-stage positions, all visited | 13,253,058,000, maximum total 281 |
| First-stage positions whose total can pass 366 | 7,064,502 |
| Totals 367 to 376, 40 parts | 7,003,123 positions, 0 left |
| Totals 377 to 380, 40 parts | 57,732 positions, 0 left |
| Totals 381 to 384, 40 parts | 3,617 positions, 0 left |
| Totals 385 and 386, 1 part | 30 positions, 0 left |

This program also leaves out mirror images. The logs are in `recheck/logs/6x6-366/`, one per part. The count after `LEFT` is what the longer searches below it then cleared. The last line of each part gives the result.

**Tests.** On the 4x4 with five tiles, all 5,765,760 positions are known exactly. The main loop missed nothing at target 72 and gave no value below the exact one (`recheck/logs/known4-366final.log`). The longer searches were tested at target 76 on a sample of 4,037 positions. That sample holds all 37 listed positions that truly need more. None of them was cleared (`recheck/logs/known4-366beam.log`).

## Checks of the first programs

- `t.cpp`, a separate program for single stages, agrees with three published maxima, two of them for the 7x7. Our figures count one extra move when the empty cell ends on an odd cell, so each can be up to 1 higher: 89 for the left column of the 6x6 (published 89), 84 for the tiles of cells 0 to 2 of the 7x7 (84), and 102 for cells 3 to 6 (101). The last one fits but is not an exact match. For the 3x3 it finds all 181,440 states and the known maximum of 31. See [logs/stage-checks.log](logs/stage-checks.log).
- `hist.cpp`, which uses the same code as `t.cpp`, counts the states at every distance ([logs/stage-histograms.log](logs/stage-histograms.log)). Its counts give the same size for the list of S1 states as `main2.cpp`: 96,352,673.
- On the 4x4, `brute4.cpp`, which shares no code with `main2.cpp` or `beam.cpp`, finds the exact worst total for seven tiles in all 518,918,400 states. 5,773 states need more than 88. With target 88, `main2` left every one of them open (itself or its mirror image), under two different splits. The second split is symmetric, so it also tests leaving out the mirror images. `beam` was given only those 5,773 states and closed none of them. So neither program claimed a solution that does not exist. See [logs/check4x4.log](logs/check4x4.log). With the short searches used in this test, `main2` also left many solvable states open there. That is a weakness of the search, not an error.
- `check_logs.py` confirms that the slices in the main log follow each other without a gap up to the end of the list, that the lists of open combinations follow each other, that the last one is empty, and that the parts of the recheck add up to the full number of positions.

## Running it again

The programs need a processor with AVX2 and BMI2, and 16 GB of memory.

```
g++ -O3 -march=native -fopenmp search/main2.cpp -o main2
g++ -O3 -march=native -fopenmp search/beam.cpp -o beam
```

`bash search/run6c.sh 364`, again until the last slice ends at 48178351 (about 6 hours on 4 cores). Then `bash search/close364.sh` (about 3 hours), after unpacking the `open-main` files if you start from the saved ones. It works in the folder `logs/leftovers-364`, so move the saved files away first. Then the last step:

```
BEAM=100000 REDO=logs/leftovers-364/w7.txt OPEN=left.txt ./beam 6 - 182 366 0 0 0,1,2,3,6/4,5,12,18,24,30
BEAM=100000 REDO=left.txt OPEN=left2.txt ./beam 6 - 182 366 0 0 0,1,2,6,12/3,4,5,18,24,30
```

The second set, in `recheck/`: `chain.py` and `stage2.cpp` make the tables, `cut.py` shortens their lists (to values from 258, 260, 264 and 266), and `full366.sh` runs the 121 parts with `join366.cpp`, built with `-DKK=1024`. The tables are not saved. The scripts keep their tables in a folder `tmp`, with a subfolder `tmp/c`, next to them, and expect the built programs there.

The searches depend on their settings and on the number of cores, so the numbers of open combinations in between can differ. The numbers of states and the maxima must be the same.

The tests:

```
g++ -O3 -march=native -fopenmp search/t.cpp -o t && ./t
g++ -O3 -march=native -fopenmp search/hist.cpp -o hist && ./hist 6 - 0,1,2,6,12
g++ -O3 search/brute4.cpp -o brute4 && ./brute4 88
for s in 0,1,2,3/4,8,12 0,1,4/2,3,8,12; do
  MARG=4 NP=300 NM=10 MAXW=5 BEAMS=3 KEEP=5 OPEN=o4.txt ./main2 4 - 32 88 0 0 $s
  python3 search/cmp4.py o4.txt
  BEAM=3000 REDO=brute4.txt OPEN=o5.txt ./beam 4 - 32 88 0 0 $s
done
```
