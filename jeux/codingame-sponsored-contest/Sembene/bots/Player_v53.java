import java.util.*;

// V53 - The maze's edges are walls until seen: only 8 of 556 edge cells are open in the 7 known mazes (test 10's
// tunnels). Each edge cell starts as a guessed wall (EDGE_WALLS); seeing it, or a ghost on it, corrects it.
// V52 - Learning the map: symmetry (strictly checked), walls shown by the ghosts' choices, and exploring while the
// ghosts scatter. Knowing the true maze from turn 1 takes V51 from 5,726 to 8,153 in the simulator.
// V51 - Decisive, and following the ghosts (the user's read of the solver's games): the solver moves in long straight
// lines and often follows a ghost, whose trail is safe from it (a ghost never turns back) and already revealed (free
// points in unknown places); V47 paced back and forth and feared unknown areas. Now: a bonus for stepping on a cell a
// ghost walked on in the last TRAIL_AGE turns while that ghost moves away from me (TRAIL_BONUS); a cost for going
// back to a cell I was on in the last PACE_TURNS turns (PACE_COST); a bonus for going straight (STRAIGHT_BONUS) and a
// cost for turning back (BACK_COST).
// V47 - Like the solver: keep moving. V42 stood still 13% of its turns (the solver 0.2%): in 8 of 10 stops no
// move had a full escape, the worst case for ghosts still waiting at their start made every escape fail, and
// staying won the tie. Now a waiting ghost may only leave once I could have eaten up to the next release count
// (V46's waitTurns), and when no move has a full escape, moving towards food beats staying on equal escapes.
// V42 - Step 4: the escape check. Every move must leave an escape for HORIZON turns against every track (a ghost
// following a model it may still have, under a mode pattern a possible timer gives), and against the worst case for
// unknown or not yet started ghosts; among those moves, the plain tour. If no move has an escape, the one whose
// escape lasts longest.
// V41 - Step 3: ghost hypotheses. For every ghost, every model that still explains what it did, under every timer
// that still explains what all the ghosts did. A model: a scatter target (near one of the 4 corners) and a chase
// rule (me, 1 to 4 cells ahead of me, or Clyde with its corner). A timer: the one measured on the tests, shifted
// by -12 to +12 turns and stretched (x0.8, x1, x1.25). Each junction a ghost takes is scored against every timer
// and model; the timers within TIMER_SLACK mistakes of the best stay possible, and for each ghost the models as
// good as the best one. A ghost no model explains (too many mistakes) is unknown: it may take any way. The bot
// predicts, for each ghost, the set of cells it may be on next turn (PRED lines, for checking), and refuses those.
// V40 - A new start (DESIGN.md), step 2: the skeleton. Written from scratch for what we know, not on top of V7-V37:
// it reads any maze and any number of ghosts, keeps the map (cells seen around me, cells the ghosts walk on), eats
// with a plain tour (always towards the nearest food) and only refuses the cells a ghost could reach next turn.
// Every turn is guarded: sizes come from the input, the thinking is wrapped (on any error: a simple safe move),
// and it stops on a work budget with the clock as a safety net. Later steps add the ghost hypotheses, the escape
// check against every hypothesis, and the zone tour.
// Every version is a complete bot: paste it into CodinGame as it is (the class must be named Player).
class Player {

    // the moves, in the game's letters; directions are 0 up, 1 right, 2 down, 3 left, 4 stay
    static final String[] MOVE = {"C", "A", "D", "E", "B"};
    static final int[] DX = {0, 1, 0, -1, 0};
    static final int[] DY = {-1, 0, 1, 0, 0};

    // what a cell is
    static final byte UNKNOWN = 0, FREE = 1, WALL = 2;

    // time: CodinGame allows 100 ms a turn (1 s on turn 1) on servers about 10 times slower than a laptop
    static final long CLOCK_NS = 35_000_000L;        // stop thinking after this, whatever the work done
    static final long FIRST_CLOCK_NS = 500_000_000L; // turn 1

    static int width, height, cells, ghosts;
    static byte[] map;                 // per cell (y * width + x): UNKNOWN, FREE or WALL
    static boolean[] eaten;            // cells I have been on
    static int[] ghost, ghostBefore;   // each ghost's cell, and its cell last turn
    static int me, meBefore = -1, start, turn = 0;
    static long turnStart, clock;

    public static void main(String[] args) {
        Scanner in = new Scanner(System.in);
        height = in.nextInt();
        width = in.nextInt();
        int count = in.nextInt();
        cells = width * height;
        ghosts = count - 1;
        map = new byte[cells];
        eaten = new boolean[cells];
        ghost = new int[ghosts];
        ghostBefore = new int[ghosts];
        Arrays.fill(ghostBefore, -1);
        while (true) {
            String[] around = new String[4];
            for (int d = 0; d < 4; d++) {
                around[d] = in.next();
            }
            turnStart = System.nanoTime();
            turn++;
            clock = turn == 1 ? FIRST_CLOCK_NS : CLOCK_NS;
            for (int g = 0; g < ghosts; g++) {
                int x = in.nextInt(), y = in.nextInt();
                ghostBefore[g] = turn == 1 ? -1 : ghost[g];
                ghost[g] = y * width + x;
            }
            int x = in.nextInt(), y = in.nextInt();
            meBefore = turn == 1 ? -1 : me;
            me = y * width + x;
            if (turn == 1) {
                start = me;
            }
            String move;
            try {
                observe(around);
                learnMap();   // V52
                learn();
                predict();
                move = decide();
            } catch (RuntimeException e) {   // never lose a game to a bug
                System.err.println("ERROR " + e);
                move = fallback();
            }
            System.out.println(move);
        }
    }

    // ---------- the map

    static int cell(int x, int y) {
        return ((y % height + height) % height) * width + (x % width + width) % width;
    }

    static int next(int c, int d) {
        return d == 4 ? c : cell(c % width + DX[d], c / width + DY[d]);
    }

    // V52: a cell I know for sure: it replaces any guess about it
    static void see(int c, byte value) {
        map[c] = value;
        if (seenMap == null) {
            seenMap = new byte[cells];
            inferred = new boolean[cells];
            symInferred = new boolean[cells];
        }
        seenMap[c] = value;
        inferred[c] = false;
        symInferred[c] = false;
    }

    static final boolean EDGE_WALLS = true;   // V53
    static boolean edgesSet = false;

    static void observe(String[] around) {
        if (EDGE_WALLS && !edgesSet) {   // V53: the edges are walls, as a guess (a cell seen later replaces it)
            edgesSet = true;
            if (seenMap == null) {
                seenMap = new byte[cells];
                inferred = new boolean[cells];
                symInferred = new boolean[cells];
            }
            for (int c = 0; c < cells; c++) {
                int x = c % width, y = c / width;
                if (x == 0 || y == 0 || x == width - 1 || y == height - 1) {
                    map[c] = WALL;
                    inferred[c] = true;
                }
            }
        }
        if (meSeenAt != null) {
            meSeenAt[me] = turn;   // V51
        }
        see(me, FREE);
        if (!eaten[me] && me != start) {
            eatenCount++;   // V46
        }
        eaten[me] = true;
        for (int d = 0; d < 4; d++) {
            see(next(me, d), around[d].charAt(0) == '#' ? WALL : FREE);
        }
        for (int g = 0; g < ghosts; g++) {
            see(ghost[g], FREE);   // a ghost walks here: a path
        }
        if (ghostSeenAt == null) {   // V51
            ghostSeenAt = new int[cells];
            meSeenAt = new int[cells];
            Arrays.fill(ghostSeenAt, -1000);
            Arrays.fill(meSeenAt, -1000);
        }
        for (int g = 0; g < ghosts; g++) {
            ghostSeenAt[ghost[g]] = turn;
        }
    }

    // food: a free cell not eaten yet, or an unseen cell next to a free one (most of those are food)
    // V52: every possible timer says scatter now
    static boolean calmNow() {
        for (int h = 0; h < TIMERS; h++) {
            if (possibleTimer[h] && !scatter(h, turn)) {
                return false;
            }
        }
        return true;
    }

    // V52: distances from sources that start at different values (dist[c] < MAX), through cells that are not walls;
    // values shifted so the nearest source is 0
    static int[] relax(int[] dist) {
        int lo = 0;
        for (int v : dist) {
            if (v != Integer.MAX_VALUE) {
                lo = Math.min(lo, v);
            }
        }
        int span = cells + 4 - lo;
        java.util.ArrayDeque<Integer>[] buckets = new java.util.ArrayDeque[span];
        for (int c = 0; c < cells; c++) {
            if (dist[c] != Integer.MAX_VALUE) {
                dist[c] -= lo;
                if (buckets[dist[c]] == null) {
                    buckets[dist[c]] = new java.util.ArrayDeque<>();
                }
                buckets[dist[c]].add(c);
            }
        }
        for (int b = 0; b < span; b++) {
            if (buckets[b] == null) {
                continue;
            }
            while (!buckets[b].isEmpty()) {
                int c = buckets[b].poll();
                if (dist[c] != b) {
                    continue;
                }
                for (int d = 0; d < 4; d++) {
                    int n = next(c, d);
                    if (map[n] != WALL && (dist[n] == Integer.MAX_VALUE || dist[n] > b + 1) && b + 1 < span) {
                        dist[n] = b + 1;
                        if (buckets[b + 1] == null) {
                            buckets[b + 1] = new java.util.ArrayDeque<>();
                        }
                        buckets[b + 1].add(n);
                    }
                }
            }
        }
        return dist;
    }

    static boolean food(int c) {
        if (map[c] == FREE) {
            return !eaten[c];
        }
        if (map[c] == UNKNOWN) {
            for (int d = 0; d < 4; d++) {
                if (map[next(c, d)] == FREE) {
                    return true;
                }
            }
        }
        return false;
    }

    // distance from every cell to the nearest food, through cells that are not walls
    static int[] foodDistance() {
        int[] dist = new int[cells];
        Arrays.fill(dist, Integer.MAX_VALUE);
        int[] queue = new int[cells];
        int head = 0, tail = 0;
        for (int c = 0; c < cells; c++) {
            if (food(c)) {
                dist[c] = 0;
                queue[tail++] = c;
            }
        }
        // V52: while every possible timer says scatter, unseen cells pull harder (they count EXPLORE_PULL nearer)
        if (EXPLORE_PULL > 0 && possibleTimer != null && calmNow()) {
            for (int c = 0; c < cells; c++) {
                if (map[c] == UNKNOWN && food(c)) {
                    dist[c] = -EXPLORE_PULL;
                }
            }
            // a plain BFS can't start at different distances: relax with a Dijkstra-like pass on unit steps
            return relax(dist);
        }
        while (head < tail) {
            int c = queue[head++];
            for (int d = 0; d < 4; d++) {
                int n = next(c, d);
                if (map[n] != WALL && dist[n] == Integer.MAX_VALUE) {
                    dist[n] = dist[c] + 1;
                    queue[tail++] = n;
                }
            }
        }
        return dist;
    }

    // ---------- the ghosts: hypotheses (V41)

    // chase models: 0 me, 1-4 ahead of me by 1-4 cells, 5-8 Clyde with corner 0-3 (me while farther than 4 in a
    // straight line, else that corner's target). Scatter models: the 4 corners' targets (1 in, 2 up or down).
    static final int CHASE = 9, CORNERS = 4;
    static final int[] BASE_SWITCH = {21, 32, 52, 72, 82, 102, 107, 147, 152};
    static final double[] STRETCH = {0.8, 1, 1.25};
    static final int SHIFT = 12;                     // timers shifted by -SHIFT..SHIFT
    static final int TIMERS = (2 * SHIFT + 1) * 3;
    static final int TIMER_SLACK = 1;                // timers within this many mistakes of the best stay possible
    static final double UNKNOWN_SHARE = 0.25;        // a ghost wrong this often under every model is unknown
    static final int UNKNOWN_MIN = 8;                // ... once it took this many junctions
    static int[][] switches;                         // per timer, its switch turns
    static int[][][] hits;                           // [timer][ghost][model: 0-3 corners, 4-12 chase models]
    static int[][][] decisions;                      // [timer][ghost][mode: 0 scatter, 1 chase]
    static boolean[] possibleTimer;
    static boolean[] started;                        // has the ghost moved yet?
    static boolean[] unknownGhost;
    static int[][] pred;                             // each ghost's possible next cells
    static int[] predCount;
    static int myStepX = 0, myStepY = 0;             // my last step

    static boolean scatter(int timer, int t) {
        int k = 0;
        for (int s : switches[timer]) {
            k += t >= s ? 1 : 0;
        }
        return k % 2 == 0;
    }

    static int cornerTargetX(int c) {
        return c == 0 || c == 2 ? 1 : width - 2;
    }

    static int cornerTargetY(int c) {
        return c < 2 ? 2 : height - 3;
    }

    // the target of a chase model, for a ghost on (gx, gy), with me on (mx, my) after a step (sx, sy)
    static int targetX, targetY;

    static void chaseTarget(int model, int gx, int gy, int mx, int my, int sx, int sy) {
        if (model <= 4) {
            targetX = mx + model * sx;
            targetY = my + model * sy;
        } else {
            int dx = gx - mx, dy = gy - my;
            boolean far = dx * dx + dy * dy > 16;
            targetX = far ? mx : cornerTargetX(model - 5);
            targetY = far ? my : cornerTargetY(model - 5);
        }
    }

    // the move a ghost on c, having come in by 'from' (4: none), takes towards (tx, ty): the closest in a straight
    // line, ties up, left, down, right; never back except in a dead end. -1: no move. Unseen cells count as walls.
    static final int[] TIE_RANK = {0, 3, 2, 1};

    static int ghostMove(int c, int from, int tx, int ty) {
        int d = ghostMove(c, from, tx, ty, FREE, false);         // ahead, through cells I know are free
        if (d < 0) {
            d = ghostMove(c, from, tx, ty, UNKNOWN, false);      // ahead, through cells that may be free
        }
        if (d < 0 && from < 4) {
            d = ghostMove(c, from, tx, ty, UNKNOWN, true);       // a real dead end: back
        }
        return d;
    }

    // the closest move to (tx, ty) through 'open' cells (FREE: known free; UNKNOWN: not walls), never back unless
    // 'back' (then only back)
    static int ghostMove(int c, int from, int tx, int ty, byte open, boolean back) {
        int best = -1;
        long bestDist = Long.MAX_VALUE;
        for (int d = 0; d < 4; d++) {
            int n = next(c, d);
            boolean isBack = from < 4 && d == (from + 2) % 4;
            if (!passable(n, open) || isBack != back) {
                continue;
            }
            long dx = n % width - tx, dy = n / width - ty;
            long dist = dx * dx + dy * dy;
            if (dist < bestDist || (dist == bestDist && TIE_RANK[d] < TIE_RANK[best])) {
                bestDist = dist;
                best = d;
            }
        }
        return best;
    }

    static boolean passable(int c, byte open) {
        return open == FREE ? map[c] == FREE : map[c] != WALL;
    }

    static int direction(int a, int b) {   // the step from cell a to cell b (4: none)
        for (int d = 0; d < 4; d++) {
            if (next(a, d) == b) {
                return d;
            }
        }
        return 4;
    }

    static int[] ghostBefore2;   // each ghost's cell two turns ago
    static int meBefore2 = -1;

    // learn from the junction each ghost just took (it was on ghostBefore, came from ghostBefore2, aimed at where I
    // was last turn)
    static void learn() {
        if (switches == null) {
            switches = new int[TIMERS][];
            int k = 0;
            for (int s = -SHIFT; s <= SHIFT; s++) {
                for (double f : STRETCH) {
                    int[] sw = new int[BASE_SWITCH.length];
                    for (int i = 0; i < sw.length; i++) {
                        sw[i] = Math.max(2, (int) Math.round(BASE_SWITCH[i] * f) + s);
                    }
                    switches[k++] = sw;
                }
            }
            hits = new int[TIMERS][ghosts][CORNERS + CHASE];
            decisions = new int[TIMERS][ghosts][2];
            possibleTimer = new boolean[TIMERS];
            Arrays.fill(possibleTimer, true);
            started = new boolean[ghosts];
            unknownGhost = new boolean[ghosts];
            pred = new int[ghosts][5];
            predCount = new int[ghosts];
            ghostBefore2 = new int[ghosts];
            Arrays.fill(ghostBefore2, -1);
        }
        int decided = turn - 1;   // the turn the ghosts' last move was decided on
        if (meBefore >= 0) {
            for (int g = 0; g < ghosts; g++) {
                int was = ghostBefore[g], now = ghost[g], before = ghostBefore2[g];
                if (was < 0 || was == now) {
                    continue;
                }
                started[g] = true;
                if (before < 0 || before == was) {
                    continue;
                }
                int came = direction(before, was), went = direction(was, now);
                if (came == 4 || went == 4) {
                    continue;
                }
                // a real choice, between cells I know?
                int ways = 0;
                boolean known = true;
                for (int d = 0; d < 4; d++) {
                    if (d == (came + 2) % 4) {
                        continue;
                    }
                    int n = next(was, d);
                    ways += map[n] == FREE ? 1 : 0;
                    known &= map[n] != UNKNOWN;
                }
                if (GHOST_WALLS && !known && confirmedAim(g, decided, was, meBefore)) {
                    wallsFromGhost(was, came, went, targetX, targetY);   // V52
                }
                if (ways < 2 || !known) {
                    continue;
                }
                // which models explain it?
                boolean[] ok = new boolean[CORNERS + CHASE];
                int gx = was % width, gy = was / width;
                for (int c = 0; c < CORNERS; c++) {
                    ok[c] = ghostMove(was, came, cornerTargetX(c), cornerTargetY(c)) == went;
                }
                int mx = meBefore % width, my = meBefore / width;
                for (int m = 0; m < CHASE; m++) {
                    chaseTarget(m, gx, gy, mx, my, myStepX, myStepY);   // my step into that turn
                    ok[CORNERS + m] = ghostMove(was, came, targetX, targetY) == went;
                }
                for (int h = 0; h < TIMERS; h++) {
                    int mode = scatter(h, decided) ? 0 : 1;
                    decisions[h][g][mode]++;
                    for (int k = mode == 0 ? 0 : CORNERS; k < (mode == 0 ? CORNERS : CORNERS + CHASE); k++) {
                        hits[h][g][k] += ok[k] ? 1 : 0;
                    }
                }
            }
        }
        // the possible timers: within TIMER_SLACK mistakes of the best (counting each ghost's best models)
        int bestErr = Integer.MAX_VALUE;
        int[] err = new int[TIMERS];
        for (int h = 0; h < TIMERS; h++) {
            int e = 0;
            for (int g = 0; g < ghosts; g++) {
                e += decisions[h][g][0] - best(hits[h][g], 0, CORNERS) + decisions[h][g][1] - best(hits[h][g], CORNERS, CORNERS + CHASE);
            }
            err[h] = e;
            bestErr = Math.min(bestErr, e);
        }
        int bestTimer = 0;
        for (int h = 0; h < TIMERS; h++) {
            possibleTimer[h] = err[h] <= bestErr + TIMER_SLACK;
            if (err[h] < err[bestTimer] || (err[h] == err[bestTimer] && Math.abs(h / 3 - SHIFT) + (h % 3 != 1 ? 1 : 0)
                    < Math.abs(bestTimer / 3 - SHIFT) + (bestTimer % 3 != 1 ? 1 : 0))) {
                bestTimer = h;
            }
        }
        // unknown ghosts: wrong too often even under their best models and the best timer
        for (int g = 0; g < ghosts; g++) {
            int n = decisions[bestTimer][g][0] + decisions[bestTimer][g][1];
            int e = n - best(hits[bestTimer][g], 0, CORNERS) - best(hits[bestTimer][g], CORNERS, CORNERS + CHASE);
            unknownGhost[g] = n >= UNKNOWN_MIN && e > UNKNOWN_SHARE * n;
        }
        // my step into this turn: the ghosts aim from where I am now with it (for predict, and next turn's learning)
        int d = meBefore >= 0 ? direction(meBefore, me) : 4;
        myStepX = d < 4 ? DX[d] : 0;
        myStepY = d < 4 ? DY[d] : 0;
        for (int g = 0; g < ghosts; g++) {
            ghostBefore2[g] = ghostBefore[g];
        }
        meBefore2 = meBefore;
    }

    // V52: is ghost g's target on turn t certain (every possible timer gives the same mode, and its model has a clear
    // record: decisions under the best timer, all explained)? Then into targetX, targetY.
    static boolean confirmedAim(int g, int t, int at, int meCell) {
        int mode = -1, bestH = -1, bestErr = Integer.MAX_VALUE;
        for (int h = 0; h < TIMERS; h++) {
            if (!possibleTimer[h]) {
                continue;
            }
            int m = scatter(h, t) ? 0 : 1;
            if (mode >= 0 && m != mode) {
                return false;
            }
            mode = m;
            int e = decisions[h][g][0] - best(hits[h][g], 0, CORNERS) + decisions[h][g][1] - best(hits[h][g], CORNERS, CORNERS + CHASE);
            if (e < bestErr) {
                bestErr = e;
                bestH = h;
            }
        }
        if (bestH < 0 || decisions[bestH][g][mode] < 4 || bestErr > 0) {
            return false;
        }
        int[] hh = hits[bestH][g];
        int lo = mode == 0 ? 0 : CORNERS, hi = mode == 0 ? CORNERS : CORNERS + CHASE, top = best(hh, lo, hi), k = -1;
        for (int i = lo; i < hi; i++) {
            if (hh[i] == top) {
                if (k >= 0) {
                    return false;   // two models as good: not certain
                }
                k = i;
            }
        }
        if (mode == 0) {
            targetX = cornerTargetX(k);
            targetY = cornerTargetY(k);
        } else {
            chaseTarget(k - CORNERS, at % width, at / width, meCell % width, meCell / width, myStepX, myStepY);
        }
        return true;
    }

    static int best(int[] a, int from, int to) {
        int b = 0;
        for (int k = from; k < to; k++) {
            b = Math.max(b, a[k]);
        }
        return b;
    }

    // the cells each ghost may be on next turn: its moves under every possible timer and every model as good as
    // its best one; an unknown or not yet started ghost may stay or go any way
    static void predict() {
        StringBuilder log = new StringBuilder("PRED");
        for (int g = 0; g < ghosts; g++) {
            predCount[g] = 0;
            int c = ghost[g];
            int from = ghostBefore[g] >= 0 && ghostBefore[g] != c ? direction(ghostBefore[g], c) : 4;
            if (!unknownGhost[g] && waitTurns(g) > 1) {   // V46: still waiting at its start
                add(g, c);
            } else if (!started[g] || unknownGhost[g] || from == 4) {
                add(g, c);
                for (int d = 0; d < 4; d++) {
                    if (map[next(c, d)] != WALL) {
                        add(g, next(c, d));
                    }
                }
            } else {
                int gx = c % width, gy = c / width, mx = me % width, my = me / width;
                for (int h = 0; h < TIMERS; h++) {
                    if (!possibleTimer[h]) {
                        continue;
                    }
                    boolean sc = scatter(h, turn);
                    int lo = sc ? 0 : CORNERS, hi = sc ? CORNERS : CORNERS + CHASE;
                    int top = best(hits[h][g], lo, hi);
                    for (int k = lo; k < hi; k++) {
                        if (hits[h][g][k] < top) {
                            continue;
                        }
                        if (sc) {
                            targetX = cornerTargetX(k);
                            targetY = cornerTargetY(k);
                        } else {
                            chaseTarget(k - CORNERS, gx, gy, mx, my, myStepX, myStepY);
                        }
                        int d = ghostMove(c, from, targetX, targetY);
                        add(g, d < 0 ? c : next(c, d));
                    }
                }
                if (predCount[g] == 0) {
                    add(g, c);
                }
            }
            log.append(' ');
            for (int k = 0; k < predCount[g]; k++) {
                log.append(k > 0 ? "," : "").append(pred[g][k]);
            }
        }
        System.err.println(log);
    }

    static void add(int g, int c) {
        for (int k = 0; k < predCount[g]; k++) {
            if (pred[g][k] == c) {
                return;
            }
        }
        pred[g][predCount[g]++] = c;
    }

    // ---------- step 4: the escape check (V42)

    // A move is safe if, after it, some sequence of my moves (any way at junctions, never back in a corridor,
    // through cells I have seen) survives HORIZON turns against every TRACK: a ghost following one model it may
    // still have, under one pattern of modes (scatter or chase, turn by turn) that a possible timer gives. Unknown
    // and not yet started ghosts are worst case: any cell they can reach in time.
    static final int HORIZON = 15;
    static final long STAY_COST = 50;   // V47: worth 5 cells of distance to food
    // V51 (in tenths of a cell of distance to food)
    static final int TRAIL_AGE = 8;
    static final long TRAIL_BONUS = 15;
    static final int PACE_TURNS = 6;
    static final long PACE_COST = 15;
    static final long STRAIGHT_BONUS = 4;
    static final long BACK_COST = 10;
    static int[] ghostSeenAt;     // per cell: the last turn a ghost was on it
    static int[] meSeenAt;        // per cell: the last turn I was on it
    static final int MAX_TRACKS_PER_GHOST = 10;
    static final int NODE_CAP = 1500;             // search nodes per first move
    static int trackCount, nodes, deepest;
    static int[] trGhost, trCorner, trChase;      // track: ghost, corner (scatter), chase model
    static boolean[][] trScatter;                 // track's mode at each depth
    static int[][] trCell, trFrom;                // per depth
    static int[][] worstDist;                     // per worst-case ghost: distance to every cell
    static int[] worstDelay;                      // V46: ... and the turns before it may move
    static int worstCount;
    static int[] path = new int[HORIZON + 2];

    static void buildTracks() {
        int n = ghosts * MAX_TRACKS_PER_GHOST;
        if (trGhost == null || trGhost.length < n) {
            trGhost = new int[n];
            trCorner = new int[n];
            trChase = new int[n];
            trScatter = new boolean[n][HORIZON + 1];
            trCell = new int[HORIZON + 2][n];
            trFrom = new int[HORIZON + 2][n];
            worstDist = new int[ghosts][];
            worstDelay = new int[ghosts];
        }
        trackCount = 0;
        worstCount = 0;
        for (int g = 0; g < ghosts; g++) {
            int from = ghostBefore[g] >= 0 && ghostBefore[g] != ghost[g] ? direction(ghostBefore[g], ghost[g]) : 4;
            if (!started[g] || unknownGhost[g] || from == 4) {
                worstDelay[worstCount] = unknownGhost[g] ? 0 : waitTurns(g);   // V46
                worstDist[worstCount++] = distancesFrom(ghost[g]);
                continue;
            }
            int first = trackCount;
            for (int h = 0; h < TIMERS && trackCount - first < MAX_TRACKS_PER_GHOST; h++) {
                if (!possibleTimer[h]) {
                    continue;
                }
                int topC = best(hits[h][g], 0, CORNERS), topM = best(hits[h][g], CORNERS, CORNERS + CHASE);
                for (int c = 0; c < CORNERS && trackCount - first < MAX_TRACKS_PER_GHOST; c++) {
                    if (hits[h][g][c] < topC) {
                        continue;
                    }
                    for (int m = 0; m < CHASE && trackCount - first < MAX_TRACKS_PER_GHOST; m++) {
                        if (hits[h][g][CORNERS + m] < topM) {
                            continue;
                        }
                        // the same behaviour as a track already there? (same modes, and the corner or model unused)
                        boolean anyScatter = false, anyChase = false;
                        boolean[] modes = new boolean[HORIZON + 1];
                        for (int k = 0; k <= HORIZON; k++) {
                            modes[k] = scatter(h, turn + k);
                            anyScatter |= modes[k];
                            anyChase |= !modes[k];
                        }
                        int cc = anyScatter || m >= 5 ? c : -1, mm = anyChase ? m : -1;
                        boolean dup = false;
                        for (int k = first; k < trackCount && !dup; k++) {
                            dup = trCorner[k] == cc && trChase[k] == mm && Arrays.equals(trScatter[k], modes);
                        }
                        if (dup) {
                            continue;
                        }
                        trGhost[trackCount] = g;
                        trCorner[trackCount] = cc;
                        trChase[trackCount] = mm;
                        trScatter[trackCount] = modes;
                        trCell[0][trackCount] = ghost[g];
                        trFrom[0][trackCount] = from;
                        trackCount++;
                    }
                }
            }
        }
    }

    // V46: turns before ghost g may move: 0 if it moves (or may), else turns until I could reach the next release
    // count, eating one cell per turn
    static final int[] RELEASES = {30, 50, 90, 120};
    static final int RELEASE_MARGIN = 3;
    static int eatenCount = 0;

    static int waitTurns(int g) {
        if (started[g] || turn <= 2) {
            return 0;
        }
        for (int r : RELEASES) {
            if (r - RELEASE_MARGIN > eatenCount) {
                return r - RELEASE_MARGIN - eatenCount;
            }
        }
        return 0;
    }

    static int[] distancesFrom(int s) {   // through cells that are not walls
        int[] dist = new int[cells];
        Arrays.fill(dist, Integer.MAX_VALUE);
        int[] queue = new int[cells];
        int head = 0, tail = 0;
        dist[s] = 0;
        queue[tail++] = s;
        while (head < tail) {
            int c = queue[head++];
            for (int d = 0; d < 4; d++) {
                int n = next(c, d);
                if (map[n] != WALL && dist[n] == Integer.MAX_VALUE) {
                    dist[n] = dist[c] + 1;
                    queue[tail++] = n;
                }
            }
        }
        return dist;
    }

    // how many turns my best escape after first move d lasts (HORIZON: it lasts)
    static int escapeDepth(int d) {
        nodes = 0;
        deepest = 0;
        search(0, me, myStepX, myStepY, d, -1);
        return deepest;
    }

    // depth: turns played; at depth k I am on 'at' and the tracks on trCell[k]
    static boolean search(int depth, int at, int sx, int sy, int forced, int came) {
        deepest = Math.max(deepest, depth);
        if (depth == HORIZON) {
            return true;
        }
        if (++nodes > NODE_CAP || ((nodes & 31) == 0 && System.nanoTime() - turnStart > clock)) {
            return false;   // out of search: no escape found
        }
        int mx = at % width, my = at / width;
        int[] cur = trCell[depth], nc = trCell[depth + 1], from = trFrom[depth], nf = trFrom[depth + 1];
        for (int k = 0; k < trackCount; k++) {   // every track's move: it aims from where I am now
            int c = cur[k];
            if (trScatter[k][depth]) {
                targetX = cornerTargetX(trCorner[k]);
                targetY = cornerTargetY(trCorner[k]);
            } else {
                chaseTarget(trChase[k], c % width, c / width, mx, my, sx, sy);
            }
            int d = ghostMove(c, from[k], targetX, targetY);
            nc[k] = d < 0 ? c : next(c, d);
            nf[k] = d < 0 ? from[k] : d;
        }
        int ways = 0;
        for (int d = 0; d < 4; d++) {
            ways += map[next(at, d)] == FREE ? 1 : 0;
        }
        for (int d = 0; d <= 4; d++) {
            if (forced >= 0 ? d != forced : d == 4 || (came >= 0 && d == (came + 2) % 4 && ways > 1)) {
                continue;
            }
            int to = next(at, d);
            if (map[to] != FREE) {
                continue;   // only through cells I have seen
            }
            boolean caught = false;
            for (int k = 0; k < trackCount && !caught; k++) {
                caught = nc[k] == to || (cur[k] == to && nc[k] == at);
            }
            for (int w = 0; w < worstCount && !caught; w++) {
                caught = worstDist[w][to] + worstDelay[w] <= depth + 1;
            }
            if (caught) {
                continue;
            }
            int nsx = d < 4 ? DX[d] : sx, nsy = d < 4 ? DY[d] : sy;
            if (search(depth + 1, to, nsx, nsy, -1, d == 4 ? came : d)) {
                return true;
            }
        }
        return false;
    }

    // ---------- V52: learning the map

    // Knowing the whole maze is worth about +2,400 in the simulator. Three ways to learn more than the cells next to
    // me and the ghosts' cells: (1) symmetry: a mirror (left-right, top-bottom, or a half turn) trusted once SYM_MIN
    // pairs of cells I know agree and none disagrees fills each unknown cell from its mirror; (2) walls shown by the
    // ghosts: a ghost whose model is confirmed passed an unknown cell its rule prefers, so that cell is a wall;
    // (3) exploring while every possible timer says scatter: unseen cells next to a path count as nearer food.
    static final int SYM_MIN = 35;
    static final boolean SYMMETRY = true, GHOST_WALLS = true;
    static final int EXPLORE_PULL = 3;   // V52: frontier cells this much nearer during scatter
    static byte[] seenMap;               // what I have really seen (no inference), for the symmetry checks
    static boolean[] symmetryOn = new boolean[3];

    static int mirror(int kind, int c) {
        int x = c % width, y = c / width;
        if (kind == 0) {
            return y * width + (width - 1 - x);
        }
        if (kind == 1) {
            return (height - 1 - y) * width + x;
        }
        return (height - 1 - y) * width + (width - 1 - x);
    }

    static void learnMap() {
        if (!SYMMETRY) {
            return;
        }
        // V52: start again from what I have seen (and the ghosts' walls): a symmetry that a cell now contradicts
        // must not leave its guesses behind
        for (int c = 0; c < cells; c++) {
            if (symInferred[c] && seenMap[c] == UNKNOWN) {
                map[c] = UNKNOWN;
                symInferred[c] = false;
                inferred[c] = false;
            }
        }
        for (int k = 0; k < 3; k++) {
            int agree = 0, disagree = 0;
            for (int c = 0; c < cells; c++) {
                int m = mirror(k, c);
                if (m <= c || seenMap[c] == UNKNOWN || seenMap[m] == UNKNOWN) {
                    continue;
                }
                if (seenMap[c] == seenMap[m]) {
                    agree++;
                } else {
                    disagree++;
                }
            }
            symmetryOn[k] = agree >= SYM_MIN && disagree == 0;
            if (symmetryOn[k]) {
                for (int c = 0; c < cells; c++) {
                    int m = mirror(k, c);
                    if (map[c] == UNKNOWN && seenMap[m] != UNKNOWN) {
                        map[c] = seenMap[m];
                        inferred[c] = true;
                        symInferred[c] = true;
                    }
                }
            }
        }
    }

    static boolean[] inferred;     // cells filled by inference (symmetry or ghosts), not seen
    static boolean[] symInferred;  // ... by symmetry (taken back when the symmetry stops holding)

    // V52: a ghost with a confirmed model took 'went' from 'was' (came in by 'came'), aiming at (tx, ty): every
    // unknown way it passed that is closer to the target (or as close and earlier in the tie order) is a wall
    static void wallsFromGhost(int was, int came, int went, int tx, int ty) {
        int n = next(was, went);
        long dx = n % width - tx, dy = n / width - ty, chosen = dx * dx + dy * dy;
        for (int d = 0; d < 4; d++) {
            if (d == went || d == (came + 2) % 4) {
                continue;
            }
            int u = next(was, d);
            if (map[u] != UNKNOWN) {
                continue;
            }
            long ex = u % width - tx, ey = u / width - ty, dist = ex * ex + ey * ey;
            if (dist < chosen || (dist == chosen && TIE_RANK[d] < TIE_RANK[went])) {
                map[u] = WALL;
                inferred[u] = true;
            }
        }
    }

    // ---------- deciding

    static String decide() {
        boolean[] danger = new boolean[cells];   // cells a ghost may be on next turn (V41: its predicted cells)
        boolean[] swap = new boolean[cells];     // cells from which a ghost may move onto mine
        for (int g = 0; g < ghosts; g++) {
            for (int k = 0; k < predCount[g]; k++) {
                int n = pred[g][k];
                danger[n] = true;
                if (n == me) {
                    swap[ghost[g]] = true;
                }
            }
        }
        int[] dist = foodDistance();
        buildTracks();   // V42
        int[] escape = new int[5];
        for (int d = 0; d <= 4; d++) {
            escape[d] = map[next(me, d)] == WALL ? -1 : escapeDepth(d);
        }
        int best = -1;
        long bestScore = Long.MIN_VALUE;
        for (int d = 0; d <= 4; d++) {
            int n = next(me, d);
            if (map[n] == WALL) {
                continue;
            }
            long score = 0;
            if (danger[n] || swap[n]) {
                score -= 1_000_000;   // only when nothing else is left
            }
            if (escape[d] < HORIZON) {
                score -= 100_000_000L - escape[d] * 1_000_000L;   // V42: no escape; the longest one first
            }
            score -= dist[n] == Integer.MAX_VALUE ? 100_000 : (long) dist[n] * 10;
            if (meBefore >= 0 && n == meBefore) {
                score -= 3 + BACK_COST;   // don't turn back without a reason (V51: more so)
            }
            if (d < 4 && meBefore >= 0 && next(meBefore, d) == me) {
                score += STRAIGHT_BONUS;   // V51: keep going straight
            }
            if (d < 4 && n != meBefore && turn - meSeenAt[n] <= PACE_TURNS) {
                score -= PACE_COST;   // V51: no pacing over cells I just left
            }
            if (d < 4 && turn - ghostSeenAt[n] <= TRAIL_AGE && trailMovesAway(n)) {
                score += TRAIL_BONUS;   // V51: a ghost's trail, the ghost moving away: safe, revealed
            }
            if (d == 4) {
                score -= STAY_COST;   // V47: staying loses to any move as safe that gets me as close to food
            }
            score += nearestGhost(n);   // ties: away from the ghosts
            if (score > bestScore) {
                bestScore = score;
                best = d;
            }
        }
        return MOVE[best < 0 ? 4 : best];
    }

    // V51: is the ghost that last walked on c (the nearest one) moving away from me?
    static boolean trailMovesAway(int c) {
        for (int g = 0; g < ghosts; g++) {
            if (ghostBefore[g] < 0 || ghostBefore[g] == ghost[g]) {
                continue;
            }
            int before = Math.abs(ghostBefore[g] % width - me % width) + Math.abs(ghostBefore[g] / width - me / width);
            int now = Math.abs(ghost[g] % width - me % width) + Math.abs(ghost[g] / width - me / width);
            int toCell = Math.abs(ghost[g] % width - c % width) + Math.abs(ghost[g] / width - c / width);
            if (toCell <= TRAIL_AGE + 1 && now > before) {
                return true;
            }
        }
        return false;
    }

    static int nearestGhost(int c) {
        int best = 99;
        for (int g = 0; g < ghosts; g++) {
            int dx = Math.abs(ghost[g] % width - c % width), dy = Math.abs(ghost[g] / width - c / width);
            best = Math.min(best, Math.min(dx, width - dx) + Math.min(dy, height - dy));
        }
        return Math.min(best, 9);
    }

    // a move when the thinking failed: a free neighbour as far as possible from the ghosts
    static String fallback() {
        int best = 4, bestDist = -1;
        for (int d = 0; d < 4; d++) {
            int n = next(me, d);
            if (map != null && map[n] != WALL && nearestGhost(n) > bestDist) {
                bestDist = nearestGhost(n);
                best = d;
            }
        }
        return MOVE[best];
    }
}
