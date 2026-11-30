import java.util.*;

// V22 - The ghosts are predictable: use it. (1) How often a ghost follows its target depends on the phase of the
// game, as measured on real games: FOLLOW_EARLY before turn 50, FOLLOW_MID until turn 150, then FOLLOW_LATE
// (almost always), so late in the game each ghost is one predicted path instead of a spreading cloud, and the
// re-scoring gets much cheaper. (2) The worst-case filter (V6: a move must survive EVERY path EVERY ghost could
// take) is replaced, when RULE_FILTER is on, by the rule: a move is only refused if a ghost following the rule
// (or, while ghosts are less predictable, any of its moves) lands on me or swaps with me next turn. The plan
// decides the rest.
// V21 - Exploring is allowed while chased. Before planning, the moves proven to survive LONGEST_SAFE turns through
// cells I have seen are the only ones allowed; a move into unseen cells can never be proven that way, so once the
// seen part is eaten the bot circles it forever (test 10: 600+ turns in "long20" mode). Now the moves proven to
// survive as long when unseen cells may be free are allowed too, and the plan (V20: unseen cells are a way on)
// chooses between them.
// V20 - Unseen cells are a way on. Until V19 a plan that walks into a cell I haven't seen stops there and is judged
// as if I then stood on it until the horizon: deadly with ghosts behind me, so the bot never explores while chased
// (test 10: it circles the half it has eaten for hundreds of turns while the other half, reached through the
// maze's edges, stays unseen). Now such a plan's survival is counted UNKNOWN_GRACE turns past its end, then times
// UNKNOWN_SAFE (the unseen part may be a dead end).
// V19 - V18, faster: the ghosts' moves come from tables built once a turn (no array per move, so no garbage
// collection pauses), and the danger map follows only the states a ghost may be on (like V10's re-scoring) instead
// of every cell of the maze. Same moves as V18 for the same work, except the danger map (chances under
// DANGER_PRUNE dropped), so more work fits in CodinGame's time.
// V18 - V15, deterministic: every turn does a fixed amount of work (WORK_BUDGET, counted in search steps)
// instead of stopping on the clock, so the same game always gets the same moves and CodinGame's tests give one
// exact score per version. A clock (SAFETY_NS) only cuts a turn that would run far too long.
// V15 - V10 with the real ghosts' rule, measured on 110 real CodinGame games (simulator/ghost_rules.py, fit_mix.py):
// at each junction a ghost takes the move closest IN A STRAIGHT LINE (no wrapping around the edges) to its
// target, ties broken up, left, down, right. Its target is me, 2 cells ahead of me, or a corner (early in the
// game, ghosts head for their corners, Pac-Man-like); late in the game they follow it 95 to 100% of the time.
// The bot learns each ghost's current target from the junctions it sees it take, and its danger map and its
// re-scoring of plans move the ghosts with that rule. (V10 used the distance along the maze's paths, with
// wrapping, which is not what the ghosts do.)
// V10 - Ghosts that follow the plan. V9's danger map aims every ghost at where I am NOW, so over 40 turns a ghost's
// chance flows past my current cell and spreads out, and staying near a spot looks safer than it is. V10 keeps
// V9's search to find candidate plans, then re-scores the best ones with a danger of their own: each ghost's
// chance spreads turn by turn towards where THAT plan has me (where I stay once it ends). Survival first.
// Every version is a complete bot: paste it into CodinGame as it is (the class must be named Player).
class Player {

    static final String MOVERIGHT = "A";
    static final String MOVENONE = "B";
    static final String MOVEUP = "C";
    static final String MOVEDOWN = "D";
    static final String MOVELEFT = "E";

    // the four directions, in the order of the inputs: up, right, down, left
    static final int[] DX = {0, 1, 0, -1};
    static final int[] DY = {-1, 0, 1, 0};
    static final String[] MOVES = {MOVEUP, MOVERIGHT, MOVEDOWN, MOVELEFT};

    static final char UNKNOWN = '\u00B7';
    static final char FREE = '_';
    static final char WALL = '#';
    static final int FAR = 1000000;   // "never reached"
    static final int ENOUGH_ROOM = 60;    // a move leading to fewer safe cells looks like a trap

    // the search (V7): plans from junction to junction, ghosts predicted turn by turn
    static final double CHASE = 0.9;         // chance a ghost takes the move that brings it closest to me
    static final int LONG_HORIZON = 40;      // turns planned ahead
    static final int BEAM7 = 300;            // plans kept at each junction step
    static final int END_CHECKS = 150;       // best plans whose end is checked
    static final int MAX_GHOST_CELLS = 6;    // cells a reacting ghost may be on (when it has equal choices)
    static final boolean WAITING_STAYS = true;   // in the plan, a ghost that hasn't moved yet keeps waiting
    static final int ZONE_SIZE = 7;          // target side of a zone, in cells
    static final double UNKNOWN_DOT = 0.5;   // an unknown cell may be a dot or a wall
    static final boolean EXPLORE_UNSEEN = true;   // V21
    static final int UNKNOWN_GRACE = 2;      // V20: a plan into an unseen cell is checked this many turns past its end
    static final double UNKNOWN_SAFE = 0.9;  // ... then this is its chance to go on safely
    static final double ZONE_WEIGHT = 3;     // value of ending close to the target zone
    // the maze's symmetry fills in unseen cells
    static final int SYMMETRY_MIN = 60;      // pairs of free cells that must agree before trusting a symmetry
    static final double SYMMETRY_ERRORS = 0.02;   // share of pairs that may disagree
    static String ghostPaths = "";          // this turn: where the plan expects each ghost to go
    static final int GHOST_PATH_TURNS = 20;  // turns of the ghosts' predicted paths printed for the replays
    static String symmetryNote = "";        // this turn: the symmetries trusted
    static final String[] SYMMETRIES = {"left-right", "top-bottom", "rotation", "diagonal", "anti-diagonal"};

    // the danger map (V8)
    static final double START_CHANCE = 0.05;     // each turn, the chance a waiting ghost sets off
    static final double BEAM_SHARE = 0.65;   // V18: share of the work budget the plan search may use
    static final double ENDS_SHARE = 0.97;   // ... and with the re-scoring of its best plans
    static final long W_TURN = 1;   // V19: a turn of a ghost in the re-scoring
    static final long W_WALK = 2, W_GHOST = 1, W_SURE = 66, W_DANGER = 100;   // V18: cost of each step (about 85 ns each unit here)
    static final double SURVIVAL_FIRST = 1000;   // survival comes first: 1% more chance to live beats 10 points
    static final double PRUNE = 0.001;
    // V15: the real ghosts' rule
    static final double FOLLOW_EARLY = 0.9;     // V22: how often a ghost takes the move towards its target, before turn 50
    static final double FOLLOW_MID = 0.88;      // ... until turn 150 (real ghosts: 78 to 93%)
    static final double FOLLOW_LATE = 0.99;     // ... then (real ghosts: 98 to 100%)
    static final boolean RULE_FILTER = true;    // V22: refuse only the moves the rule says are caught next turn
    static final double SURE_FOLLOW = 0.97;     // at or above this, a ghost's next move is taken as known
    static double FOLLOW = FOLLOW_EARLY;        // this turn's
    static int turnNow = 1;
    static final double TARGET_MEMORY = 0.9;    // weight of past decisions when learning a ghost's target
    static final int[] TIE_RANK = {0, 3, 2, 1}; // ties broken up, left, down, right (rank of up, right, down, left)
    static double[][] targetScore = new double[0][6];
    static int[] ghostTarget = new int[0];      // each ghost's target: 0 me, 1 two ahead of me, 2 to 5 a corner
    static int lastStepX, lastStepY;            // my last step           // V10: a ghost's chances under this are dropped (speed)
    static final double DANGER_SHARE = 0.35;     // share of the turn's budget the danger map may use

    // V6: only allow first moves that are sure to survive SAFE_TURNS turns, from where ghosts CAN be each turn
    static final int SAFE_TURNS = 12;
    static final int LONGEST_SAFE = 20;      // try first to be sure for this many turns, then 16, then SAFE_TURNS
    static final boolean REACH_UNKNOWN = true;    // may my escapes go through cells I haven't seen?
    static final int REACH_ROOM = 8;         // enough safe end cells: more doesn't make a move safer
    static boolean escapeUnknown = false;   // may sureMoves' escapes go through unseen cells?
    static String safety = "v3";            // this turn: longN, seen, unseen, shortN, none (V3 decided) or v3
    static String plannedPath = "";         // this turn: the cells of the chosen path

    // the time budget: CodinGame allows 100 ms per turn, on servers slower than ours. Everything this turn must
    // finish within BUDGET_NS of reading the input; each expensive step cuts its work short when time runs out.
    // V18: the budget is counted in work (search steps, weighted by their cost), not in time
    static final long WORK_BUDGET = 100_000L;   // V19: measured on CodinGame, 130k or more fit in 60 ms on almost every turn
    static final long SAFETY_NS = 80_000_000L;   // never go past this, whatever the work (CodinGame's limit: 100 ms)
    static final long FIRST_SAFETY_NS = 700_000_000L;   // turn 1: Java warms up, and CodinGame allows 1 s
    static long safetyNs = FIRST_SAFETY_NS;
    static boolean clockCut = false;
    static final int WARM_UPS = 8;                    // turn 1: searches run only to warm Java up
    static final long WARM_NS = 400_000_000L;         // ... within this time    // this turn, did the clock cut the work? (then the game may differ)
    static long turnStart = 0;
    static long work = 0;
    static boolean used(double share) {   // has this share of the turn's budget gone?
        if (work > (long) (share * WORK_BUDGET)) {
            return true;
        }
        if (System.nanoTime() - turnStart > safetyNs) {   // the clock: only for a turn far too long
            clockCut = true;
            return true;
        }
        return false;
    }
    static long markWork, markNs;
    static void mark(String stage) {   // measuring: the work and time of each stage
        if (MEASURE) {
            long ns = System.nanoTime();
            System.err.println("WK " + stage + " " + (work - markWork) + " " + (ns - markNs));
            markWork = work;
            markNs = ns;
        }
    }
    static final boolean MEASURE = false;

    public static void main(String args[]) {
        Scanner in = new Scanner(System.in);
        int mazeHeight = in.nextInt();
        int mazeWidth = in.nextInt();
        int coordsCount = in.nextInt();
        in.nextLine();

        // what each cell is: UNKNOWN, FREE or WALL. 'seen' holds what I have seen; 'maze' adds what the maze's
        // symmetry tells about the cells I haven't seen
        char[][] seen = new char[mazeHeight][mazeWidth];
        for (char[] row : seen) {
            Arrays.fill(row, UNKNOWN);
        }
        char[][] maze = seen;

        // how many turns I have spent on each cell
        int[][] visits = new int[mazeHeight][mazeWidth];

        int ghostCount = coordsCount - 1;   // everyone except me
        int[] ghostX = new int[ghostCount];
        int[] ghostY = new int[ghostCount];
        int[] previousX = new int[ghostCount];   // where each ghost was last turn
        int[] previousY = new int[ghostCount];
        int[] beforeX = new int[ghostCount];     // ... and two turns ago (V15: to learn its target)
        int[] beforeY = new int[ghostCount];
        int meX1 = -1, meY1 = -1, meX2 = -1, meY2 = -1;   // where I was one and two turns ago
        targetScore = new double[ghostCount][6];
        ghostTarget = new int[ghostCount];
        int count = 1;

        // game loop
        while (true) {
            char[] around = new char[4];
            for (int d = 0; d < 4; d++) {
                around[d] = in.nextLine().charAt(0);
            }
            turnStart = System.nanoTime();   // the turn's clock starts when its input arrives
            work = 0;
            clockCut = false;
            markWork = 0;
            markNs = turnStart;
            for (int i = 0; i < ghostCount; i++) {
                beforeX[i] = previousX[i];
                beforeY[i] = previousY[i];
                previousX[i] = ghostX[i];
                previousY[i] = ghostY[i];
                ghostX[i] = in.nextInt();
                ghostY[i] = in.nextInt();
                if (count == 1) {   // no history yet
                    previousX[i] = ghostX[i];
                    previousY[i] = ghostY[i];
                    beforeX[i] = ghostX[i];
                    beforeY[i] = ghostY[i];
                }
                seen[ghostY[i]][ghostX[i]] = FREE;   // a ghost walks here, so it's a path
            }
            int myX = in.nextInt();   // I'm last
            int myY = in.nextInt();
            in.nextLine();

            visits[myY][myX]++;
            seen[myY][myX] = FREE;
            for (int d = 0; d < 4; d++) {
                seen[wrap(myY + DY[d], mazeHeight)][wrap(myX + DX[d], mazeWidth)] = around[d];
            }
            maze = withSymmetry(seen);
            buildGhostMoves(maze);   // V18: each ghost state's moves, for this turn's maze
            System.err.println("SYM" + symmetryNote);
            // V15: learn each ghost's target from the junction it just took, then remember my last step
            if (meX2 >= 0) {
                learnTargets(maze, ghostX, ghostY, previousX, previousY, beforeX, beforeY, meX1, meY1, meX2, meY2);
            }
            lastStepX = meX1 < 0 ? 0 : stepBetween(meX1, myX, mazeWidth);
            lastStepY = meY1 < 0 ? 0 : stepBetween(meY1, myY, mazeHeight);
            meX2 = meX1;
            meY2 = meY1;
            meX1 = myX;
            meY1 = myY;

            System.err.println("turn " + count + ", me: " + myX + " " + myY);
            if (count % 25 == 1) {   // the whole map is a lot of text: print it now and then
                printMaze(maze, visits, myX, myY, ghostX, ghostY);
            }

            int[][] ghostDistance = ghostDistances(maze, ghostX, ghostY, previousX, previousY);
            safety = "v3";
            plannedPath = "";
            ghostPaths = "";
            // V18: turn 1 may take 1 s. Java compiles the search as it runs, so the first turns are slow; run the
            // search a few times now (the answers are thrown away) so that the next turns finish their work in time
            for (int warm = 0; count == 1 && warm < WARM_UPS && System.nanoTime() - turnStart < WARM_NS; warm++) {
                planV15(maze, visits, ghostDistance, myX, myY, ghostX, ghostY, previousX, previousY);
                work = 0;
            }
            safety = "v3";
            plannedPath = "";
            ghostPaths = "";
            mark("start");
            String action = planV15(maze, visits, ghostDistance, myX, myY, ghostX, ghostY, previousX, previousY);
            // for the simulator's replays: how sure the move was, and the path planned (cells y * width + x)
            mark("rest");
            if (clockCut) {
                System.err.println("CLOCK: turn " + count + " cut by the clock after " + work + " work");
            }
            safetyNs = SAFETY_NS;
            System.err.println("PATH " + safety + plannedPath);
            System.err.println("GHOSTS" + ghostPaths);
            System.out.println(action);
            count++;
            turnNow = count;   // V22
            FOLLOW = count < 50 ? FOLLOW_EARLY : count < 150 ? FOLLOW_MID : FOLLOW_LATE;
        }
    }

    // The maze is a torus: leaving on one side brings you back on the other
    static int wrap(int value, int size) {
        return (value + size) % size;
    }

    // Moves the closest ghost needs to reach each cell.
    // Ghosts don't turn back, so their first step can't be the cell they just left.
    static int[][] ghostDistances(char[][] maze, int[] ghostX, int[] ghostY, int[] previousX, int[] previousY) {
        int height = maze.length;
        int width = maze[0].length;
        int[][] closest = new int[height][width];
        for (int[] row : closest) {
            Arrays.fill(row, FAR);
        }
        for (int i = 0; i < ghostX.length; i++) {
            int reach = FAR;
            int[][] distance = new int[height][width];
            for (int[] row : distance) {
                Arrays.fill(row, FAR);
            }
            ArrayDeque<int[]> queue = new ArrayDeque<>();
            distance[ghostY[i]][ghostX[i]] = 0;
            queue.add(new int[]{ghostX[i], ghostY[i]});
            while (!queue.isEmpty()) {
                int[] cell = queue.poll();
                int current = distance[cell[1]][cell[0]];
                closest[cell[1]][cell[0]] = Math.min(closest[cell[1]][cell[0]], current);
                if (current >= reach) {
                    continue;
                }
                for (int d = 0; d < 4; d++) {
                    int x = wrap(cell[0] + DX[d], width);
                    int y = wrap(cell[1] + DY[d], height);
                    if (maze[y][x] == WALL || distance[y][x] != FAR) {
                        continue;
                    }
                    if (current == 0 && x == previousX[i] && y == previousY[i]) {
                        continue;
                    }
                    distance[y][x] = current + 1;
                    queue.add(new int[]{x, y});
                }
            }
        }
        return closest;
    }

    // Strategy 1: among the moves that leave enough room, go towards the nearest unvisited cell.
    // If every move looks like a trap, take the one with the most room.
    static String explore(char[][] maze, int[][] visits, int[][] ghostDistance, int myX, int myY) {
        int height = maze.length;
        int width = maze[0].length;
        String action = MOVENONE;
        int bestRoom = -1;
        int bestDot = FAR;
        int bestVisits = FAR;
        int bestGhost = -1;

        for (int d = 0; d < 4; d++) {
            int x = wrap(myX + DX[d], width);
            int y = wrap(myY + DY[d], height);
            if (maze[y][x] != FREE || ghostDistance[y][x] <= 1) {
                continue;   // a wall, or a cell a ghost could enter this turn
            }
            int[] result = lookAhead(maze, visits, ghostDistance, myX, myY, x, y);
            int room = Math.min(result[0], ENOUGH_ROOM);
            int dot = result[1];
            boolean better = room > bestRoom
                    || (room == bestRoom && dot < bestDot)
                    || (room == bestRoom && dot == bestDot && visits[y][x] < bestVisits);
            if (better) {
                bestRoom = room;
                bestDot = dot;
                bestVisits = visits[y][x];
                action = MOVES[d];
            }
        }
        System.err.println(action.equals(MOVENONE) ? "plan: escape" : "plan: dot, " + action);
        if (!action.equals(MOVENONE)) {
            return action;
        }
        // no safe move: take the least bad one, or stay
        bestGhost = ghostDistance[myY][myX];
        for (int d = 0; d < 4; d++) {
            int x = wrap(myX + DX[d], width);
            int y = wrap(myY + DY[d], height);
            if (maze[y][x] == FREE && ghostDistance[y][x] > bestGhost) {
                bestGhost = ghostDistance[y][x];
                action = MOVES[d];
            }
        }
        return action;
    }

    // BFS after a first move to (startX, startY), through cells I reach before any ghost.
    // Returns {number of safe cells, distance to the nearest unvisited one}.
    static int[] lookAhead(char[][] maze, int[][] visits, int[][] ghostDistance,
                           int myX, int myY, int startX, int startY) {
        int height = maze.length;
        int width = maze[0].length;
        int[][] distance = new int[height][width];
        for (int[] row : distance) {
            Arrays.fill(row, FAR);
        }
        distance[myY][myX] = 0;   // don't count coming straight back as room
        distance[startY][startX] = 1;
        ArrayDeque<int[]> queue = new ArrayDeque<>();
        queue.add(new int[]{startX, startY});
        int room = 0;
        int dot = FAR;
        while (!queue.isEmpty()) {
            int[] cell = queue.poll();
            int current = distance[cell[1]][cell[0]];
            room++;
            if (visits[cell[1]][cell[0]] == 0 && dot == FAR) {
                dot = current;
            }
            for (int d = 0; d < 4; d++) {
                int x = wrap(cell[0] + DX[d], width);
                int y = wrap(cell[1] + DY[d], height);
                if (maze[y][x] == WALL || distance[y][x] != FAR || ghostDistance[y][x] <= current + 1) {
                    continue;
                }
                distance[y][x] = current + 1;
                queue.add(new int[]{x, y});
            }
        }
        return new int[]{room, dot};
    }

    // The first moves allowed this turn (0-3, 4 = stay): V6's sure moves, or V3's moves with the most room.
    // False when there is no safe move at all.
    static boolean safeFirstMoves(char[][] maze, int[][] visits, int[][] ghostDistance, int myX, int myY,
                                  int[] ghostX, int[] ghostY, int[] previousX, int[] previousY, boolean[] allowed) {
        int height = maze.length;
        int width = maze[0].length;
        if (RULE_FILTER && ruleAllowed(maze, myX, myY, ghostX, ghostY, previousX, previousY, allowed)) {
            safety = "rule";   // V22
            return true;
        }
        if (reachAllowed(maze, myX, myY, ghostX, ghostY, previousX, previousY, allowed)) {
            return true;
        }
        int bestRoom = -1;
        int[] room = new int[4];
        for (int d = 0; d < 4; d++) {
            int x = wrap(myX + DX[d], width);
            int y = wrap(myY + DY[d], height);
            room[d] = -1;
            if (maze[y][x] == FREE && ghostDistance[y][x] > 1) {
                room[d] = Math.min(lookAhead(maze, visits, ghostDistance, myX, myY, x, y)[0], ENOUGH_ROOM);
                bestRoom = Math.max(bestRoom, room[d]);
            }
        }
        for (int d = 0; d < 4; d++) {
            allowed[d] = room[d] >= 0 && room[d] >= bestRoom;
        }
        return bestRoom >= 0;
    }

    // V22: the moves no ghost catches next turn, with the ghosts' rule. A ghost whose next move is known (it follows
    // its target at least SURE_FOLLOW of the time, and has started) takes it; otherwise any of its moves counts.
    // Caught: a ghost ends on my cell, or we swap cells. False when every move is caught.
    static boolean ruleAllowed(char[][] maze, int myX, int myY, int[] ghostX, int[] ghostY,
                               int[] previousX, int[] previousY, boolean[] allowed) {
        int height = maze.length;
        int width = maze[0].length;
        int me = myY * width + myX;
        boolean[] ghostNext = new boolean[width * height];   // cells a ghost may be on next turn
        boolean[] swapInto = new boolean[width * height];    // cells whose ghost may move onto mine
        for (int g = 0; g < ghostX.length; g++) {
            int c = ghostY[g] * width + ghostX[g];
            int from = directionBetween(previousX[g], previousY[g], ghostX[g], ghostY[g], width, height);
            int s = c * 5 + from;
            int n = gmCount[s];
            if (from == 4) {
                ghostNext[c] = true;   // waiting: it may stay
            }
            if (n == 0) {
                ghostNext[c] = true;
                continue;
            }
            if (FOLLOW >= SURE_FOLLOW && from != 4) {
                int best = bestOption(s, width, targetX(ghostTarget[g], myX, lastStepX, width),
                        targetY(ghostTarget[g], myY, lastStepY, height));
                ghostNext[gmNext[s][best]] = true;
                if (gmNext[s][best] == me) {
                    swapInto[c] = true;
                }
            } else {
                for (int i = 0; i < n; i++) {
                    ghostNext[gmNext[s][i]] = true;
                    if (gmNext[s][i] == me) {
                        swapInto[c] = true;
                    }
                }
            }
        }
        boolean any = false;
        for (int d = 0; d <= 4; d++) {
            int x = d == 4 ? myX : wrap(myX + DX[d], width), y = d == 4 ? myY : wrap(myY + DY[d], height);
            int c = y * width + x;
            allowed[d] = maze[y][x] == FREE && !ghostNext[c] && !swapInto[c];
            any |= allowed[d];
        }
        return any;
    }

    // One V7 plan: where it is, the cell it came from, how many turns it takes, and the reacting ghosts
    static class Plan {
        boolean unknownEnd;   // V20: the plan ends on a cell I haven't seen
        int cell, from = -1, t, firstMove = -1, length;
        int[] cells = new int[LONG_HORIZON + 1];
        double alive = 1, points, score;
        boolean done;   // can't go further: out of turns, or into a cell I haven't seen
        int[][] ghostCell, ghostFrom;
        int[] ghostCount;
    }

    // Between two junctions there is no choice to make, so a plan only branches at junctions: it reaches much
    // further than V4's cell-by-cell search (LONG_HORIZON turns). The ghosts react: each turn they head for
    // where the plan has me. At the end of a plan, what counts is the area I reach before every ghost, and
    // whether it holds a loop: on a loop, I can keep circling away from the ghosts.
    static String planV15(char[][] maze, int[][] visits, int[][] ghostDistance, int myX, int myY,
                         int[] ghostX, int[] ghostY, int[] previousX, int[] previousY) {
        int height = maze.length;
        int width = maze[0].length;
        boolean[] allowed = new boolean[5];
        if (!safeFirstMoves(maze, visits, ghostDistance, myX, myY, ghostX, ghostY, previousX, previousY, allowed)) {
            return explore(maze, visits, ghostDistance, myX, myY);   // no safe move: V3's escape
        }
        mark("sure");
        int[][] toZone = distanceToTargetZone(maze, visits, ghostDistance, myX, myY);
        double[][][] danger = dangerMap(maze, myX, myY, ghostX, ghostY, previousX, previousY, LONG_HORIZON);
        mark("danger");

        int ghosts = ghostX.length;
        Plan start = new Plan();
        start.cell = myY * width + myX;
        start.ghostCell = new int[ghosts][MAX_GHOST_CELLS];
        start.ghostFrom = new int[ghosts][MAX_GHOST_CELLS];
        start.ghostCount = new int[ghosts];
        for (int g = 0; g < ghosts; g++) {
            start.ghostCell[g][0] = ghostY[g] * width + ghostX[g];
            start.ghostFrom[g][0] = previousY[g] * width + previousX[g];
            start.ghostCount[g] = 1;
        }
        List<Plan> frontier = new ArrayList<>();
        frontier.add(start);
        List<Plan> ends = new ArrayList<>();
        int depth = 0;
        while (!frontier.isEmpty() && !used(BEAM_SHARE)) {
            depth++;
            Map<Long, Plan> bestAt = new HashMap<>();   // one plan per (cell, came from): the best one
            for (Plan p : frontier) {
                if (used(BEAM_SHARE)) {
                    break;
                }
                for (int d = 0; d < 4; d++) {
                    Plan n = walk(maze, visits, danger, p, d);
                    if (n == null) {
                        continue;
                    }
                    if (n.done) {
                        ends.add(n);
                        continue;
                    }
                    long key = (long) n.cell * width * height + n.from;
                    Plan old = bestAt.get(key);
                    if (old == null || n.score > old.score) {
                        bestAt.put(key, n);
                    }
                }
            }
            frontier = new ArrayList<>(bestAt.values());
            frontier.sort((a, b) -> Double.compare(b.score, a.score));
            if (frontier.size() > BEAM7) {
                frontier = new ArrayList<>(frontier.subList(0, BEAM7));
            }
            ends.addAll(frontier);   // a plan may also stop at any junction
        }

        // the end of each plan: room and loop I reach before the ghosts, closeness to the target zone
        mark("beam");
        ends.removeIf(p -> !allowed[p.firstMove]);
        ends.sort((a, b) -> Double.compare(b.score, a.score));
        // the best plans, best first, re-scored with ghosts that follow them, while the budget lasts
        Plan best = null;
        Map<Integer, int[][]> distanceFrom = new HashMap<>();   // BFS from a cell, computed when first needed
        for (int i = 0; i < Math.min(ends.size(), END_CHECKS) && (i == 0 || !used(ENDS_SHARE)); i++) {
            Plan p = ends.get(i);
            int x = p.cell % width, y = p.cell / width;
            p.alive = followedSurvival(maze, p, start.cell, ghostX, ghostY, previousX, previousY, distanceFrom);
            p.score = SURVIVAL_FIRST * p.alive + p.points
                    + ZONE_WEIGHT * (toZone[y][x] >= FAR ? 0 : 1.0 / (1 + toZone[y][x]));
            if (best == null || p.score > best.score) {
                best = p;
            }
        }
        mark("ends");
        if (best == null) {
            return allowed[4] ? MOVENONE : explore(maze, visits, ghostDistance, myX, myY);
        }
        System.err.println("plan V15: " + MOVES[best.firstMove] + " depth " + depth + ", " + best.t + " turns, alive "
                + Math.round(best.alive * 100) + "% points " + Math.round(best.points * 10) / 10.0);
        StringBuilder path = new StringBuilder();
        for (int i = 0; i < best.length; i++) {
            path.append(' ').append(best.cells[i]);
        }
        plannedPath = path.toString();
        ghostPaths = predictedGhostPaths(maze, start, best, distanceFrom);   // reuses the re-scoring's BFS
        return MOVES[best.firstMove];
    }

    // For the simulator's replays: where the plan expects each ghost to be, turn by turn, if I follow it
    // (the same reacting ghosts as in walk). One group per ghost, cells (y * width + x) separated by commas.
    static String predictedGhostPaths(char[][] maze, Plan start, Plan best, Map<Integer, int[][]> distanceFrom) {
        int width = maze[0].length;
        int ghosts = start.ghostCount.length;
        int[][] cell = start.ghostCell, from = start.ghostFrom;
        int[] count = start.ghostCount;
        StringBuilder[] out = new StringBuilder[ghosts];
        for (int g = 0; g < ghosts; g++) {
            out[g] = new StringBuilder();
        }
        int me = start.cell;
        for (int i = 0; i < Math.min(best.length, GHOST_PATH_TURNS) && !used(0.95); i++) {
            final int at = me;
            int[][] toMe = distanceFrom.computeIfAbsent(at, k -> bfs(maze, new int[]{k % width}, new int[]{k / width}));
            int[][] nextCell = new int[ghosts][MAX_GHOST_CELLS];
            int[][] nextFrom = new int[ghosts][MAX_GHOST_CELLS];
            int[] nextCount = new int[ghosts];
            for (int g = 0; g < ghosts; g++) {
                chaseStep(maze, toMe, cell[g], from[g], count[g], nextCell[g], nextFrom[g], nextCount, g);
                out[g].append(i == 0 ? "" : ",").append(nextCell[g][0]);
            }
            cell = nextCell;
            from = nextFrom;
            count = nextCount;
            me = best.cells[i];
        }
        StringBuilder s = new StringBuilder();
        for (StringBuilder b : out) {
            s.append(' ').append(b);
        }
        return s.toString();
    }

    // Plan p, then direction d, then straight on along the corridor up to the next junction (or a cell I
    // haven't seen, or the end of the horizon). Each step reads the danger map: the chance a ghost is on the cell
    // when I am there (or was there just before: we would cross). Null if d is a wall, or turns back.
    static Plan walk(char[][] maze, int[][] visits, double[][][] danger, Plan p, int d) {
        int height = maze.length;
        int width = maze[0].length;
        work += W_WALK;
        int x = p.cell % width, y = p.cell / width;
        int next = wrap(y + DY[d], height) * width + wrap(x + DX[d], width);
        if (maze[next / width][next % width] == WALL) {
            return null;
        }
        if (p.from >= 0 && next == p.from) {
            int ways = 0;
            for (int e = 0; e < 4; e++) {
                ways += maze[wrap(y + DY[e], height)][wrap(x + DX[e], width)] == WALL ? 0 : 1;
            }
            if (ways > 1) {
                return null;   // turning back is only for dead ends
            }
        }
        Plan n = new Plan();
        n.firstMove = p.firstMove < 0 ? d : p.firstMove;
        n.t = p.t;
        n.alive = p.alive;
        n.points = p.points;
        n.length = p.length;
        System.arraycopy(p.cells, 0, n.cells, 0, p.length);
        n.ghostCell = p.ghostCell;
        n.ghostFrom = p.ghostFrom;
        n.ghostCount = p.ghostCount;
        int prev = p.cell, cur = next;
        while (true) {
            n.t++;
            int cy = cur / width, cx = cur % width;
            double risk = n.t < danger.length ? danger[n.t][cy][cx] + danger[n.t - 1][cy][cx] : 0;
            n.alive *= 1 - Math.min(1, risk);
            if (walkOn(maze, visits, n, prev, cur)) {
                break;
            }
            int onward = n.from;   // walkOn leaves the next cell here when the corridor goes on
            prev = cur;
            cur = onward;
        }
        n.score = planScore(n, danger, width);
        return n;
    }

    // One step of a walk: eat the cell, then decide whether the corridor goes on. True when the walk stops
    // here; otherwise n.from holds the next cell (and is set properly on the next step).
    static boolean walkOn(char[][] maze, int[][] visits, Plan n, int prev, int cur) {
        int height = maze.length;
        int width = maze[0].length;
        boolean eaten = visits[cur / width][cur % width] > 0;
        for (int i = 0; i < n.length && !eaten; i++) {
            eaten = n.cells[i] == cur;
        }
        char c = maze[cur / width][cur % width];
        n.points += eaten ? 0 : n.alive * (c == UNKNOWN ? UNKNOWN_DOT : 1);
        n.cells[n.length++] = cur;
        n.cell = cur;
        n.from = prev;
        if (c == UNKNOWN || n.t >= LONG_HORIZON) {
            n.unknownEnd = c == UNKNOWN;   // V20
            n.done = true;
            return true;
        }
        int onward = -1, ways = 0;
        for (int e = 0; e < 4; e++) {
            int o = wrap(cur / width + DY[e], height) * width + wrap(cur % width + DX[e], width);
            if (o != prev && maze[o / width][o % width] != WALL) {
                ways++;
                onward = o;
            }
        }
        if (ways != 1 || maze[onward / width][onward % width] != FREE) {
            return true;   // a junction, a dead end, or a cell I haven't seen: decide here
        }
        n.from = onward;
        return false;
    }

    // V10: the chance to survive LONG_HORIZON turns on plan p, with ghosts that chase where THIS plan has me each
    // turn (once it ends, where I stay). Each ghost is a few states (cell, the direction it came in by; 4 =
    // waiting) with a chance each, moved with the same rule as the danger map; chances under PRUNE are dropped.
    // A turn's danger on my cell: the chance a ghost lands on it, or was on it and we cross.
    static double followedSurvival(char[][] maze, Plan p, int myCell, int[] ghostX, int[] ghostY,
                                   int[] previousX, int[] previousY, Map<Integer, int[][]> distanceFrom) {
        int height = maze.length;
        int width = maze[0].length;
        int states = width * height * 5;
        int ghosts = ghostX.length;
        if (chanceNow == null || chanceNow[0].length != states || chanceNow.length != ghosts) {
            chanceNow = new double[ghosts][states];
            chanceNext = new double[ghosts][states];
            listNow = new int[ghosts][states];
            listNext = new int[ghosts][states];
            countNow = new int[ghosts];
            countNext = new int[ghosts];
        }
        for (int g = 0; g < ghosts; g++) {   // clear what the last plan left, then put each ghost where it is
            for (int k = 0; k < countNow[g]; k++) {
                chanceNow[g][listNow[g][k]] = 0;
            }
            int s = (ghostY[g] * width + ghostX[g]) * 5
                    + directionBetween(previousX[g], previousY[g], ghostX[g], ghostY[g], width, height);
            chanceNow[g][s] = 1;
            listNow[g][0] = s;
            countNow[g] = 1;
        }
        double survive = 1;
        int me = myCell;
        int stepX = lastStepX, stepY = lastStepY;   // my last step, for the ghosts aiming 2 cells ahead of me
        int[] tx = new int[ghosts], ty = new int[ghosts];
        for (int t = 1; t <= LONG_HORIZON; t++) {
            if (p.unknownEnd && t > p.length + UNKNOWN_GRACE) {   // V20: the unseen part goes on, probably
                survive *= UNKNOWN_SAFE;
                break;
            }
            int mine = t <= p.length ? p.cells[t - 1] : p.cell;   // where the plan has me after t turns
            work += ghosts * W_TURN;   // V19: each turn of each ghost costs, even with few states
            for (int g = 0; g < ghosts; g++) {   // each ghost's target, from where I am now
                tx[g] = targetX(ghostTarget[g], me % width, stepX, width);
                ty[g] = targetY(ghostTarget[g], me / width, stepY, maze.length);
            }
            double safe = 1;
            for (int g = 0; g < ghosts; g++) {
                double wasThere = 0;
                for (int k = 0; k < countNow[g]; k++) {
                    int s = listNow[g][k];
                    if (s / 5 == mine) {
                        wasThere += chanceNow[g][s];
                    }
                    moveGhost(maze, s, chanceNow[g][s], g, width, height, tx[g], ty[g]);
                }
                // the new states become the current ones; tiny chances are dropped
                for (int k = 0; k < countNow[g]; k++) {
                    chanceNow[g][listNow[g][k]] = 0;
                }
                double lands = 0;
                int kept = 0;
                for (int k = 0; k < countNext[g]; k++) {
                    int s = listNext[g][k];
                    double c = chanceNext[g][s];
                    chanceNext[g][s] = 0;
                    if (c < PRUNE) {
                        continue;
                    }
                    if (s / 5 == mine) {
                        lands += c;
                    }
                    chanceNow[g][s] = c;
                    listNow[g][kept++] = s;
                }
                countNow[g] = kept;
                countNext[g] = 0;
                safe *= 1 - Math.min(1, lands + wasThere);
            }
            survive *= safe;
            stepX = stepBetween(me % width, mine % width, width);
            stepY = stepBetween(me / width, mine / width, height);
            me = mine;
        }
        return survive;
    }

    // One turn of one ghost state for followedSurvival: the real rule (V15): the move closest in a straight line to
    // its target (tx, ty), ties up, left, down, right, followed with FOLLOW, the other moves share the rest; never
    // back (except in a dead end); a waiting ghost stays or sets off with START_CHANCE.
    static void moveGhost(char[][] maze, int s, double p, int g, int width, int height, int tx, int ty) {
        work += W_GHOST;
        if (s % 5 == 4 && WAITING_STAYS) {
            addChance(g, s, p * (1 - START_CHANCE));
            p *= START_CHANCE;
        }
        int count = gmCount[s];
        if (count == 0) {
            addChance(g, s, p);   // boxed in: it stays
            return;
        }
        int[] next = gmNext[s], dir = gmDir[s];
        if (count == 1) {
            addChance(g, next[0] * 5 + dir[0], p);
            return;
        }
        int best = bestOption(s, width, tx, ty);
        double other = p * (1 - FOLLOW) / (count - 1);
        for (int i = 0; i < count; i++) {
            addChance(g, next[i] * 5 + dir[i], i == best ? p * FOLLOW : other);
        }
    }

    // V18: each ghost state's moves (state = cell * 5 + the direction it came in by, 4 = it hasn't moved yet):
    // how many, their directions and the cells they lead to, as ghostOptions gives them. Built once a turn.
    static int[] gmCount = new int[0];
    static int[][] gmDir = new int[0][], gmNext = new int[0][];

    static void buildGhostMoves(char[][] maze) {
        int height = maze.length;
        int width = maze[0].length;
        int states = width * height * 5;
        if (gmCount.length != states) {
            gmCount = new int[states];
            gmDir = new int[states][4];
            gmNext = new int[states][4];
        }
        int[] options = new int[4];
        for (int c = 0; c < width * height; c++) {
            int x = c % width, y = c / width;
            for (int from = 0; from < 5; from++) {
                int s = c * 5 + from;
                int n = ghostOptions(maze, x, y, from, options);
                gmCount[s] = n;
                for (int i = 0; i < n; i++) {
                    int d = options[i];
                    gmDir[s][i] = d;
                    gmNext[s][i] = wrap(y + DY[d], height) * width + wrap(x + DX[d], width);
                }
            }
        }
    }

    // V18: which of state s's moves goes towards (tx, ty), as pickOption: the closest in a straight line, ties
    // broken up, left, down, right
    static int bestOption(int s, int width, int tx, int ty) {
        int n = gmCount[s];
        int[] next = gmNext[s], dir = gmDir[s];
        int best = 0;
        long bestDist = Long.MAX_VALUE;
        for (int i = 0; i < n; i++) {
            long dx = next[i] % width - tx, dy = next[i] / width - ty;
            long dist = dx * dx + dy * dy;
            if (dist < bestDist || (dist == bestDist && TIE_RANK[dir[i]] < TIE_RANK[dir[best]])) {
                bestDist = dist;
                best = i;
            }
        }
        return best;
    }

    // A ghost's possible moves from (x, y), having come in by direction 'from' (4: it hasn't moved yet): never
    // back, except in a dead end. Returns how many, in options.
    static int ghostOptions(char[][] maze, int x, int y, int from, int[] options) {
        int height = maze.length;
        int width = maze[0].length;
        int count = 0;
        for (int d = 0; d < 4; d++) {
            if (from < 4 && d == (from + 2) % 4) {
                continue;
            }
            if (maze[wrap(y + DY[d], height)][wrap(x + DX[d], width)] != WALL) {
                options[count++] = d;
            }
        }
        if (count == 0 && from < 4) {
            int d = (from + 2) % 4;   // a dead end: the only way is back
            if (maze[wrap(y + DY[d], height)][wrap(x + DX[d], width)] != WALL) {
                options[count++] = d;
            }
        }
        return count;
    }

    // V15: the move a ghost at (x, y) takes towards (tx, ty): the closest in a straight line (no wrapping), ties
    // broken up, left, down, right (as measured on real games)
    static int pickOption(int x, int y, int[] options, int count, int tx, int ty, int width, int height) {
        int best = -1;
        long bestDist = Long.MAX_VALUE;
        for (int i = 0; i < count; i++) {
            int d = options[i];
            long nx = wrap(x + DX[d], width), ny = wrap(y + DY[d], height);
            long dist = (nx - tx) * (nx - tx) + (ny - ty) * (ny - ty);
            if (dist < bestDist || (dist == bestDist && TIE_RANK[d] < TIE_RANK[best])) {
                bestDist = dist;
                best = d;
            }
        }
        return best;
    }

    // V15: the cell a ghost aims for: 0 me, 1 two cells ahead of me, 2 to 5 the corners (top-left, top-right,
    // bottom-left, bottom-right)
    static int targetX(int type, int myX, int stepX, int width) {   // V18: targetOf's x, without an array
        return type == 1 ? myX + 2 * stepX : type == 2 || type == 4 ? 0 : type == 3 || type == 5 ? width - 1 : myX;
    }

    static int targetY(int type, int myY, int stepY, int height) {
        return type == 1 ? myY + 2 * stepY : type == 2 || type == 3 ? 0 : type == 4 || type == 5 ? height - 1 : myY;
    }

    static int[] targetOf(int type, int myX, int myY, int stepX, int stepY, int width, int height) {
        switch (type) {
            case 1: return new int[]{myX + 2 * stepX, myY + 2 * stepY};
            case 2: return new int[]{0, 0};
            case 3: return new int[]{width - 1, 0};
            case 4: return new int[]{0, height - 1};
            case 5: return new int[]{width - 1, height - 1};
            default: return new int[]{myX, myY};
        }
    }

    // V15: which target explains the junction each ghost just took (it was at previous, came from before, and
    // went to where it is now, aiming from where I was one turn ago). Each target keeps a score, recent decisions
    // counting more (TARGET_MEMORY), since ghosts switch between their corner and me; the best one is used.
    static void learnTargets(char[][] maze, int[] gx, int[] gy, int[] px, int[] py, int[] bx, int[] by,
                             int m1x, int m1y, int m2x, int m2y) {
        int height = maze.length;
        int width = maze[0].length;
        int sx = stepBetween(m2x, m1x, width), sy = stepBetween(m2y, m1y, height);
        for (int g = 0; g < gx.length; g++) {
            int came = directionBetween(bx[g], by[g], px[g], py[g], width, height);
            int went = directionBetween(px[g], py[g], gx[g], gy[g], width, height);
            if (came == 4 || went == 4) {
                continue;   // it hasn't moved, or we don't know where it came from
            }
            int[] options = new int[4];
            int count = ghostOptions(maze, px[g], py[g], came, options);
            boolean known = count >= 2;
            for (int i = 0; i < count && known; i++) {
                known = maze[wrap(py[g] + DY[options[i]], height)][wrap(px[g] + DX[options[i]], width)] == FREE;
            }
            if (!known) {
                continue;   // no choice, or a choice we can't judge (unseen cells)
            }
            int best = 0;
            for (int type = 0; type < 6; type++) {
                int[] tgt = targetOf(type, m1x, m1y, sx, sy, width, height);
                boolean hit = pickOption(px[g], py[g], options, count, tgt[0], tgt[1], width, height) == went;
                targetScore[g][type] = targetScore[g][type] * TARGET_MEMORY + (hit ? 1 : 0);
                if (targetScore[g][type] > targetScore[g][best] + 1e-9) {
                    best = type;
                }
            }
            ghostTarget[g] = best;
        }
    }

    // A step along one axis, -1, 0 or 1 (wrapping around the maze's edges)
    static int stepBetween(int from, int to, int size) {
        int d = to - from;
        if (d == size - 1) {
            return -1;
        }
        if (d == -(size - 1)) {
            return 1;
        }
        return Math.abs(d) <= 1 ? d : 0;
    }

    static void addChance(int g, int s, double c) {
        if (chanceNext[g][s] == 0) {
            listNext[g][countNext[g]++] = s;
        }
        chanceNext[g][s] += c;
    }

    // followedSurvival's buffers, reused every plan and every turn (no garbage)
    static double[][] chanceNow, chanceNext;
    static int[][] listNow, listNext;
    static int[] countNow, countNext;

    // Survival first: the chance to survive the whole horizon, then points to break ties. A plan that stops before
    // the horizon (a junction it didn't search further, or a cell I haven't seen) is judged as if I then stayed on
    // its last cell: if the ghosts are closing in on it, that shows.
    static double planScore(Plan p, double[][][] danger, int width) {
        double survive = p.alive;
        int y = p.cell / width, x = p.cell % width;
        int end = p.unknownEnd ? Math.min(danger.length, p.t + 1 + UNKNOWN_GRACE) : danger.length;   // V20
        for (int t = p.t + 1; t < end; t++) {
            survive *= 1 - Math.min(1, danger[t][y][x] + danger[t - 1][y][x]);
        }
        if (p.unknownEnd && end < danger.length) {
            survive *= UNKNOWN_SAFE;
        }
        return SURVIVAL_FIRST * survive + p.points;
    }

    static char[][] withSymmetry(char[][] seen) {
        int height = seen.length;
        int width = seen[0].length;
        char[][] out = null;
        StringBuilder note = new StringBuilder();
        for (int s = 0; s < SYMMETRIES.length; s++) {
            if (s >= 3 && width != height) {
                continue;
            }
            int agree = 0, differ = 0;
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    int m = mirror(s, x, y, width, height);
                    char a = seen[y][x], b = seen[m / width][m % width];
                    if (a != UNKNOWN && b != UNKNOWN) {
                        if (a != b) {
                            differ++;
                        } else if (a == FREE && m != y * width + x) {
                            agree++;   // walls agree too easily (most cells are walls): only free pairs count
                        }
                    }
                }
            }
            if (agree < SYMMETRY_MIN || differ > SYMMETRY_ERRORS * agree) {
                continue;
            }
            if (out == null) {
                out = new char[height][];
                for (int y = 0; y < height; y++) {
                    out[y] = seen[y].clone();
                }
            }
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    int m = mirror(s, x, y, width, height);
                    if (out[y][x] == UNKNOWN && seen[m / width][m % width] != UNKNOWN) {
                        out[y][x] = seen[m / width][m % width];
                    }
                }
            }
            note.append(' ').append(SYMMETRIES[s]);
        }
        symmetryNote = note.toString();
        return out == null ? seen : out;
    }

    // The cell (y * width + x) that (x, y) is the mirror image of, for symmetry s
    static int mirror(int s, int x, int y, int width, int height) {
        switch (s) {
            case 0: return y * width + (width - 1 - x);
            case 1: return (height - 1 - y) * width + x;
            case 2: return (height - 1 - y) * width + (width - 1 - x);
            case 3: return x * width + y;
            default: return (width - 1 - x) * width + (width - 1 - y);
        }
    }

    // V6: a first move is allowed if, after it, some way of moving survives SAFE_TURNS turns whatever the
    // ghosts do: never on a cell a ghost may be on, never swapping places with one. Among those, moves that
    // keep at least REACH_ROOM safe end cells (or the most, if none does) are allowed.
    // Returns false when no move is sure to survive (then V3's room check decides).
    // If no move is sure to survive SAFE_TURNS turns through known cells, it tries (with REACH_UNKNOWN) through
    // unseen cells too, then fewer turns through known cells: the moves that survive longest are allowed.
    static boolean reachAllowed(char[][] maze, int myX, int myY, int[] ghostX, int[] ghostY,
                                int[] previousX, int[] previousY, boolean[] allowed) {
        boolean[][] reach = ghostReach(maze, ghostX, ghostY, previousX, previousY,
                Math.max(SAFE_TURNS, LONGEST_SAFE));
        escapeUnknown = false;
        // the longest guarantee first: more warning before a trap closes (beyond ~30 turns nothing is ever sure)
        for (int turns = LONGEST_SAFE; turns > SAFE_TURNS && !used(0.15); turns -= 4) {
            if (sureMoves(maze, myX, myY, reach, turns, allowed)) {
                safety = "long" + turns;   // sure for that many turns through cells I have seen
                alsoThroughUnseen(maze, myX, myY, reach, turns, allowed);   // V21
                return true;
            }
        }
        if (sureMoves(maze, myX, myY, reach, SAFE_TURNS, allowed)) {
            safety = "seen";   // sure for SAFE_TURNS turns through cells I have seen
            alsoThroughUnseen(maze, myX, myY, reach, SAFE_TURNS, allowed);   // V21
            return true;
        }
        escapeUnknown = REACH_UNKNOWN;
        if (REACH_UNKNOWN && sureMoves(maze, myX, myY, reach, SAFE_TURNS, allowed)) {
            safety = "unseen";   // sure only if some unseen cells are free
            return true;
        }
        for (int turns = SAFE_TURNS - 1; turns >= 2 && !used(0.3); turns--) {
            if (sureMoves(maze, myX, myY, reach, turns, allowed)) {
                System.err.println("reach: sure for " + turns + " turns only");
                safety = "short" + turns;
                return true;
            }
        }
        System.err.println("reach: no move is sure to survive");
        safety = "none";
        return false;
    }

    // Sets allowed[] to the first moves sure to survive 'turns' turns; false if there is none
    // V21: also allow the moves sure for as many turns when unseen cells may be free
    static void alsoThroughUnseen(char[][] maze, int myX, int myY, boolean[][] reach, int turns, boolean[] allowed) {
        if (!EXPLORE_UNSEEN) {
            return;
        }
        boolean[] more = new boolean[5];
        escapeUnknown = true;
        if (sureMoves(maze, myX, myY, reach, turns, more)) {
            for (int d = 0; d < 5; d++) {
                allowed[d] |= more[d];
            }
        }
        escapeUnknown = false;
    }

    static boolean sureMoves(char[][] maze, int myX, int myY, boolean[][] reach, int turns, boolean[] allowed) {
        int height = maze.length;
        int width = maze[0].length;
        int cells = width * height;
        work += (long) cells * turns * W_SURE / 100;
        // safe[t][c]: being on c after t turns, I can still survive until turn 'turns'
        boolean[][] safe = new boolean[turns + 1][cells];
        for (int c = 0; c < cells; c++) {
            safe[turns][c] = step(maze, c, 4) >= 0 && !reach[turns][c];
        }
        for (int t = turns - 1; t >= 1; t--) {
            for (int c = 0; c < cells; c++) {
                if (step(maze, c, 4) < 0 || reach[t][c]) {
                    continue;
                }
                for (int d = 0; d <= 4 && !safe[t][c]; d++) {
                    int n = step(maze, c, d);
                    safe[t][c] = n >= 0 && safe[t + 1][n] && !(reach[t][n] && reach[t + 1][c]);
                }
            }
        }
        int me = myY * width + myX;
        int[] room = new int[5];
        int bestRoom = 0;
        for (int d = 0; d <= 4; d++) {
            int first = step(maze, me, d);
            if (first < 0 || !safe[1][first] || (reach[0][first] && reach[1][me])) {
                continue;
            }
            // safe end cells reachable after this first move
            boolean[] at = new boolean[cells];
            at[first] = true;
            for (int t = 1; t < turns; t++) {
                boolean[] next = new boolean[cells];
                for (int c = 0; c < cells; c++) {
                    if (!at[c]) {
                        continue;
                    }
                    for (int e = 0; e <= 4; e++) {
                        int n = step(maze, c, e);
                        if (n >= 0 && safe[t + 1][n] && !(reach[t][n] && reach[t + 1][c])) {
                            next[n] = true;
                        }
                    }
                }
                at = next;
            }
            for (boolean b : at) {
                room[d] += b ? 1 : 0;
            }
            bestRoom = Math.max(bestRoom, room[d]);
        }
        if (bestRoom == 0) {
            return false;
        }
        for (int d = 0; d <= 4; d++) {
            allowed[d] = room[d] > 0 && room[d] >= Math.min(bestRoom, REACH_ROOM);
        }
        return true;
    }

    // The cell after moving from c in direction d (4 = stay), or -1 for a wall
    static int step(char[][] maze, int c, int d) {
        int height = maze.length;
        int width = maze[0].length;
        int x = d == 4 ? c % width : wrap(c % width + DX[d], width);
        int y = d == 4 ? c / width : wrap(c / width + DY[d], height);
        return maze[y][x] == WALL || (maze[y][x] == UNKNOWN && !escapeUnknown) ? -1 : y * width + x;
    }

    // V6: where the ghosts CAN be, turn by turn. A moving ghost never stops and never turns back (except
    // in a dead end), so at each turn it can only be on a few cells, not on every cell it could have reached
    // by then. A ghost that hasn't moved yet may stay or start in any direction. Unknown cells are open.
    // reach[t][y * width + x]: some ghost may be on (x, y) after t turns.
    static boolean[][] ghostReach(char[][] maze, int[] ghostX, int[] ghostY, int[] previousX, int[] previousY,
                                  int turns) {
        int height = maze.length;
        int width = maze[0].length;
        int cells = width * height;
        boolean[][] reach = new boolean[turns + 1][cells];
        for (int g = 0; g < ghostX.length; g++) {
            // state: cell * 5 + direction it came in by (0-3), or 4 = not moving yet
            boolean[] now = new boolean[cells * 5];
            int cell = ghostY[g] * width + ghostX[g];
            int came = 4;
            if (previousX[g] != ghostX[g] || previousY[g] != ghostY[g]) {
                came = directionBetween(previousX[g], previousY[g], ghostX[g], ghostY[g], width, height);
            }
            now[cell * 5 + came] = true;
            reach[0][cell] = true;
            for (int t = 1; t <= turns; t++) {
                boolean[] next = new boolean[cells * 5];
                for (int s = 0; s < now.length; s++) {
                    if (!now[s]) {
                        continue;
                    }
                    int c = s / 5, in = s % 5, x = c % width, y = c / width;
                    if (in == 4) {
                        next[s] = true;   // may still be waiting
                    }
                    int back = in == 4 ? -1 : (in + 2) % 4;
                    boolean moved = false;
                    for (int d = 0; d < 4; d++) {
                        int nx = wrap(x + DX[d], width), ny = wrap(y + DY[d], height);
                        if (d == back || maze[ny][nx] == WALL) {
                            continue;
                        }
                        next[(ny * width + nx) * 5 + d] = true;
                        moved = true;
                    }
                    if (!moved && back >= 0) {   // dead end: the only way is back
                        int nx = wrap(x + DX[back], width), ny = wrap(y + DY[back], height);
                        next[(ny * width + nx) * 5 + back] = true;
                    }
                }
                now = next;
                for (int s = 0; s < now.length; s++) {
                    if (now[s]) {
                        reach[t][s / 5] = true;
                    }
                }
            }
        }
        return reach;
    }

    // One turn of a reacting ghost: from each cell it may be on, it takes the move(s) closest to me,
    // never turning back unless it is in a dead end. Equal choices are all kept (up to MAX_GHOST_CELLS).
    static void chaseStep(char[][] maze, int[][] toMe, int[] cell, int[] from, int count,
                          int[] nextCell, int[] nextFrom, int[] nextCount, int g) {
        int height = maze.length;
        int width = maze[0].length;
        for (int k = 0; k < count; k++) {
            if (WAITING_STAYS && from[k] == cell[k]) {
                // a ghost that hasn't moved yet keeps waiting (V6's worst case still covers it starting)
                if (nextCount[g] < MAX_GHOST_CELLS) {
                    nextCell[nextCount[g]] = cell[k];
                    nextFrom[nextCount[g]] = cell[k];
                    nextCount[g]++;
                }
                continue;
            }
            int x = cell[k] % width;
            int y = cell[k] / width;
            int best = Integer.MAX_VALUE;
            int[] options = new int[4];
            int n = 0;
            for (int pass = 0; pass < 2 && n == 0; pass++) {   // pass 1 allows turning back (dead end)
                for (int d = 0; d < 4; d++) {
                    int nx = wrap(x + DX[d], width);
                    int ny = wrap(y + DY[d], height);
                    int target = ny * width + nx;
                    if (maze[ny][nx] == WALL || (pass == 0 && target == from[k] && from[k] != cell[k])) {
                        continue;
                    }
                    options[n++] = target;
                }
            }
            if (n == 0) {
                options[n++] = cell[k];   // boxed in: it stays
            }
            for (int i = 0; i < n; i++) {
                best = Math.min(best, toMe[options[i] / width][options[i] % width]);
            }
            for (int i = 0; i < n; i++) {
                int target = options[i];
                if (toMe[target / width][target % width] != best || nextCount[g] >= MAX_GHOST_CELLS) {
                    continue;
                }
                boolean known = false;
                for (int j = 0; j < nextCount[g]; j++) {
                    known |= nextCell[j] == target;
                }
                if (!known) {
                    nextCell[nextCount[g]] = target;
                    nextFrom[nextCount[g]] = cell[k];
                    nextCount[g]++;
                }
            }
        }
    }

    // The danger map. danger[t][y][x] = the chance that some ghost is on (x, y) after t turns.
    // Each ghost starts at 100% on its cell; every turn its chance splits over the moves it can take (never
    // back, never stopping once it moves): CHASE (about 90%) to the move closest to me, the rest evenly.
    // A ghost that hasn't moved yet stays, with a START_CHANCE each turn to set off in any direction.
    // Distance is built in: a far ghost puts nothing on the cells near me before it could get there.
    // Computed one turn ahead at a time; when its share of the turn's budget is gone, the map stops there.
    static double[][][] dangerMap(char[][] maze, int myX, int myY, int[] ghostX, int[] ghostY,
                                  int[] previousX, int[] previousY, int turns) {
        int height = maze.length;
        int width = maze[0].length;
        int cells = width * height;
        int ghosts = ghostX.length;
        int[] tx = new int[ghosts], ty = new int[ghosts];
        for (int g = 0; g < ghosts; g++) {   // V15: each ghost's target, from where I am now
            tx[g] = targetX(ghostTarget[g], myX, lastStepX, width);
            ty[g] = targetY(ghostTarget[g], myY, lastStepY, height);
        }
        // V18: sparse, as in followedSurvival: each ghost's states (cell * 5 + came in by, 4 = waiting) and chances
        int states = cells * 5;
        if (dNow == null || dNow.length != ghosts || dNow[0].length != states) {
            dNow = new double[ghosts][states];
            dNext = new double[ghosts][states];
            dListNow = new int[ghosts][states];
            dListNext = new int[ghosts][states];
            dCountNow = new int[ghosts];
            dCountNext = new int[ghosts];
            dHere = new double[cells];
        }
        double[][][] danger = new double[turns + 1][height][width];
        for (int g = 0; g < ghosts; g++) {
            for (int k = 0; k < dCountNow[g]; k++) {
                dNow[g][dListNow[g][k]] = 0;
            }
            int s = (ghostY[g] * width + ghostX[g]) * 5
                    + directionBetween(previousX[g], previousY[g], ghostX[g], ghostY[g], width, height);
            dNow[g][s] = 1;
            dListNow[g][0] = s;
            dCountNow[g] = 1;
            danger[0][ghostY[g]][ghostX[g]] = 1;
        }
        double[] safe = new double[cells];
        int t = 1;
        for (; t <= turns && !used(DANGER_SHARE); t++) {
            Arrays.fill(safe, 1);
            for (int g = 0; g < ghosts; g++) {
                double[] now = dNow[g];
                for (int k = 0; k < dCountNow[g]; k++) {
                    int s = dListNow[g][k];
                    double p = now[s];
                    now[s] = 0;
                    work += W_GHOST;
                    if (s % 5 == 4 && WAITING_STAYS) {
                        addDanger(g, s, p * (1 - START_CHANCE));
                        p *= START_CHANCE;
                    }
                    int count = gmCount[s];
                    if (count == 0) {
                        addDanger(g, s, p);   // boxed in: it stays
                        continue;
                    }
                    int[] next = gmNext[s], dir = gmDir[s];
                    if (count == 1) {
                        addDanger(g, next[0] * 5 + dir[0], p);
                        continue;
                    }
                    int best = bestOption(s, width, tx[g], ty[g]);
                    double other = p * (1 - FOLLOW) / (count - 1);
                    for (int i = 0; i < count; i++) {
                        addDanger(g, next[i] * 5 + dir[i], i == best ? p * FOLLOW : other);
                    }
                }
                int kept = 0;
                for (int k = 0; k < dCountNext[g]; k++) {
                    int s = dListNext[g][k];
                    double c = dNext[g][s];
                    dNext[g][s] = 0;
                    if (c < DANGER_PRUNE) {
                        continue;
                    }
                    now[s] = c;
                    dListNow[g][kept++] = s;
                    dHere[s / 5] += c;
                }
                dCountNow[g] = kept;
                dCountNext[g] = 0;
                for (int k = 0; k < kept; k++) {
                    int c = dListNow[g][k] / 5;
                    if (dHere[c] != 0) {
                        safe[c] *= 1 - Math.min(1, dHere[c]);
                        dHere[c] = 0;
                    }
                }
            }
            for (int c = 0; c < cells; c++) {
                danger[t][c / width][c % width] = 1 - safe[c];
            }
        }
        return t > turns ? danger : Arrays.copyOf(danger, t);   // out of work: the turns computed so far
    }

    // dangerMap's buffers, reused every turn
    static double[][] dNow, dNext;
    static int[][] dListNow, dListNext;
    static int[] dCountNow, dCountNext;
    static double[] dHere;
    static final double DANGER_PRUNE = 0.0001;   // V18: a ghost's chances under this are dropped from the danger map

    static void addDanger(int g, int s, double c) {
        if (dNext[g][s] == 0) {
            dListNext[g][dCountNext[g]++] = s;
        }
        dNext[g][s] += c;
    }

    static void clear(double[][][] grid) {
        for (double[][] row : grid) {
            for (double[] cell : row) {
                Arrays.fill(cell, 0);
            }
        }
    }

    // V15: moves the chance p of a ghost on (x, y), that came in by 'from', one turn ahead with the real rule
    static void spreadToward(char[][] maze, int x, int y, int from, double p, double[][][] next, int tx, int ty) {
        int height = maze.length;
        int width = maze[0].length;
        int[] options = new int[4];
        int count = ghostOptions(maze, x, y, from, options);
        if (count == 0) {
            next[y][x][from] += p;   // boxed in: it stays
            return;
        }
        int best = pickOption(x, y, options, count, tx, ty, width, height);
        for (int i = 0; i < count; i++) {
            int d = options[i];
            double share = count == 1 ? p : d == best ? p * FOLLOW : p * (1 - FOLLOW) / (count - 1);
            next[wrap(y + DY[d], height)][wrap(x + DX[d], width)][d] += share;
        }
    }

    static void spread(char[][] maze, int[][] toMe, int x, int y, int from, double p, double[][][] next,
                       boolean flees, double follow) {
        int height = maze.length;
        int width = maze[0].length;
        int[] options = new int[4];
        int count = 0;
        for (int d = 0; d < 4; d++) {
            boolean back = from < 4 && d == (from + 2) % 4;
            int nx = wrap(x + DX[d], width);
            int ny = wrap(y + DY[d], height);
            if (!back && maze[ny][nx] != WALL) {
                options[count++] = d;
            }
        }
        if (count == 0 && from < 4) {   // a dead end: the only way is back
            int d = (from + 2) % 4;
            if (maze[wrap(y + DY[d], height)][wrap(x + DX[d], width)] != WALL) {
                options[count++] = d;
            }
        }
        if (count == 0) {
            next[y][x][from] += p;   // boxed in: it stays
            return;
        }
        int closest = flees ? Integer.MIN_VALUE : Integer.MAX_VALUE;   // the distance the ghost aims for
        for (int i = 0; i < count; i++) {
            int d = options[i];
            int value = toMe[wrap(y + DY[d], height)][wrap(x + DX[d], width)];
            closest = flees ? Math.max(closest, value) : Math.min(closest, value);
        }
        int winners = 0;
        for (int i = 0; i < count; i++) {
            int d = options[i];
            if (toMe[wrap(y + DY[d], height)][wrap(x + DX[d], width)] == closest) {
                winners++;
            }
        }
        int others = count - winners;
        for (int i = 0; i < count; i++) {
            int d = options[i];
            int nx = wrap(x + DX[d], width);
            int ny = wrap(y + DY[d], height);
            boolean wins = toMe[ny][nx] == closest;
            double share = others == 0 ? p / winners
                    : wins ? p * follow / winners : p * (1 - follow) / others;
            next[ny][nx][d] += share;
        }
    }

    // Splits the maze into zones of about ZONE_SIZE x ZONE_SIZE cells, scores each zone (dots left,
    // distance from me, ghosts nearby), and returns the distance from each cell to the best zone's dots
    static int[][] distanceToTargetZone(char[][] maze, int[][] visits, int[][] ghostDistance, int myX, int myY) {
        int height = maze.length;
        int width = maze[0].length;
        int zonesX = (width + ZONE_SIZE - 1) / ZONE_SIZE;
        int zonesY = (height + ZONE_SIZE - 1) / ZONE_SIZE;
        double[][] dots = new double[zonesY][zonesX];
        int[][] near = new int[zonesY][zonesX];      // moves from me to the zone's closest cell
        int[][] ghosts = new int[zonesY][zonesX];    // moves from the closest ghost to the zone
        for (int[] row : near) Arrays.fill(row, FAR);
        for (int[] row : ghosts) Arrays.fill(row, FAR);
        int[][] toMe = bfs(maze, new int[]{myX}, new int[]{myY});
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (maze[y][x] == WALL) {
                    continue;
                }
                int zx = x * zonesX / width;
                int zy = y * zonesY / height;
                if (visits[y][x] == 0) {
                    dots[zy][zx] += maze[y][x] == UNKNOWN ? UNKNOWN_DOT : 1;
                }
                near[zy][zx] = Math.min(near[zy][zx], toMe[y][x]);
                ghosts[zy][zx] = Math.min(ghosts[zy][zx], ghostDistance[y][x]);
            }
        }
        int bestX = -1, bestY = -1;
        double bestScore = 0;
        for (int zy = 0; zy < zonesY; zy++) {
            for (int zx = 0; zx < zonesX; zx++) {
                if (dots[zy][zx] < 1 || near[zy][zx] >= FAR) {
                    continue;
                }
                double danger = ghosts[zy][zx] <= near[zy][zx] ? 2 : 1;   // a ghost gets there first
                double score = dots[zy][zx] / (1 + near[zy][zx] / 5.0) / danger;
                if (score > bestScore) {
                    bestScore = score;
                    bestX = zx;
                    bestY = zy;
                }
            }
        }
        // multi-source BFS from the target zone's uneaten cells
        List<int[]> targets = new ArrayList<>();
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (maze[y][x] != WALL && visits[y][x] == 0
                        && (bestX < 0 || (x * zonesX / width == bestX && y * zonesY / height == bestY))) {
                    targets.add(new int[]{x, y});
                }
            }
        }
        int[] tx = new int[targets.size()];
        int[] ty = new int[targets.size()];
        for (int i = 0; i < targets.size(); i++) {
            tx[i] = targets.get(i)[0];
            ty[i] = targets.get(i)[1];
        }
        return bfs(maze, tx, ty);
    }

    // The direction that leads from (fromX, fromY) to (x, y), or 4 when it didn't move
    static int directionBetween(int fromX, int fromY, int x, int y, int width, int height) {
        for (int d = 0; d < 4; d++) {
            if (wrap(fromX + DX[d], width) == x && wrap(fromY + DY[d], height) == y) {
                return d;
            }
        }
        return 4;
    }

    // Moves from the closest of the start cells to each cell, through anything that is not a wall
    static int[][] bfs(char[][] maze, int[] startX, int[] startY) {
        int height = maze.length;
        int width = maze[0].length;
        int[][] distance = new int[height][width];
        for (int[] row : distance) {
            Arrays.fill(row, FAR);
        }
        ArrayDeque<int[]> queue = new ArrayDeque<>();
        for (int i = 0; i < startX.length; i++) {
            distance[startY[i]][startX[i]] = 0;
            queue.add(new int[]{startX[i], startY[i]});
        }
        while (!queue.isEmpty()) {
            int[] cell = queue.poll();
            for (int d = 0; d < 4; d++) {
                int x = wrap(cell[0] + DX[d], width);
                int y = wrap(cell[1] + DY[d], height);
                if (maze[y][x] != WALL && distance[y][x] == FAR) {
                    distance[y][x] = distance[cell[1]][cell[0]] + 1;
                    queue.add(new int[]{x, y});
                }
            }
        }
        return distance;
    }

    // Draws the maze with * for me and G for ghosts, without storing them in it
    static void printMaze(char[][] maze, int[][] visits, int myX, int myY, int[] ghostX, int[] ghostY) {
        for (int y = 0; y < maze.length; y++) {
            StringBuilder row = new StringBuilder();
            for (int x = 0; x < maze[y].length; x++) {
                if (x == myX && y == myY) row.append('*');
                else if (isGhost(x, y, ghostX, ghostY)) row.append('G');
                else if (visits[y][x] > 9) row.append('+');
                else if (visits[y][x] > 0) row.append(visits[y][x]);
                else row.append(maze[y][x]);
            }
            System.err.println(row);
        }
    }

    static boolean isGhost(int x, int y, int[] ghostX, int[] ghostY) {
        for (int i = 0; i < ghostX.length; i++) {
            if (ghostX[i] == x && ghostY[i] == y) {
                return true;
            }
        }
        return false;
    }
}
