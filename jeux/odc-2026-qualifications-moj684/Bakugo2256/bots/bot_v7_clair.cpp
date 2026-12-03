#pragma GCC optimize("O3,unroll-loops")
// Bakugo2256 « méthode claire » : minimax profondeur 1 + alpha-bêta sur des coups concentrés, évaluation courte.
// Principes (analyse du n° 1) : concentrer (5 sur une planète), sauter (5 + propagation), territoire compact,
// tenir les portes. Coups : 5 sur p, 5 sur p + propagation p, 5 sur p + propagation depuis un stock, 4 sur p + 1 sur q.
#include <bits/stdc++.h>
using namespace std;
typedef chrono::steady_clock CK;

#ifndef W_PLAN
#define W_PLAN 10.0
#endif
#ifndef W_TERR
#define W_TERR 4.0
#endif
#ifndef W_UNIT
#define W_UNIT 2.5
#endif
#ifndef W_TOL
#define W_TOL 0.6
#endif
#ifndef W_COMP
#define W_COMP 1.5
#endif
#ifndef W_GATE
#define W_GATE 3.0
#endif
#ifndef ROB
#define ROB 1.0
#endif
#ifndef ERO
#define ERO 2
#endif
#ifndef W_SPOT
#define W_SPOT 0.0
#endif
#ifndef W_LOCK
#define W_LOCK 0.0
#endif
#ifndef KMY
#define KMY 10
#endif
#ifndef KOP
#define KOP 7
#endif
#ifndef BUDGET
#define BUDGET 25.0
#endif

const int MX = 96;
int N, E;
vector<int> adj[MX];
int gateSz[MX];
struct St { int u[2][MX]; int tol[2][MX]; int turn; };
struct Mv { int t[5]; int sp; };

static inline int own(const St& s, int p) { return s.u[0][p] > s.u[1][p] ? 0 : (s.u[1][p] > s.u[0][p] ? 1 : -1); }

void computeCan(const St& s, bool can[2][MX]) {
    int c[MX]; for (int p = 0; p < N; p++) c[p] = own(s, p);
    for (int q = 0; q < 2; q++) for (int p = 0; p < N; p++) {
        bool ok = false;
        if (s.tol[q][p] > 0) { if (s.u[q][p] > 0) ok = true; else for (int w : adj[p]) if (c[w] == q) { ok = true; break; } }
        can[q][p] = ok;
    }
}

void step(St& s, const Mv& m0, const Mv& m1, bool can[2][MX]) {
    const Mv* m[2] = {&m0, &m1};
    for (int q = 0; q < 2; q++) {
        bool touched[MX] = {};
        for (int k = 0; k < 5; k++) { int t = m[q]->t[k]; if (t >= 0 && t < N && can[q][t]) { s.u[q][t]++; touched[t] = 1; } }
        for (int p = 0; p < N; p++) if (touched[p]) s.tol[q][p]--;
    }
    for (int q = 0; q < 2; q++) { int sp = m[q]->sp; if (sp >= 0 && s.u[q][sp] >= 5) { s.u[q][sp] -= 5; for (int w : adj[sp]) s.u[q][w]++; } }
    int c[MX]; for (int p = 0; p < N; p++) c[p] = own(s, p);
    for (int p = 0; p < N; p++) {
        int a = 0, b = 0; for (int w : adj[p]) { if (c[w] == 0) a++; else if (c[w] == 1) b++; }
        if (s.u[0][p] > 0 && b > a) s.u[0][p]--;
        if (s.u[1][p] > 0 && a > b) s.u[1][p]--;
    }
    s.turn++;
}

// erosion only (no placement), k turns, on a copy of the units
void erode(int u[2][MX], int k) {
    for (int it = 0; it < k; it++) {
        int c[MX]; for (int p = 0; p < N; p++) c[p] = u[0][p] > u[1][p] ? 0 : (u[1][p] > u[0][p] ? 1 : -1);
        bool any = false; int l0[MX], l1[MX];
        for (int p = 0; p < N; p++) {
            int a = 0, b = 0; for (int w : adj[p]) { if (c[w] == 0) a++; else if (c[w] == 1) b++; }
            l0[p] = (u[0][p] > 0 && b > a); l1[p] = (u[1][p] > 0 && a > b); any |= l0[p] | l1[p];
        }
        if (!any) break;
        for (int p = 0; p < N; p++) { u[0][p] -= l0[p]; u[1][p] -= l1[p]; }
    }
}

double evalSt(const St& s, int pl) {
    int o = 1 - pl, left = N - s.turn;
    int u[2][MX]; memcpy(u, s.u, sizeof u);
    int mc = 0, oc = 0;
    if (left <= 2) {   // endgame: planets only
        for (int p = 0; p < N; p++) { int d = s.u[pl][p] - s.u[o][p]; if (d > 0) mc++; else if (d < 0) oc++; }
        return 1000.0 * (mc - oc) + 0.01 * 0;
    }
    erode(u, ERO);
    int c[MX], tot[2] = {0, 0};
    for (int p = 0; p < N; p++) {
        c[p] = u[pl][p] > u[o][p] ? pl : (u[o][p] > u[pl][p] ? o : -1);
        if (c[p] == pl) mc++; else if (c[p] == o) oc++;
        tot[0] += u[pl][p]; tot[1] += u[o][p];
    }
    if (tot[0] == 0 && tot[1] > 0) return -1e7;
    double v = W_PLAN * (mc - oc) + W_UNIT * (tot[0] - tot[1]);
    // territory (Voronoi over neutral planets) and compactness / frontier tolerance
    int dm[MX], dop[MX];
    for (int side = 0; side < 2; side++) {
        int* d = side == 0 ? dm : dop; int who = side == 0 ? pl : o;
        int q[MX], h = 0, t = 0;
        for (int p = 0; p < N; p++) { d[p] = 999; if (c[p] == who) { d[p] = 0; q[t++] = p; } }
        while (h < t) { int x = q[h++]; for (int w : adj[x]) if (d[w] > d[x] + 1) { d[w] = d[x] + 1; q[t++] = w; } }
    }
    double ts = min(1.0, left / 10.0);
    for (int p = 0; p < N; p++) {
        if (c[p] == -1) {
            if (dm[p] < dop[p] && dm[p] <= left) v += W_TERR * ts;
            else if (dop[p] < dm[p] && dop[p] <= left) v -= W_TERR * ts;
        } else {
            int a = 0, b = 0; for (int w : adj[p]) { if (c[w] == c[p]) a++; else if (c[w] >= 0) b++; }
            double sg = c[p] == pl ? 1 : -1;
            if (a >= b) v += sg * W_COMP * ts;
            if (b > 0) v += sg * W_TOL * (c[p] == pl ? s.tol[pl][p] : s.tol[o][p]) * ts;   // frontier tolerance
            if (gateSz[p] > 0) v += sg * W_GATE * gateSz[p] * ts;
        }
    }
    // spread potential: a stock of 5+ next to planets that +1 would win (or tie->win)
    if (W_SPOT > 0) for (int side = 0; side < 2; side++) {
        int me = side == 0 ? pl : o, him = 1 - me; double sg = side == 0 ? 1 : -1;
        for (int p = 0; p < N; p++) if (s.u[me][p] >= 5) {
            double g = 0;
            for (int w : adj[p]) { int a = s.u[me][w], b = s.u[him][w]; if (a <= b && a + 1 > b) g += 1; else if (a + 1 == b) g += 0.5; }
            v += sg * W_SPOT * g * ts;
        }
    }
    // locked gate: tied, no tolerance left -> stock on its neighbours decides
    if (W_LOCK > 0) for (int g = 0; g < N; g++) {
        if (gateSz[g] <= 0 || s.tol[0][g] > 0 || s.tol[1][g] > 0) continue;
        if (abs(s.u[0][g] - s.u[1][g]) > 1 || s.u[0][g] + s.u[1][g] == 0) continue;
        double a = 0, b = 0;
        for (int w : adj[g]) { a += s.u[pl][w]; b += s.u[o][w]; }
        double d = max(-10.0, min(10.0, a - b));
        v += W_LOCK * gateSz[g] * d / 5.0;
    }
    return v;
}

void computeGates(int sa, int sb) {
    for (int p = 0; p < N; p++) {
        gateSz[p] = 0;
        if (p == sa || p == sb) continue;
        int comp[MX]; for (int i = 0; i < N; i++) comp[i] = -1;
        int nc = 0;
        for (int st = 0; st < N; st++) {
            if (st == p || comp[st] >= 0) continue;
            vector<int> q{st}; comp[st] = nc;
            for (size_t h = 0; h < q.size(); h++) for (int w : adj[q[h]]) if (w != p && comp[w] < 0) { comp[w] = nc; q.push_back(w); }
            nc++;
        }
        if (nc <= 1) continue;
        for (int i = 0; i < N; i++) if (i != p && comp[i] != comp[sa] && comp[i] != comp[sb]) gateSz[p]++;
    }
}

Mv nullMv() { Mv m; for (int k = 0; k < 5; k++) m.t[k] = -1; m.sp = -1; return m; }
bool sameMv(const Mv& a, const Mv& b) {
    if (a.sp != b.sp) return false;
    int x[5], y[5]; memcpy(x, a.t, sizeof x); memcpy(y, b.t, sizeof y); sort(x, x + 5); sort(y, y + 5);
    return memcmp(x, y, sizeof x) == 0;
}
void addMv(vector<Mv>& v, const Mv& m) { for (auto& x : v) if (sameMv(x, m)) return; v.push_back(m); }

// candidate moves for player q: concentrated placements on its K best planets
void genMoves(const St& s, int q, bool can[2][MX], int K, vector<Mv>& out) {
    vector<pair<double,int>> sc;
    Mv nm = nullMv();
    for (int p = 0; p < N; p++) if (can[q][p]) {
        Mv m = nm; for (int k = 0; k < 5; k++) m.t[k] = p;
        St t = s; if (q == 0) step(t, m, nm, can); else step(t, nm, m, can);
        sc.push_back({evalSt(t, q), p});
    }
    sort(sc.rbegin(), sc.rend());
    int T = min((int)sc.size(), K);
    vector<int> stocks;
    for (int p = 0; p < N; p++) if (s.u[q][p] >= 5) stocks.push_back(p);
    sort(stocks.begin(), stocks.end(), [&](int a, int b) { return adj[a].size() > adj[b].size(); });
    if (stocks.size() > 2) stocks.resize(2);
    for (int i = 0; i < T; i++) {
        int p = sc[i].second;
        Mv m = nm; for (int k = 0; k < 5; k++) m.t[k] = p;
        addMv(out, m);
        if (adj[p].size() >= 3) { Mv a = m; a.sp = p; addMv(out, a); }
        if (i < 4) for (int st : stocks) if (st != p) { Mv a = m; a.sp = st; addMv(out, a); }
        if (i < 4) for (int j = 0; j < T && j < 6; j++) if (j != i) { Mv a = m; a.t[4] = sc[j].second; addMv(out, a); }
    }
    if (out.empty()) { Mv m = nm; for (int st : stocks) { m.sp = st; addMv(out, m); } if (out.empty()) out.push_back(nm); }
}

Mv decide(const St& s, CK::time_point t0, double budget) {
    auto el = [&]() { return chrono::duration<double, milli>(CK::now() - t0).count(); };
    bool can[2][MX]; computeCan(s, can);
    vector<Mv> mine, theirs;
    genMoves(s, 0, can, KMY, mine);
    genMoves(s, 1, can, KOP, theirs);
    theirs.push_back(nullMv());
    // order our moves by score against the opponent's first (best) move
    vector<pair<double,int>> ord;
    for (int i = 0; i < (int)mine.size(); i++) { St t = s; step(t, mine[i], theirs[0], can); ord.push_back({evalSt(t, 0), i}); }
    sort(ord.rbegin(), ord.rend());
    Mv best = mine[ord[0].second]; double bestV = -1e18; int killer = 0;
    for (auto& oi : ord) {
        if (el() > budget) break;
        const Mv& m = mine[oi.second];
        double worst = 1e18, sum = 0; int cnt = 0;
        for (int jj = 0; jj < (int)theirs.size(); jj++) {
            int j = jj == 0 ? killer : (jj == killer ? 0 : jj);
            St t = s; step(t, m, theirs[j], can);
            double e = evalSt(t, 0);
            sum += e; cnt++;
            if (e < worst) { worst = e; killer = j; }
            if (ROB >= 1.0 && worst <= bestV) break;   // alpha-beta cut (pure minimax only)
        }
        double val = ROB * worst + (1 - ROB) * (sum / max(1, cnt));
        if (val > bestV) { bestV = val; best = m; }
    }
    return best;
}

int main() {
    ios::sync_with_stdio(false);
    cin >> N >> E;
    for (int i = 0; i < E; i++) { int a, b; cin >> a >> b; adj[a].push_back(b); adj[b].push_back(a); }
    St s; s.turn = 0;
    while (true) {
        int canIn[MX]; CK::time_point t0;
        for (int p = 0; p < N; p++) {
            if (!(cin >> s.u[0][p])) return 0;
            if (p == 0) t0 = CK::now();
            cin >> s.tol[0][p] >> s.u[1][p] >> s.tol[1][p] >> canIn[p];
        }
        if (s.turn == 0) { int a = -1, b = -1; for (int p = 0; p < N; p++) { if (s.u[0][p]) a = p; if (s.u[1][p]) b = p; } if (a >= 0 && b >= 0) computeGates(a, b); }
        double ts = 1.0; if (const char* e = getenv("TS")) ts = atof(e);
        Mv m = decide(s, t0, (s.turn == 0 ? 300.0 : BUDGET) * ts);
        int fb = 0; for (int p = 0; p < N; p++) if (canIn[p]) { fb = p; break; }
        for (int k = 0; k < 5; k++) cout << (m.t[k] >= 0 && m.t[k] < N ? m.t[k] : fb) << "\n";
        bool spOk = m.sp >= 0;
        if (spOk) { int u = s.u[0][m.sp]; for (int k = 0; k < 5; k++) if (m.t[k] == m.sp && canIn[m.sp]) u++; spOk = u >= 5; }
        if (spOk) cout << m.sp << "\n"; else cout << "NONE\n";
        cout.flush();
        s.turn++;
    }
}
