# A new bot: design draft

Built from what we know (27 November). It replaces the survival-era stack (V7 to V37) with a design aimed at the
real goal, clearing the maze, that should hold on mazes and ghosts we have not seen.

## Goals, in order

1. **Never lose a game to the code.** No crash and no timeout, whatever the number of ghosts or the maze size.
   This is needed for 100% completion; below that a submission never counts.
2. **Clear the maze.** Clearing a maze of N cells at one cell per turn is worth about N + 1,150. Being caught
   loses the cells left plus that bonus. Surviving to turn 999 is worth only 100.
3. **Hold up on what the tests don't show:** more ghosts, another timer, other chase rules, other release counts.
4. **Stay deterministic and cheap.** CodinGame is about 10 times slower than the laptop, so turns run on a fixed
   work budget, with a 45 ms clock as a safety net.

## The pieces

### 1. What the bot knows about the maze

- **The map:**
  - cells seen (walls and free);
  - cells the ghosts walked on (free);
  - a symmetry guess, used **only for planning** and never for safety.
- **The junction graph:** junctions, corridors with their cells and length, and dead ends. Rebuilt when new
  cells appear; it is cheap.
- **Food:** uneaten free cells, plus unseen cells next to a free cell, likely food.

### 2. What the bot knows about each ghost: a set of hypotheses

For each ghost, every model still consistent with what it has done:

- **Scatter target:** each corner's point, 1 in and 2 up or down from the corner. A few other offsets are also
  allowed, in case the validators differ.
- **Chase rule:**
  - me;
  - 1, 2, 3 or 4 cells ahead of me;
  - Clyde, at a few thresholds;
  - an Inky-like vector.
- **Mode:** a global belief about scatter or chase:
  - the measured timer as the prior;
  - shifted versions of it;
  - "seen now", from the junctions where scatter and chase disagree.
- **Release:** waiting, or moving. A waiting ghost may leave at the next count of cells eaten, or at any turn if
  the counts don't match.
- **The unknown ghost:** when no hypothesis survives (like test 4's ghost 1), it is treated as **worst case**:
  any move at every junction, within reach.

Hypotheses are dropped only after mistakes, with a small tolerance, so a single unexpected move doesn't empty the
set.

### 3. Safety: a hard filter

A move is allowed only if **an escape exists for 15 turns** against every track: one track per ghost and per
hypothesis still alive (V34), plus the reach of unknown ghosts. The escape uses seen cells only.

- **When nothing passes:** take the move whose escape lasts the longest.
- **Track count:** grows with the number of ghosts. There is no fixed limit.

### 4. Strategy: a tour of zones

- **Zones:** the known map is cut into zones of a few connected corridors each (graph clustering).
- **The tour:** an order of the zones with food: nearest first, then improved by swapping zones (2-opt) on the
  zone graph. Within a zone, eat corridors fully, so no lone cells are left behind.
- **Each turn:**
  1. Follow the route to the next cell of the tour, if the safety filter allows it.
  2. If not, pick the zone with the best value: food, minus distance, minus danger. Danger comes from ghost
     arrival times on its entry corridors.
- **Commit and verify** (V27): keep the route while the ghosts behave as projected; replan when a ghost does
  something else or the margin drops.
- **Timing:**
  - Enter dangerous zones during scatter (seen or expected).
  - Eat near the ghosts' start before they are released.
  - Keep easy-to-leave leftovers for the late game, when ghosts chase for good.

### 5. Running the turn safely

- Arrays sized from the input.
- Every loop checks the work budget, and the expensive loops check the clock.
- Each turn's thinking is wrapped: on any error, play a simple safe move.
- Warm-up searches on turn 1, which allows 1 s.

## Measuring it

- **Simulator, "validator-like" set:** the same 7 mazes at 4, 5 and 6 ghosts, the measured timer and shifted
  ones, and other release counts. The extra ghosts use rules drawn from the ones we know.
- **What to report:** clear rate, clear turn, catches, completion (no crash, no timeout) and the score.
- **What counts:** a gain counts only above about 700 on 100 games, or with a clear jump in clear rate.
- **The Patterns tab:** run on every new version, to see what still causes catches.
- **CodinGame:**
  - the 10 tests for timing and crashes;
  - submissions judged on the site's completion and points (the API lags).

## Steps

1. **Simulator:** the validator-like set (more ghosts, other timers, other releases), and a crash/time check.
2. **Skeleton:** the turn loop with input, map, graph and timing guards. Plays a plain nearest-food tour. Check
   that it never crashes.
3. **Ghost hypotheses:** learning and the unknown-ghost fallback. Measure prediction accuracy, as done for V30.
4. **Safety filter:** escapes against every track. Measure catches with the plain tour on top.
5. **Zone tour:** commit and verify, and the timing rules. Measure clears.
6. **Submit** once the validator-like set is clearly better than V34 there.
