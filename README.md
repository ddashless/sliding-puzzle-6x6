# 6x6 sliding puzzle: 366 moves are always enough

One move slides one tile into the empty cell. The solved position has the empty cell in the bottom right corner. There are 35 tiles.

| Metric | Bound | Previously listed | Here | Proof | In Lean 4 |
|---|---|---|---|---|---|
| Single-tile moves | upper | 382 | **366** | [single-tile-moves/PROOF.md](single-tile-moves/PROOF.md) | no |

The listed values are the ones in the [God's Algorithm table](https://www.speedsolving.com/wiki/index.php/God%27s_Algorithm) of the speedsolving.com wiki. We have no new lower bound; the listed one is 230.

**Status.** The whole list of cases was searched in full by two separately written sets of programs, on top of the published 5x5 bound. This is a computer proof. Nobody outside has reviewed it. The programs and this text were written with an AI system. Nothing here is checked in Lean.

**The bound relies on a published result that was not rerun here:** the 5x5 puzzle can always be solved in 182 moves (Johan de Ruiter, see [Credits](#credits)). If that number were wrong, the bound would fall with it.

The top row and the left column are solved first, in two stages searched together. Then a 5x5 puzzle is left.

- `python3 check_logs.py`, run in `single-tile-moves/`, checks in under a minute that the saved logs cover the whole list of cases, with nothing left open. It does not repeat the search.

## Credits

Names are the ones shown on the pages. None of these people took part in this work or has reviewed it.

- **The 5x5 bound of 182**, which the bound here rests on, is by **Johan de Ruiter**, as credited by Ben Whitmore in a comment on [OEIS A087725](https://oeis.org/A087725). The argument is in a comment in the forum thread ["5x5 sliding puzzle can be solved in 205 moves"](http://forum.cubeman.org/?q=node/view/559). The copy of that page we could read shows no author on its comments.
- **Ben Whitmore** started that thread, with a 5x5 bound of 205 (the author name is from the forum's list of topics).
- **The stage maxima for the 6x6**, 111 and 89, are in the same thread, computed in 2016, with no author shown. With the 182 they add up to the listed 382. The wiki page names no source for it. The 89 was used here to test our program.
- **Ideas taken from that thread**: starting each stage from the number of moves still needed for each final place of the empty cell, using the mirror image, and joining two stages into one. It describes them for the 5x5.

The search for the bad combinations and all programs were made for this project. No code or tables were copied.
