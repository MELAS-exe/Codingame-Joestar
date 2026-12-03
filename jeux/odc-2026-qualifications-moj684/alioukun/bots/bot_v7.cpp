// alioukun v7 (C++) : Detection dynamique des Verrous/Ponts (Articulation & Subtree Gateways) + Artillerie de Spread
// + Gravitation universelle sur graphe + Recherche hybride 4-passes Nash & 2-ply tactique.
//
// concu apres analyse topologique des replays contre le Top 5 mondial (934040254, 934040669, 934041560) :
// 1. Calcul exact a chaque tour de `bridgeImp[p]` (nombre de planetes neutres coupees si l'ennemi verrouille `p`).
//    Un pont qui commande un continent de 10 planetes vaut strategiquement bien plus qu'une planete de cul-de-sac !
// 2. Mecanique d'Artillerie de Spread (rampe adjacente a un pont) : comme la tolerance plafonne a 5 placements mais que
//    la propagation ignore la tolerance et injecte une 6e unite (ex. 5 sur le pont + spread depuis un voisin a >=5),
//    preparer >=5 unites sur une voisine d'un pont critique (ex. `8 8 8 8 8 + spread base` au tour 1, ou `4 4 4 4 4 + spread 4`
//    quand la tolerance du pont est epuisee) est la cle pour briser les egalites sur les goulots d'etranglement.
// 3. `fastPolicy` en 2-ply inclut desormais les combos [5 sur pont + spread voisin] et [5 sur voisin de pont + spread voisin],
//    permettant au 2-ply de voir en T+1 -> T+2 la percée complete sur un pont.

#include <iostream>
#include <vector>
#include <chrono>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <string>
#include <cmath>

using namespace std;
using Clock = chrono::steady_clock;

static const int MX = 96;
static int N, E, TURN;
static int degP[MX];
static int adj[MX][MX];
static int distG[MX][MX];
static double btwNorm[MX];
static double gravK[MX];

// Updated dynamically at the start of each turn in <0.05 ms
static double gateMy[MX];
static double gateOp[MX];
static double bridgeImp[MX];
static double dynMass[MX];

static uint64_t rng_state = 0x9E3779B97F4A7C15ULL;
static inline uint32_t xrng() {
    rng_state ^= rng_state << 7;
    rng_state ^= rng_state >> 9;
    return (uint32_t)rng_state;
}
static inline int rnd(int n) { return (int)(xrng() % (uint32_t)n); }

struct St {
    int16_t u[2][MX];
    int8_t tol[2][MX];
};

struct Mv {
    int8_t a[5];
    int8_t sp; // -1 for NONE
};

static inline bool sameMv(const Mv& x, const Mv& y) {
    if (x.sp != y.sp) return false;
    int cx[MX] = {0}, cy[MX] = {0};
    for (int k = 0; k < 5; k++) {
        if (x.a[k] >= 0) cx[x.a[k]]++;
        if (y.a[k] >= 0) cy[y.a[k]]++;
    }
    for (int k = 0; k < 5; k++) {
        int p = x.a[k];
        if (p >= 0 && cx[p] != cy[p]) return false;
    }
    return true;
}

static inline int ownerOf(const St& s, int p) {
    return s.u[0][p] > s.u[1][p] ? 0 : (s.u[1][p] > s.u[0][p] ? 1 : -1);
}

static void computeCan(const St& s, bool can[2][MX]) {
    int8_t own[MX];
    for (int i = 0; i < N; i++) own[i] = (int8_t)ownerOf(s, i);
    for (int pl = 0; pl < 2; pl++) {
        for (int i = 0; i < N; i++) {
            if (s.tol[pl][i] <= 0) { can[pl][i] = false; continue; }
            if (s.u[pl][i] > 0) { can[pl][i] = true; continue; }
            bool ok = false;
            int dg = degP[i];
            for (int k = 0; k < dg; k++) {
                if (own[adj[i][k]] == pl) { ok = true; break; }
            }
            can[pl][i] = ok;
        }
    }
}

static inline void step(St& s, const Mv& m0, const Mv& m1, const bool can[2][MX]) {
    const Mv* mm[2] = {&m0, &m1};
    for (int pl = 0; pl < 2; pl++) {
        uint8_t touched[MX] = {0};
        for (int k = 0; k < 5; k++) {
            int p = mm[pl]->a[k];
            if (p >= 0 && p < N && can[pl][p]) {
                s.u[pl][p]++;
                touched[p] = 1;
            }
        }
        for (int i = 0; i < N; i++) if (touched[i]) s.tol[pl][i]--;
    }
    for (int pl = 0; pl < 2; pl++) {
        int sp = mm[pl]->sp;
        if (sp >= 0 && sp < N && s.u[pl][sp] >= 5) {
            s.u[pl][sp] -= 5;
            int dg = degP[sp];
            for (int k = 0; k < dg; k++) s.u[pl][adj[sp][k]]++;
        }
    }
    int8_t own[MX];
    for (int i = 0; i < N; i++) own[i] = (int8_t)ownerOf(s, i);
    for (int i = 0; i < N; i++) {
        int c0 = 0, c1 = 0, dg = degP[i];
        for (int k = 0; k < dg; k++) {
            int w = own[adj[i][k]];
            if (w == 0) c0++;
            else if (w == 1) c1++;
        }
        if (c1 > c0 && s.u[0][i] > 0) s.u[0][i]--;
        if (c0 > c1 && s.u[1][i] > 0) s.u[1][i]--;
    }
}

static void bfsOwned(const int8_t* own, int side, int* d) {
    int q[MX], h = 0, t = 0;
    for (int i = 0; i < N; i++) {
        if (own[i] == side) { d[i] = 0; q[t++] = i; }
        else d[i] = 999;
    }
    while (h < t) {
        int x = q[h++];
        int nd = d[x] + 1, dg = degP[x];
        for (int k = 0; k < dg; k++) {
            int y = adj[x][k];
            if (d[y] > nd) { d[y] = nd; q[t++] = y; }
        }
    }
}

// Compute how many unclaimed/contested planets are cut off from `side` if planet `blocked` is locked by the enemy
static void computeGateways(const St& s, int side, double* gateOut) {
    int op = 1 - side;
    int8_t own[MX];
    for (int i = 0; i < N; i++) own[i] = (int8_t)ownerOf(s, i);

    auto runBfs = [&](int blocked, int* d) {
        int q[MX], h = 0, t = 0;
        for (int i = 0; i < N; i++) {
            d[i] = 999;
            if (i == blocked) continue;
            if (own[i] == side || (s.u[side][i] > 0 && own[i] != op)) {
                d[i] = 0;
                q[t++] = i;
            }
        }
        while (h < t) {
            int x = q[h++];
            int nd = d[x] + 1, dg = degP[x];
            for (int k = 0; k < dg; k++) {
                int y = adj[x][k];
                if (y == blocked) continue;
                // Don't route through solidly held enemy planets
                if (own[y] == op && s.u[op][y] - s.u[side][y] >= 3) continue;
                if (d[y] > nd) { d[y] = nd; q[t++] = y; }
            }
        }
    };

    int baseD[MX];
    runBfs(-1, baseD);
    int dCut[MX];
    for (int p = 0; p < N; p++) {
        gateOut[p] = 0.0;
        if (baseD[p] >= 999) continue;
        // Even if we currently own `p` (e.g. only by 1-2 units on the frontier), losing `p` could cut off a continent!
        if (own[p] == side && s.u[side][p] - s.u[op][p] >= 6 && s.tol[op][p] == 0) continue;
        runBfs(p, dCut);
        double cut = 0.0;
        for (int q = 0; q < N; q++) {
            if (q == p || own[q] == side || baseD[q] >= 999) continue;
            if (dCut[q] >= 999) cut += 1.0;
            else if (dCut[q] >= baseD[q] + 3) cut += 0.5;
        }
        gateOut[p] = cut;
    }
}

static void updateTurnTopology(const St& s) {
    computeGateways(s, 0, gateMy);
    computeGateways(s, 1, gateOp);
    for (int i = 0; i < N; i++) {
        // Strategic importance of a bottleneck/gateway planet
        bridgeImp[i] = max(gateMy[i], gateOp[i]);
        double bCap = min(8.0, bridgeImp[i]);
        dynMass[i] = 1.0 + 0.06 * degP[i] + 0.35 * btwNorm[i] + 0.28 * bCap;
    }
}

static double evalState(const St& s, int pl, int turnsLeft) {
    int op = 1 - pl;
    int8_t own[MX];
    int mc = 0, oc = 0;
    int totM = 0, totO = 0;
    for (int i = 0; i < N; i++) {
        int um = s.u[pl][i], uo = s.u[op][i];
        totM += um; totO += uo;
        if (um > uo) { own[i] = (int8_t)pl; mc++; }
        else if (uo > um) { own[i] = (int8_t)op; oc++; }
        else own[i] = -1;
    }
    if (totM == 0 && totO > 0) return -1e7;
    if (totO == 0 && totM > 0) return 1e7;
    if (mc == N) return 1e7;
    if (oc == N) return -1e7;
    if (turnsLeft <= 0) return (mc - oc) * 1000.0 + (totM - totO) * 0.01;

    double v = 10.0 * (mc - oc);
    v += 0.20 * (totM - totO);

    int dm[MX], dop[MX];
    bfsOwned(own, pl, dm);
    bfsOwned(own, op, dop);
    double timeScale = min(1.0, turnsLeft / 9.0);
    const double* gMe = (pl == 0) ? gateMy : gateOp;
    const double* gOp = (pl == 0) ? gateOp : gateMy;

    for (int i = 0; i < N; i++) {
        int um = s.u[pl][i], uo = s.u[op][i];
        int dg = degP[i];
        double bImp = min(7.0, bridgeImp[i]);

        if (own[i] == -1) {
            double gm = (dm[i] <= turnsLeft && dm[i] < MX) ? gravK[dm[i]] : 0.0;
            double go = (dop[i] <= turnsLeft && dop[i] < MX) ? gravK[dop[i]] : 0.0;
            v += timeScale * dynMass[i] * (3.4 * (gm - go));
            if (dm[i] < dop[i] && dm[i] <= turnsLeft) v += timeScale * 1.6 * dynMass[i];
            else if (dop[i] < dm[i] && dop[i] <= turnsLeft) v -= timeScale * 1.6 * dynMass[i];

            bool rm = (um > 0), ro = (uo > 0);
            for (int k = 0; k < dg; k++) {
                int w = own[adj[i][k]];
                if (w == pl) rm = true;
                else if (w == op) ro = true;
            }
            if (rm && s.tol[pl][i] > 0) v += 1.05 * dynMass[i];
            if (ro && s.tol[op][i] > 0) v -= 1.05 * dynMass[i];

            // Contested tie (um == uo > 0) OR imminent symmetric gateway race (dm[i] == dop[i] == 1 && bImp >= 2)
            if (um > 0 && um == uo) {
                double tieImportance = 0.55 + 0.35 * bImp * timeScale;
                v += tieImportance * (s.tol[pl][i] - s.tol[op][i]);
                // Penalize dumping tons of units into a non-gateway tie!
                if (bImp < 1.5 && um >= 5) {
                    // Units locked in a dead-end tie could have taken free planets; keep mild pressure against starting new wars
                }
            }
            // Artillery / Spread-Ramp support around an unclaimed/tied gateway `i`!
            if (bImp >= 2.0 && turnsLeft >= 2 && (um == uo || (dm[i] <= 2 && dop[i] <= 2))) {
                int myRamps = 0, opRamps = 0;
                for (int k = 0; k < dg; k++) {
                    int nb = adj[i][k];
                    if (s.u[pl][nb] >= 5) myRamps++;
                    if (s.u[op][nb] >= 5) opRamps++;
                }
                v += timeScale * min(4.0, bImp) * 0.95 * (myRamps - opRamps);
            }
        } else if (own[i] == pl) {
            int d = um - uo;
            // Controlling a critical gateway is worth extra while there are turns left to exploit the continent behind it!
            if (bImp >= 2.0 && turnsLeft >= 2) {
                v += timeScale * 1.45 * min(6.0, max(gMe[i], 0.6 * bImp));
            }
            bool front = (uo > 0);
            int opAdj = 0, myAdj = 0;
            for (int k = 0; k < dg; k++) {
                int w = own[adj[i][k]];
                if (w != pl) front = true;
                if (w == op) opAdj++;
                else if (w == pl) myAdj++;
            }
            if (opAdj > myAdj && d == 1) v -= 2.2 * dynMass[i];
            int cap = (front && s.tol[op][i] > 0) ? (bImp >= 2.0 ? 5 : 4) : (opAdj > myAdj ? 3 : 1);
            v += 0.65 * min(d, cap);
            if (front) v += 0.25 * s.tol[pl][i];
        } else {
            int d = uo - um;
            if (bImp >= 2.0 && turnsLeft >= 2) {
                v -= timeScale * 1.45 * min(6.0, max(gOp[i], 0.6 * bImp));
            }
            bool front = (um > 0);
            int opAdj = 0, myAdj = 0;
            for (int k = 0; k < dg; k++) {
                int w = own[adj[i][k]];
                if (w != op) front = true;
                if (w == pl) myAdj++;
                else if (w == op) opAdj++;
            }
            if (myAdj > opAdj && d == 1) v += 2.2 * dynMass[i];
            int cap = (front && s.tol[pl][i] > 0) ? (bImp >= 2.0 ? 5 : 4) : (myAdj > opAdj ? 3 : 1);
            v -= 0.65 * min(d, cap);
            if (front) v -= 0.25 * s.tol[op][i];
        }

        // Next-turn spread power: having >=5 units on a hub/ramp with capturable or gateway neighbors
        if (turnsLeft >= 1) {
            if (um >= 5) {
                double spGain = 0;
                for (int k = 0; k < dg; k++) {
                    int j = adj[i][k];
                    if (s.u[pl][j] == s.u[op][j]) spGain += 1.05 * dynMass[j];
                    else if (s.u[op][j] - s.u[pl][j] == 1) spGain += 0.55 * dynMass[j];
                }
                if (um - 5 <= uo && um > uo) spGain -= 0.95 * dynMass[i];
                if (spGain > 0) v += 0.70 * spGain;
            }
            if (uo >= 5) {
                double spGain = 0;
                for (int k = 0; k < dg; k++) {
                    int j = adj[i][k];
                    if (s.u[op][j] == s.u[pl][j]) spGain += 1.05 * dynMass[j];
                    else if (s.u[pl][j] - s.u[op][j] == 1) spGain += 0.55 * dynMass[j];
                }
                if (uo - 5 <= um && uo > um) spGain -= 0.95 * dynMass[i];
                if (spGain > 0) v -= 0.70 * spGain;
            }
        }
    }
    return v;
}

static Mv greedyMove(const St& s, int pl, const bool can[2][MX]) {
    int op = 1 - pl;
    int add[MX] = {0};
    int units = 5;
    while (units > 0) {
        int best = -1, bestNeed = 0;
        double bestVal = 0.0;
        for (int i = 0; i < N; i++) {
            if (!can[pl][i] || s.u[pl][i] + add[i] > s.u[op][i]) continue;
            int need = s.u[op][i] - (s.u[pl][i] + add[i]) + 1;
            if (need > units) continue;
            double gain = (s.u[op][i] > s.u[pl][i] ? 2.0 : 1.0) * dynMass[i];
            double val = gain / need + 0.02 * degP[i];
            if (val > bestVal) { bestVal = val; best = i; bestNeed = need; }
        }
        if (best < 0) break;
        add[best] += bestNeed;
        units -= bestNeed;
    }
    while (units > 0) {
        int best = -1;
        double bestVal = -1e9;
        for (int i = 0; i < N; i++) {
            if (!can[pl][i]) continue;
            int freeN = 0, dg = degP[i];
            for (int k = 0; k < dg; k++) {
                int j = adj[i][k];
                if (s.u[pl][j] <= s.u[op][j]) freeN++;
            }
            double val = freeN * dynMass[i] + (s.u[pl][i] + add[i] > s.u[op][i] ? 1.0 : 0.0);
            if (val > bestVal) { bestVal = val; best = i; }
        }
        if (best < 0) break;
        add[best]++;
        units--;
    }
    Mv m;
    int idx = 0, fallback = 0;
    for (int i = 0; i < N; i++) {
        if (can[pl][i]) fallback = i;
        for (int c = 0; c < add[i] && idx < 5; c++) m.a[idx++] = (int8_t)i;
    }
    while (idx < 5) m.a[idx++] = (int8_t)fallback;

    int bestSp = -1;
    double bestGain = 1.0;
    for (int i = 0; i < N; i++) {
        int mine = s.u[pl][i] + add[i];
        if (mine < 5) continue;
        double gain = 0;
        int dg = degP[i];
        for (int k = 0; k < dg; k++) {
            int j = adj[i][k];
            int b = s.u[pl][j] + add[j], o = s.u[op][j];
            int before = b > o ? 1 : (o > b ? -1 : 0);
            int after = (b + 1) > o ? 1 : (o > (b + 1) ? -1 : 0);
            gain += (after - before) * dynMass[j];
        }
        int oSelf = s.u[op][i];
        int selfBefore = mine > oSelf ? 1 : (oSelf > mine ? -1 : 0);
        int selfAfter = (mine - 5) > oSelf ? 1 : (oSelf > (mine - 5) ? -1 : 0);
        gain -= (selfBefore - selfAfter) * dynMass[i];
        if (gain > bestGain) { bestGain = gain; bestSp = i; }
    }
    m.sp = (int8_t)bestSp;
    return m;
}

static Mv stackSpreadMove(const St& s, int pl, const bool can[2][MX]) {
    int op = 1 - pl;
    int best = -1;
    double bestGain = 0.5;
    for (int i = 0; i < N; i++) {
        if (!can[pl][i] || s.u[pl][i] + 5 < 5) continue;
        double gain = 0;
        int dg = degP[i];
        for (int k = 0; k < dg; k++) {
            int j = adj[i][k];
            int b = s.u[pl][j], o = s.u[op][j];
            int before = b > o ? 1 : (o > b ? -1 : 0);
            int after = (b + 1) > o ? 1 : (o > (b + 1) ? -1 : 0);
            gain += (after - before) * dynMass[j];
        }
        if (gain > bestGain) { bestGain = gain; best = i; }
    }
    if (best < 0) return greedyMove(s, pl, can);
    Mv m;
    for (int k = 0; k < 5; k++) m.a[k] = (int8_t)best;
    m.sp = (int8_t)best;
    return m;
}

// Fast tactical policy for T+2 rollout, including gateway-overcharge (5 on gateway + spread from adjacent >=5 ramp!)
static Mv fastPolicy(const St& s, int pl, const Mv& oppExpected, const bool can[2][MX], int turnsLeft) {
    Mv best = greedyMove(s, pl, can);
    auto eval1 = [&](const Mv& m) {
        St ns = s;
        if (pl == 0) step(ns, m, oppExpected, can);
        else step(ns, oppExpected, m, can);
        return evalState(ns, pl, turnsLeft);
    };
    double bestV = eval1(best);
    Mv ss = stackSpreadMove(s, pl, can);
    {
        double v = eval1(ss);
        if (v > bestV) { bestV = v; best = ss; }
    }

    int spReady[MX], nSpR = 0;
    for (int i = 0; i < N; i++) if (s.u[pl][i] >= 5) spReady[nSpR++] = i;

    if (nSpR > 0 && best.sp < 0) {
        for (int r = 0; r < nSpR && r < 3; r++) {
            Mv m = best; m.sp = (int8_t)spReady[r];
            double v = eval1(m);
            if (v > bestV) { bestV = v; best = m; }
        }
    }

    // Top 5 high-value reachable planets (gateways, contested hubs, bridges)
    int topH[5] = {-1, -1, -1, -1, -1};
    double topS[5] = {-1e9, -1e9, -1e9, -1e9, -1e9};
    for (int i = 0; i < N; i++) {
        if (!can[pl][i]) continue;
        double sc = degP[i] * dynMass[i] + 2.5 * bridgeImp[i] + (s.u[pl][i] <= s.u[1 - pl][i] ? 3.0 : 0.0);
        for (int b = 0; b < 5; b++) {
            if (sc > topS[b]) {
                for (int r = 4; r > b; r--) { topS[r] = topS[r - 1]; topH[r] = topH[r - 1]; }
                topS[b] = sc; topH[b] = i;
                break;
            }
        }
    }
    for (int b = 0; b < 5; b++) {
        int p = topH[b];
        if (p < 0) continue;
        Mv m;
        for (int k = 0; k < 5; k++) m.a[k] = (int8_t)p;
        m.sp = -1;
        double v0 = eval1(m);
        if (v0 > bestV) { bestV = v0; best = m; }

        if (degP[p] >= 2) {
            m.sp = (int8_t)p;
            double v1 = eval1(m);
            if (v1 > bestV) { bestV = v1; best = m; }
        }
        // Overcharge `p` (e.g., 5 units on gateway `12` + spread from adjacent ramp `8` -> 6 units on `12`!)
        for (int r = 0; r < nSpR; r++) {
            int sp = spReady[r];
            if (sp != p) {
                m.sp = (int8_t)sp;
                double v2 = eval1(m);
                if (v2 > bestV) { bestV = v2; best = m; }
            }
        }
    }
    return best;
}

static inline double scoreAgainst(const St& s0, int pl, const Mv& act, const Mv* guesses, const double* gw, int nG,
                                  const bool can[2][MX], int turnsLeft) {
    double tot = 0.0;
    for (int g = 0; g < nG; g++) {
        St s = s0;
        if (pl == 0) step(s, act, guesses[g], can);
        else step(s, guesses[g], act, can);
        tot += gw[g] * evalState(s, pl, turnsLeft);
    }
    return tot;
}

static double score2Ply(const St& s0, int pl, const Mv& act, const Mv* guesses, const double* gw, int nG,
                        const bool can[2][MX], int turnsLeft) {
    if (turnsLeft <= 0) return scoreAgainst(s0, pl, act, guesses, gw, nG, can, turnsLeft);
    double tot = 0.0;
    for (int g = 0; g < nG; g++) {
        St s1 = s0;
        if (pl == 0) step(s1, act, guesses[g], can);
        else step(s1, guesses[g], act, can);
        double e1 = evalState(s1, pl, turnsLeft);

        bool can2[2][MX];
        computeCan(s1, can2);
        Mv myBase = greedyMove(s1, pl, can2);
        Mv op2 = fastPolicy(s1, 1 - pl, myBase, can2, turnsLeft - 1);
        Mv my2 = fastPolicy(s1, pl, op2, can2, turnsLeft - 1);
        St s2 = s1;
        if (pl == 0) step(s2, my2, op2, can2);
        else step(s2, op2, my2, can2);
        double e2 = evalState(s2, pl, turnsLeft - 1);

        tot += gw[g] * (0.38 * e1 + 0.62 * e2);
    }
    return tot;
}

struct TopKeep {
    Mv mv[24];
    double sc[24];
    int sz = 0;
    int cap = 16;

    void push(const Mv& m, double v) {
        if (sz == cap && v <= sc[sz - 1]) return;
        for (int i = 0; i < sz; i++) {
            if (sameMv(mv[i], m)) {
                if (v > sc[i]) {
                    sc[i] = v;
                    while (i > 0 && sc[i] > sc[i - 1]) {
                        swap(sc[i], sc[i - 1]);
                        swap(mv[i], mv[i - 1]);
                        i--;
                    }
                }
                return;
            }
        }
        int pos = sz;
        if (sz < cap) sz++;
        else pos = cap - 1;
        mv[pos] = m; sc[pos] = v;
        while (pos > 0 && sc[pos] > sc[pos - 1]) {
            swap(sc[pos], sc[pos - 1]);
            swap(mv[pos], mv[pos - 1]);
            pos--;
        }
    }
};

static Mv searchMove(const St& s, int pl, const Mv* guesses, const double* gw, int nG,
                     const bool can[2][MX], int turnsLeft, Clock::time_point t0, double deadlineMs, int maxK,
                     const Mv* seedMv = nullptr, TopKeep* pool = nullptr) {
    auto elapsed = [&]() { return chrono::duration<double, milli>(Clock::now() - t0).count(); };
    int op = 1 - pl;

    int reach[MX], nR = 0;
    double cScore[MX];
    int8_t own[MX];
    for (int i = 0; i < N; i++) own[i] = (int8_t)ownerOf(s, i);

    double pot[MX] = {0};
    for (int i = 0; i < N; i++) {
        if (!can[pl][i]) continue;
        double p = 0;
        for (int q = 0; q < N; q++) {
            if (own[q] != pl && distG[i][q] < MX) {
                double w = (own[q] == op) ? 1.6 : 1.0;
                p += w * dynMass[q] * gravK[distG[i][q]];
            }
        }
        pot[i] = p;
    }
    double maxPot = 1e-9;
    for (int i = 0; i < N; i++) if (pot[i] > maxPot) maxPot = pot[i];

    for (int i = 0; i < N; i++) {
        if (!can[pl][i]) continue;
        reach[nR++] = i;
        int need = s.u[op][i] - s.u[pl][i] + 1;
        double v = 0;
        if (own[i] == pl) {
            v = 1.0 + 1.2 / (1 + s.u[pl][i] - s.u[op][i]);
        } else {
            v = (3.5 / max(1, need)) * (own[i] == op ? 2.0 : 1.0) * dynMass[i];
        }
        int dg = degP[i];
        for (int k = 0; k < dg; k++) {
            int nb = adj[i][k];
            if (own[nb] != pl) v += 0.38 * dynMass[nb];
            // Ramp next to a major gateway!
            if (bridgeImp[nb] >= 2.0) v += 0.85 * min(6.0, bridgeImp[nb]);
        }
        if (s.u[pl][i] + 5 >= 5 && dg >= 3) v += 0.30 * dg;
        v += 1.2 * min(6.0, bridgeImp[i]) + 1.8 * (pot[i] / maxPot);
        cScore[i] = v;
    }

    Mv best = greedyMove(s, pl, can);
    auto consider = [&](const Mv& m, double& bestV) {
        double v = scoreAgainst(s, pl, m, guesses, gw, nG, can, turnsLeft);
        if (pool) pool->push(m, v);
        if (v > bestV) { bestV = v; best = m; }
        return v;
    };

    if (nR == 0) {
        double bestV = -1e18;
        consider(best, bestV);
        for (int i = 0; i < N; i++) {
            if (s.u[pl][i] >= 5) {
                Mv m = best; m.sp = (int8_t)i;
                consider(m, bestV);
            }
        }
        return best;
    }

    vector<int> sortedR(reach, reach + nR);
    sort(sortedR.begin(), sortedR.end(), [&](int x, int y) { return cScore[x] > cScore[y]; });

    double bestV = -1e18;
    consider(best, bestV);
    if (seedMv != nullptr) consider(*seedMv, bestV);
    consider(stackSpreadMove(s, pl, can), bestV);

    int baseSpreads[MX], nBaseSp = 0;
    for (int i = 0; i < N; i++) if (s.u[pl][i] >= 5) baseSpreads[nBaseSp++] = i;

    for (int i : sortedR) {
        if (elapsed() > deadlineMs) return best;
        Mv m;
        for (int k = 0; k < 5; k++) m.a[k] = (int8_t)i;
        m.sp = -1;
        consider(m, bestV);
        if (s.u[pl][i] + 5 >= 5 && degP[i] >= 2) {
            m.sp = (int8_t)i;
            consider(m, bestV);
        }
        for (int b = 0; b < nBaseSp; b++) {
            if (baseSpreads[b] != i) {
                m.sp = (int8_t)baseSpreads[b];
                consider(m, bestV);
            }
        }
    }

    int K = min(maxK, nR);
    if (K > 0) {
        int idx[5] = {0, 0, 0, 0, 0};
        int add[MX] = {0};
        int iter = 0;
        while (true) {
            if ((++iter & 15) == 0 && elapsed() > deadlineMs) break;

            int p0 = sortedR[idx[0]], p1 = sortedR[idx[1]], p2 = sortedR[idx[2]], p3 = sortedR[idx[3]], p4 = sortedR[idx[4]];
            add[p0]++; add[p1]++; add[p2]++; add[p3]++; add[p4]++;

            Mv act;
            act.a[0] = (int8_t)p0; act.a[1] = (int8_t)p1; act.a[2] = (int8_t)p2; act.a[3] = (int8_t)p3; act.a[4] = (int8_t)p4;
            act.sp = -1;
            consider(act, bestV);

            for (int b = 0; b < nBaseSp; b++) {
                act.sp = (int8_t)baseSpreads[b];
                consider(act, bestV);
            }
            int touched[5] = {p0, p1, p2, p3, p4};
            for (int t = 0; t < 5; t++) {
                int pt = touched[t];
                if (t > 0 && pt == touched[t - 1]) continue;
                if (s.u[pl][pt] < 5 && s.u[pl][pt] + add[pt] >= 5) {
                    act.sp = (int8_t)pt;
                    consider(act, bestV);
                }
            }

            add[p0]--; add[p1]--; add[p2]--; add[p3]--; add[p4]--;

            int t = 4;
            while (t >= 0 && idx[t] == K - 1) t--;
            if (t < 0) break;
            idx[t]++;
            for (int r = t + 1; r < 5; r++) idx[r] = idx[t];
        }
    }

    int allSp[MX + 1], nAllSp = 0;
    allSp[nAllSp++] = -1;
    for (int i = 0; i < N; i++) if (s.u[pl][i] + 5 >= 5 && (s.u[pl][i] >= 5 || can[pl][i])) allSp[nAllSp++] = i;

    auto validSp = [&](const Mv& m) {
        if (m.sp < 0) return true;
        int u = s.u[pl][m.sp];
        for (int k = 0; k < 5; k++) if (m.a[k] == m.sp && can[pl][m.sp]) u++;
        return u >= 5;
    };

    int iter = 0;
    bool improved = true;
    while (improved && elapsed() <= deadlineMs) {
        improved = false;
        for (int slot = 0; slot < 5 && elapsed() <= deadlineMs; slot++) {
            int8_t orig = best.a[slot];
            for (int r = 0; r < nR; r++) {
                if ((++iter & 15) == 0 && elapsed() > deadlineMs) break;
                int8_t cand = (int8_t)sortedR[r];
                if (cand == orig) continue;
                best.a[slot] = cand;
                if (!validSp(best)) continue;
                double v = scoreAgainst(s, pl, best, guesses, gw, nG, can, turnsLeft);
                if (pool && v > bestV - 3.0) pool->push(best, v);
                if (v > bestV + 1e-9) { bestV = v; orig = cand; improved = true; }
            }
            best.a[slot] = orig;
        }
        int8_t origSp = best.sp;
        for (int spIdx = 0; spIdx < nAllSp && elapsed() <= deadlineMs; spIdx++) {
            if ((++iter & 15) == 0 && elapsed() > deadlineMs) break;
            int8_t candSp = (int8_t)allSp[spIdx];
            if (candSp == origSp) continue;
            best.sp = candSp;
            if (!validSp(best)) continue;
            double v = scoreAgainst(s, pl, best, guesses, gw, nG, can, turnsLeft);
            if (pool && v > bestV - 3.0) pool->push(best, v);
            if (v > bestV + 1e-9) { bestV = v; origSp = candSp; improved = true; }
        }
        best.sp = origSp;
    }

    Mv cur = best;
    double curV = bestV;
    while (true) {
        if ((++iter & 7) == 0 && elapsed() > deadlineMs) break;
        Mv m = cur;
        int r = rnd(10);
        if (r < 5) {
            m.a[rnd(5)] = (int8_t)reach[rnd(nR)];
        } else if (r < 8) {
            int8_t p = (int8_t)reach[rnd(nR)];
            int cnt = 2 + rnd(4);
            for (int k = 0; k < cnt; k++) m.a[rnd(5)] = p;
            if (rnd(2) == 0 && s.u[pl][p] + 5 >= 5) m.sp = p;
        } else {
            m.sp = (int8_t)allSp[rnd(nAllSp)];
        }
        if (!validSp(m)) m.sp = -1;
        double v = scoreAgainst(s, pl, m, guesses, gw, nG, can, turnsLeft);
        if (pool && v > bestV - 2.5) pool->push(m, v);
        if (v >= curV - 1e-9) {
            curV = v; cur = m;
            if (v > bestV + 1e-9) { bestV = v; best = m; }
        }
    }
    if (pool) pool->push(best, bestV);
    return best;
}

static Mv decide(const St& s, Clock::time_point t0, double budgetMs) {
    auto elapsed = [&]() { return chrono::duration<double, milli>(Clock::now() - t0).count(); };
    updateTurnTopology(s);

    bool can[2][MX];
    computeCan(s, can);
    int turnsLeft = N - TURN;

    Mv myG = greedyMove(s, 0, can);
    Mv mySS = stackSpreadMove(s, 0, can);
    Mv oppG = greedyMove(s, 1, can);
    Mv oppSS = stackSpreadMove(s, 1, can);

    Mv myInit[2] = {myG, mySS};
    double myInitW[2] = {0.5, 0.5};
    Mv opp1 = searchMove(s, 1, myInit, myInitW, 2, can, turnsLeft, t0, budgetMs * 0.16, 7);

    TopKeep pool;
    pool.cap = (TURN == 1) ? 22 : 14;
    Mv oppGuesses1[3] = {opp1, oppG, oppSS};
    double oppGW1[3] = {0.55, 0.25, 0.20};
    int maxK = (TURN == 1) ? 10 : 8;
    Mv my1 = searchMove(s, 0, oppGuesses1, oppGW1, 3, can, turnsLeft, t0, budgetMs * 0.48, maxK, nullptr, &pool);

    Mv myRef[2] = {my1, myG};
    double myRefW[2] = {0.75, 0.25};
    Mv opp2 = searchMove(s, 1, myRef, myRefW, 2, can, turnsLeft, t0, budgetMs * 0.62, 6, &opp1);

    Mv oppGuesses2[4] = {opp2, opp1, oppG, oppSS};
    double oppGW2[4] = {0.45, 0.30, 0.15, 0.10};
    Mv my2 = searchMove(s, 0, oppGuesses2, oppGW2, 4, can, turnsLeft, t0, budgetMs * 0.76, 0, &my1, &pool);

    // Ensure all gateway-ramp springboards (e.g. `8 8 8 8 8 + spread base` or `4 4 4 4 4 + spread 4`) are in `pool` for 2-ply!
    int baseSp = -1;
    for (int i = 0; i < N; i++) if (s.u[0][i] >= 5) { baseSp = i; break; }
    for (int i = 0; i < N; i++) {
        if (!can[0][i]) continue;
        bool nearBridge = (bridgeImp[i] >= 2.0);
        for (int k = 0; k < degP[i]; k++) if (bridgeImp[adj[i][k]] >= 2.0) nearBridge = true;
        if (nearBridge || degP[i] >= 3) {
            Mv sb;
            for (int k = 0; k < 5; k++) sb.a[k] = (int8_t)i;
            if (baseSp >= 0 && baseSp != i) {
                sb.sp = (int8_t)baseSp;
                pool.push(sb, scoreAgainst(s, 0, sb, oppGuesses2, oppGW2, 4, can, turnsLeft));
            }
            if (degP[i] >= 2) {
                sb.sp = (int8_t)i;
                pool.push(sb, scoreAgainst(s, 0, sb, oppGuesses2, oppGW2, 4, can, turnsLeft));
            }
        }
    }

    if (turnsLeft >= 1 && elapsed() < budgetMs * 0.96 && pool.sz > 1) {
        Mv best2 = my2;
        double best2V = -1e18;
        Mv opp2Ply[2] = {opp2, opp1};
        double opp2W[2] = {0.60, 0.40};
        for (int i = 0; i < pool.sz; i++) {
            if (i > 0 && elapsed() > budgetMs) break;
            double v2 = score2Ply(s, 0, pool.mv[i], opp2Ply, opp2W, 2, can, turnsLeft);
            if (v2 > best2V) {
                best2V = v2;
                best2 = pool.mv[i];
            }
        }
        return best2;
    }
    return my2;
}

static void precomputeGraph() {
    for (int d = 0; d < MX; d++) gravK[d] = 4.0 / ((1.0 + d) * (1.0 + d));

    for (int s = 0; s < N; s++) {
        for (int i = 0; i < N; i++) distG[s][i] = 999;
        int q[MX], h = 0, t = 0;
        distG[s][s] = 0; q[t++] = s;
        while (h < t) {
            int x = q[h++];
            for (int k = 0; k < degP[x]; k++) {
                int y = adj[x][k];
                if (distG[s][y] > distG[s][x] + 1) {
                    distG[s][y] = distG[s][x] + 1;
                    q[t++] = y;
                }
            }
        }
    }
    double btw[MX] = {0};
    for (int s = 0; s < N; s++) {
        int order[MX], cnt = 0;
        double sigma[MX] = {0}, delta[MX] = {0};
        sigma[s] = 1.0;
        int q[MX], h = 0, t = 0;
        q[t++] = s;
        bool vis[MX] = {false}; vis[s] = true;
        while (h < t) {
            int v = q[h++];
            order[cnt++] = v;
            for (int k = 0; k < degP[v]; k++) {
                int w = adj[v][k];
                if (!vis[w]) { vis[w] = true; q[t++] = w; }
                if (distG[s][w] == distG[s][v] + 1) sigma[w] += sigma[v];
            }
        }
        for (int i = cnt - 1; i >= 0; i--) {
            int w = order[i];
            for (int k = 0; k < degP[w]; k++) {
                int v = adj[w][k];
                if (distG[s][w] == distG[s][v] + 1 && sigma[w] > 0) {
                    delta[v] += (sigma[v] / sigma[w]) * (1.0 + delta[w]);
                }
            }
            if (w != s) btw[w] += delta[w];
        }
    }
    double maxBtw = 1.0;
    for (int i = 0; i < N; i++) if (btw[i] > maxBtw) maxBtw = btw[i];

    for (int i = 0; i < N; i++) {
        btwNorm[i] = btw[i] / maxBtw;
        dynMass[i] = 1.0 + 0.06 * degP[i] + 0.45 * btwNorm[i];
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    if (!(cin >> N >> E)) return 0;
    memset(degP, 0, sizeof(degP));
    for (int i = 0; i < E; i++) {
        int a, b; cin >> a >> b;
        bool dup = false;
        for (int k = 0; k < degP[a]; k++) if (adj[a][k] == b) dup = true;
        if (!dup) {
            adj[a][degP[a]++] = b;
            adj[b][degP[b]++] = a;
        }
    }
    precomputeGraph();

    for (TURN = 1;; TURN++) {
        St s;
        Clock::time_point t0;
        int canIn[MX];
        for (int i = 0; i < N; i++) {
            int u0, t0i, u1, t1i, c;
            if (!(cin >> u0)) return 0;
            if (i == 0) t0 = Clock::now();
            cin >> t0i >> u1 >> t1i >> c;
            s.u[0][i] = (int16_t)u0; s.tol[0][i] = (int8_t)t0i;
            s.u[1][i] = (int16_t)u1; s.tol[1][i] = (int8_t)t1i;
            canIn[i] = c;
        }
        double budget = (TURN == 1) ? 420.0 : 28.0;
        Mv act = decide(s, t0, budget);

        int fallback = 0;
        for (int i = 0; i < N; i++) if (canIn[i]) { fallback = i; break; }
        for (int k = 0; k < 5; k++) {
            int p = act.a[k];
            if (p < 0 || p >= N) p = fallback;
            cout << p << '\n';
        }
        if (act.sp >= 0 && act.sp < N) cout << (int)act.sp << '\n';
        else cout << "NONE\n";
        cout.flush();
    }
    return 0;
}
