// Sembene v8 = Bakugo2256 v3 (copié de Bakugo2256/bots/bot_v3.cpp, merci) + le « mur » (idée du joueur Sembene) :
//  - zones fixées au tour 1 par distance aux départs ; le mur d'un joueur = ses planètes de zone qui touchent le
//    milieu ou la zone adverse (3,5 planètes en moyenne sur 75 cartes, 95 % résistent à l'érosion).
//  - marge comptée jusqu'à capWall (au lieu de cap) sur les planètes du mur : une pile adverse de 5 ne passe plus.
//  - territoire scellé : planète neutre que l'adversaire ne peut pas atteindre sans passer par une planète « solide »
//    à nous (marge >= solidM, ou sa tolérance y est à 0) : comptée presque à nous (wSeal).
//  - tolérance sur le mur : garder la nôtre (wTolW), user la sienne (wTolO).
//  - maison : pénalité wHome par planète de notre zone qu'il contrôle.
// Pourquoi : sur 77 parties de classement de Sembene v7, qui casse le mur de l'autre gagne (voir Sembene/README.md).
//
// Bakugo2256 v3 (paramètres VAR=52) : v2 +
//  - recherche en 2 étapes : candidats générés et classés « bon marché » (contre le coup adverse prédit seul,
//    sans anticipation), puis seuls les 10 meilleurs notés avec toutes les hypothèses + anticipation.
//    Pourquoi : sur CG on ne fait que ~600 simulations par tour (contre 20 000 en local) ; v2 ne finissait même pas
//    le remplissage glouton (7 hypothèses x 2 tours par simulation) -> ne propageait jamais sur les cartes denses.
//  - anticipation : 1 tour nul simulé après le coup (l'attrition qui suit est comptée)
//  - poids : unités 0,35, marge 0,4 (économie d'unités, cf. Sembene)
//  - compiler avec -DSIMCAP=600 pour reproduire le budget CG en local (outils/ref.py)
#include <bits/stdc++.h>
using namespace std;
typedef chrono::steady_clock CK;

const int MX = 96;
int N, E;
bool gDebug = false;
long long gSims = 0;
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
Mv gProbe = {{14, 14, 14, 14, 14}, -1};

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
    double wvFade = 0;
    int oppHill = 0;     // hill-climb the opponent prediction
    double wStack = 0;
    double robust = 0;   // weight of the worst case over all opponent hypotheses
    int hypAll = 0;      // opponent hypotheses from its strongest simple moves (incl. spreads)
    int bfsBlock = 0;    // territory BFS can't pass through opponent planets
    int twoStage = 0;    // cheap candidate generation, full robust scoring of the top ones
    int topK = 10;
    int roll = 0;        // lookahead turns use the rollout policy instead of null moves
    int extra = 0;       // null turns simulated after the move (projects attrition)
    int spreadExtra = 0; // spread candidates also with need+1 and 5 units on the source
    int stackSeeds = 0;  // try "all 5 on one planet" as search seeds
    double capWall = 0;  // v8: margin cap on wall planets (0 = same as cap)
    double wSeal = 0;    // v8: per neutral planet the opponent cannot reach through our solid planets
    int solidM = 6;      // v8: margin that makes one of our planets a solid wall
    double wTolW = 0;    // v8: per point of our tolerance left on our wall planets
    double wTolO = 0;    // v8: per point of the opponent's tolerance left on our wall planets (we want it low)
    double wHome = 0;    // v8: extra cost per planet of our zone the opponent controls
    int tolScope = 0;    // v8: tolerance terms on 0 = the fixed wall, 1 = our planets touching theirs, 2 = every planet
    int nContest = 0;    // add "opponent stacks 5 here" hypotheses for up to n contested planets   // weight of hypothesis: opponent stacks 5 on its best single planet   // if >0: territory weight * min(1, left / (wvFade*N))
};

int gBfsBlock = 0;
// v8: zones from the starting planets (fixed for the game)
int gD[2][MX];
bool gHome[2][MX], gWall[2][MX];
void initZones(int s0, int s1) {
    int st[2] = {s0, s1};
    for (int q = 0; q < 2; q++) {
        for (int p = 0; p < N; p++) gD[q][p] = 999;
        int qu[MX], h = 0, t = 0; gD[q][st[q]] = 0; qu[t++] = st[q];
        while (h < t) { int x = qu[h++]; for (int w : adj[x]) if (gD[q][w] > gD[q][x] + 1) { gD[q][w] = gD[q][x] + 1; qu[t++] = w; } }
    }
    for (int q = 0; q < 2; q++) for (int p = 0; p < N; p++) gHome[q][p] = gD[q][p] < gD[1 - q][p];
    for (int q = 0; q < 2; q++) for (int p = 0; p < N; p++) {
        gWall[q][p] = false;
        if (gHome[q][p]) for (int w : adj[p]) if (!gHome[q][w]) { gWall[q][p] = true; break; }
    }
}
void bfsDist(const int* ctrl, int q, int* d) {
    static int qu[MX];
    int h = 0, t = 0;
    for (int p = 0; p < N; p++) { d[p] = 999; if (ctrl[p] == q) { d[p] = 0; qu[t++] = p; } }
    while (h < t) {
        int p = qu[h++];
        for (int w : adj[p]) {
            if (gBfsBlock && ctrl[w] == 1 - q) continue;  // can't walk through the other side's planets
            if (d[w] > d[p] + 1) { d[w] = d[p] + 1; qu[t++] = w; }
        }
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


// cheap rollout policy: better of "5 on best hub + spread from it" and "1 unit on 5 best gains"
Mv rollPolicy(const St& s, int q, bool* can) {
    int o = 1 - q;
    Mv m; m.sp = -1;
    // single-unit gain per planet
    double g1[MX];
    for (int p = 0; p < N; p++) {
        g1[p] = -1;
        if (!can[p]) continue;
        int a = s.u[q][p], b = s.u[o][p];
        if (a + 1 > b && a <= b) g1[p] = (b == a ? 1.0 : 2.0) ; // tie->win counts 1, loss->win 2 (flip)
        else if (a + 1 == b) g1[p] = 0.5;                         // loss -> tie
        else g1[p] = 0.05;
    }
    // thin option: 5 best g1
    int idx[MX], k = 0;
    for (int p = 0; p < N; p++) if (can[p]) idx[k++] = p;
    if (k == 0) { for (int i = 0; i < 5; i++) m.t[i] = -1; return m; }
    sort(idx, idx + k, [&](int x, int y) { return g1[x] > g1[y]; });
    double thin = 0;
    for (int i = 0; i < 5; i++) { m.t[i] = idx[min(i, k - 1)]; if (i < k) thin += g1[idx[i]]; }
    // hub option
    double bestH = -1; int bh = -1;
    for (int i = 0; i < k; i++) {
        int p = idx[i];
        if (s.u[q][p] + 5 < 5) continue;
        double v = 0;
        for (int w : adj[p]) {
            int a = s.u[q][w], b = s.u[o][w];
            if (a + 1 > b && a <= b) v += (b == a ? 1.0 : 2.0);
            else if (a + 1 == b) v += 0.5;
            else v += 0.15;
        }
        int a = s.u[q][p] + 5 - 5, b = s.u[o][p];
        bool had = s.u[q][p] > b;
        if (had && a <= b) v -= 1.5;
        if (v > bestH) { bestH = v; bh = p; }
    }
    if (bh >= 0 && bestH > thin) { for (int i = 0; i < 5; i++) m.t[i] = bh; m.sp = bh; }
    return m;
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
        int cp = (P.capWall > 0 && (gWall[pl][p] || gWall[o][p])) ? (int)P.capWall : P.cap;
        if (d > 0) v += wm * min(d - 1, cp);
        else if (d < 0) v -= wm * min(-d - 1, cp);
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
        gBfsBlock = P.bfsBlock;
        bfsDist(c, pl, dm);
        bfsDist(c, o, dop);
        for (int p = 0; p < N; p++) {
            if (c[p] == -1) {
                double wvv = P.wvFade > 0 ? P.wv * min(1.0, left / (P.wvFade * N)) : P.wv;
                if (dm[p] < dop[p] && dm[p] <= left) v += wvv;
                else if (dop[p] < dm[p] && dop[p] <= left) v -= wvv;
            }
        }
    }
    v += P.wu * tu;
    if (P.wSeal > 0) {
        // who can reach each planet without crossing a solid planet of the other side
        for (int side = 0; side < 2; side++) {
            int other = 1 - side;            // `other` walks, `side` walls
            static int dd[MX], qu[MX];
            int h = 0, t = 0;
            for (int p = 0; p < N; p++) { dd[p] = 0; if (c[p] == other || s.u[other][p] > 0) { dd[p] = 1; qu[t++] = p; } }
            while (h < t) {
                int x = qu[h++];
                for (int w : adj[x]) {
                    if (dd[w]) continue;
                    bool solid = c[w] == side && (s.tol[other][w] == 0 || s.u[side][w] - s.u[other][w] >= P.solidM);
                    if (solid) continue;
                    dd[w] = 1; qu[t++] = w;
                }
            }
            int sealed = 0;
            for (int p = 0; p < N; p++) if (!dd[p] && c[p] == -1) sealed++;
            double lfs = min(1.0, left / 5.0);
            v += (side == pl ? 1 : -1) * P.wSeal * lfs * sealed;
        }
    }
    if (P.wTolW > 0 || P.wTolO > 0 || P.wHome > 0) {
        for (int p = 0; p < N; p++) {
            bool wp = gWall[pl][p], wo = gWall[o][p];
            if (P.tolScope >= 1) {
                bool tp = false, to = false;
                for (int w : adj[p]) { if (c[w] == o) tp = true; if (c[w] == pl) to = true; }
                wp = P.tolScope == 2 ? c[p] == pl : (c[p] == pl && tp);
                wo = P.tolScope == 2 ? c[p] == o : (c[p] == o && to);
            }
            if (wp) v += P.wTolW * s.tol[pl][p] - P.wTolO * s.tol[o][p];
            if (wo) v -= P.wTolW * s.tol[o][p] - P.wTolO * s.tol[pl][p];
            if (gHome[pl][p] && c[p] == o) v -= P.wHome;
            if (gHome[o][p] && c[p] == pl) v += P.wHome;
        }
    }
    return v;
}

struct Searcher {
    const St* s0;
    int pl;
    const Params* P;
    bool can[2][MX];
    vector<int> cands;
    Mv opp[10];
    double oppW[10];
    double robust = 0;
    int nOpp;
    long long sims = 0;
    bool cheap = false;   // score vs the first hypothesis only, no lookahead

    double score(const Mv& m) {
        double tot = 0, mn = 1e18;
        if (cheap) {
            St s = *s0;
            Mv mm[2]; mm[pl] = m; mm[1 - pl] = opp[0];
            step(s, mm, can);
            sims++; gSims++;
            return evalSt(s, pl, *P);
        }
        for (int i = 0; i < nOpp; i++) {
            St s = *s0;
            Mv mm[2];
            mm[pl] = m;
            mm[1 - pl] = opp[i];
            step(s, mm, can);
            for (int x = 0; x < P->extra && s.turn < N; x++) {
                Mv nn[2]; nn[0] = nn[1] = Mv{{-1, -1, -1, -1, -1}, -1};
                if (P->roll) {
                    bool c2[2][MX]; computeCan(s, 0, c2[0]); computeCan(s, 1, c2[1]);
                    nn[0] = rollPolicy(s, 0, c2[0]); nn[1] = rollPolicy(s, 1, c2[1]);
                    step(s, nn, c2);
                } else step(s, nn, can);
            }
            sims++; gSims++;
            double e = evalSt(s, pl, *P);
            tot += oppW[i] * e;
            if (e < mn) mn = e;
        }
        if (robust > 0 && nOpp > 1) return (1 - robust) * tot + robust * mn;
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
        double lim = (P.twoStage && hill) ? tl * 0.6 : tl;
        long long blim = (P.twoStage && hill) ? budget * 6 / 10 : budget;
        auto out = [&]() { return G.sims > blim || ((G.sims & 7) == 0 && elapsed() > lim); };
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
        bool two = P.twoStage && hill;
        if (two) G.cheap = true;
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
            int opts[3] = {need, need + 1, 5}, no = P.spreadExtra ? 3 : 1;
            for (int oi = 0; oi < no && !stop; oi++) {
                int put = opts[oi];
                if (put > 5 || (oi > 0 && (put == opts[oi - 1] || !G.can[who][p]))) continue;
                if (oi == 2 && opts[1] == 5) continue;
                Mv m = nullMove(N);
                m.sp = p;
                for (int k = 0; k < put; k++) m.t[k] = p;
                for (int k = put; k < 5; k++) m.t[k] = base.t[k - put];
                double v = G.score(m);
                sc.push_back({v, m});
                if (out()) stop = true;
            }
        }
        // stack seeds: all 5 units on one planet (hill climbing can't reach these one unit at a time)
        if (P.stackSeeds) {
            for (int p : G.cands) {
                if (stop) break;
                Mv m = nullMove(N);
                for (int k = 0; k < 5; k++) m.t[k] = p;
                double v = G.score(m);
                sc.push_back({v, m});
                if (out()) stop = true;
            }
        }
        sort(sc.begin(), sc.end(), [](const pair<double, Mv>& a, const pair<double, Mv>& b) { return a.first > b.first; });
        for (auto& x : sc) if (x.first > bestSc) { bestSc = x.first; best = x.second; break; }
        if (hill) {
            vector<Mv> pool;
            pool.push_back(base);
            for (int i = 0; i < (int)sc.size() && i < 3 && !stop; i++) {
                Mv m = sc[i].second;
                int need = 0;
                if (m.sp < 0) need = 5;
                else while (need < 5 && m.t[need] == m.sp) need++;
                fill(m, need);
                if (stop) break;
                pool.push_back(m);
                double v = G.score(m);
                if (v > bestSc) { bestSc = v; best = m; }
            }
            if (two) {
                // stage 2: full robust scoring of the best cheap candidates
                stop = false; lim = tl; blim = budget;
                for (int i = 0; i < (int)sc.size() && i < P.topK; i++) pool.push_back(sc[i].second);
                G.cheap = false;
                bestSc = -1e18;
                for (auto& m : pool) {
                    if (!spreadValid(s, who, m, G.can[who])) continue;
                    double v = G.score(m);
                    if (v > bestSc) { bestSc = v; best = m; }
                    if (elapsed() > tl || G.sims > budget) { stop = true; break; }
                }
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
        if (gDebug && who == pl && hill) {
            fprintf(stderr, "best score %.3f\n", bestSc);
            Mv pr = gProbe;
            fprintf(stderr, "probe score %.3f\n", G.score(pr));
            for (int i = 0; i < G.nOpp; i++) {
                for (int j = 0; j < 2; j++) {
                    St t = s; Mv mm[2]; mm[who] = j ? pr : best; mm[1 - who] = G.opp[i];
                    step(t, mm, G.can);
                    for (int x = 0; x < P.extra && t.turn < N; x++) { Mv nn[2]; nn[0] = nn[1] = Mv{{-1, -1, -1, -1, -1}, -1}; step(t, nn, G.can); }
                    fprintf(stderr, "  hyp%d %s eval %.2f\n", i, j ? "probe" : "best ", evalSt(t, who, P));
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
        Mv om = greedy(1 - pl, simBudget / 3, P.oppHill != 0, timeMs * 0.3);
        S.opp[0] = om; S.oppW[0] = P.hedge;
        S.opp[1] = nm; S.oppW[1] = 1 - P.hedge - P.wStack;
        S.nOpp = 2;
        if (P.wStack > 0) {
            // opponent's best "all 5 on one planet (+ optional spread from it)" vs our null move
            Searcher G = S; G.pl = 1 - pl; G.opp[0] = nm; G.oppW[0] = 1; G.nOpp = 1;
            double bs = -1e18; Mv bm = nm;
            for (int p = 0; p < N; p++) if (S.can[1 - pl][p]) {
                for (int sp = 0; sp < 2; sp++) {
                    Mv m = nm; for (int k = 0; k < 5; k++) m.t[k] = p;
                    if (sp) { if (adj[p].size() < 3) continue; m.sp = p; }
                    double v = G.score(m);
                    if (v > bs) { bs = v; bm = m; }
                }
            }
            S.opp[2] = bm; S.oppW[2] = P.wStack; S.nOpp = 3;
        }
        if (P.nContest > 0) {
            int o = 1 - pl;
            Searcher G = S; G.pl = o; G.opp[0] = nm; G.oppW[0] = 1; G.nOpp = 1; G.robust = 0;
            if (P.hypAll) {
                // opponent's strongest simple moves: 5 on p, 5 on p + spread p, spread from any planet with >= 5
                vector<pair<double, Mv>> hs;
                int bestP = -1; double bestV = -1e18;
                for (int p = 0; p < N; p++) if (S.can[o][p]) {
                    Mv m = nm; for (int k = 0; k < 5; k++) m.t[k] = p;
                    double v = G.score(m);
                    hs.push_back({v, m});
                    if (v > bestV) { bestV = v; bestP = p; }
                    if (adj[p].size() >= 3) { m.sp = p; hs.push_back({G.score(m), m}); }
                    if (elapsed() > timeMs * 0.45) break;
                }
                for (int q = 0; q < N; q++) if (s.u[o][q] >= 5) {
                    Mv m = nm;
                    int tgt = S.can[o][q] ? q : bestP;
                    for (int k = 0; k < 5; k++) m.t[k] = tgt;
                    m.sp = q;
                    hs.push_back({G.score(m), m});
                }
                sort(hs.begin(), hs.end(), [](const pair<double, Mv>& a, const pair<double, Mv>& b) { return a.first > b.first; });
                for (int i = 0; i < (int)hs.size() && i < P.nContest && S.nOpp < 10; i++) {
                    S.opp[S.nOpp] = hs[i].second; S.oppW[S.nOpp] = 0; S.nOpp++;
                }
            } else {
                vector<pair<double, int>> cs;
                for (int p = 0; p < N; p++) if (S.can[pl][p] && S.can[o][p]) {
                    Mv m = nm; for (int k = 0; k < 5; k++) m.t[k] = p;
                    cs.push_back({G.score(m), p});
                }
                sort(cs.rbegin(), cs.rend());
                for (int i = 0; i < (int)cs.size() && i < P.nContest && S.nOpp < 10; i++) {
                    Mv m = nm; for (int k = 0; k < 5; k++) m.t[k] = cs[i].second;
                    S.opp[S.nOpp] = m; S.oppW[S.nOpp] = 0; S.nOpp++;
                }
            }
            S.robust = P.robust;
            if (gDebug) for (int i = 0; i < S.nOpp; i++) {
                fprintf(stderr, "hyp%d w=%.2f:", i, S.oppW[i]);
                for (int k = 0; k < 5; k++) fprintf(stderr, " %d", S.opp[i].t[k]);
                fprintf(stderr, " sp=%d\n", S.opp[i].sp);
            }
        }
    } else {
        S.opp[0] = nm; S.oppW[0] = 1; S.nOpp = 1;
    }
    return greedy(pl, simBudget, true, timeMs);
}

Params paramVariant(int v) {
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
        case 13: P.wr = 0.2; break;
        case 14: P.wr = 0.2; P.wv = 0.8; break;
        case 15: P.wvFade = 0.3; P.wv = 0.8; break;
        case 16: P.wr = 0.35; break;
        case 17: P.wr = 0.2; P.hedge = 0.4; break;
        case 18: P.wr = 0.2; P.wv = 0.3; break;
        case 19: P.wr = 0.2; P.hedge = 0.8; break;
        case 20: P.wr = 0.2; P.wm = 0.25; break;
        case 21: P.wr = 0.2; P.wu = 0.08; break;
        case 22: P.wr = 0.2; P.wu = 0.08; P.hedge = 0.8; break;
        case 23: P.wr = 0.2; P.wu = 0.08; P.hedge = 0.8; P.oppHill = 1; break;
        case 24: P.wr = 0.2; P.wu = 0.08; P.hedge = 0.6; P.wStack = 0.2; break;
        case 26: P.wr = 0.2; P.wu = 0.08; P.hedge = 0.6; P.wStack = 0.3; P.oppHill = 1; P.nContest = 3; P.robust = 0.3; break;
        case 27: P.wr = 0.2; P.wu = 0.08; P.hedge = 0.6; P.wStack = 0.3; P.oppHill = 1; P.nContest = 3; P.robust = 0.5; break;
        case 28: P.wr = 0.2; P.wu = 0.08; P.hedge = 0.8; P.nContest = 3; P.robust = 0.3; break;
        case 29: P = paramVariant(27); P.stackSeeds = 1; break;
        case 33: P = paramVariant(29); P.hypAll = 1; P.nContest = 4; break;
        case 36: P = paramVariant(33); P.spreadExtra = 1; break;
        case 38: P = paramVariant(36); P.extra = 1; break;
        case 40: P = paramVariant(38); P.bfsBlock = 1; break;
        case 42: P = paramVariant(38); P.wu = 0.25; break;
        case 43: P = paramVariant(38); P.wu = 0.5; break;
        case 44: P = paramVariant(38); P.wu = 0.35; P.wm = 0.25; break;
        case 45: P = paramVariant(38); P.wu = 0.5; P.wm = 0.25; break;
        case 46: P = paramVariant(38); P.wu = 0.35; P.wm = 0.4; break;
        case 47: P = paramVariant(46); P.wm = 0.6; break;
        case 49: P = paramVariant(46); P.roll = 1; break;
        case 52: P = paramVariant(46); P.twoStage = 1; break;
        case 55: P = paramVariant(52); P.extra = 0; break;
        case 56: P = paramVariant(52); P.nContest = 2; break;
        case 57: P = paramVariant(52); P.oppHill = 0; break;
        // v8 variants (base 52 = Bakugo2256 v3)
        case 60: P = paramVariant(52); P.capWall = 7; break;
        case 61: P = paramVariant(52); P.wSeal = 0.4; break;
        case 62: P = paramVariant(52); P.wTolW = 0.03; P.wTolO = 0.03; break;
        case 63: P = paramVariant(52); P.wHome = 0.3; break;
        case 64: P = paramVariant(52); P.capWall = 7; P.wSeal = 0.4; P.wTolW = 0.03; P.wTolO = 0.03; P.wHome = 0.3; break;
        case 65: P = paramVariant(52); P.wSeal = 0.8; break;
        case 66: P = paramVariant(52); P.wSeal = 0.2; break;
        case 67: P = paramVariant(52); P.capWall = 6; break;
        case 68: P = paramVariant(52); P.wHome = 0.6; break;
        case 70: P = paramVariant(52); P.wTolW = 0.03; break;
        case 71: P = paramVariant(52); P.wTolO = 0.03; break;
        case 72: P = paramVariant(52); P.wTolW = 0.06; P.wTolO = 0.06; break;
        case 73: P = paramVariant(52); P.wTolW = 0.015; P.wTolO = 0.015; break;
        case 74: P = paramVariant(62); P.capWall = 7; break;
        case 75: P = paramVariant(62); P.tolScope = 1; break;
        case 76: P = paramVariant(62); P.tolScope = 2; break;
        case 77: P = paramVariant(52); P.wTolW = 0.1; P.wTolO = 0.1; break;
        case 80: P = paramVariant(72); P.wu = 0.5; break;
        case 81: P = paramVariant(72); P.extra = 2; break;
        case 82: P = paramVariant(72); P.cap = 5; break;
        case 83: P = paramVariant(72); P.wm = 0.6; break;
        case 84: P = paramVariant(72); P.wu = 0.25; break;
        case 85: P = paramVariant(72); P.hedge = 0.8; break;
        case 86: P = paramVariant(72); P.wv = 0.8; break;
        case 87: P = paramVariant(72); P.wv = 0.3; break;
        case 53: P = paramVariant(48); P.twoStage = 1; break;
        case 54: P = paramVariant(46); P.twoStage = 1; P.topK = 20; break;
        case 50: P = paramVariant(46); P.roll = 1; P.extra = 2; break;
        case 51: P = paramVariant(46); P.roll = 1; P.extra = 3; break;
        case 48: P = paramVariant(46); P.cap = 7; break;
        case 41: P = paramVariant(38); P.bfsBlock = 1; P.wv = 0.8; break;
        case 39: P = paramVariant(36); P.extra = 2; break;
        case 37: P = paramVariant(35); P.spreadExtra = 1; break;
        case 34: P = paramVariant(30); P.hypAll = 1; P.nContest = 3; P.robust = 0.3; break;
        case 35: P = paramVariant(29); P.hypAll = 1; P.nContest = 4; P.robust = 0.3; break;
        case 30: P = paramVariant(25); P.stackSeeds = 1; break;
        case 31: P = paramVariant(28); P.stackSeeds = 1; break;
        case 32: P = paramVariant(26); P.stackSeeds = 1; break;
        case 25: P.wr = 0.2; P.wu = 0.08; P.hedge = 0.6; P.wStack = 0.3; P.oppHill = 1; break;
    }
    return P;
}
#ifndef VAR
#define VAR 72
#endif

#ifdef DEBUGPOS
// debug: read state.txt (from tools/replay.py <log> <turn>), print hypotheses and our choice
int main() {
    ifstream f("state.txt");
    f >> N >> E;
    for (int i = 0; i < E; i++) { int a, b; f >> a >> b; adj[a].push_back(b); adj[b].push_back(a); }
    St s; f >> s.turn;
    for (int p = 0; p < N; p++) f >> s.u[0][p] >> s.tol[0][p] >> s.u[1][p] >> s.tol[1][p];
    Params P = paramVariant(VAR);
    gDebug = true;
    Mv r = decide(s, 0, P, 1e9, 20000, true, CK::now());
    printf("chosen:"); for (int k = 0; k < 5; k++) printf(" %d", r.t[k]); printf(" sp=%d\n", r.sp);
}
#elif !defined(ARENA)
int main() {
    ios::sync_with_stdio(false);
    cin >> N >> E;
    vector<pair<int,int>> edges;
    for (int i = 0; i < E; i++) {
        int a, b; cin >> a >> b;
        adj[a].push_back(b); adj[b].push_back(a);
        edges.push_back({a, b});
    }
    Params P = paramVariant(VAR);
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
            if (a >= 0 && b >= 0) initZones(a, b);
            cerr << "MAP " << N << " " << E;
            for (auto& e : edges) cerr << " " << e.first << " " << e.second;
            cerr << " " << a << " " << b << endl;
        }
        #ifdef SIMCAP
        Mv m = decide(s, 0, P, 1e9, first ? SIMCAP * 10 : SIMCAP, true, start);
#else
        Mv m = decide(s, 0, P, first ? 300 : 20, (1LL << 40), true, start);
#endif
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
        cerr << "t" << s.turn << " " << chrono::duration<double, milli>(CK::now() - start).count() << "ms sims=" << gSims << endl;
        gSims = 0;
        first = false;
        s.turn++;
    }
}
#else
// Local arena: arena <mapsfile> <variantA> <variantB> [budget]

int main(int argc, char** argv) {
    ifstream f(argv[1]);
    int va = atoi(argv[2]), vb = atoi(argv[3]);
    long long budget = argc > 4 ? atoll(argv[4]) : 20000;
    Params PA = paramVariant(va), PB = paramVariant(vb);
    int n, e;
    int wa = 0, wb = 0, dr = 0; long diff = 0;
    while (f >> n >> e) {
        N = n; E = e;
        for (int i = 0; i < MX; i++) adj[i].clear();
        for (int i = 0; i < e; i++) { int a, b; f >> a >> b; adj[a].push_back(b); adj[b].push_back(a); }
        int sa, sb; f >> sa >> sb;
        initZones(sa, sb);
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
