# Learning how ghosts move

`ghost_model.py` learns, from the logged CodinGame games in `logs/`, how a ghost chooses its move at a junction.
Plain Python, no packages:

```powershell
python sponsored-contest\learning\ghost_model.py
```

## What it does

- **Data.** `logs/` holds 20 games (V3 and V4 on the 10 tests), one `LOG turn walls myX myY ghostX ghostY ...` line
  per turn. Replaying them, we rebuild what the bot knew at each turn (its partial map), so everything learned
  can be computed by the bot itself.
- **Examples.** Each time a ghost leaves a junction (two or more ways forward, never back), every possible move
  gets 15 features: does it bring the ghost closer to me or further, does it go straight, its direction, towards
  its start, away from the other ghosts, into a cell I haven't seen, and "closest to me" times how much this ghost
  has chased so far in the game.
- **Model.** A softmax: each move gets the probability `exp(weights · features)`, normalised over the moves.
  Trained by gradient descent on tests 1 to 5, 8 and 9 (11,615 choices); tests 6, 7 and 10 (8,403 choices) are kept
  aside to check it.

## Results

| How often the most likely move is the real one | Training tests | Kept aside |
|---|---|---|
| Random | 39% | 40% |
| Always chase (closest to me) | 49% | 51% |
| Model | 86% | 86% |
| **Only choices where every move is known to be free:** | | |
| Random | 47% | 48% |
| Always chase | 81% | 83% |
| Model | 79% | 82% |

The big gain comes from a single weight: **-3.57 for moving into a cell the bot hasn't seen**. Those cells are
usually walls (cells beside a ghost's straight path are walls 92% of the time), so a ghost almost never goes there.
Where every move is known, the model does no better than "always chase".

**Tried in the bot:** `GHOSTS_AVOID_UNKNOWN` in [`Player_v5.java`](../bots/Player_v5.java). When a ghost has a move into a known free cell, the
prediction no longer sends it into unseen cells. In the simulator (20 games per test) it scored 3174 ± 180,
against 3253 ± 191 without: no gain, so it is off. The rest of the model isn't used: it adds nothing over chasing.

Together with V5, this says that **predicting the ghosts better doesn't raise the score**: the bot's losses
come from how it plans its escape, not from how well it guesses the ghosts.
