// alioukun v5 (C++) : Recherche hybride (combinatoire exhaustive + hill climbing) + Double reponse mutuelle (Nash 2-pass)
// + Potentiel gravitationnel sur graphe pondere par la centralite de Brandes (detection automatique des ponts et hubs).
//
// Changements par rapport a v4 :
// - Double raffinement mutuel (adversaire -> nous -> adversaire raffine -> nous raffines) pour anticiper les pieges tactiques
//   et courses aux armements (corrige les defaites contre les hill-climbers purs comme simply_ablaye v3).
// - Evaluation d'attrition de prochain tour : penalise les planetes controlees avec 1 seule unite encerclees par l'ennemi.
// - Budget temps resserre a 28 ms (au lieu de 32 ms) + verification stricte dans toutes les boucles pour 0 timeout serveur.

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
static double massP[MX];
static double gravK[MX]; // 4.0 / (1 + d)^2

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

// Exact 1-turn step (verified: placements -> control -> spreads -> control -> simultaneous erosion)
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

#ifndef W_GRAV
#define W_GRAV 3.4
#endif
#ifndef W_VOR
#define W_VOR 1.4
#endif
#ifndef W_REACH
#define W_REACH 1.0
#endif

// Evaluate resulting state after simulating current turn from player `pl`'s perspective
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

    int dm[MX], dop[MX];
    bfsOwned(own, pl, dm);
    bfsOwned(own, op, dop);
    double timeScale = min(1.0, turnsLeft / 9.0);

    for (int i = 0; i < N; i++) {
        int um = s.u[pl][i], uo = s.u[op][i];
        int dg = degP[i];
        if (own[i] == -1) {
            double gm = (dm[i] <= turnsLeft && dm[i] < MX) ? gravK[dm[i]] : 0.0;
            double go = (dop[i] <= turnsLeft && dop[i] < MX) ? gravK[dop[i]] : 0.0;
            v += timeScale * massP[i] * (W_GRAV * (gm - go));
            if (dm[i] < dop[i] && dm[i] <= turnsLeft) v += timeScale * W_VOR * massP[i];
            else if (dop[i] < dm[i] && dop[i] <= turnsLeft) v -= timeScale * W_VOR * massP[i];

            bool rm = (um > 0), ro = (uo > 0);
            for (int k = 0; k < dg; k++) {
                int w = own[adj[i][k]];
                if (w == pl) rm = true;
                else if (w == op) ro = true;
            }
            if (rm && s.tol[pl][i] > 0) v += W_REACH * massP[i];
            if (ro && s.tol[op][i] > 0) v -= W_REACH * massP[i];
        } else if (own[i] == pl) {
            int d = um - uo;
            bool front = (uo > 0);
            int opAdj = 0, myAdj = 0;
            for (int k = 0; k < dg; k++) {
                int w = own[adj[i][k]];
                if (w != pl) front = true;
                if (w == op) opAdj++;
                else if (w == pl) myAdj++;
            }
            // Next-turn erosion awareness: if opAdj > myAdj and d == 1, planet is fragile!
            if (opAdj > myAdj && d == 1) v -= 2.2 * massP[i];
            int cap = (front && s.tol[op][i] > 0) ? 4 : (opAdj > myAdj ? 3 : 1);
            v += 0.65 * min(d, cap);
            if (front) v += 0.22 * s.tol[pl][i];
            if (turnsLeft > 3) v += 0.35 * (massP[i] - 1.0); // holding bridges/hubs is strategic
        } else {
            int d = uo - um;
            bool front = (um > 0);
            int opAdj = 0, myAdj = 0;
            for (int k = 0; k < dg; k++) {
                int w = own[adj[i][k]];
                if (w != op) front = true;
                if (w == pl) myAdj++;
                else if (w == op) opAdj++;
            }
            if (myAdj > opAdj && d == 1) v += 2.2 * massP[i];
            int cap = (front && s.tol[pl][i] > 0) ? 4 : (myAdj > opAdj ? 3 : 1);
            v -= 0.65 * min(d, cap);
            if (front) v -= 0.22 * s.tol[op][i];
            if (turnsLeft > 3) v -= 0.35 * (massP[i] - 1.0);
        }
        if (um >= 5) {
            int targets = 0;
            for (int k = 0; k < dg; k++) if (own[adj[i][k]] != pl) targets++;
            v += 0.16 * targets;
        }
        if (uo >= 5) {
            int targets = 0;
            for (int k = 0; k < dg; k++) if (own[adj[i][k]] != op) targets++;
            v -= 0.16 * targets;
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
            double gain = (s.u[op][i] > s.u[pl][i] ? 2.0 : 1.0) * massP[i];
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
            double val = freeN * massP[i] + (s.u[pl][i] + add[i] > s.u[op][i] ? 1.0 : 0.0);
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

    int bestSp = -1, bestGain = 1;
    for (int i = 0; i < N; i++) {
        int mine = s.u[pl][i] + add[i];
        if (mine < 5) continue;
        int gain = 0, dg = degP[i];
        for (int k = 0; k < dg; k++) {
            int j = adj[i][k];
            int b = s.u[pl][j] + add[j], o = s.u[op][j];
            int before = b > o ? 1 : (o > b ? -1 : 0);
            int after = (b + 1) > o ? 1 : (o > (b + 1) ? -1 : 0);
            gain += after - before;
        }
        int oSelf = s.u[op][i];
        int selfBefore = mine > oSelf ? 1 : (oSelf > mine ? -1 : 0);
        int selfAfter = (mine - 5) > oSelf ? 1 : (oSelf > (mine - 5) ? -1 : 0);
        gain -= (selfBefore - selfAfter);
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
            gain += (after - before) * massP[j];
        }
        if (gain > bestGain) { bestGain = gain; best = i; }
    }
    if (best < 0) return greedyMove(s, pl, can);
    Mv m;
    for (int k = 0; k < 5; k++) m.a[k] = (int8_t)best;
    m.sp = (int8_t)best;
    return m;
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

static Mv searchMove(const St& s, int pl, const Mv* guesses, const double* gw, int nG,
                     const bool can[2][MX], int turnsLeft, Clock::time_point t0, double deadlineMs, int maxK,
                     const Mv* seedMv = nullptr) {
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
                p += w * massP[q] * gravK[distG[i][q]];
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
            v = (3.5 / max(1, need)) * (own[i] == op ? 2.0 : 1.0) * massP[i];
        }
        int dg = degP[i];
        for (int k = 0; k < dg; k++) {
            if (own[adj[i][k]] != pl) v += 0.35 * massP[adj[i][k]];
        }
        if (s.u[pl][i] + 5 >= 5 && dg >= 3) v += 0.25 * dg;
        v += 1.8 * (pot[i] / maxPot);
        cScore[i] = v;
    }

    Mv best = greedyMove(s, pl, can);
    if (nR == 0) {
        double bestV = scoreAgainst(s, pl, best, guesses, gw, nG, can, turnsLeft);
        for (int i = 0; i < N; i++) {
            if (s.u[pl][i] >= 5) {
                Mv m = best; m.sp = (int8_t)i;
                double v = scoreAgainst(s, pl, m, guesses, gw, nG, can, turnsLeft);
                if (v > bestV) { bestV = v; best = m; }
            }
        }
        return best;
    }

    vector<int> sortedR(reach, reach + nR);
    sort(sortedR.begin(), sortedR.end(), [&](int x, int y) { return cScore[x] > cScore[y]; });

    double bestV = scoreAgainst(s, pl, best, guesses, gw, nG, can, turnsLeft);
    if (seedMv != nullptr) {
        double vs = scoreAgainst(s, pl, *seedMv, guesses, gw, nG, can, turnsLeft);
        if (vs > bestV) { bestV = vs; best = *seedMv; }
    }
    Mv stSp = stackSpreadMove(s, pl, can);
    {
        double v = scoreAgainst(s, pl, stSp, guesses, gw, nG, can, turnsLeft);
        if (v > bestV) { bestV = v; best = stSp; }
    }

    for (int i : sortedR) {
        if (elapsed() > deadlineMs) return best;
        Mv m;
        for (int k = 0; k < 5; k++) m.a[k] = (int8_t)i;
        m.sp = -1;
        double v = scoreAgainst(s, pl, m, guesses, gw, nG, can, turnsLeft);
        if (v > bestV) { bestV = v; best = m; }
        if (s.u[pl][i] + 5 >= 5 && degP[i] >= 2) {
            m.sp = (int8_t)i;
            double vs = scoreAgainst(s, pl, m, guesses, gw, nG, can, turnsLeft);
            if (vs > bestV) { bestV = vs; best = m; }
        }
    }

    int baseSpreads[MX], nBaseSp = 0;
    for (int i = 0; i < N; i++) if (s.u[pl][i] >= 5) baseSpreads[nBaseSp++] = i;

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

            double v = scoreAgainst(s, pl, act, guesses, gw, nG, can, turnsLeft);
            if (v > bestV) { bestV = v; best = act; }

            for (int b = 0; b < nBaseSp; b++) {
                act.sp = (int8_t)baseSpreads[b];
                double vs = scoreAgainst(s, pl, act, guesses, gw, nG, can, turnsLeft);
                if (vs > bestV) { bestV = vs; best = act; }
            }
            int touched[5] = {p0, p1, p2, p3, p4};
            for (int t = 0; t < 5; t++) {
                int pt = touched[t];
                if (t > 0 && pt == touched[t - 1]) continue;
                if (s.u[pl][pt] < 5 && s.u[pl][pt] + add[pt] >= 5) {
                    act.sp = (int8_t)pt;
                    double vs = scoreAgainst(s, pl, act, guesses, gw, nG, can, turnsLeft);
                    if (vs > bestV) { bestV = vs; best = act; }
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
        if (v >= curV - 1e-9) {
            curV = v; cur = m;
            if (v > bestV + 1e-9) { bestV = v; best = m; }
        }
    }
    return best;
}

static Mv decide(const St& s, Clock::time_point t0, double budgetMs) {
    bool can[2][MX];
    computeCan(s, can);
    int turnsLeft = N - TURN;

    Mv myG = greedyMove(s, 0, can);
    Mv mySS = stackSpreadMove(s, 0, can);
    Mv oppG = greedyMove(s, 1, can);
    Mv oppSS = stackSpreadMove(s, 1, can);

    // Pass 1: opponent predicts our heuristics and finds best response
    Mv myInit[2] = {myG, mySS};
    double myInitW[2] = {0.5, 0.5};
    Mv opp1 = searchMove(s, 1, myInit, myInitW, 2, can, turnsLeft, t0, budgetMs * 0.20, 7);

    // Pass 2: we find best response against {opp1, oppG, oppSS}
    Mv oppGuesses1[3] = {opp1, oppG, oppSS};
    double oppGW1[3] = {0.55, 0.25, 0.20};
    int maxK = (TURN == 1) ? 10 : 8;
    Mv my1 = searchMove(s, 0, oppGuesses1, oppGW1, 3, can, turnsLeft, t0, budgetMs * 0.62, maxK);

    // Pass 3: opponent counter-adapts to our actual move `my1`!
    Mv myRef[2] = {my1, myG};
    double myRefW[2] = {0.75, 0.25};
    Mv opp2 = searchMove(s, 1, myRef, myRefW, 2, can, turnsLeft, t0, budgetMs * 0.78, 6, &opp1);

    // Pass 4: final optimization against {opp2, opp1, oppG, oppSS}, seeded with `my1`
    Mv oppGuesses2[4] = {opp2, opp1, oppG, oppSS};
    double oppGW2[4] = {0.45, 0.30, 0.15, 0.10};
    return searchMove(s, 0, oppGuesses2, oppGW2, 4, can, turnsLeft, t0, budgetMs, 0, &my1);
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
        massP[i] = 1.0 + 0.06 * degP[i] + 0.45 * (btw[i] / maxBtw);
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
        double budget = (TURN == 1) ? 400.0 : 28.0;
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
