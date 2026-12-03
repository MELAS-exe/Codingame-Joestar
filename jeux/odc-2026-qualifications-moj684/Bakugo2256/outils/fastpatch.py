"""Speed up the evaluation of a v4.1-derived bot without changing its result.
usage: python fastpatch.py in.cpp out.cpp [--check]   (--check embeds the original eval and reports mismatches)
Patches: erosion cascade stops when nothing eroded, neighbour counts of the first cascade step are reused in the
main loop, ownership BFS stop once all neutral planets are reached (or beyond turnsLeft)."""
import sys

src, dst = sys.argv[1], sys.argv[2]
check = '--check' in sys.argv
s = open(src, encoding='utf-8').read()
i = s.index("static double evalState(const St& s, int pl, int turnsLeft) {")
j = s.index("static Mv greedyMove(", i)
orig = s[i:j]
b = orig

def rep(old, new):
    global b
    assert b.count(old) == 1, ('pattern', old[:60], b.count(old))
    b = b.replace(old, new)

rep("""        int8_t l0[MX] = {0}, l1[MX] = {0};
        for (int i = 0; i < N; i++) {
            int c0 = 0, c1 = 0, dg = degP[i];
            for (int k = 0; k < dg; k++) {
                int w = eo[adj[i][k]];
                if (w == 0) c0++;
                else if (w == 1) c1++;
            }""", """        int8_t l0[MX] = {0}, l1[MX] = {0};
        for (int i = 0; i < N; i++) {
            int c0 = 0, c1 = 0, dg = degP[i];
            for (int k = 0; k < dg; k++) {
                int w = eo[adj[i][k]];
                if (w == 0) c0++;
                else if (w == 1) c1++;
            }
            if (stepE == 0) { cnt0[i] = (int8_t)c0; cnt1[i] = (int8_t)c1; }""")
rep("""        for (int i = 0; i < N; i++) {
            eu[0][i] -= l0[i];
            eu[1][i] -= l1[i];
        }
    }""", """        bool anyE = false;
        for (int i = 0; i < N; i++) {
            eu[0][i] -= l0[i];
            eu[1][i] -= l1[i];
            anyE |= (l0[i] | l1[i]) != 0;
        }
        if (!anyE) break;
    }""")
# declare counts right after nErode line (whatever its exact form)
k = b.index("    int nErode = ")
e = b.index("\n", k)
b = b[:e + 1] + "    int8_t cnt0[MX], cnt1[MX]; bool haveCnt = nErode > 0;\n" + b[e + 1:]
rep("""        int myAdj = 0, opAdj = 0;
        for (int k = 0; k < dg; k++) {
            int w = ownNow[adj[i][k]];
            if (w == pl) myAdj++;
            else if (w == op) opAdj++;
        }""", """        int myAdj = 0, opAdj = 0;
        if (haveCnt) { myAdj = pl == 0 ? cnt0[i] : cnt1[i]; opAdj = pl == 0 ? cnt1[i] : cnt0[i]; }
        else for (int k = 0; k < dg; k++) {
            int w = ownNow[adj[i][k]];
            if (w == pl) myAdj++;
            else if (w == op) opAdj++;
        }""")
rep("""    bfsOwned(ownPost, pl, dm);
    bfsOwned(ownPost, op, dop);""", """    { int nNeu = N - mcPost - ocPost;
      if (nNeu > 0) { bfsOwnedFast(ownPost, pl, dm, nNeu, turnsLeft); bfsOwnedFast(ownPost, op, dop, nNeu, turnsLeft); } }""")

fast_bfs = '''// Bakugo2256 fastpatch: BFS stopping once all neutral planets are reached (distances only read there, up to maxD)
static void bfsOwnedFast(const int8_t* own, int side, int* d, int nNeu, int maxD) {
    int q[MX], h = 0, t = 0;
    for (int i = 0; i < N; i++) { if (own[i] == side) { d[i] = 0; q[t++] = i; } else d[i] = 999; }
    while (h < t && nNeu > 0) {
        int x = q[h++];
        int nd = d[x] + 1, dg = degP[x];
        if (nd > maxD) break;
        for (int k = 0; k < dg; k++) { int y = adj[x][k]; if (d[y] > nd) { d[y] = nd; q[t++] = y; if (own[y] == -1) nNeu--; } }
    }
}
'''
newfn = b.replace("static double evalState(const St& s, int pl, int turnsLeft) {", "static double evalStateFast(const St& s, int pl, int turnsLeft) {", 1)
wrapper = "static double evalState(const St& s, int pl, int turnsLeft) {\n    double a = evalStateFast(s, pl, turnsLeft);\n"
if check:
    reff = orig.replace("static double evalState(const St& s, int pl, int turnsLeft) {", "static double evalStateRef(const St& s, int pl, int turnsLeft) {", 1)
    newfn = reff + newfn
    wrapper += "    double r = evalStateRef(s, pl, turnsLeft);\n    static int mis = 0; if (fabs(a - r) > 1e-6 && mis++ < 5) cerr << \"MISMATCH \" << a << \" \" << r << endl;\n"
wrapper += "    return a;\n}\n"
s = s[:i] + fast_bfs + newfn + wrapper + s[j:]
open(dst, 'w', encoding='utf-8', newline='\n').write(s)
print("patched", dst)
