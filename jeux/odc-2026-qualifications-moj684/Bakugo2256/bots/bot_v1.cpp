// Bakugo2256 v1 (soumission 41887337, 2026-12-03 08:28 UTC)
// Simulateur exact d'un tour + recherche : remplissage glouton des 5 unités, score de chaque propagation possible,
// raffinement des 3 meilleures puis hill climbing, contre le coup adverse prédit (même recherche côté adverse,
// pondéré 0,6) et le coup nul (0,4). Évaluation : planètes contrôlées, marge d'unités, portée, unités,
// territoire BFS (planètes neutres plus proches de nous). 30 ms par tour, horloge lancée après la lecture.
#include <bits/stdc++.h>
using namespace std;
typedef chrono::steady_clock CK;

const int MX = 96;
int N, E;
vector<int> adj[MX];

struct St {
    int u[2][MX];
    int tol[2][MX];
    int turn;
};
struct Mv {
    int t[5];
    int sp;
};

struct Params {
    double wm = 0.15;    // margin bonus per extra unit
    int cap = 4;         // margin cap
    double wr = 0.08;    // reach weight
    double wu = 0.04;    // unit weight
    double hedge = 0.6;  // weight vs predicted opp move (rest vs null move)
    double wmEnd = 0.05; // margin weight in late game
    int lateTurns = 3;   // turns remaining considered "late"
    double wv = 0.5;     // voronoi weight for neutral planets
    double wvo = 0.0;    // voronoi weight for planets owned (threat/support)
};

void bfsDist(const int* ctrl, int q, int* d) {
    static int qu[MX];
    int h = 0, t = 0;
    for (int p = 0; p < N; p++) { d[p] = 999; if (ctrl[p] == q) { d[p] = 0; qu[t++] = p; } }
    while (h < t) {
        int p = qu[h++];
        for (int w : adj[p]) if (d[w] > d[p] + 1) { d[w] = d[p] + 1; qu[t++] = w; }
    }
}

static inline int ctrlOf(const St& s, int p) {
    return s.u[0][p] > s.u[1][p] ? 0 : (s.u[1][p] > s.u[0][p] ? 1 : -1);
}

void computeCan(const St& s, int pl, bool* can) {
    int c[MX];
    for (int p = 0; p < N; p++) c[p] = ctrlOf(s, p);
    for (int p = 0; p < N; p++) {
        bool ok = false;
        if (s.tol[pl][p] > 0) {
            if (s.u[pl][p] > 0) ok = true;
            else for (int q : adj[p]) if (c[q] == pl) { ok = true; break; }
        }
        can[p] = ok;
    }
}

// apply a turn; can[pl] precomputed from s
void step(St& s, const Mv* m, bool can[2][MX]) {
    for (int pl = 0; pl < 2; pl++) {
        bool touched[MX] = {};
        for (int k = 0; k < 5; k++) {
            int t = m[pl].t[k];
            if (t >= 0 && t < N && can[pl][t]) { s.u[pl][t]++; touched[t] = 1; }
        }
        for (int p = 0; p < N; p++) if (touched[p]) s.tol[pl][p]--;
    }
    for (int pl = 0; pl < 2; pl++) {
        int sp = m[pl].sp;
        if (sp >= 0 && s.u[pl][sp] >= 5) {
            s.u[pl][sp] -= 5;
            for (int q : adj[sp]) s.u[pl][q]++;
        }
    }
    int c[MX];
    for (int p = 0; p < N; p++) c[p] = ctrlOf(s, p);
    for (int p = 0; p < N; p++) {
        int c0 = 0, c1 = 0;
        for (int q : adj[p]) { if (c[q] == 0) c0++; else if (c[q] == 1) c1++; }
        if (s.u[0][p] > 0 && c1 > c0) s.u[0][p]--;
        if (s.u[1][p] > 0 && c0 > c1) s.u[1][p]--;
    }
    s.turn++;
}

int countCtrl(const St& s, int pl) {
    int r = 0;
    for (int p = 0; p < N; p++) if (ctrlOf(s, p) == pl) r++;
    return r;
}

double evalSt(const St& s, int pl, const Params& P) {
    int o = 1 - pl;
    int left = N - s.turn;
    double v = 0;
    int mc = 0, oc = 0;
    long tu = 0;
    for (int p = 0; p < N; p++) {
        int d = s.u[pl][p] - s.u[o][p];
        if (d > 0) mc++; else if (d < 0) oc++;
        tu += s.u[pl][p] - s.u[o][p];
    }
    if (left <= 0) return (mc - oc) * 1000.0 + tu * 0.001;
    if (mc == 0 && countCtrl(s, pl) == 0) {
        long t = 0; for (int p = 0; p < N; p++) t += s.u[pl][p];
        if (t == 0) return -1e6;
    }
    double wm = left <= P.lateTurns ? P.wmEnd : P.wm;
    v += mc - oc;
    for (int p = 0; p < N; p++) {
        int d = s.u[pl][p] - s.u[o][p];
        if (d > 0) v += wm * min(d - 1, P.cap);
        else if (d < 0) v -= wm * min(-d - 1, P.cap);
    }
    // reach
    int c[MX];
    for (int p = 0; p < N; p++) c[p] = ctrlOf(s, p);
    int r[2] = {0, 0};
    for (int p = 0; p < N; p++) {
        for (int q = 0; q < 2; q++) {
            if (s.tol[q][p] <= 0) continue;
            bool ok = s.u[q][p] > 0;
            if (!ok) for (int w : adj[p]) if (c[w] == q) { ok = true; break; }
            if (ok) r[q]++;
        }
    }
    double lf = min(1.0, left / 10.0);
    v += P.wr * lf * (r[pl] - r[o]);
    if (P.wv > 0 || P.wvo > 0) {
        int dm[MX], dop[MX];
        bfsDist(c, pl, dm);
        bfsDist(c, o, dop);
        for (int p = 0; p < N; p++) {
            if (c[p] == -1) {
                if (dm[p] < dop[p] && dm[p] <= left) v += P.wv;
                else if (dop[p] < dm[p] && dop[p] <= left) v -= P.wv;
            }
        }
    }
    v += P.wu * tu;
    return v;
}

struct Searcher {
    const St* s0;
    int pl;
    const Params* P;
    bool can[2][MX];
    vector<int> cands;
    Mv opp[2];
    double oppW[2];
    int nOpp;
    long long sims = 0;

    double score(const Mv& m) {
        double tot = 0;
        for (int i = 0; i < nOpp; i++) {
            St s = *s0;
            Mv mm[2];
            mm[pl] = m;
            mm[1 - pl] = opp[i];
            step(s, mm, can);
            sims++;
            tot += oppW[i] * evalSt(s, pl, *P);
        }
        return tot;
    }
};

Mv nullMove(int N_) {
    Mv m; for (int k = 0; k < 5; k++) m.t[k] = -1; m.sp = -1; return m;
}

bool spreadValid(const St& s, int pl, const Mv& m, bool* can) {
    if (m.sp < 0) return true;
    int u = s.u[pl][m.sp];
    for (int k = 0; k < 5; k++) if (m.t[k] == m.sp && can[m.sp]) u++;
    return u >= 5;
}

// decide move for player pl
Mv decide(const St& s, int pl, const Params& P, double timeMs, long long simBudget, bool predictOpp, CK::time_point start) {
    Searcher S;
    S.s0 = &s; S.pl = pl; S.P = &P;
    computeCan(s, 0, S.can[0]);
    computeCan(s, 1, S.can[1]);
    auto elapsed = [&]() { return chrono::duration<double, milli>(CK::now() - start).count(); };

    auto buildCands = [&](int who, vector<int>& cd) {
        cd.clear();
        for (int p = 0; p < N; p++) if (S.can[who][p]) cd.push_back(p);
    };

    // greedy for player `who` against opp moves currently in S
    // greedy for player `who` against opp moves currently in S; tl = time limit (ms since start)
    auto greedy = [&](int who, long long budget, bool hill, double tl) -> Mv {
        Searcher G = S;
        G.pl = who;
        G.sims = 0;
        buildCands(who, G.cands);
        auto out = [&]() { return G.sims > budget || ((G.sims & 7) == 0 && elapsed() > tl); };
        Mv best = nullMove(N);
        if (G.cands.empty()) {
            double bs = G.score(best);
            for (int p = 0; p < N; p++) if (s.u[who][p] >= 5) {
                Mv m = nullMove(N); m.sp = p;
                double sc = G.score(m);
                if (sc > bs) { bs = sc; best = m; }
            }
            return best;
        }
        // fill slots [from,5) greedily, one unit at a time
        bool stop = false;
        auto fill = [&](Mv& m, int from) {
            for (int k = from; k < 5; k++) {
                double bs = -1e18; int bt = G.cands[0];
                for (int t : G.cands) {
                    m.t[k] = t;
                    for (int j = k + 1; j < 5; j++) m.t[j] = -1;
                    double sc = G.score(m);
                    if (sc > bs) { bs = sc; bt = t; }
                    if (out()) { stop = true; break; }
                }
                m.t[k] = bt;
                if (stop) { for (int j = k + 1; j < 5; j++) m.t[j] = bt; break; }
            }
        };
        Mv base = nullMove(N);
        fill(base, 0);
        double bestSc = G.score(base);
        best = base;
        // spread candidates, cheap scoring: forced units first then the base picks
        vector<pair<double, Mv>> sc;
        for (int p = 0; p < N && !stop; p++) {
            int need = max(0, 5 - s.u[who][p]);
            if (need > 0 && !G.can[who][p]) continue;
            if (need == 5 && adj[p].size() < 3) continue;
            Mv m = nullMove(N);
            m.sp = p;
            for (int k = 0; k < need; k++) m.t[k] = p;
            for (int k = need; k < 5; k++) m.t[k] = base.t[k - need];
            double v = G.score(m);
            sc.push_back({v, m});
            if (out()) stop = true;
        }
        sort(sc.begin(), sc.end(), [](const pair<double, Mv>& a, const pair<double, Mv>& b) { return a.first > b.first; });
        for (auto& x : sc) if (x.first > bestSc) { bestSc = x.first; best = x.second; break; }
        if (hill) {
            for (int i = 0; i < (int)sc.size() && i < 3 && !stop; i++) {
                Mv m = sc[i].second;
                int need = max(0, 5 - s.u[who][m.sp]);
                fill(m, need);
                if (stop) break;
                double v = G.score(m);
                if (v > bestSc) { bestSc = v; best = m; }
            }
            bool imp = true;
            while (imp && !stop) {
                imp = false;
                for (int k = 0; k < 5 && !imp && !stop; k++) {
                    int old = best.t[k];
                    for (int t : G.cands) {
                        if (t == old) continue;
                        best.t[k] = t;
                        if (!spreadValid(s, who, best, G.can[who])) continue;
                        double v = G.score(best);
                        if (v > bestSc + 1e-9) { bestSc = v; old = t; imp = true; }
                        if (out()) { stop = true; break; }
                    }
                    best.t[k] = old;
                }
                if (!imp && !stop) {
                    int old = best.sp;
                    for (int p = -1; p < N; p++) {
                        if (p == old) continue;
                        best.sp = p;
                        if (!spreadValid(s, who, best, G.can[who])) continue;
                        double v = G.score(best);
                        if (v > bestSc + 1e-9) { bestSc = v; old = p; imp = true; }
                        if (out()) { stop = true; break; }
                    }
                    best.sp = old;
                }
            }
        }
        if (!spreadValid(s, who, best, G.can[who])) best.sp = -1;
        for (int k = 0; k < 5; k++) if (best.t[k] < 0) best.t[k] = G.cands[0];
        return best;
    };

    Mv nm = nullMove(N);
    if (predictOpp) {
        S.opp[0] = nm; S.oppW[0] = 1; S.nOpp = 1;
        Mv om = greedy(1 - pl, simBudget / 3, false, timeMs * 0.3);
        S.opp[0] = om; S.oppW[0] = P.hedge;
        S.opp[1] = nm; S.oppW[1] = 1 - P.hedge;
        S.nOpp = 2;
    } else {
        S.opp[0] = nm; S.oppW[0] = 1; S.nOpp = 1;
    }
    return greedy(pl, simBudget, true, timeMs);
}

#ifndef ARENA
int main() {
    ios::sync_with_stdio(false);
    cin >> N >> E;
    vector<pair<int,int>> edges;
    for (int i = 0; i < E; i++) {
        int a, b; cin >> a >> b;
        adj[a].push_back(b); adj[b].push_back(a);
        edges.push_back({a, b});
    }
    Params P;
    St s;
    s.turn = 0;
    bool first = true;
    while (true) {
        CK::time_point start;
        int canIn[MX];
        for (int p = 0; p < N; p++) {
            if (!(cin >> s.u[0][p])) return 0;
            if (p == 0) start = CK::now();
            cin >> s.tol[0][p] >> s.u[1][p] >> s.tol[1][p] >> canIn[p];
        }
        if (first) {
            int a = -1, b = -1;
            for (int p = 0; p < N; p++) { if (s.u[0][p]) a = p; if (s.u[1][p]) b = p; }
            cerr << "MAP " << N << " " << E;
            for (auto& e : edges) cerr << " " << e.first << " " << e.second;
            cerr << " " << a << " " << b << endl;
        }
        Mv m = decide(s, 0, P, first ? 300 : 30, (1LL << 40), true, start);
        // safety: ensure valid outputs
        vector<int> valid;
        for (int p = 0; p < N; p++) if (canIn[p]) valid.push_back(p);
        for (int k = 0; k < 5; k++) {
            int t = m.t[k];
            if (t < 0 || t >= N) t = valid.empty() ? 0 : valid[0];
            cout << t << "\n";
        }
        if (m.sp >= 0) cout << m.sp << "\n"; else cout << "NONE\n";
        cout.flush();
        cerr << "t" << s.turn << " " << chrono::duration<double, milli>(CK::now() - start).count() << "ms" << endl;
        first = false;
        s.turn++;
    }
}
#else
// Local arena: arena <mapsfile> <variantA> <variantB> [budget]
Params variant(int v) {
    Params P;
    switch (v) {
        case 0: break;
        case 1: P.hedge = 1.0; break;
        case 2: P.wr = 0.0; break;
        case 3: P.wu = 0.1; break;
        case 4: P.wm = 0.3; break;
        case 5: P.wm = 0.05; break;
        case 6: P.wr = 0.2; break;
        case 7: P.hedge = 0.3; break;
        case 8: P.wu = 0.0; break;
        case 9: P.wv = 0; break;
        case 10: P.wv = 0.3; break;
        case 11: P.wv = 0.8; break;
        case 12: P.wv = 1.2; break;
    }
    return P;
}
int main(int argc, char** argv) {
    ifstream f(argv[1]);
    int va = atoi(argv[2]), vb = atoi(argv[3]);
    long long budget = argc > 4 ? atoll(argv[4]) : 20000;
    Params PA = variant(va), PB = variant(vb);
    int n, e;
    int wa = 0, wb = 0, dr = 0; long diff = 0;
    while (f >> n >> e) {
        N = n; E = e;
        for (int i = 0; i < MX; i++) adj[i].clear();
        for (int i = 0; i < e; i++) { int a, b; f >> a >> b; adj[a].push_back(b); adj[b].push_back(a); }
        int sa, sb; f >> sa >> sb;
        for (int sw = 0; sw < 2; sw++) {
            St s; memset(&s, 0, sizeof s);
            for (int p = 0; p < N; p++) s.tol[0][p] = s.tol[1][p] = 5;
            s.u[0][sa] = 5; s.tol[0][sa] = 4; s.u[1][sb] = 5; s.tol[1][sb] = 4;
            const Params* pp[2] = {sw ? &PB : &PA, sw ? &PA : &PB};
            int winner = -1;
            while (s.turn < N) {
                Mv m[2];
                for (int pl = 0; pl < 2; pl++) m[pl] = decide(s, pl, *pp[pl], 1e9, budget, true, CK::now());
                bool can[2][MX]; computeCan(s, 0, can[0]); computeCan(s, 1, can[1]);
                step(s, m, can);
                int c0 = countCtrl(s, 0), c1 = countCtrl(s, 1);
                long t0 = 0, t1 = 0; for (int p = 0; p < N; p++) { t0 += s.u[0][p]; t1 += s.u[1][p]; }
                if (t0 == 0 && t1 > 0) { winner = 1; break; }
                if (t1 == 0 && t0 > 0) { winner = 0; break; }
                if (c0 == N) { winner = 0; break; }
                if (c1 == N) { winner = 1; break; }
            }
            int c0 = countCtrl(s, 0), c1 = countCtrl(s, 1);
            if (winner < 0) winner = c0 > c1 ? 0 : (c1 > c0 ? 1 : -1);
            int aSide = sw ? 1 : 0;
            if (winner == aSide) wa++; else if (winner == 1 - aSide) wb++; else dr++;
            diff += (aSide == 0 ? c0 - c1 : c1 - c0);
            fprintf(stderr, "map N=%d sw=%d : %d-%d\n", N, sw, aSide == 0 ? c0 : c1, aSide == 0 ? c1 : c0);
        }
    }
    printf("A(v%d) wins %d  B(v%d) wins %d  draws %d  diff %ld\n", va, wa, vb, wb, dr, diff);
}
#endif
