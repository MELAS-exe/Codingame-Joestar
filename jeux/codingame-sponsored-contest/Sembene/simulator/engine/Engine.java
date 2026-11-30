import java.io.*;
import java.util.*;

// The engine: scores every move of a position, like a chess engine, for analysing the bot's games.
// Unlike the bot it knows the true maze and the true ghost rules (the simulator's), and has no time limit.
// A move's score: play it, then play out the next HORIZON turns many times (ROLLOUTS) with ghosts that behave
// exactly as in the simulator and a simple fleeing policy for me; survival = share of playouts still alive.
//
// Protocol (stdin/stdout, one line each):
//   MAZE width height rollouts horizon seed      then `height` lines of the maze ('#' walls)
//   STATE turn startCell meCell eatenCount cell... ghostCount (cell prev release rule follow target)...
//       rule: 0 chases me, 1 flees from me, 2 heads for `target`; prev = -1 when it hasn't moved yet
//   STATE2 ... the same, then stepX stepY (my last step) before the ghost count, and after each ghost's fields:
//       releaseCells (-1: none) and, for the 3 phases (turns < 50, < 150, after), kind (0 me, 1 two cells ahead of
//       me, 2 a fixed cell) cell rate: the real ghosts' model (simulate.py, SIM_GHOSTS=mix)
//   -> EVAL survival points  x5, for up, right, down, left, stay (survival -1 for a wall)
class Engine {
    static int W, H, N, ROLLOUTS, HORIZON;
    static boolean[] wall;
    static int[][] next;                     // next[cell][d]: the cell in direction d (up, right, down, left)
    static int[][] distFrom;                 // BFS distances from a cell, computed when first needed
    static final int[] DX = {0, 1, 0, -1}, DY = {-1, 0, 1, 0};
    static SplittableRandom rng;

    public static void main(String[] args) throws IOException {
        BufferedReader in = new BufferedReader(new InputStreamReader(System.in));
        PrintWriter out = new PrintWriter(new BufferedWriter(new OutputStreamWriter(System.out)));
        String line;
        while ((line = in.readLine()) != null) {
            String[] p = line.trim().split(" ");
            if (p[0].equals("MAZE")) {
                W = Integer.parseInt(p[1]);
                H = Integer.parseInt(p[2]);
                ROLLOUTS = Integer.parseInt(p[3]);
                HORIZON = Integer.parseInt(p[4]);
                rng = new SplittableRandom(Long.parseLong(p[5]));
                N = W * H;
                wall = new boolean[N];
                for (int y = 0; y < H; y++) {
                    String row = in.readLine();
                    for (int x = 0; x < W; x++) {
                        wall[y * W + x] = row.charAt(x) == '#';
                    }
                }
                next = new int[N][4];
                for (int c = 0; c < N; c++) {
                    for (int d = 0; d < 4; d++) {
                        next[c][d] = ((c / W + DY[d] + H) % H) * W + (c % W + DX[d] + W) % W;
                    }
                }
                distFrom = new int[N][];
            } else if (p[0].equals("STATE") || p[0].equals("STATE2")) {
                out.println(evaluate(new State(p)));
                out.flush();
            }
        }
    }

    // A position: me, the ghosts, the cells eaten, the turn
    static class State {
        int turn, start, me, ghosts;
        int[] cell, prev, release, rule, target;
        double[] follow;
        BitSet eaten = new BitSet();
        // the real ghosts' model (STATE2)
        boolean mixed;
        int stepX, stepY;                  // my last step
        int[] releaseCells;                // a ghost waits until I have eaten this many cells (-1: by turn)
        int[][] kind, aim;                 // per ghost and phase: target kind (0 me, 1 two ahead, 2 a cell) and cell
        double[][] rate;                   // per ghost and phase: how often it takes the move towards its target

        State() {
        }

        State(String[] p) {
            int i = 1;
            turn = Integer.parseInt(p[i++]);
            start = Integer.parseInt(p[i++]);
            me = Integer.parseInt(p[i++]);
            int count = Integer.parseInt(p[i++]);
            for (int k = 0; k < count; k++) {
                eaten.set(Integer.parseInt(p[i++]));
            }
            mixed = p[0].equals("STATE2");
            if (mixed) {
                stepX = Integer.parseInt(p[i++]);
                stepY = Integer.parseInt(p[i++]);
            }
            ghosts = Integer.parseInt(p[i++]);
            releaseCells = new int[ghosts];
            kind = new int[ghosts][3];
            aim = new int[ghosts][3];
            rate = new double[ghosts][3];
            cell = new int[ghosts];
            prev = new int[ghosts];
            release = new int[ghosts];
            rule = new int[ghosts];
            target = new int[ghosts];
            follow = new double[ghosts];
            for (int g = 0; g < ghosts; g++) {
                cell[g] = Integer.parseInt(p[i++]);
                prev[g] = Integer.parseInt(p[i++]);
                release[g] = Integer.parseInt(p[i++]);
                rule[g] = Integer.parseInt(p[i++]);
                follow[g] = Double.parseDouble(p[i++]);
                target[g] = Integer.parseInt(p[i++]);
                if (mixed) {
                    releaseCells[g] = Integer.parseInt(p[i++]);
                    for (int ph = 0; ph < 3; ph++) {
                        kind[g][ph] = Integer.parseInt(p[i++]);
                        aim[g][ph] = Integer.parseInt(p[i++]);
                        rate[g][ph] = Double.parseDouble(p[i++]);
                    }
                }
            }
        }

        State copy() {
            State s = new State();
            s.turn = turn;
            s.start = start;
            s.me = me;
            s.ghosts = ghosts;
            s.cell = cell.clone();
            s.prev = prev.clone();
            s.release = release;
            s.rule = rule;
            s.target = target;
            s.follow = follow;
            s.eaten = (BitSet) eaten.clone();
            s.mixed = mixed;
            s.stepX = stepX;
            s.stepY = stepY;
            s.releaseCells = releaseCells;
            s.kind = kind;
            s.aim = aim;
            s.rate = rate;
            return s;
        }
    }

    static String evaluate(State s) {
        StringBuilder out = new StringBuilder("EVAL");
        for (int d = 0; d <= 4; d++) {
            if (d < 4 && wall[next[s.me][d]]) {
                out.append(" -1 0");
                continue;
            }
            int alive = 0;
            long points = 0;
            for (int r = 0; r < ROLLOUTS; r++) {
                State t = s.copy();
                int before = t.eaten.cardinality();
                boolean survived = step(t, d);
                for (int k = 1; k < HORIZON && survived && t.turn <= 999; k++) {
                    survived = step(t, policy(t));
                }
                alive += survived ? 1 : 0;
                points += 2L * (t.eaten.cardinality() - before);
            }
            out.append(' ').append(String.format(Locale.ROOT, "%.4f", (double) alive / ROLLOUTS))
               .append(' ').append(String.format(Locale.ROOT, "%.1f", (double) points / ROLLOUTS));
        }
        return out.toString();
    }

    // One turn, exactly as the simulator plays it. False if I am caught.
    static boolean step(State s, int d) {
        int oldMe = s.me;
        if (d < 4 && !wall[next[s.me][d]]) {
            s.me = next[s.me][d];
        }
        int[] toMe = dist(oldMe);   // the ghosts move at the same time, towards where I was
        int[] oldCell = s.cell.clone();
        for (int g = 0; g < s.ghosts; g++) {
            if (s.mixed && s.releaseCells[g] >= 0) {
                if (s.eaten.cardinality() < s.releaseCells[g]) {
                    continue;   // it leaves once I have eaten that many cells
                }
            } else if (s.turn + 1 < s.release[g]) {
                continue;
            }
            int pos = s.cell[g];
            int[] opts = new int[4];
            int n = 0;
            for (int e = 0; e < 4; e++) {
                int o = next[pos][e];
                if (!wall[o] && o != s.prev[g]) {
                    opts[n++] = o;
                }
            }
            if (n == 0) {   // a dead end: back is the only way
                for (int e = 0; e < 4; e++) {
                    if (!wall[next[pos][e]]) {
                        opts[n++] = next[pos][e];
                    }
                }
            }
            if (n == 0) {
                continue;
            }
            if (s.mixed) {   // the real rule: the move closest in a straight line to its target, ties up, left, down, right
                int ph = s.turn < 50 ? 0 : s.turn < 150 ? 1 : 2;
                int tx, ty;
                if (s.kind[g][ph] == 2) {
                    tx = s.aim[g][ph] % W;
                    ty = s.aim[g][ph] / W;
                } else {
                    int ahead = s.kind[g][ph] == 1 ? 2 : 0;
                    tx = oldMe % W + ahead * s.stepX;
                    ty = oldMe / W + ahead * s.stepY;
                }
                int bestI = 0;
                long bestD = Long.MAX_VALUE;
                for (int i = 0; i < n; i++) {
                    long ox = opts[i] % W, oy = opts[i] / W;
                    long dd = (ox - tx) * (ox - tx) + (oy - ty) * (oy - ty);
                    if (dd < bestD || (dd == bestD && TIE_RANK[dirOf(pos, opts[i])] < TIE_RANK[dirOf(pos, opts[bestI])])) {
                        bestD = dd;
                        bestI = i;
                    }
                }
                int pickI = bestI;
                if (n > 1 && rng.nextDouble() >= s.rate[g][ph]) {
                    pickI = rng.nextInt(n - 1);
                    if (pickI >= bestI) {
                        pickI++;
                    }
                }
                s.prev[g] = pos;
                s.cell[g] = opts[pickI];
                continue;
            }
            int best = Integer.MAX_VALUE;
            int[] value = new int[n];
            for (int i = 0; i < n; i++) {
                int o = opts[i];
                value[i] = s.rule[g] == 1 ? -toMe[o] : s.rule[g] == 2 ? dist(s.target[g])[o] : toMe[o];
                best = Math.min(best, value[i]);
            }
            int closest = 0;
            for (int i = 0; i < n; i++) {
                closest += value[i] == best ? 1 : 0;
            }
            int others = n - closest;
            boolean follows = others == 0 || rng.nextDouble() < s.follow[g];
            int pick = rng.nextInt(follows ? closest : others);
            for (int i = 0; i < n; i++) {
                if ((value[i] == best) == follows && pick-- == 0) {
                    s.prev[g] = pos;
                    s.cell[g] = opts[i];
                    break;
                }
            }
        }
        if ((s.me != oldMe || s.turn == 1) && s.me != s.start) {
            s.eaten.set(s.me);
        }
        s.stepX = stepOf(oldMe % W, s.me % W, W);   // my step, for the ghosts aiming 2 cells ahead of me
        s.stepY = stepOf(oldMe / W, s.me / W, H);
        s.turn++;
        for (int g = 0; g < s.ghosts; g++) {
            if (s.cell[g] == s.me || (s.cell[g] == oldMe && oldCell[g] == s.me)) {
                return false;
            }
        }
        return true;
    }

    // My policy in the playouts: the move that keeps the most cells I reach before any ghost (up to 80),
    // never next to a ghost if it can help it, then an uneaten cell; ties broken at random
    static int policy(State s) {
        int[] ghostDist = new int[N];
        Arrays.fill(ghostDist, Integer.MAX_VALUE);
        ArrayDeque<Integer> queue = new ArrayDeque<>();
        for (int g = 0; g < s.ghosts; g++) {
            ghostDist[s.cell[g]] = 0;
            queue.add(s.cell[g]);
        }
        while (!queue.isEmpty()) {
            int c = queue.poll();
            for (int e = 0; e < 4; e++) {
                int o = next[c][e];
                if (!wall[o] && ghostDist[o] == Integer.MAX_VALUE) {
                    ghostDist[o] = ghostDist[c] + 1;
                    queue.add(o);
                }
            }
        }
        int bestMove = 4;
        double bestScore = -1e9;
        int[] mine = new int[N];
        for (int d = 0; d <= 4; d++) {
            int c = d == 4 ? s.me : next[s.me][d];
            if (wall[c]) {
                continue;
            }
            double score;
            if (ghostDist[c] <= 1) {
                score = -1000 + ghostDist[c];
            } else {
                Arrays.fill(mine, -1);
                mine[c] = 1;
                queue.add(c);
                int room = 0;
                while (!queue.isEmpty() && room < 80) {
                    int x = queue.poll();
                    room++;
                    for (int e = 0; e < 4; e++) {
                        int o = next[x][e];
                        if (!wall[o] && mine[o] < 0 && mine[x] + 1 < ghostDist[o]) {
                            mine[o] = mine[x] + 1;
                            queue.add(o);
                        }
                    }
                }
                queue.clear();
                score = room * 10 + (s.eaten.get(c) || c == s.start ? 0 : 5);
            }
            score += rng.nextDouble();
            if (score > bestScore) {
                bestScore = score;
                bestMove = d;
            }
        }
        return bestMove;
    }

    static final int[] TIE_RANK = {0, 3, 2, 1};   // ties: up, left, down, right (rank of up, right, down, left)

    static int dirOf(int from, int to) {
        for (int d = 0; d < 4; d++) {
            if (next[from][d] == to) {
                return d;
            }
        }
        return 0;
    }

    static int stepOf(int a, int b, int size) {
        int d = b - a;
        if (d == size - 1) {
            return -1;
        }
        if (d == -(size - 1)) {
            return 1;
        }
        return Math.abs(d) <= 1 ? d : 0;
    }

    static int[] dist(int from) {
        if (distFrom[from] == null) {
            int[] d = new int[N];
            Arrays.fill(d, 1000000);
            d[from] = 0;
            ArrayDeque<Integer> queue = new ArrayDeque<>();
            queue.add(from);
            while (!queue.isEmpty()) {
                int c = queue.poll();
                for (int e = 0; e < 4; e++) {
                    int o = next[c][e];
                    if (!wall[o] && d[o] == 1000000) {
                        d[o] = d[c] + 1;
                        queue.add(o);
                    }
                }
            }
            distFrom[from] = d;
        }
        return distFrom[from];
    }
}
