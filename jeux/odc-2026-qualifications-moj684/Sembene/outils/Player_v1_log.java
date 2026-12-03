import java.util.*;

// V1 - greedy. Each of the 5 units goes where it takes a planet for the fewest units (a neutral planet costs 1, an
// opponent's planet costs the gap + 1 and counts double). Left-over units defend our weakest threatened planet, or
// pile up on a planet with many neighbors we don't control. Then spread (5 units -> 1 on each neighbor) when it
// takes at least 2 more planets than it loses. Any error falls back to a valid output.
class Player {

    static int n;
    static List<Integer>[] adj;

    @SuppressWarnings("unchecked")
    public static void main(String[] args) {
        Scanner in = new Scanner(System.in);
        n = in.nextInt();
        int edges = in.nextInt();
        adj = new List[n];
        for (int i = 0; i < n; i++) {
            adj[i] = new ArrayList<>();
        }
        StringBuilder eg = new StringBuilder("G " + n);
        for (int i = 0; i < edges; i++) {
            int a = in.nextInt(), b = in.nextInt();
            eg.append(' ').append(a).append('-').append(b);
            adj[a].add(b);
            adj[b].add(a);
        }
        System.err.println(eg);
        int turn = 0;
        while (true) {
            int[] my = new int[n], myTol = new int[n], ot = new int[n], otTol = new int[n];
            boolean[] can = new boolean[n];
            for (int i = 0; i < n; i++) {
                my[i] = in.nextInt();
                myTol[i] = in.nextInt();
                ot[i] = in.nextInt();
                otTol[i] = in.nextInt();
                can[i] = in.nextInt() == 1;
            }
            turn++;
            StringBuilder st = new StringBuilder("S");
            for (int i = 0; i < n; i++) {
                st.append(' ').append(my[i]).append(',').append(myTol[i]).append(',').append(ot[i]).append(',').append(otTol[i]).append(',').append(can[i] ? 1 : 0);
            }
            System.err.println(st);
            String out;
            try {
                out = decide(my, myTol, ot, otTol, can);
            } catch (RuntimeException e) {   // never lose a game to a bug
                System.err.println("ERROR " + e);
                int any = 0;
                for (int i = 0; i < n; i++) {
                    if (can[i]) {
                        any = i;
                    }
                }
                out = (any + "\n").repeat(5) + "NONE";
            }
            System.out.println(out);
        }
    }

    static int owner(int my, int ot) {
        return my > ot ? 1 : ot > my ? -1 : 0;
    }

    static String decide(int[] my, int[] myTol, int[] ot, int[] otTol, boolean[] can) {
        int[] add = new int[n];
        int units = 5;
        int[] own = new int[n];
        for (int i = 0; i < n; i++) {
            own[i] = owner(my[i], ot[i]);
        }
        // 1. take planets, cheapest first
        while (units > 0) {
            int best = -1;
            double bestValue = 0;
            int bestNeed = 0;
            for (int i = 0; i < n; i++) {
                if (!can[i] || owner(my[i] + add[i], ot[i]) == 1) {
                    continue;
                }
                int need = ot[i] - my[i] - add[i] + 1;
                if (need > units) {
                    continue;
                }
                double gain = own[i] == -1 ? 2 : 1;
                double value = gain / need + 0.01 * adj[i].size();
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
        // 2. left-over units: defend the weakest threatened planet, else build up a spread
        while (units > 0) {
            int best = -1;
            double bestValue = -1e9;
            for (int i = 0; i < n; i++) {
                if (!can[i]) {
                    continue;
                }
                int margin = my[i] + add[i] - ot[i];
                boolean threatened = otTol[i] > 0 && (ot[i] > 0 || touches(i, my, ot, -1)) && margin <= 5;
                double value;
                if (threatened) {
                    value = 100 - margin;
                } else {
                    int free = 0;
                    for (int j : adj[i]) {
                        if (owner(my[j], ot[j]) != 1) {
                            free++;
                        }
                    }
                    value = free;
                }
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
        // 3. spread
        int spread = -1;
        int bestGain = 1;
        for (int i = 0; i < n; i++) {
            int mine = my[i] + add[i];
            if (mine < 5) {
                continue;
            }
            int gain = 0;
            for (int j : adj[i]) {
                int before = owner(my[j] + add[j], ot[j]);
                int after = owner(my[j] + add[j] + 1, ot[j]);
                gain += after - before;
            }
            gain -= owner(my[i] + add[i], ot[i]) - owner(mine - 5, ot[i]);
            if (gain > bestGain) {
                bestGain = gain;
                spread = i;
            }
        }
        StringBuilder sb = new StringBuilder();
        int last = 0;
        for (int i = 0; i < n; i++) {
            if (can[i]) {
                last = i;
            }
        }
        int written = 0;
        for (int i = 0; i < n; i++) {
            for (int k = 0; k < add[i]; k++) {
                sb.append(i).append('\n');
                written++;
                last = i;
            }
        }
        for (; written < 5; written++) {
            sb.append(last).append('\n');
        }
        sb.append(spread < 0 ? "NONE" : String.valueOf(spread));
        return sb.toString();
    }

    // does planet i have a neighbor owned by side (1 = us, -1 = opponent)?
    static boolean touches(int i, int[] my, int[] ot, int side) {
        for (int j : adj[i]) {
            if (owner(my[j], ot[j]) == side) {
                return true;
            }
        }
        return false;
    }
}
