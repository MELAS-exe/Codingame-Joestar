# Strategies and results

Each version below starts with the idea in plain words, then shows the code that matters and its
scores on the 10 test cases (`M1L1` is test 1). Scores are 2 points per new cell, plus an
unexplained bonus of about 100 in some games. Nothing has been submitted yet.

| Version | Idea | Total (10 tests) |
|---|---|---|
| [V0](#v0--one-letter-every-turn) | One letter every turn (experiments) | test 1 only: 2 to 16 |
| [V1](#v1--fewest-visits) | Go to the neighbour you visited least | 756 |
| [V2](#v2--nearest-safe-dot) | Walk to the nearest safe unvisited cell | 1300 |
| [V3](#v3--room-to-escape) | Keep room to escape, then eat | 2722 |
| [V4](#v4--zones-and-predicted-ghosts-current) | Zones and predicted ghosts (current) | **3356** |
| [V5](#v5--learn-each-ghosts-rule-off) | V4 + learn each ghost's rule during the game | simulated: same as V4 |
| V6 | V4 + only moves sure to survive 12 turns, whatever the ghosts do | simulated: 3465, caught 50/100 |
| V7 | Plans from junction to junction 40 turns ahead, loops, the maze's symmetry | simulated: 3095, caught 42/100 |
| V8 | V7's plans scored on a danger map (chance a ghost is on each cell), survival first | simulated: 3221, caught 46/100 |

Each version is its own complete file in [`bots/`](bots): `Player_v0.java` to `Player_v8.java`.

---

## V0 – One letter every turn

**Idea.** Not a strategy but the first experiments: play the same letter every turn, compare the logs,
and work out what each input and letter means.

```java
System.out.println("A");   // then B, C, D, E in other runs
```

**Results on test 1.** A: 16, B: 2, C: 2, D: 2, E: 14. Comparing the inputs turn by turn showed that the
last pair is you, the four characters are walls (up, right, down, left), and the other pairs chase you.

---

## V1 – Fewest visits

**Idea.** Keep a grid that counts how many turns you spent on each cell. Each turn, among the
neighbours that aren't walls, move to the one with the smallest count. New cells (count 0) come
first, so the bot keeps finding dots. It ignores the ghosts completely.

```java
String action = "B";
int best = Integer.MAX_VALUE;

if (up == '_' && visits(maze, myX, myY - 1) < best) {
    best = visits(maze, myX, myY - 1);
    action = "C";
}
if (right == '_' && visits(maze, myX + 1, myY) < best) {
    best = visits(maze, myX + 1, myY);
    action = "A";
}
// same for down ("D") and left ("E")
```

**Results.** 110, 40, 122, 110, 26, 26, 26, 80, 54, 162: **756**.
Most games ended in under 60 turns: the bot walked straight into ghosts.

---

## V2 – Nearest safe dot

**Idea.** Two breadth-first searches (BFS: explore the maze one step of distance at a time).
The first, from all ghosts at once, gives how many moves the nearest ghost needs to reach each
cell. The second, from you, only walks through cells you reach **before** any ghost, and stops at
the first unvisited cell. Remembering the first move of each path gives the move to play. When no
safe unvisited cell exists, move where the ghosts are furthest.

```java
// BFS from me through safe cells; the first unvisited cell found gives the move to play
if (ghostDistance[y][x] <= next) {
    continue;   // a ghost could be there first
}
myDistance[y][x] = next;
firstMove[y][x] = next == 1 ? d : firstMove[cell[1]][cell[0]];
if (visits[y][x] == 0) {
    return firstMove[y][x];
}
```

**Results.** 118, 132, 108, 114, 172, 180, 58, 104, 52, 262: **1300**.
Two problems showed up in the logs:
- **Edge openings:** the bot stopped there, thinking they were dead ends. The maze wraps around.
- **Dead ends:** a cell can be safe to reach but impossible to leave, and the bot walked into such corridors.

---

## V3 – Room to escape

**Idea.** Three changes, each from something the logs showed:

1. **The maze wraps around**, so every neighbour goes through `wrap`.
2. **Ghosts don't turn back**, so a ghost's first step can't be the cell it just left. This makes
   cells behind a ghost safe.
3. **Look ahead before moving.** For each free neighbour, count the cells you could still reach
   before any ghost ("room"). A move with little room is a trap. Pick the move with the most room
   (counting up to 60 cells, `ENOUGH_ROOM`), then the nearest unvisited cell, then the fewest visits.

```java
// The maze is a torus: leaving on one side brings you back on the other
static int wrap(int value, int size) {
    return (value + size) % size;   // Java's % keeps the sign: -1 % 28 is -1
}
```

```java
// in ghostDistances: a ghost's first step can't be the cell it just left
if (current == 0 && x == previousX[i] && y == previousY[i]) {
    continue;
}
```

```java
// in explore: compare the safe moves
int[] result = lookAhead(maze, visits, ghostDistance, myX, myY, x, y);
int room = Math.min(result[0], ENOUGH_ROOM);
int dot = result[1];
boolean better = room > bestRoom
        || (room == bestRoom && dot < bestDot)
        || (room == bestRoom && dot == bestDot && visits[y][x] < bestVisits);
```

```java
// in lookAhead: only walk through cells I reach before any ghost
if (maze[y][x] == WALL || distance[y][x] != FAR || ghostDistance[y][x] <= current + 1) {
    continue;
}
```

**Results.** 118, 312, 682, 180, 234, 224, 166, 192, 52, 562: **2722** (reproduced on 2026-11-26).
We tried four settings; the one kept lets ghosts move through unknown cells (cautious) and uses a room of 60:

| Ghosts through unknown cells | `ENOUGH_ROOM` | Total |
|---|---|---|
| yes | 25 | 2304 |
| no | 25 | 1744 |
| no | 60 | 1838 |
| **yes** | **60** | **2722** |

All four were tuned on these same 10 tests, so the hidden validators may score lower.

**Still weak.**
- **Early traps:** tests 1 and 9 end within 63 turns.
- **Safe but not eating:** test 4 reaches turn 999 with only 180 points, because room always wins over dots.
- **Unknown cells count as room**, so the bot can see an escape that is really a wall.

---

## V4 – Zones and predicted ghosts (current)

**Idea.** Give the bot a long-term goal and a better idea of where ghosts will be.

1. **Predict the ghosts.** Simulate each ghost 10 turns ahead. It never turns back, and with a
   probability of 90% (`CHASE`) it takes the move that brings it closest to you; otherwise it takes
   one of its other moves. This gives, for each turn and cell, the chance that a ghost is there.
2. **Zones.** Split the maze into a grid of zones of about 7×7 cells, so it fits any maze size. Score
   each zone by its uneaten cells, divided by how far it is, and halved when a ghost can get there
   first. The best zone is the target.
3. **Search paths.** Try every move (and staying) turn after turn, 10 turns deep, keeping only the 200
   best paths (a beam search). A path is worth the cells it eats, each weighted by the chance of
   still being alive then, plus a big bonus for surviving, room to escape at the end, and being
   close to the target zone.
4. **Keep V3's safety.** Probabilities missed two ghosts closing in from both sides, so the first
   move must also be one of the moves with the most worst-case room, as in V3.

```java
// predictGhosts / spread: a ghost goes to the cell closest to me with probability CHASE
boolean wins = toMe[ny][nx] == closest;
double share = others == 0 ? p / winners
        : wins ? p * CHASE / winners : p * (1 - CHASE) / others;
next[ny][nx][d] += share;
```

```java
// planV4: one step of the beam search (d = 4 means stay)
double risk = Math.min(1, danger[t][y][x] + danger[t - 1][y][x]);   // a ghost here now, or crossing me
n.alive = p.alive * (1 - risk);
n.points = p.points + n.alive * dotValue(maze, visits, x, y, p, width);
n.score = n.points + SURVIVAL_WEIGHT * n.alive;
```

```java
// planV4: only first moves with the most worst-case room (V3's rule) are allowed
room[d] = Math.min(lookAhead(maze, visits, ghostDistance, myX, myY, x, y)[0], ENOUGH_ROOM);
...
allowed[d] = room[d] >= 0 && room[d] >= bestRoom;
```

```java
// distanceToTargetZone: zones follow the maze size
int zonesX = (width + ZONE_SIZE - 1) / ZONE_SIZE;   // ceil(width / 7)
int zonesY = (height + ZONE_SIZE - 1) / ZONE_SIZE;
double danger = ghosts[zy][zx] <= near[zy][zx] ? 2 : 1;   // a ghost gets there first
double score = dots[zy][zx] / (1 + near[zy][zx] / 5.0) / danger;
```

The search stops going deeper after 60 ms (`TIME_LIMIT_NS`), so a slow turn plans fewer turns ahead
instead of running out of time. The slowest turn we measured took 91 ms, on turn 1 while Java is still
compiling the code; the others stayed under 80 ms.

**Results.** 686, 296, 216, 180, 202, 486, 246, 206, 212, 626: **3356**, against 2722 for V3 (+23%).

| Version tried | Total |
|---|---|
| Probabilities only, `CHASE` 0.8 | 2766 |
| + V3's safety on the first move | 2744 |
| + `CHASE` 0.95 | 3288 |
| **`CHASE` 0.9 (kept)** | **3356** |
| `CHASE` 1.0 | 3290 |
| `CHASE` 0.95, survival weighted 150 | 2682 |
| `CHASE` 0.95, zone weighted 12 | 2742 |
| `CHASE` 0.95, 14 turns ahead | 2848 |

- **What matters most:** predicting the ghosts sharply (`CHASE` 0.9 to 1.0) gains about 20%.
- **Small differences are noise:** changing one early move leads to a completely different game,
  so gaps of a few percent between settings don't mean much.
- **Tuned on the same tests:** all of this was measured on the 10 public tests, so the hidden validators
  may score lower.

**Still weak.**
- **Worse than V3 on some tests:** test 3 dropped from 682 to 216, and test 5 from 234 to 202.
- **Corridor zones aren't done:** the switch to zones along the corridors, once enough of the map is
  known, is the next step.
- **The 100-point bonus** is still unexplained (see the follow-ups below).

### V4 follow-ups: why the score doesn't jump

We logged V4 like V3 and compared where the turns go (all numbers from the 10 test cases):

| | V3 | V4 |
|---|---|---|
| Turns played | 3,820 | 4,912 |
| Cells eaten | 1,218 | 1,481 |
| Games reaching turn 999 | 3 | 4 |

- **Some mazes are almost finished.** Test 1: 293 of the 300 known free cells eaten (686 points). Test 6: 193 of 196
  (486). A rough ceiling, if every maze were fully eaten with the bonus, is around 5,800; V4 is at 58%.
- **Getting caught costs the most (about 2,000 points).** Tests 2, 3, 5, 7, 8 and 9 have 4 ghosts and end between
  turns 130 and 185, with two or three ghosts 1 cell away. Until the last turn or two, the bot predicts 86 to 100%
  survival: the prediction sends ghosts to where I am **now**, but a pincer only forms as they react to my moves.
- **Endless escaping (test 4).** 40 cells eaten, then 896 turns without a new one. Ghosts revealed 132 more cells,
  but the one ghost that turns back paces up and down column 5, guarding the way. The bot survives to turn 999 by
  running in a loop, with 180 points.
- **Getting closer to ghosts without noticing (M1L1, turns 36 to 50).** At the junction (21,28) the bot went up
  towards a ghost, the nearest ghost fell from 16 to 4 cells, and it still rated its survival 99 to 100%. A path only
  loses value when a ghost can actually reach it within 10 turns, so a ghost 4 cells away counts like one 30 away.
- **The 100-point bonus** came in every game that reached turn 999, but also in two V1 games caught at turns 5 and
  11. So it isn't only survival; a special cell is possible.
- **Cells beside a ghost's path are walls** 92% of the time when the ghost goes straight (32,981 walls, 3,036 free),
  57% when it turns. True on straight stretches, weak at junctions.

**Two experiments (in the code, off by default).**

- `REACTIVE`: in the search, ghosts chase where the path takes me, keeping every equally close choice.
- `MARGIN_WEIGHT`: a path is worth more when it ends far from the ghosts.

| Setting | Runs on the same 10 tests | Totals |
|---|---|---|
| V4 as committed | 2 | 3356, 3356 |
| `REACTIVE` | 1 | 3260 |
| `MARGIN_WEIGHT` 8 or 20 | 1 each | 2726, 2120 |
| `REACTIVE` + `MARGIN_WEIGHT` 8 | 3 | 3576, 2878, 3032 |
| `REACTIVE` + `MARGIN_WEIGHT` 8, 120 paths | 2 | 3360, 3646 |

- **Run-to-run noise is about 700 points.** With `REACTIVE`, some turns hit the time limit, the search stops at a
  different depth, one move changes and the rest of the game with it. The same code then scores 2878 to 3646.
- **So none of these changes is proven.** Their differences are smaller than the noise. V4 as committed plays the
  same every run (3356 twice).
- **`REACTIVE` is too slow as written:** the slowest turn took 133 ms, over the 100 ms limit.

To measure improvements reliably, we need many more games than the 10 public tests: hence the simulator below.

### The simulator, and the ghosts' personalities

[`simulator/`](simulator/) plays the bot on the 10 mazes rebuilt from our logs, hundreds of games at a time,
with a web interface to watch games and compare settings (see its [README](simulator/README.md)).

Building it showed that **ghosts don't all chase**. Fitting each ghost's choices at junctions:

| Test | Ghosts | Rule that fits best |
|---|---|---|
| 1, 3, 6 | most | Chase you, 84 to 95% of their choices |
| 2, 5, 7 | most | Chase you, 62 to 81% |
| 4 | all four | Head for a fixed cell of their own, 74 to 84% (patrols) |
| 10 | 0, 1, 2 | **Flee from you**, 67 to 79% |
| 10 | 3 | Chase you, 89% |
| 8, 9 | all | No rule fits well (51 to 59%) |

So in test 10, V4 spent its game avoiding three ghosts that were running away from it, and V4's single
`CHASE` setting is wrong for many ghosts. **A bot that learns each ghost's rule during the game** (counting at
each junction whether the ghost chased or fled) could treat fleeing ghosts as harmless and predict patrols.

**Simulated comparison**, 20 games per test, ghosts as measured:

| Setting | Simulated total | ± range |
|---|---|---|
| V3 (`STRATEGY=3`) | 3056 | 195 |
| V4 as committed | 3244 | 191 |
| `MARGIN_WEIGHT=8` | 3410 | 185 |
| `REACTIVE=true` | 3314 | 186 |
| `REACTIVE=true`, `MARGIN_WEIGHT=8` | 3328 | 175 |

The margin is the most promising (+166) but still inside the range: more games are needed before switching
it on. Real CodinGame scores sit in the same region (V4: 2948, V3: 2416 without the bonus).

**Measurement behind point 1.** We logged every ghost on the 10 test cases and checked each choice at a
junction (where it had at least two ways forward and the map around it was known):

| Rule | Matches the ghost's choice |
|---|---|
| Random choice | about 46% |
| Cell closest to you **now** | **80%** of 2,413 choices |
| Cell closest to you next turn | 80% |
| Cell closest to 2 cells ahead of you | 80% |
| Cell closest to where you were last turn | 66% |
| Cell closest to 4 cells ahead of you | 76% |

- **Ties count as part right:** when two options were equally close, a match counts 1/2.
- **Long, well-mapped games:** "closest to you now" reaches 95 to 98% (test 3, and ghost 3 in test 10).
- **Short games:** some ghosts fall to 50 to 60%. That may be a different behaviour, or just our partial map
  of the maze giving the wrong distances. We can't tell yet.
- **Turning back:** 166 of 14,667 ghost moves, all by one ghost in test 4 that paces up and down a column.

---

## V5 – Learn each ghost's rule (off)

**Idea.** The simulator showed that ghosts don't all chase: some flee, some patrol. So V5 watches each ghost
during the game. At every junction it passes, the bot checks whether the ghost took the move closest to where
I was (chase) or the furthest (flee), using only cells known to be free. Each ghost then gets its own rule and
rate, starting from "chases 85%". A ghost that fled at least 65% of 15 or more choices is mostly harmless: the
worst-case safety check only watches it within 2 cells.

```java
// learnGhosts: judge one choice of a ghost at a junction
int chosen = toMe[ghostY[g]][ghostX[g]];
decisions[g]++;
if (chosen == closest) chased[g]++;
if (chosen == furthest) fled[g]++;
```

```java
// each turn: the ghost's rule, with 4 "chasing" decisions assumed before any evidence
double chaseRate = (chased[g] + PRIOR_DECISIONS * PRIOR_CHASE) / (decisions[g] + PRIOR_DECISIONS);
double fleeRate = (fled[g] + PRIOR_DECISIONS * (1 - PRIOR_CHASE)) / (decisions[g] + PRIOR_DECISIONS);
GHOST_FLEES[g] = fleeRate > chaseRate;
```

**What we learned building it.**
- **Distances through unknown cells fooled it.** The first version measured them on the map with unknown cells
  open, and saw test 10's fleeing ghosts as 50/50. With known cells only, it finds them: 70 to 85% flee.
- **Ignoring fleeing ghosts got the bot caught.** They still turn towards you 15 to 30% of the time, and test
  4's patrolling ghosts can briefly look like they flee. Hence the 2-cell limit and the 15 choices required.

**Results (simulator).**

| | All 10 tests, 20 games each | Test 10, 40 games |
|---|---|---|
| V4 | 3253 ± 191 | 589, survived 34/40 |
| V5 | 3222 ± 192 | 580, survived 28/40 |
| V5, no ghost ever harmless | | 575, survived 32/40 |

**Why it doesn't help.** Test 10, the one with fleeing ghosts, is already close to its ceiling with V4 (about
680 points for its 341 known cells). The points are lost on tests 1, 3, 5 and 6, where the ghosts do chase, so
knowing their rule changes nothing. V5 stays in the code, switched off.

**Next.** Escaping chasers better is where the points are. Tuning V4's settings automatically in the simulator
(random search or CMA-ES over `SURVIVAL_WEIGHT`, `ROOM_WEIGHT`, `ZONE_WEIGHT`, `CHASE`, `MARGIN_WEIGHT`...),
checked on tests kept aside, is the cheapest way to try.
