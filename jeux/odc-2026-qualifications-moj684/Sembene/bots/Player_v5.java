import java.util.*;

// V5 - V3 + the map in memory and the team's strategies:
//  - HUBS: every turn, the planets where "5 units + spread" takes the most planets are always tried (with every
//    planet that already holds 5+ units: a spread that costs no placement);
//  - TERRITORY: each planet nobody holds counts for the side closer to it in the graph (BFS from the planets each
//    side controls), worth TERRITORY/10 of a planet (2 = 0.2 planet: beat 5 by 5.6 planets a game locally), fading over the last 10 turns: this is what
//    makes the bot take the "bridges" into empty zones first;
//  - CLIMB: after the full search, the best move is refined until the time is up (move one unit or the spread).
class Player {

    static boolean OPP_SEARCH = true;   // add the opponent's own search to the guesses
    static boolean WORST = false;       // judge a move by its worst case over the guesses (else the average)
    static double TERRITORY = 2.0;
    static boolean HUBS = true;
    static boolean CLIMB = true;
    static Random rng = new Random(7);
    static int n;
    static int[][] adj;
    static int turn = 0;
    static long start;

    public static void main(String[] args) {
        Scanner in = new Scanner(System.in);
        n = in.nextInt();
        int edges = in.nextInt();
        List<List<Integer>> a = new ArrayList<>();
        for (int i = 0; i < n; i++) {
            a.add(new ArrayList<>());
        }
        for (int i = 0; i < edges; i++) {
            int x = in.nextInt(), y = in.nextInt();
            a.get(x).add(y);
            a.get(y).add(x);
        }
        StringBuilder eg = new StringBuilder("G " + n);
        for (int i = 0; i < n; i++) {
            for (int j : a.get(i)) {
                if (i < j) {
                    eg.append(' ').append(i).append('-').append(j);
                }
            }
        }
        System.err.println(eg);   // the map, to replay games locally
        adj = new int[n][];
        for (int i = 0; i < n; i++) {
            adj[i] = a.get(i).stream().mapToInt(Integer::intValue).toArray();
        }
        while (true) {
            State s = new State();
            boolean[] can = new boolean[n];
            for (int i = 0; i < n; i++) {
                s.u[0][i] = in.nextInt();
                s.tol[0][i] = in.nextInt();
                s.u[1][i] = in.nextInt();
                s.tol[1][i] = in.nextInt();
                can[i] = in.nextInt() == 1;
            }
            start = System.nanoTime();
            turn++;
            if (turn == 1) {
                int m0 = 0, m1 = 0;
                for (int i = 0; i < n; i++) {
                    if (s.u[0][i] > 0) {
                        m0 = i;
                    }
                    if (s.u[1][i] > 0) {
                        m1 = i;
                    }
                }
                System.err.println("P " + m0 + " " + m1);   // starting planets (us, them)
            }
            int[] act;
            try {
                act = decide(s);
            } catch (RuntimeException e) {   // never lose a game to a bug
                System.err.println("ERROR " + e);
                act = greedy(s, 0);
            }
            StringBuilder sb = new StringBuilder();
            for (int k = 0; k < 5; k++) {
                sb.append(act[k]).append('\n');
            }
            sb.append(act[5] < 0 ? "NONE" : String.valueOf(act[5]));
            System.out.println(sb);
        }
    }

    static class State {
        int[][] u = new int[2][n];     // units, [0] = us, [1] = opponent
        int[][] tol = new int[2][n];

        State copy() {
            State c = new State();
            for (int p = 0; p < 2; p++) {
                c.u[p] = u[p].clone();
                c.tol[p] = tol[p].clone();
            }
            return c;
        }

        State mirror() {
            State c = new State();
            c.u[0] = u[1].clone();
            c.u[1] = u[0].clone();
            c.tol[0] = tol[1].clone();
            c.tol[1] = tol[0].clone();
            return c;
        }

        int owner(int i) {   // 1 us, -1 opponent, 0 nobody
            return u[0][i] > u[1][i] ? 1 : u[1][i] > u[0][i] ? -1 : 0;
        }

        boolean canAssign(int p, int i) {
            if (tol[p][i] <= 0) {
                return false;
            }
            if (u[p][i] > 0) {
                return true;
            }
            int side = p == 0 ? 1 : -1;
            for (int j : adj[i]) {
                if (owner(j) == side) {
                    return true;
                }
            }
            return false;
        }
    }

    // one game turn, as the referee does it. act = 5 planets + spread planet (-1 = none)
    static State step(State s, int[] a0, int[] a1) {
        State r = s.copy();
        int[][] acts = {a0, a1};
        boolean[][] can = new boolean[2][n];
        for (int p = 0; p < 2; p++) {
            for (int i = 0; i < n; i++) {
                can[p][i] = s.canAssign(p, i);
            }
        }
        for (int p = 0; p < 2; p++) {
            boolean[] done = new boolean[n];
            for (int k = 0; k < 5; k++) {
                int i = acts[p][k];
                if (i >= 0 && i < n && can[p][i]) {
                    r.u[p][i]++;
                    done[i] = true;
                }
            }
            for (int i = 0; i < n; i++) {
                if (done[i]) {
                    r.tol[p][i]--;
                }
            }
        }
        for (int p = 0; p < 2; p++) {
            int sp = acts[p][5];
            if (sp >= 0 && sp < n && r.u[p][sp] >= 5) {
                r.u[p][sp] -= 5;
                for (int j : adj[sp]) {
                    r.u[p][j]++;
                }
            }
        }
        int[] own = new int[n];
        for (int i = 0; i < n; i++) {
            own[i] = r.owner(i);
        }
        for (int i = 0; i < n; i++) {
            int mine = 0, theirs = 0;
            for (int j : adj[i]) {
                if (own[j] == 1) {
                    mine++;
                } else if (own[j] == -1) {
                    theirs++;
                }
            }
            if (theirs > mine && r.u[0][i] > 0) {
                r.u[0][i]--;
            }
            if (mine > theirs && r.u[1][i] > 0) {
                r.u[1][i]--;
            }
        }
        return r;
    }

    static int me(int p) {
        return p == 0 ? 1 : -1;
    }

    // V1's greedy, for either side: cheapest captures, then defense / build-up, then a spread that gains 2+
    static int[] greedy(State s, int p) {
        int q = 1 - p;
        int side = me(p);
        int[] add = new int[n];
        int units = 5;
        boolean[] can = new boolean[n];
        for (int i = 0; i < n; i++) {
            can[i] = s.canAssign(p, i);
        }
        while (units > 0) {
            int best = -1, bestNeed = 0;
            double bestValue = 0;
            for (int i = 0; i < n; i++) {
                if (!can[i] || s.u[p][i] + add[i] > s.u[q][i]) {
                    continue;
                }
                int need = s.u[q][i] - s.u[p][i] - add[i] + 1;
                if (need > units) {
                    continue;
                }
                double gain = s.owner(i) == -side ? 2 : 1;
                double value = gain / need + 0.01 * adj[i].length;
                if (value > bestValue) {
                    bestValue = value;
                    best = i;
                    bestNeed = need;
                }
            }
            if (best < 0) {
                break;
            }
            add[best] += bestNeed;
            units -= bestNeed;
        }
        while (units > 0) {
            int best = -1;
            double bestValue = -1e9;
            for (int i = 0; i < n; i++) {
                if (!can[i]) {
                    continue;
                }
                int free = 0;
                for (int j : adj[i]) {
                    if (s.owner(j) != side) {
                        free++;
                    }
                }
                double value = free + (s.u[p][i] + add[i] > s.u[q][i] ? 1 : 0);
                if (value > bestValue) {
                    bestValue = value;
                    best = i;
                }
            }
            if (best < 0) {
                break;
            }
            add[best]++;
            units--;
        }
        int[] act = new int[6];
        int k = 0, last = 0;
        for (int i = 0; i < n; i++) {
            if (can[i]) {
                last = i;
            }
            for (int c = 0; c < add[i] && k < 5; c++) {
                act[k++] = i;
            }
        }
        while (k < 5) {
            act[k++] = last;
        }
        act[5] = bestSpread(s, p, add, 1);
        return act;
    }

    // the spread (after adding add[]) that gains the most planets, if it gains more than minGain
    static int bestSpread(State s, int p, int[] add, int minGain) {
        int q = 1 - p;
        int best = -1, bestGain = minGain;
        for (int i = 0; i < n; i++) {
            int mine = s.u[p][i] + add[i];
            if (mine < 5) {
                continue;
            }
            int gain = 0;
            for (int j : adj[i]) {
                int b = s.u[p][j] + add[j], o = s.u[q][j];
                gain += Integer.compare(b + 1, o) - Integer.compare(b, o);
            }
            gain -= Integer.compare(mine, s.u[q][i]) - Integer.compare(mine - 5, s.u[q][i]);
            if (gain > bestGain) {
                bestGain = gain;
                best = i;
            }
        }
        return best;
    }

    // the opponent stacks its 5 units on its best spread planet and spreads
    static int[] stackSpread(State s, int p) {
        int q = 1 - p;
        int best = -1, bestGain = 0;
        for (int i = 0; i < n; i++) {
            if (!s.canAssign(p, i) || s.u[p][i] + 5 < 5) {
                continue;
            }
            int gain = 0;
            for (int j : adj[i]) {
                gain += Integer.compare(s.u[p][j] + 1, s.u[q][j]) - Integer.compare(s.u[p][j], s.u[q][j]);
            }
            if (gain > bestGain) {
                bestGain = gain;
                best = i;
            }
        }
        if (best < 0) {
            return greedy(s, p);
        }
        return new int[]{best, best, best, best, best, best};
    }

    // evaluation from our side
    static double eval(State s, boolean last) {
        double v = 0;
        int[] own = new int[n];
        for (int i = 0; i < n; i++) {
            own[i] = s.owner(i);
            v += 10 * own[i];
        }
        if (last) {
            return v;
        }
        if (TERRITORY > 0) {
            int[] d0 = dist(own, 1), d1 = dist(own, -1);
            int left = n - turn;
            double w = TERRITORY * Math.min(1.0, left / 10.0);
            for (int i = 0; i < n; i++) {
                if (own[i] == 0) {
                    if (d0[i] < d1[i] && d0[i] <= left) {
                        v += w;
                    } else if (d1[i] < d0[i] && d1[i] <= left) {
                        v -= w;
                    }
                }
            }
        }
        for (int i = 0; i < n; i++) {
            int d = s.u[0][i] - s.u[1][i];
            if (own[i] == 1) {
                v += 0.6 * Math.min(d, s.tol[1][i] > 0 ? 4 : 1);    // safety margin, worth less if they can't add
            } else if (own[i] == -1) {
                v -= 0.6 * Math.min(-d, s.tol[0][i] > 0 ? 4 : 1);
            }
            // reachable planets nobody holds: next turn's cheap captures
            if (own[i] == 0) {
                boolean r0 = false, r1 = false;
                for (int j : adj[i]) {
                    r0 |= own[j] == 1;
                    r1 |= own[j] == -1;
                }
                if (r0 && s.tol[0][i] > 0) {
                    v += 1.0;
                }
                if (r1 && s.tol[1][i] > 0) {
                    v -= 1.0;
                }
            }
            v += 0.1 * (s.u[0][i] >= 5 ? 1 : 0) * adj[i].length - 0.1 * (s.u[1][i] >= 5 ? 1 : 0) * adj[i].length;
        }
        return v;
    }

    // graph distance from the planets owned by side (BFS)
    static int[] dist(int[] own, int side) {
        int[] d = new int[n];
        Arrays.fill(d, 1 << 20);
        int[] q = new int[n];
        int h = 0, t = 0;
        for (int i = 0; i < n; i++) {
            if (own[i] == side) {
                d[i] = 0;
                q[t++] = i;
            }
        }
        while (h < t) {
            int x = q[h++];
            for (int y : adj[x]) {
                if (d[y] > d[x] + 1) {
                    d[y] = d[x] + 1;
                    q[t++] = y;
                }
            }
        }
        return d;
    }

    // planets taken (or freed from the opponent) by putting 5 units on i and spreading from it
    static int spreadGain(State s, int i) {
        int g = 0;
        for (int j : adj[i]) {
            g += Integer.compare(s.u[0][j] + 1, s.u[1][j]) - Integer.compare(s.u[0][j], s.u[1][j]);
        }
        return g;
    }

    static int[] decide(State s) {
        boolean last = turn >= n;
        int[][] guesses = {greedy(s, 1), stackSpread(s, 1)};
        if (OPP_SEARCH) {
            State m = s.mirror();
            int[] opp = search(m, new int[][]{greedy(m, 1), stackSpread(m, 1)}, last, (turn == 1 ? 150 : 14));
            guesses = new int[][]{guesses[0], guesses[1], opp};
        }
        return search(s, guesses, last, (turn == 1 ? 400 : 38));
    }

    static int[] search(State s, int[][] guesses, boolean last, double budgetMs) {
        // candidate planets for our units
        List<Integer> cands = new ArrayList<>();
        double[] score = new double[n];
        for (int i = 0; i < n; i++) {
            if (!s.canAssign(0, i)) {
                continue;
            }
            int own = s.owner(i);
            int need = s.u[1][i] - s.u[0][i] + 1;
            double v = own == 1 ? 1 + 1.0 / (1 + s.u[0][i] - s.u[1][i]) : 3.0 / Math.max(1, need) * (own == -1 ? 2 : 1);
            for (int j : adj[i]) {
                if (s.owner(j) != 1) {
                    v += 0.3;
                }
            }
            score[i] = v;
            cands.add(i);
        }
        if (cands.isEmpty()) {
            return greedy(s, 0);
        }
        cands.sort((x, y) -> Double.compare(score[y], score[x]));
        int k = Math.min(7, cands.size());
        int[] c = new int[k];
        for (int i = 0; i < k; i++) {
            c[i] = cands.get(i);
        }
        int[] best = greedy(s, 0);
        double bestV = value(s, best, guesses, last);
        if (HUBS) {
            // the best spread hubs among the reachable planets: try "5 there + spread", and keep them as candidates
            List<Integer> hubs = new ArrayList<>(cands);
            int[] g = new int[n];
            for (int i : hubs) {
                g[i] = spreadGain(s, i);
            }
            hubs.sort((x, y) -> g[y] - g[x]);
            for (int h = 0; h < Math.min(3, hubs.size()); h++) {
                int hub = hubs.get(h);
                int[] act = {hub, hub, hub, hub, hub, hub};
                double v = value(s, act, guesses, last);
                if (v > bestV) {
                    bestV = v;
                    best = act;
                }
                if (h < 2) {
                    boolean in = false;
                    for (int x : c) {
                        in |= x == hub;
                    }
                    if (!in && k >= 3) {
                        c[k - 1 - h] = hub;   // replace the weakest candidates
                    }
                }
            }
        }
        int[] idx = new int[5];
        // all multisets of 5 among the k candidates
        outer:
        while (true) {
            int[] add = new int[n];
            for (int t = 0; t < 5; t++) {
                add[c[idx[t]]]++;
            }
            // spread options: none, and every planet with 5+ units after adding
            List<Integer> spreads = new ArrayList<>();
            spreads.add(-1);
            for (int i = 0; i < n; i++) {
                if (s.u[0][i] + add[i] >= 5) {
                    spreads.add(i);
                }
            }
            for (int sp : spreads) {
                int[] act = {c[idx[0]], c[idx[1]], c[idx[2]], c[idx[3]], c[idx[4]], sp};
                double v = value(s, act, guesses, last);
                if (v > bestV) {
                    bestV = v;
                    best = act;
                }
            }
            if ((System.nanoTime() - start) / 1e6 > budgetMs * (CLIMB ? 0.75 : 1.0)) {
                break;
            }
            // next non-decreasing index tuple
            int t = 4;
            while (t >= 0 && idx[t] == k - 1) {
                t--;
            }
            if (t < 0) {
                break outer;
            }
            idx[t]++;
            for (int r = t + 1; r < 5; r++) {
                idx[r] = idx[t];
            }
        }
        if (CLIMB) {
            // refine: move one unit to another reachable planet, or change the spread; keep it if better
            int m = cands.size();
            while ((System.nanoTime() - start) / 1e6 < budgetMs) {
                int[] act = best.clone();
                if (rng.nextInt(4) == 0) {
                    int[] add = new int[n];
                    for (int t = 0; t < 5; t++) {
                        add[act[t]]++;
                    }
                    int sp = rng.nextInt(n + 1) - 1;
                    if (sp >= 0 && s.u[0][sp] + add[sp] < 5) {
                        sp = -1;
                    }
                    act[5] = sp;
                } else {
                    act[rng.nextInt(5)] = cands.get(rng.nextInt(m));
                }
                double v = value(s, act, guesses, last);
                if (v > bestV) {
                    bestV = v;
                    best = act;
                }
            }
        }
        return best;
    }

    static double value(State s, int[] act, int[][] guesses, boolean last) {
        double v = 0, worst = 1e18;
        for (int[] g : guesses) {
            double e = eval(step(s, act, g), last);
            v += e;
            worst = Math.min(worst, e);
        }
        return WORST ? worst : v / guesses.length;
    }
}
