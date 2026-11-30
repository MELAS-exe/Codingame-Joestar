# Simulator

Plays a bot (by default the newest in `../bots/`) against the 10 test mazes on your computer, so a change can be judged on hundreds of
games instead of the 10 public tests, where one game's luck swings the total by hundreds of points.

Needs Python 3 (no packages) and a JDK (`javac` and `java` on the PATH).

## Web interface

```powershell
python sponsored-contest\simulator\gui.py
```

It opens http://127.0.0.1:8770 in your browser (only this computer can reach it; Ctrl+C stops it).

- **Watch a game**: pick a test and a game number, then replay it turn by turn: you (yellow), the ghosts
  coloured by behaviour (red chases, blue flees, purple heads for a fixed cell), the dots left, the score,
  each move and how long the bot took.
- **Compare settings**: change the bot's settings on the left (read from the bot's file, which is never
  modified), add each version as a configuration, pick the tests and the number of games, and run. The table
  gives the mean score per test, the total with its 95% range, and says whether a difference is bigger than
  the luck.
- **Training**: start or stop an automatic tuning run (`tune.py`, see below) and watch it work: the
  candidates as they are tried (total on the training tests, gain over the file, settings changed), and
  every game of each candidate. Click a game to replay it, or tick "Follow live" to keep watching the newest
  game. Runs started from the command line, or on another laptop (copy its `runs/` files), show up too.
  Replays are exact: each game is saved as its moves (`runs/games-worker{N}.jsonl`), and the simulator's
  ghosts do the same thing again for the same moves and game number.
- **Ghosts**: as measured in our logs, or "all chase me" with a chance you choose.
- **Engine** (in every replay): "Analyze this game" scores every move of every turn, like a chess engine.
  Each move shows its chance to survive the next 60 turns and the cells it eats; the best move gets a ★ and a
  green arrow on the maze, the bot's move is underlined, and a verdict says whether it was the best move, an
  inaccuracy (5% less survival), a mistake (15%) or a blunder (30%). The graph under the replay shows, for the
  whole game, survival with the bot's moves (yellow) and with the best moves (green), mistakes in red; click it
  to jump to a turn.

## The engine

[`engine/Engine.java`](engine/Engine.java) knows what the bot doesn't: the true maze and the true ghost rules,
and it has no time limit. It scores a move by playing it, then playing out the next 60 turns 64 times with the
simulator's own ghosts and a simple fleeing policy for me (keep the most cells I reach before any ghost, then
eat). Survival = the share of playouts still alive. Its scores are a lower bound: a smarter playout policy could
only survive more. A 40-turn game takes about 5 seconds, a full game about 2 minutes (4 engines in parallel).

```powershell
python sponsored-contest\simulator\analyze.py --test 1 --seed 301006 --moves CCAD...   # one game, turn by turn
```

## Command line

```powershell
python sponsored-contest\simulator\simulate.py --games 20
python sponsored-contest\simulator\simulate.py --games 20 --bot sponsored-contest\bots\Player_v6.java
python sponsored-contest\simulator\simulate.py --tests 1,10 --chase 0.9
python sponsored-contest\simulator\timing.py              # time per turn of every version (safe for CodinGame?)
python sponsored-contest\simulator\losses.py --label name # where the points go; watchable in the Training tab
```

## How it works

| Part | From |
|---|---|
| Mazes (`mazes.json`) | Every cell seen in 110 real CodinGame games; cells never seen are walls (almost none left) |
| Start positions | Turn 1 of the logs |
| When each ghost starts moving | Immediately, or once you have eaten 30 or 90 cells (50 on test 9), as measured |
| How each ghost moves | The real rule, measured on 110 real games (below) |
| Score | 2 points per cell where you end a turn for the first time; CodinGame adds 100 if you survive to turn 999 |

**The ghosts (since 27 November, `SIM_GHOSTS=mix`, the default).** Measured on 110 real games
(`ghost_rules.py`, `fit_mix.py`): at each junction a ghost takes the move closest **in a straight line, without
wrapping around the edges**, to its target, ties broken up, left, down, right, and never turns back. Its target
depends on the phase of the game, Pac-Man-like: early, its own corner (80 to 100% of its moves); late, you or 2
cells ahead of you (98 to 100% for most ghosts). For each test, ghost and phase (before turn 50, 50 to 149, then
after), the target and how often the ghost follows it are in `mazes.json` (`behaviour[g]["mix"]`); the other
moves are picked at random. Checked against the real game: this model ranks V4 first among V4, V6, V8 and V10, as
CodinGame does (the old model ranked it last).

**The old model** (`SIM_GHOSTS=fitted`, below) measured distances along the maze's paths, with wrapping. It
was wrong: test 10's three "fleeing" ghosts actually chase in a straight line.

**Old ghost rules**, fitted by `fit_ghosts.py` from the logs: at every junction a ghost reached, its choice is
compared with three rules, and the one that matches most often is kept:

- **chase**: the move closest to you (most ghosts, 62 to 95% of their choices)
- **flee**: the move furthest from you (test 10, ghosts 0 to 2: 67 to 79%)
- **target**: the move closest to one fixed cell (test 4: 74 to 84%)

**How close to CodinGame it is.** With 20 games per test, V4 averages 3244 and V3 3056 in the simulator,
against 2948 and 2416 on CodinGame (one game per test, without the unexplained ~100 bonus). Most real scores
fall inside the simulated range of their test. Known gaps:

- Test 4's real ghost that paces up and down a column isn't reproduced, and that maze is only half known.
- Tests 8 and 9's ghosts fit no rule well (51 to 59%): they probably follow another one.
- The ~100 bonus isn't simulated.
- The bot runs on your machine, so its time limits cut the search at different points than on CodinGame.

Use it to compare versions of the bot, not to predict an exact CodinGame score.

## Updating the data

`extract_maps.py` and `fit_ghosts.py` rebuild `mazes.json` from CodinGame logs where the bot printed one
`LOG turn walls myX myY ghostX ghostY ...` line per turn (see `STRATEGIES.md`). Run them in the folder that
holds the logs:

```powershell
python extract_maps.py
python fit_ghosts.py G*.log H*.log
```

Then fit the real ghost model on the same logs: `python fit_mix.py ../learning/logs/*.log ../learning/logs-cg/*.log`
(and `fit_euclid.py` for the simpler straight-line model). The release thresholds (`release_cells`) were
measured once, on 27 November: see the night log.

## Working with CodinGame (through its API)

These need the CodinGame token in `~/.config/codingame/token` (see the CodinGame skill). Each test game counts
against CodinGame's limits (300 per hour).

| Script | What it does |
|---|---|
| `cg_tests.py runs/bot.java` | Plays a bot on CodinGame's 10 real test cases, checks every frame for a timeout, sums the scores |
| `cg_collect.py runs/log-vN.java:2 ...` | Plays logging copies of bots on the real tests and saves the turn-by-turn logs in `../learning/logs-cg/` |
| `ghost_rules.py <logs>` | Tests candidate ghost rules on real logs: which explains their moves |
| `fit_mix.py <logs>` | Fits the real ghost model into `mazes.json` |

**The real game is deterministic**: a bot that always makes the same choices gets exactly the same game every
time (V4 scores 3356 on the 10 tests, every time). But it is **chaotic**: any change to a bot changes the whole
game, so each test is almost a coin toss for it. Compare versions on many simulated games, then check on the
real tests.
