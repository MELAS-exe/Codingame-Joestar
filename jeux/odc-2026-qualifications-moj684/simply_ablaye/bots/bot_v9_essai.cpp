// ODC 2026 v9 : v6 + simulation de la suite de la partie (rollout) : les K meilleurs coups de la recherche à 1 tour
// sont rejoués H tours de plus avec les deux joueurs en glouton, et on garde celui qui finit le mieux.
// v6 : v5 + l'évaluation regarde ROLL tours d'attrition sans placement après le coup (les planètes
// exposées à plus de voisines adverses se vident : les meilleurs nous battent par cette usure en milieu de partie).
// v5 : v4 avec plus de marge de temps (30 ms) et contrôle du temps dans la boucle des propagations.
// v4 : fusion de simply_ablaye v3 (C++, rapide) et Sembene v4 (Java) :
// - évaluation de Sembene v4 (contrôle 10, territoire 2 si atteignable avant la fin, marge, captures faciles au tour suivant)
// - coup jugé sur la moyenne de 3 coups adverses prédits (glouton, empiler+propager, notre recherche vue de son côté)
// - recherche : toutes les répartitions des 5 unités sur les k meilleures planètes (k selon le temps) x propagations,
//   puis recherche locale aléatoire avec le temps restant.
#include <bits/stdc++.h>
using namespace std;
using Clock = chrono::steady_clock;
static Clock::time_point T0;
static double ms() { return chrono::duration<double, milli>(Clock::now() - T0).count(); }
static uint64_t rs = 88172645463325252ULL;
static inline uint64_t xr() { rs ^= rs << 7; rs ^= rs >> 9; return rs; }
static inline int rnd(int n) { return (int)(xr() % (uint64_t)n); }
static double envd(const char* k, double d) { const char* v = getenv(k); return v ? atof(v) : d; }

int n, turn = 0;
vector<vector<int>> adj;
double TERR = envd("TERR", 2.0), MARG = envd("MARG", 0.6), REACH = envd("REACH", 1.0), HUB = envd("HUB", 0.1);
int KMAX = (int)envd("KMAX", 9); int ROLL = (int)envd("ROLL", 3); int TOPK = (int)envd("TOPK", 12), HOR = (int)envd("HOR", 8); double RBUD = envd("RBUD", 14), MIX = envd("MIX", 0.0);
struct Cand { double v; int a[6]; };
vector<Cand> pool; bool collect = false; double RW = envd("RW", 1.0);
double BUD = envd("BUD", 30), OBUD = envd("OBUD", 10);

struct S { int u[2][90], tol[2][90];
    int owner(int i) const { return u[0][i] > u[1][i] ? 1 : u[1][i] > u[0][i] ? -1 : 0; }
    bool can(int p, int i) const {
        if (tol[p][i] <= 0) return false; if (u[p][i] > 0) return true;
        int side = p == 0 ? 1 : -1; for (int j : adj[i]) if (owner(j) == side) return true; return false; }
    S mirror() const { S c; memcpy(c.u[0], u[1], sizeof u[0]); memcpy(c.u[1], u[0], sizeof u[0]); memcpy(c.tol[0], tol[1], sizeof tol[0]); memcpy(c.tol[1], tol[0], sizeof tol[0]); return c; }
};
struct A { int a[6]; }; // 5 planètes + propagation (-1)

S step(const S& s, const A& a0, const A& a1) {
    S r = s; const A* acts[2] = {&a0, &a1};
    for (int p = 0; p < 2; p++) {
        bool done[90] = {false};
        for (int k = 0; k < 5; k++) { int i = acts[p]->a[k]; if (i >= 0 && i < n && s.can(p, i)) { r.u[p][i]++; done[i] = true; } }
        for (int i = 0; i < n; i++) if (done[i]) r.tol[p][i]--;
    }
    for (int p = 0; p < 2; p++) { int sp = acts[p]->a[5]; if (sp >= 0 && sp < n && r.u[p][sp] >= 5) { r.u[p][sp] -= 5; for (int j : adj[sp]) r.u[p][j]++; } }
    int own[90]; for (int i = 0; i < n; i++) own[i] = r.owner(i);
    int d0[90], d1[90];
    for (int i = 0; i < n; i++) { int m = 0, t = 0; for (int j : adj[i]) { m += own[j] == 1; t += own[j] == -1; } d0[i] = t > m && r.u[0][i] > 0; d1[i] = m > t && r.u[1][i] > 0; }
    for (int i = 0; i < n; i++) { r.u[0][i] -= d0[i]; r.u[1][i] -= d1[i]; }
    return r;
}
void attr(S& r) {
    int own[90]; for (int i = 0; i < n; i++) own[i] = r.owner(i);
    int d0[90], d1[90];
    for (int i = 0; i < n; i++) { int m = 0, t = 0; for (int j : adj[i]) { m += own[j] == 1; t += own[j] == -1; } d0[i] = t > m && r.u[0][i] > 0; d1[i] = m > t && r.u[1][i] > 0; }
    for (int i = 0; i < n; i++) { r.u[0][i] -= d0[i]; r.u[1][i] -= d1[i]; }
}
double eval(const S& s, bool last);
double evalR(const S& s0, bool last) {
    if (last || ROLL <= 0) return eval(s0, last);
    S s = s0; int R = min(ROLL, n - turn); for (int k = 0; k < R; k++) attr(s);
    double a = eval(s0, last), b = eval(s, false); return (a + RW * b) / (1 + RW);
}
void dist(const int* own, int side, int* d) {
    int q[90], h = 0, t = 0;
    for (int i = 0; i < n; i++) { d[i] = 1 << 20; if (own[i] == side) { d[i] = 0; q[t++] = i; } }
    while (h < t) { int x = q[h++]; for (int y : adj[x]) if (d[y] > d[x] + 1) { d[y] = d[x] + 1; q[t++] = y; } }
}
double eval(const S& s, bool last) {
    double v = 0; int own[90];
    for (int i = 0; i < n; i++) { own[i] = s.owner(i); v += 10 * own[i]; }
    if (last) return v;
    int left = n - turn;
    if (TERR > 0) {
        int d0[90], d1[90]; dist(own, 1, d0); dist(own, -1, d1);
        double w = TERR * min(1.0, left / 10.0);
        for (int i = 0; i < n; i++) if (own[i] == 0) { if (d0[i] < d1[i] && d0[i] <= left) v += w; else if (d1[i] < d0[i] && d1[i] <= left) v -= w; }
    }
    for (int i = 0; i < n; i++) {
        int d = s.u[0][i] - s.u[1][i];
        if (own[i] == 1) v += MARG * min(d, s.tol[1][i] > 0 ? 4 : 1);
        else if (own[i] == -1) v -= MARG * min(-d, s.tol[0][i] > 0 ? 4 : 1);
        else {
            bool r0 = false, r1 = false; for (int j : adj[i]) { r0 |= own[j] == 1; r1 |= own[j] == -1; }
            if (r0 && s.tol[0][i] > 0) v += REACH; if (r1 && s.tol[1][i] > 0) v -= REACH;
        }
        v += HUB * ((s.u[0][i] >= 5) - (s.u[1][i] >= 5)) * (int)adj[i].size();
    }
    return v;
}
int bestSpread(const S& s, int p, const int* add, int minGain) {
    int q = 1 - p, best = -1, bg = minGain;
    auto cmp = [](int a, int b) { return (a > b) - (a < b); };
    for (int i = 0; i < n; i++) {
        int mine = s.u[p][i] + add[i]; if (mine < 5) continue;
        int g = 0; for (int j : adj[i]) { int b = s.u[p][j] + add[j], o = s.u[q][j]; g += cmp(b + 1, o) - cmp(b, o); }
        g -= cmp(mine, s.u[q][i]) - cmp(mine - 5, s.u[q][i]);
        if (g > bg) { bg = g; best = i; }
    }
    return best;
}
A greedy(const S& s, int p) {
    int q = 1 - p, side = p == 0 ? 1 : -1; int add[90] = {0}; int units = 5; bool can[90];
    for (int i = 0; i < n; i++) can[i] = s.can(p, i);
    while (units > 0) {
        int best = -1, bn = 0; double bv = 0;
        for (int i = 0; i < n; i++) {
            if (!can[i] || s.u[p][i] + add[i] > s.u[q][i]) continue;
            int need = s.u[q][i] - s.u[p][i] - add[i] + 1; if (need > units) continue;
            double v = (s.owner(i) == -side ? 2.0 : 1.0) / need + 0.01 * adj[i].size();
            if (v > bv) { bv = v; best = i; bn = need; }
        }
        if (best < 0) break; add[best] += bn; units -= bn;
    }
    while (units > 0) {
        int best = -1; double bv = -1e9;
        for (int i = 0; i < n; i++) { if (!can[i]) continue; int fr = 0; for (int j : adj[i]) fr += s.owner(j) != side;
            double v = fr + (s.u[p][i] + add[i] > s.u[q][i] ? 1 : 0); if (v > bv) { bv = v; best = i; } }
        if (best < 0) break; add[best]++; units--;
    }
    A a; int k = 0, last = 0;
    for (int i = 0; i < n; i++) { if (can[i]) last = i; for (int c = 0; c < add[i] && k < 5; c++) a.a[k++] = i; }
    while (k < 5) a.a[k++] = last;
    a.a[5] = bestSpread(s, p, add, 1);
    return a;
}
A stackSpread(const S& s, int p) {
    int q = 1 - p, best = -1, bg = 0;
    auto cmp = [](int a, int b) { return (a > b) - (a < b); };
    for (int i = 0; i < n; i++) {
        if (!s.can(p, i)) continue;
        int g = 0; for (int j : adj[i]) g += cmp(s.u[p][j] + 1, s.u[q][j]) - cmp(s.u[p][j], s.u[q][j]);
        if (s.u[p][i] + 5 >= 5 && g > bg) { bg = g; best = i; }
    }
    if (best < 0) return greedy(s, p);
    A a; for (int k = 0; k < 6; k++) a.a[k] = best; return a;
}
double value(const S& s, const A& act, const vector<A>& G, bool last) {
    double v = 0; for (auto& g : G) v += evalR(step(s, act, g), last); return v / G.size();
}
A search(const S& s, const vector<A>& G, bool last, double until) {
    vector<int> cands; double sc[90];
    for (int i = 0; i < n; i++) {
        if (!s.can(0, i)) continue;
        int own = s.owner(i), need = s.u[1][i] - s.u[0][i] + 1;
        double v = own == 1 ? 1 + 1.0 / (1 + s.u[0][i] - s.u[1][i]) : 3.0 / max(1, need) * (own == -1 ? 2 : 1);
        for (int j : adj[i]) if (s.owner(j) != 1) v += 0.3;
        sc[i] = v; cands.push_back(i);
    }
    if (cands.empty()) return greedy(s, 0);
    sort(cands.begin(), cands.end(), [&](int x, int y) { return sc[x] > sc[y]; });
    A best = greedy(s, 0); double bv = value(s, best, G, last);
    // énumération des multiensembles sur les k meilleures planètes, k croissant tant qu'il reste du temps
    int k0 = 0;
    for (int k = min(5, (int)cands.size()); k <= min(KMAX, (int)cands.size()); k++) {
        int idx[5] = {0, 0, 0, 0, 0}; bool stop = false;
        while (true) {
            // n'évaluer que les tuples qui utilisent la planète k-1 (les autres sont déjà faits avec k-1)
            bool uses = k == k0 + 1 && k0 > 0 ? false : true;
            if (!uses) for (int t = 0; t < 5; t++) if (idx[t] == k - 1) uses = true;
            if (uses) {
                int add[90] = {0}; for (int t = 0; t < 5; t++) add[cands[idx[t]]]++;
                A act; for (int t = 0; t < 5; t++) act.a[t] = cands[idx[t]];
                act.a[5] = -1; double v = value(s, act, G, last); if (collect) { Cand c; c.v = v; memcpy(c.a, act.a, sizeof c.a); pool.push_back(c); } if (v > bv) { bv = v; best = act; }
                for (int i = 0; i < n; i++) if (s.u[0][i] + add[i] >= 5) { if (ms() > until) break; act.a[5] = i; v = value(s, act, G, last); if (collect) { Cand c; c.v = v; memcpy(c.a, act.a, sizeof c.a); pool.push_back(c); } if (v > bv) { bv = v; best = act; } }
                if (ms() > until) { stop = true; break; }
            }
            int t = 4; while (t >= 0 && idx[t] == k - 1) t--; if (t < 0) break;
            idx[t]++; for (int r = t + 1; r < 5; r++) idx[r] = idx[t];
        }
        k0 = k;
        if (stop) break;
    }
    // recherche locale avec le temps restant
    A cur = best; double cv = bv; int it = 0;
    while (ms() < until && it < 200000) {
        it++; A m = cur; int r = rnd(10);
        if (r < 6) m.a[rnd(5)] = cands[rnd(cands.size())];
        else if (r < 8) { int p = cands[rnd(cands.size())]; int c = 1 + rnd(5); for (int t = 0; t < c; t++) m.a[rnd(5)] = p; }
        else { m.a[5] = rnd(3) == 0 ? -1 : rnd(n); }
        double v = value(s, m, G, last);
        if (v >= cv) { cv = v; cur = m; if (collect && v > bv - 5) { Cand c; c.v = v; memcpy(c.a, m.a, sizeof c.a); pool.push_back(c); } if (v > bv) { bv = v; best = m; } }
    }
    return best;
}
A decide(const S& s) {
    bool last = turn >= n;
    S m = s.mirror();
    double ob = turn == 1 ? 150 : OBUD, mb = turn == 1 ? 400 : BUD;
    vector<A> G = {greedy(s, 1), stackSpread(s, 1)};
    // le coup adverse : sa recherche (vue de son côté) contre nos coups simples
    vector<A> Gm = {greedy(m, 1), stackSpread(m, 1)};
    G.push_back(search(m, Gm, last, ob));
    if (last || TOPK <= 1) return search(s, G, last, mb);
    collect = true; pool.clear();
    double sb = mb - (turn == 1 ? 150 : RBUD);
    A b1 = search(s, G, last, sb);
    collect = false;
    // K meilleurs coups distincts (même multiensemble + même propagation = même coup)
    for (auto& c : pool) sort(c.a, c.a + 5);
    sort(pool.begin(), pool.end(), [](const Cand& x, const Cand& y) { return x.v > y.v; });
    vector<Cand> top;
    for (auto& c : pool) { bool dup = false; for (auto& t : top) if (!memcmp(t.a, c.a, sizeof c.a)) { dup = true; break; } if (!dup) top.push_back(c); if ((int)top.size() >= TOPK) break; }
    if (top.empty()) return b1;
    int H = min(HOR, n - turn);
    double bestV = -1e18; A best = b1;
    for (auto& c : top) {
        if (ms() > mb) break;
        A act; memcpy(act.a, c.a, sizeof act.a);
        double tot = 0;
        for (auto& g : G) {
            S r = step(s, act, g);
            int t0 = turn;
            for (int h = 0; h < H; h++) { turn++; A m0 = greedy(r, 0), m1 = greedy(r, 1); r = step(r, m0, m1); }
            tot += eval(r, turn >= n);
            turn = t0;
        }
        double v = tot / G.size() + MIX * c.v;
        if (v > bestV) { bestV = v; best = act; }
    }
    return best;
}
int main() {
    cin >> n; int e; cin >> e; adj.assign(n, {});
    cerr << "G " << n << " " << e; for (int i = 0; i < e; i++) { int a, b; cin >> a >> b; adj[a].push_back(b); adj[b].push_back(a); cerr << " " << a << " " << b; } cerr << endl;
    while (true) {
        S s; int c;
        for (int i = 0; i < n; i++) if (!(cin >> s.u[0][i] >> s.tol[0][i] >> s.u[1][i] >> s.tol[1][i] >> c)) return 0;
        T0 = Clock::now(); turn++;
        { cerr << "S"; for (int i = 0; i < n; i++) cerr << " " << s.u[0][i] << " " << s.tol[0][i] << " " << s.u[1][i] << " " << s.tol[1][i] << " 0"; cerr << endl; }
        A a;
        try { a = decide(s); } catch (...) { a = greedy(s, 0); }
        string out; for (int k = 0; k < 5; k++) out += to_string(max(0, a.a[k])) + "\n";
        out += a.a[5] < 0 ? "NONE" : to_string(a.a[5]);
        cout << out << endl;
        cerr << "t=" << turn << " ms=" << (int)ms() << endl;
    }
}
