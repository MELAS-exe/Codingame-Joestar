import java.util.*;

// An offline solver: with the whole maze and the exact ghosts (ghost_exact.py), find a sequence of moves that clears
// the maze as early as possible without being caught. Beam search over turns: each turn, every kept position tries
// its moves, played with the exact rules (the same as simulate.py with SIM_NOISE=0); caught positions are dropped,
// equal ones merged, and the best WIDTH are kept, ranked by cells eaten then closeness to the nearest uneaten cell,
// with at most PER_CELL positions per cell of mine (so the beam doesn't all walk into the same trap).
//
// Input (stdin): W H / H rows / meX meY / G / G lines: x y corner(0 TL,1 TR,2 BL,3 BR) rule(0 me, 1-3 ahead, 4 clyde)
// release(-1: none) / S switches... / width perCell maxTurns
// Output: "MOVES <letters>", "SCORE <score>", "END cleared|caught|alive <turn>"
public class Solver {
    static int W, H, N, G, start, total;
    static boolean[] wall;
    static int[] cornerX, cornerY, rule, release;
    static int[] switches;
    static int[][] dist;   // all-pairs distances through free cells
    static final int[] DX = {0, 1, 0, -1, 0}, DY = {-1, 0, 1, 0, 0};
    static final String LETTERS = "CADEB";   // up, right, down, left, stay
    static final int[] TIE = {0, 3, 2, 1};   // rank of up, right, down, left in the tie order up, left, down, right

    static int cell(int x, int y) {
        return ((y % H + H) % H) * W + ((x % W) + W) % W;
    }

    static int next(int c, int d) {
        return d == 4 ? c : cell(c % W + DX[d], c / W + DY[d]);
    }

    static boolean scatter(int turn) {
        int k = 0;
        for (int s : switches) {
            k += turn >= s ? 1 : 0;
        }
        return k % 2 == 0;
    }

    static final class State {
        int me, before;             // my cell, and last turn's
        int[] gh, prev;             // ghosts' cells, and the cell each came from (-1: none)
        long[] eaten;
        int count;                  // cells eaten
        int parent, move;           // for the moves
        long key;
        int rank;
    }

    public static void main(String[] args) {
        Scanner in = new Scanner(System.in);
        W = in.nextInt();
        H = in.nextInt();
        N = W * H;
        wall = new boolean[N];
        for (int y = 0; y < H; y++) {
            String row = in.next();
            for (int x = 0; x < W; x++) {
                wall[y * W + x] = row.charAt(x) == '#';
            }
        }
        start = cell(in.nextInt(), in.nextInt());
        G = in.nextInt();
        int[] gx = new int[G];
        cornerX = new int[G];
        cornerY = new int[G];
        rule = new int[G];
        release = new int[G];
        for (int g = 0; g < G; g++) {
            gx[g] = cell(in.nextInt(), in.nextInt());
            int c = in.nextInt();
            cornerX[g] = c == 0 || c == 2 ? 1 : W - 2;
            cornerY[g] = c < 2 ? 2 : H - 3;
            rule[g] = in.nextInt();
            release[g] = in.nextInt();
        }
        switches = new int[in.nextInt()];
        for (int i = 0; i < switches.length; i++) {
            switches[i] = in.nextInt();
        }
        int width = in.nextInt(), perCell = in.nextInt(), maxTurns = in.nextInt();
        // cells to eat: every free cell reachable from the start, except the start
        dist = new int[N][];
        int[] fromStart = bfs(start);
        for (int c = 0; c < N; c++) {
            if (!wall[c] && fromStart[c] >= 0 && c != start) {
                total++;
            }
        }
        for (int c = 0; c < N; c++) {
            if (!wall[c]) {
                dist[c] = bfs(c);
            }
        }
        State s0 = new State();
        s0.me = start;
        s0.before = start;
        s0.gh = gx.clone();
        s0.prev = new int[G];
        Arrays.fill(s0.prev, -1);
        s0.eaten = new long[(N + 63) / 64];
        s0.parent = -1;
        List<List<State>> layers = new ArrayList<>();
        List<State> beam = new ArrayList<>(List.of(s0));
        layers.add(beam);
        State done = null;
        String end = "caught";
        int endTurn = 0;
        for (int turn = 1; turn <= maxTurns && !beam.isEmpty() && done == null; turn++) {
            Map<Long, State> next = new HashMap<>();
            for (int i = 0; i < beam.size() && done == null; i++) {
                State s = beam.get(i);
                for (int d = 0; d < 5; d++) {
                    int to = next(s.me, d);
                    if (wall[to]) {
                        continue;   // the same as staying
                    }
                    State n = step(s, to, turn);
                    if (n == null) {
                        continue;   // caught
                    }
                    n.parent = i;
                    n.move = d;
                    if (n.count >= total) {
                        done = n;
                        end = "cleared";
                        endTurn = turn;
                        break;
                    }
                    State old = next.get(n.key);
                    if (old == null || n.rank > old.rank) {
                        next.put(n.key, n);
                    }
                }
            }
            if (done != null) {
                layers.add(List.of(done));
                break;
            }
            List<State> all = new ArrayList<>(next.values());
            all.sort((a, b) -> Integer.compare(b.rank, a.rank));
            int[] perMe = new int[N];
            List<State> kept = new ArrayList<>();
            for (State s : all) {
                if (kept.size() >= width) {
                    break;
                }
                if (perMe[s.me]++ < perCell) {
                    kept.add(s);
                }
            }
            beam = kept;
            layers.add(beam);
            endTurn = turn;
            if (turn == maxTurns && !beam.isEmpty()) {
                end = "alive";
            }
        }
        // the moves of the best final position
        State best = done;
        int layer = layers.size() - 1;
        if (best == null) {
            while (layer > 0 && layers.get(layer).isEmpty()) {
                layer--;
            }
            best = layers.get(layer).isEmpty() ? null : layers.get(layer).get(0);
        }
        StringBuilder moves = new StringBuilder();
        int idx = done != null ? 0 : 0;
        for (int l = layer; l > 0 && best != null; l--) {
            moves.append(LETTERS.charAt(best.move));
            best = layers.get(l - 1).get(best.parent);
        }
        moves.reverse();
        State last = done != null ? done : (layers.get(layer).isEmpty() ? null : layers.get(layer).get(0));
        int count = last == null ? 0 : last.count;
        int score = 2 * count + (end.equals("cleared") ? 152 + 999 - endTurn : end.equals("alive") ? 102 : 0);
        System.out.println("MOVES " + moves);
        System.out.println("SCORE " + score);
        System.out.println("END " + end + " " + endTurn + " eaten " + count + "/" + total);
    }

    static int[] bfs(int s) {
        int[] d = new int[N];
        Arrays.fill(d, -1);
        int[] q = new int[N];
        int h = 0, t = 0;
        d[s] = 0;
        q[t++] = s;
        while (h < t) {
            int c = q[h++];
            for (int k = 0; k < 4; k++) {
                int n = next(c, k);
                if (!wall[n] && d[n] < 0) {
                    d[n] = d[c] + 1;
                    q[t++] = n;
                }
            }
        }
        return d;
    }

    // one turn: I move to 'to'; the ghosts move at the same time, aiming at where I was (simulate.py's exact model)
    static State step(State s, int to, int turn) {
        int oldMe = s.me;
        int sx = 0, sy = 0;   // my last step (before_me -> old me)
        for (int d = 0; d < 4; d++) {
            if (next(s.before, d) == oldMe) {
                sx = DX[d];
                sy = DY[d];
            }
        }
        boolean sc = scatter(turn);
        int[] gh = new int[G], prev = s.prev.clone();
        for (int g = 0; g < G; g++) {
            int pos = s.gh[g];
            gh[g] = pos;
            if (release[g] >= 0 && s.count < release[g]) {
                continue;   // waiting at its start
            }
            int tx, ty;
            if (sc) {
                tx = cornerX[g];
                ty = cornerY[g];
            } else if (rule[g] == 4) {
                int dx = pos % W - oldMe % W, dy = pos / W - oldMe / W;
                boolean far = dx * dx + dy * dy > 16;
                tx = far ? oldMe % W : cornerX[g];
                ty = far ? oldMe / W : cornerY[g];
            } else {
                tx = oldMe % W + rule[g] * sx;
                ty = oldMe / W + rule[g] * sy;
            }
            int best = -1, bestD = 0;
            boolean anyForward = false;
            for (int d = 0; d < 4; d++) {
                int n = next(pos, d);
                if (!wall[n] && n != s.prev[g]) {
                    anyForward = true;
                }
            }
            for (int d = 0; d < 4; d++) {
                int n = next(pos, d);
                if (wall[n] || (anyForward && n == s.prev[g])) {
                    continue;
                }
                int ddx = n % W - tx, ddy = n / W - ty, dd = ddx * ddx + ddy * ddy;
                if (best < 0 || dd < bestD || (dd == bestD && TIE[d] < TIE[best])) {
                    best = d;
                    bestD = dd;
                }
            }
            if (best >= 0) {
                prev[g] = pos;
                gh[g] = next(pos, best);
            }
        }
        // caught: a ghost on my new cell, or we swapped
        for (int g = 0; g < G; g++) {
            if (gh[g] == to || (gh[g] == oldMe && s.gh[g] == to)) {
                return null;
            }
        }
        State n = new State();
        n.me = to;
        n.before = oldMe;
        n.gh = gh;
        n.prev = prev;
        n.eaten = s.eaten;
        n.count = s.count;
        if (to != start && (s.eaten[to >> 6] & (1L << (to & 63))) == 0 && (to != oldMe || turn == 1)) {
            n.eaten = s.eaten.clone();
            n.eaten[to >> 6] |= 1L << (to & 63);
            n.count++;
        }
        // rank: cells eaten first, then closeness to the nearest uneaten cell
        int near = 999;
        for (int c = 0; c < N; c++) {
            if (!wall[c] && c != start && dist[to][c] >= 0 && (n.eaten[c >> 6] & (1L << (c & 63))) == 0) {
                near = Math.min(near, dist[to][c]);
            }
        }
        n.rank = n.count * 1000 - near * 10 + Math.min(9, nearestGhost(to, gh));
        long k = to * 1_000_003L + Arrays.hashCode(gh) * 31L + Arrays.hashCode(prev) * 17L + Arrays.hashCode(n.eaten);
        n.key = k;
        return n;
    }

    static int nearestGhost(int c, int[] gh) {
        int best = 99;
        for (int g : gh) {
            if (dist[c][g] >= 0) {
                best = Math.min(best, dist[c][g]);
            }
        }
        return best;
    }
}
