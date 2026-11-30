# Night log, 26–27 November 2026

You asked me to work autonomously overnight: decide, test and submit on CodinGame. This is what I did and why,
in order. The summary for the morning is at the top; the details follow.

## Summary

**Your CodinGame score is unchanged: 3500 points, rank 226 of 21,175** (your V8 submission from yesterday). I
submitted V6, V10 and V15; none beat 3500 (CodinGame keeps the best submission, so none could lower it).

**The big finding: our simulator was wrong about the ghosts, so most of yesterday's "progress" didn't carry over
to the real game.** On CodinGame's real tests, V4 (3356) beats every newer version (V6 to V15: 2000 to 2650).
From 110 real logged games (90 collected tonight through the API):

- **The real ghosts are almost deterministic, Pac-Man style.** At each junction a ghost takes the move closest
  *in a straight line* (no wrapping around the edges) to its target, ties up, left, down, right. Early in the
  game the target is its own corner (80 to 100%); late, it's me or 2 cells ahead of me (98 to 100%). Our model
  used distance along the maze's paths with wrapping, which made test 10's chasing ghosts look like fleeing.
- **The late ghosts leave their start after I've eaten 30 or 90 cells** (50 on test 9), not at a set turn.
- **The "about 100 bonus" is for surviving to turn 999.**
- **The real game is deterministic but chaotic:** V4 gets exactly the same game every time, but any change to a
  bot changes everything, so each of the 10 tests is almost a coin toss. V4's 3356 is partly a lucky draw.

**The simulator now uses the real ghost model by default** (`SIM_GHOSTS=mix`), and it ranks V4 first among V4,
V6, V8 and V10, as the real game does (the old model ranked it last).

**Best candidate on the improved simulator: V15** (V10 with the real ghost rule, learned during the game):
caught 65 times in 100 games against 88 for V4, best total once the survival bonus counts. It isn't better on
the real tests yet (one round: 2466). Things that didn't help: V14 (rule R1 from the engine's games), V16 (V4
with the real ghost rule: 2814 on the real tests), V17 (a pull towards the dots left), hungrier settings.

**Suggested next steps:**
1. ~~Update the engine to the real ghost model~~: **done at 03:00** (see section 12). Its analyses from before,
   and the night's engine run (`engine-games.jsonl`), used the old model: re-run them if needed.
2. **Make the bots deterministic** (a fixed amount of search per turn instead of a time budget), so CodinGame's
   tests give an exact, repeatable score for each version, as they do for V4.
3. **Use how predictable the ghosts are:** late in the game they're nearly deterministic, so the bot can predict
   them almost exactly and search much deeper.
4. **Look at test 10 with the engine:** V15 to V17 survive there but stop eating (stuck for 200+ turns).

**Nothing is committed.** New and changed files are listed at the end.

## Details

### 1. Where things stood (about 00:00)

- **CodinGame:** your best submission scores **3500 points, rank 226 of 21,175** (submission 41826756, V8,
  submitted yesterday at 20:28 despite the timeout you saw). CodinGame keeps the best submission's score for this
  puzzle, so trying other versions can't lower it.
- **Simulator, 100 games each:** V10 is the best for survival (35 catches, 3263 points), V6 for points
  (50 catches, 3465 points). V11 (waiting), V12 (waiting near a ghost) and V13 (symmetry sooner, exploring) were
  not better than V10.
- **The engine run** (the engine plays 100 games with perfect knowledge) started at 23:00, about 3 hours.

### 2. Safer copies for CodinGame

A single turn over 100 ms ends a game on CodinGame. Locally, V6 to V10 still have a few turns over 50 ms, so the
copies I submit have their time budget lowered from 45 to 30 ms: `simulator/runs/submit-v6.java`,
`submit-v8.java`, `submit-v10.java` (the files in `bots/` are unchanged).

### 3. CodinGame's test cases before submitting

New tool `simulator/cg_tests.py`: plays a version on CodinGame's 10 test cases through the API, checks every
frame for a timeout, and sums the scores. (A first run hit a bug in the script: fixed.)

Results, one game per test, all **without any timeout** (30 ms budget):

| Version | Total on CodinGame's 10 tests |
|---|---|
| V6 | 2906 |
| V10 | 2752 |
| V8 | 2594 |

CodinGame's real mazes are bigger than our rebuilt ones (V10 scored 460 on test 7, above the simulator's
maximum of 390): cells we never saw in the logs are walls in the simulator.

### 4. First submissions (about 00:40)

I checked the API reference first: the score and rank shown are those of the **best** submission, so a worse
submission cannot lower your 3500.

- **V6** (submission 41828424): did not beat 3500.
- **V10** (submission 41828427): did not beat 3500.

Their own scores are not shown when they don't beat the best. Your V8's 3500 was probably a lucky draw: every
version scores 2600 to 2900 on CodinGame's tests tonight, and one game per test is very noisy.

### 5. Rules from the engine's games

`simulator/rules.py` learns, from the engine's moves, which moves are blunders, using only what the bot can see.
On 158,000 moves of 61 engine games, one feature dominates: **the room a move leaves** (cells I reach before any
ghost, through cells I have seen). Room 0: 99% blunders; room 1 or 2 in a corridor: 71%; more than 12: 0%.
On games kept aside, its "blunder" verdict is right 100% of the time.

12 of the 21 losing moves of V10's catches left only 1 cell of room. Rule **R1**: never play a move with room
1 or less when another move (waiting included) keeps 3 or more. It would have forbidden 6 of those 21 losing
moves (the others had no better option). **V14 = V10 + R1** (`bots/Player_v14.java`).

### 6. Comparing on real mazes

Since the simulator's mazes differ from the real ones and one game is noisy, I play V4, V6, V8, V10 and V14
three times on CodinGame's 10 tests (150 test games, about an hour), then submit the best real average.

**R1 checked on the engine's moves:** of the 62,306 moves R1 would forbid, 98.4% are real blunders (30% less
chance to survive than the best move) and only 429 (0.7%) were good moves. A safe rule.

**Results on CodinGame's real tests, 3 rounds each (about 01:10):**

| Version | Round 1 | Round 2 | Round 3 | Average | Caught (30 games) |
|---|---|---|---|---|---|
| **V4** | 3356 | 3356 | 3356 | **3356** | 18 |
| V8 | 2952 | 2182 | 2800 | 2645 | 17 |
| V6 | 2530 | 2436 | 2104 | 2357 | 22 |
| V14 | 2238 | 2462 | 1690 | 2130 | 22 |
| V10 | 2272 | 2226 | 1528 | 2009 | 21 |

Two big lessons:
1. **The real game is deterministic:** V4 gets exactly the same game every time. The later versions vary because
   their time budget cuts the search at different points, and that costs them.
2. **The simulator was misleading:** V4, the worst of these in the simulator, is the best on real mazes, and every
   version is caught far more often for real (57 to 73% of games) than in the simulator (35% for V10).

### 7. Why the simulator misled us: the real ghosts chase in a straight line

`simulator/ghost_rules.py` tests candidate rules on logged real games. The rule that fits: **at each junction a
ghost takes the move closest to me in a straight line, without wrapping around the edges** (ties up, left,
down, right). Our model measured distance along the maze's paths, with wrapping.

- It explains 88% of all ghost decisions, and **95% after turn 150** (79% from 50 to 149, 50% before 50): the
  early game looks like Pac-Man's scatter phases (each ghost heads for its corner at times).
- **Test 10's three "fleeing" ghosts actually chase** (94 to 97%): they only looked like fleeing with our
  path-and-wrapping distance.
- Test 4's ghosts don't chase: they patrol their own spots (one heads for the top-right corner 100% of the time).

The simulator has the new model behind `SIM_GHOSTS=euclid` (fitted by `simulator/fit_euclid.py`, per ghost and
per phase). Checked against the real games (V4 is caught on tests 2, 3, 5, 7, 8, 9 for real):

| Test | Real (V4) | Old model: caught | New model: caught |
|---|---|---|---|
| 1 | survived | 10/10 | 9/10 |
| 2 | caught | 9/10 | 9/10 |
| 3 | caught | 10/10 | 6/10 |
| 4 | survived | 2/10 | 10/10 |
| 5 | caught | 10/10 | 10/10 |
| 6 | survived | 9/10 | 8/10 |
| 7 | caught | 1/10 | 9/10 |
| 8 | caught | 3/10 | 9/10 |
| 9 | caught | 0/10 | 10/10 |
| 10 | survived | 9/10 | 4/10 |

The new model gets tests 7, 8 and 9 right (where the old one thought V4 safe), but test 4 wrong (patrolling
ghosts). Next: a mixed model (each ghost's best rule), and mazes rebuilt from 90 new real games
(`learning/logs-cg/`, collected by `simulator/cg_collect.py` with logging copies of V4, V6, V8, V10, V14).

### 8. The engine run (done at 01:35, old ghost model)

The engine with perfect knowledge: caught 23 of 100, 4395 points (V10: 35 caught, 3263 points). Its games are
in the Training tab ("Engine (perfect knowledge)") and `simulator/runs/engine-games.jsonl`. Since the ghost
model was wrong, these numbers matter less than hoped.

### 9. The real ghosts are almost deterministic, Pac-Man style (02:00)

With the 90 new real games (110 in all), `simulator/fit_mix.py` finds, for each ghost and each phase, the target
that explains its moves (straight line, no wrapping, ties up, left, down, right):

- **Early in the game, each ghost heads for its own corner**, 80 to 100% of the time (e.g. test 10: top-left
  100%, top-right 100%, top-left 100%).
- **Late in the game, each chases me or 2 cells ahead of me**, 98 to 100% of the time for most.
- In between (turns 50 to 149), 78 to 93%: the scatter and chase phases alternate.
- **The late ghosts leave their start after I have eaten a set number of cells: 30, 90 (50 on test 9)**, in
  every game, whatever the turn. The simulator used an average turn, wrong in almost every game.
- **The "about 100 bonus" is for surviving to turn 999** (V4's 686 on test 1 = 586 from cells + 100).
- The rebuilt mazes were already complete except test 4 (+23 free cells).

The simulator now has this model: `SIM_GHOSTS=mix` (targets per phase from fit_mix.py, release by cells eaten).
Old mazes and fits are saved in `simulator/runs/mazes-before-night.json`.

**Does it rank the versions like the real game?** 100 games each, points from cells:

| Version | Real CodinGame (3 rounds) | Old simulator | Improved simulator (mix) |
|---|---|---|---|
| V4 | **3356** | 3208 | **2622** |
| V6 | 2357 | 3465 | 2526 |
| V10 | 2009 | 3263 | 2318 |
| V8 | 2645 | 3221 | 2220 |

V4 comes first in the improved simulator, as in the real game (the old simulator had it last).

### 10. V15 and V16: the real ghost rule inside the bot

- **V15 = V10 + the real rule** (`bots/Player_v15.java`): the bot learns each ghost's target (me, 2 ahead of me,
  a corner) from the junctions it sees it take, and its danger map and plan re-scoring move the ghosts with
  the straight-line rule. Real tests: 2466 (one round, noisy). Improved simulator: **caught 65 times in 100 (V4:
  88), 2458 points; 2808 with the survival bonus (V4: 2742): the best.** Too cautious on test 10.
- **V16 = V4 + the real rule** (`bots/Player_v16.java`, deterministic like V4). Real tests: **2814** (V4: 3356),
  the gap is almost entirely test 1 (V4 survives it, V16 doesn't). Improved simulator: same as V4.

**The real game is deterministic but chaotic:** any change to a bot changes the whole game, so each of the 10
tests is almost a coin toss and V4's 3356 is partly one lucky draw. The improved simulator, with many games, is
the better yardstick.

### 11. Last steps (02:30)

- **Hungrier V15** (survival weight 300 or 100 instead of 1000): no better (2256 and 2418 points).
- **V17 = V15 + a pull towards the dots left** (`bots/Player_v17.java`, 2 or 5 points per cell closer to the
  target zone): no better (2238 and 2264), test 10 still stuck. The problem there is something else.
- **Submitted V15** (submission 41828841): did not beat 3500.
- **The simulator's default ghost model is now `mix`** (the real one); `SIM_GHOSTS=fitted` gives the old one.
  The web page was restarted with it. Note: the tools' default bot is the newest file, now `Player_v17.java`,
  which is not better than V15: pass `--bot` to pick another.

### Files

New: `NIGHT_LOG.md`; `bots/Player_v13.java` to `Player_v17.java`; `simulator/cg_tests.py`, `cg_collect.py`,
`ghost_rules.py`, `fit_euclid.py`, `fit_mix.py`, `rules.py`, `engine_play.py`, `timing.py`, `analyze.py`,
`engine/Engine.java`; `learning/logs-cg/` (90 real games). Changed: `simulator/simulate.py` (ghost models,
release by cells eaten, a move-chooser hook), `mazes.json` (refit; the old one is in `simulator/runs/`),
`gui.py`, `gui.html`, `losses.py`, `README.md`. Generated files are in `simulator/runs/` (ignored by git).

### 12. The engine moves the ghosts the real way (03:00)

`simulator/engine/Engine.java` now reads a `STATE2` line (sent by `analyze.py` when the simulator uses the real
model, the default): each ghost's target and follow rate for each phase, its release threshold in cells eaten,
and my last step. Its ghosts move exactly like the simulator's: the straight-line move towards their target, ties
up, left, down, right. Checked on 4 simulated games of V4 ending in a catch: the engine rates the fatal last moves
at 0 to 3% survival (test 9's ghosts follow their targets less, so 34% there). The engine's analyses in the web
interface now reflect the real game.

## Day, 27 November: deterministic bots and CodinGame's real speed

- **V18** (V15 with a work budget instead of a clock): the same game gives the same moves. On CodinGame it
  needed two fixes. Turn 1 now warms Java up (8 throw-away searches; turn 1 may take 1 s), and the budget went down
  to 50k work units. Two identical runs then gave the same 2484, test by test.
- **CodinGame's server is about 10 times slower than this laptop.** Probes (`runs/probe-v*.java`, no work limit, 60
  ms clock, `cg_tests.py --clock`) measured the work that fits in 60 ms there. So the time-budgeted versions (V8 to
  V17) ran their full search in our simulator but only a fraction of it on CodinGame. With the same 50k budget,
  the simulator predicts V18 at about 2430, against 2484 real: **the simulator matches once compute matches.**
- **V19**: same moves, faster. Ghost-move tables are built once a turn, so no arrays are allocated per move and
  there are no garbage-collection pauses. The danger map is sparse. A 100k budget fits on CodinGame on almost
  every turn. The clock still cuts a few turns now and then (CodinGame's speed varies), so it isn't fully exact.
- **V20**: a plan into an unseen cell is a way on (checked 2 turns past its end, then times 0.9), instead of
  "I stand there until the horizon".
- Sweeps on V18 and V19 (budget shares, FOLLOW, PRUNE, DANGER_PRUNE, twice the budget): nothing beyond noise
  (±230 on 100 games).

Simulator, 100 games, score plus 100 per game that reached turn 999 (per game, over the 10 tests):

| Version | Score | Reached 999 | Total |
|---|---|---|---|
| V4 | 2622 | 12 | ~2740 |
| V20 | 2346 | 37 | ~2720 |
| V19 | 2225 | 29 | ~2515 |
| V18 (50k) | 2172 | 26 | ~2430 |

**Test 10.** The maze is two halves joined only through the top and bottom edges (columns 7 and 21). V19 and
V20 eat one half, then circle there with the ghosts 2 or 3 cells away, or bounce across the edge, for hundreds
of turns: 178 points there. V4 eats the maze: 513. Everywhere else V20 survives far more than V4 (V4 is caught
88 times in 100, V20 63). **A V20 that eats test 10 like V4 would be the best version by about 300.**

**V21: exploring allowed while chased.** The real cause of the test 10 stall: before planning, only the moves
proven to survive 20 turns through *seen* cells are allowed, and a move into unseen cells can never be proven that
way. All 600+ stuck turns of a test 10 game ran in that mode ("long20"). V21 also allows the moves proven as safe
when unseen cells may be free, and the planner chooses. Test 10 goes from 178 to about 320 points (V4: 513). Over
200 simulated games (2 seeds) V21 totals about 2810, against about 2740 for V4.
ZONE_WEIGHT=30 with UNKNOWN_SAFE=1.0 looked like 3110 on the first seed, but tied on the second: that was luck.
On CodinGame, one run of the real tests scored 2480. **Submitted (41829971): the best stays 3500, rank 226.**

**V22: the ghosts are predictable, so use it.** Two changes from V21:
- **Safety by the rule.** V6's worst-case filter (a move must survive every path every ghost could take) is
  replaced: a move is refused only if a ghost following the rule lands on me or swaps with me next turn. While
  ghosts follow less than 97% of the time, any of their moves counts. The plan decides the rest.
- **How often a ghost follows its target depends on the phase:** 0.9 before turn 50, 0.88 until turn 150, then
  0.99.

Simulator results, 100 games per seed:

| Version | Seed 3 | Seed 11 |
|---|---|---|
| V22 | 3024 + 24 survivals ≈ 3260 | 3045 + 24 ≈ 3285 |
| V21 | ~2800 | ~2830 |

The rule filter is the main gain: without it, V22 is at about 2900. FOLLOW_LATE=1.0 is worse (10 survivals), and
SURE_FOLLOW=0.85 is about the same. On CodinGame's real tests, one run scored **3145**, the best of any version
since V4. A few turns were cut by the clock (12 on test 8), but none timed out.

**V22's real games, analysed** (`simulator/cg_full.py` keeps full logs in `learning/logs-full/`,
`simulator/analyze_cg.py` reads them). The logging copy scored the same 3145 as V22, so V22 is deterministic on
CodinGame.

- **Catches (7 of 10 tests):** every one is a pincer in a corridor. The plan already rated survival at 0 to 10%
  several turns before (test 5: 7 turns before), so the decisive mistake comes earlier, when a corridor is
  entered with two ghosts able to close both ends.
- **Stalls in the games it survives:** test 2 went 592 turns without a new cell, test 9 379, test 10 736 (only 62
  cells eaten), and test 4 281 before its catch. That is most of the points left.
- **How well the bot predicts a ghost's choice at junctions:** 57% before turn 50, 71% until turn 150, 90% after.
  The real rule explains 80 to 100% of the early moves, so the bot's early guess of each ghost's target (which
  corner) is poor. Test 4's ghosts stay at 54% all game.
- **Clock:** at most 1 cut turn per game, no timeouts.

**V22 submitted (41830587):** the best stays 3500, rank 226.

**V23: against stalls (not better yet).** On the real test 10 the bot knew 308 food cells, often 4 to 11 cells
away, but every plan rated survival at 97 to 100%, and 1% of survival was worth 10 cells: a safe loop always won.
It is shut in the top-right quarter, whose only exits cross the maze's edges into unseen cells.

V23 adds two changes:
- a pull towards the nearest food (FOOD_STEP per cell from a plan's end);
- a cap: survival above SAFE_CAP=0.95 counts as 0.95, so points decide between plans that safe.

Simulator totals (score plus 100 per survival; 100 games each):

| Version | Seed 3 | Seed 11 | Mean |
|---|---|---|---|
| V22 | 3264 | 3285 | 3275 |
| V23 (food pull only) | 3368 | 3073 | 3220 |
| V23 (pull + cap) | 3488 | 3005 | 3247 |
| V23, UNKNOWN_SAFE=1.0 | 2975 | 3169 | 3072 |

The differences are within the noise: one seed of 100 games swings by ±250. On real test 10, UNKNOWN_SAFE=1.0
scored 400 instead of 224, but that is one draw. Telling these versions apart will need several hundred games
each.

**500 games each** (50 per test, seed 21; total = score + 100 per survival; ± is the 95% range):

| Version | Total | Survivals |
|---|---|---|
| V22 | 3086 ± 142 | 119 |
| V23 | 3182 ± 144 | 105 |
| V23, UNKNOWN_SAFE=1.0 | 3188 ± 144 | 93 |

The range on a difference between two versions is about ±200, so these three are still tied. V23 is ahead,
but not proven. Settling a 100-point difference would take about 2000 games each.

**V24: exact lookahead (playouts).** For each allowed first move, playouts of ROLL_HORIZON turns: the ghosts move
by the rule (learned target, phase's chance of straying, waiting ghosts released at 29 and 89 cells eaten), I move
by a quick policy (fresh cells, away from where the ghosts go next, no turning back). The best average wins.
Loops, edges, phases and the release come out of the playouts by themselves.

- A bug first made every playout freeze: unseen cells were open to the policy but closed to the move. After the
  fix, playouts compare the moves fairly, with common random numbers.
- Results (100 games, seed 3): **~2530 with 40-turn playouts** (25 turns: ~2115; 30: ~2360; 20: ~2570).
- **Test 10: 507**, the best of any version (V22 ~370, V4 513). But V24 is caught 86 times in 100. Its policy
  in the playouts is too crude to escape pincers, and only about 300 playouts of 40 turns fit in CodinGame's
  time.
- **V25 (V22's plans on half the budget, playouts when the best plan eats nothing): ~2950,** below V22 on the
  same games (3264). Half the budget costs the plans too much survival.

Next for the playouts: a better policy inside them, for example one that keeps the room to escape that the
engine used (the engine survived 77% of its games), or playouts started from the plans' best paths rather than
from a single move.
