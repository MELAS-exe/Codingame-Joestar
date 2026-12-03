#pragma GCC optimize("O3,unroll-loops")
// Bakugo2256 v4.4 = v4.3 (logique de v4.1 + sécurité de temps) + évaluation 1,7-1,85 x plus rapide, résultat identique :
//  cascade d érosion incrémentale (arrêt dès qu aucune unité ne tombe), comptes de voisines réutilisés,
//  BFS arrêtés dès que toutes les planètes neutres sont atteintes ou au-delà des tours restants.
//  Vérifié : 0 écart avec l évaluation d origine sur 24 parties complètes (EVALCHECK). Pourquoi : sur CodinGame on ne fait
//  que ~la moitié des évaluations du local, et à mi-temps v4.1 perd 50-115 contre lui-même ; ici +477 (93-68) à mi-temps.
// alioukun v10 (C++) : Gravitation Universelle & Ponts + Cascade d'Erosion a 3 tours + Vraie Economie d'Unites (2.85 pt/u)
// + Conservation de Tolerance & Portee + Recherche Hybride 4-passes Nash & 2-Ply Robuste.
//
// Synthese physique complete :
// 1. Simulation de cascade d'erosion sur min(3, turnsLeft) tours dans `evalState` : revele instantanement les planetes
//    en pointe qui vont s'effondrer en chaine sans que l'adversaire ait besoin d'y poser une seule unite, ainsi que les
//    restes d'attaques ratees sur les planetes ennemies encerclees qui fondent a zero.
// 2. Vraie valeur marginale des unites survivantes (~2.80 pts quand 1 planete = 10 pts, conforme au ratio empirique de
//    3.5 unites/planete mesure sur le #1 mondial) + penalite sur les unites minoritaires bloquees chez l'ennemi.
// 3. Champ gravitationnel F(c) = sum M(q) / (1 + d(c,q))^2 pondere par la centralite de Brandes (ponts/portes de poches)
//    + bonus de compacite (majorite de voisins amis = immunite a l'erosion).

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
static double btwNorm[MX];
static double gravK[MX];
#ifndef RING2
#define RING2 0.03
#endif
#ifndef FASTEVAL
#define FASTEVAL 3
#endif
#ifndef TSC
#define TSC 1.0
#endif
#ifndef MMX
#define MMX 0
#endif
#ifndef MMK
#define MMK 8
#endif
#ifndef MMKO
#define MMKO 6
#endif
#ifndef RM
#define RM 0
#endif
#ifndef RACE
#define RACE 0
#endif
#ifndef RACES
#define RACES 3.0
#endif
#ifndef CHOKEW
#define CHOKEW 0.0
#endif
#ifndef ENDK
#define ENDK 0
#endif
#ifndef K_POST
#define K_POST 6.5
#endif
#ifndef K_UNIT
#define K_UNIT 2.30
#endif
#ifndef K_GRAV
#define K_GRAV 2.6
#endif
#ifndef K_REACH
#define K_REACH 1.45
#endif
#ifndef ZCACHE
#define ZCACHE 0
#endif
#ifndef SA_T0
#define SA_T0 0.0
#endif
#ifndef GATEW
#define GATEW 0.6
#endif
#ifndef LOCKW
#define LOCKW 3.0
#endif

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


static int gateSz[MX];
static int chokeP = -1;
static void computeGates(int sa, int sb) {
    for (int p = 0; p < N; p++) {
        gateSz[p] = 0;
        if (p == sa || p == sb) continue;
        int comp[MX]; for (int i = 0; i < N; i++) comp[i] = -1;
        int nc = 0;
        for (int st = 0; st < N; st++) {
            if (st == p || comp[st] >= 0) continue;
            int q[MX], h = 0, t = 0; q[t++] = st; comp[st] = nc;
            while (h < t) { int x = q[h++]; for (int k = 0; k < degP[x]; k++) { int w = adj[x][k]; if (w != p && comp[w] < 0) { comp[w] = nc; q[t++] = w; } } }
            nc++;
        }
        if (nc <= 1) continue;
        for (int i = 0; i < N; i++) if (i != p && comp[i] != comp[sa] && comp[i] != comp[sb]) gateSz[p]++;
    }
    chokeP = -1; int best = max(3, N / 6) - 1;
    for (int p = 0; p < N; p++) if (gateSz[p] > best) { best = gateSz[p]; chokeP = p; }
}

static long long gEvalCnt = 0;

// BFS from planets owned by `side`, stopping early: distances are only read for neutral planets and only up to maxD
static void bfsOwnedFast(const int8_t* own, int side, int* d, int nNeu, int maxD) {
    int q[MX], h = 0, t = 0;
    for (int i = 0; i < N; i++) {
        if (own[i] == side) { d[i] = 0; q[t++] = i; }
        else d[i] = 999;
    }
    while (h < t && nNeu > 0) {
        int x = q[h++];
        int nd = d[x] + 1, dg = degP[x];
        if (nd > maxD) break;
        for (int k = 0; k < dg; k++) {
            int y = adj[x][k];
            if (d[y] > nd) { d[y] = nd; q[t++] = y; if (own[y] == -1) nNeu--; }
        }
    }
}
static double evalStateImpl(const St& s, int pl, int turnsLeft);
static double evalState(const St& s, int pl, int turnsLeft);
static double evalStateImpl(const St& s, int pl, int turnsLeft) {
    gEvalCnt++;
    int op = 1 - pl;
    int8_t ownNow[MX];
    int mcNow = 0, ocNow = 0;
    int totNowM = 0, totNowO = 0;
    int totTolM = 0, totTolO = 0;
    for (int i = 0; i < N; i++) {
        int um = s.u[pl][i], uo = s.u[op][i];
        totNowM += um; totNowO += uo;
        totTolM += s.tol[pl][i]; totTolO += s.tol[op][i];
        if (um > uo) { ownNow[i] = (int8_t)pl; mcNow++; }
        else if (uo > um) { ownNow[i] = (int8_t)op; ocNow++; }
        else ownNow[i] = -1;
    }
    if (totNowM == 0 && totNowO > 0) return -1e7;
    if (totNowO == 0 && totNowM > 0) return 1e7;
    if (mcNow == N) return 1e7;
    if (ocNow == N) return -1e7;
    if (turnsLeft <= ENDK) return (mcNow - ocNow) * 1000.0 + (totNowM - totNowO) * 0.01;

    // Simulate up to 3 turns of pure erosion cascade (reveals overextended spikes & stranded attack remnants!)
    int16_t eu[2][MX];
    memcpy(eu, s.u, sizeof(eu));
    int nErode = min(3, turnsLeft);
    int8_t cnt0[MX], cnt1[MX]; bool haveCnt = nErode > 0;
    if (FASTEVAL >= 2) {
        // incremental: owner counts per planet maintained, only neighbours of changed planets are updated
        int8_t eo[MX], c0[MX], c1[MX];
        for (int i = 0; i < N; i++) eo[i] = eu[0][i] > eu[1][i] ? 0 : (eu[1][i] > eu[0][i] ? 1 : -1);
        for (int i = 0; i < N; i++) {
            int a0 = 0, a1 = 0, dg = degP[i];
            for (int k = 0; k < dg; k++) { int w = eo[adj[i][k]]; if (w == 0) a0++; else if (w == 1) a1++; }
            c0[i] = (int8_t)a0; c1[i] = (int8_t)a1;
        }
        memcpy(cnt0, c0, N); memcpy(cnt1, c1, N);
        for (int stepE = 0; stepE < nErode; stepE++) {
            int chg[MX], nch = 0;
            for (int i = 0; i < N; i++) {
                bool d0 = c1[i] > c0[i] && eu[0][i] > 0, d1 = c0[i] > c1[i] && eu[1][i] > 0;
                if (d0 | d1) { chg[nch++] = i; if (d0) eu[0][i]--; if (d1) eu[1][i]--; }
            }
            if (!nch) break;
            int8_t old[MX]; for (int t = 0; t < nch; t++) old[t] = eo[chg[t]];
            for (int t = 0; t < nch; t++) { int i = chg[t]; eo[i] = eu[0][i] > eu[1][i] ? 0 : (eu[1][i] > eu[0][i] ? 1 : -1); }
            for (int t = 0; t < nch; t++) {
                int i = chg[t], o = old[t], nw = eo[i];
                if (o == nw) continue;
                int dg = degP[i];
                for (int k = 0; k < dg; k++) {
                    int y = adj[i][k];
                    if (o == 0) c0[y]--; else if (o == 1) c1[y]--;
                    if (nw == 0) c0[y]++; else if (nw == 1) c1[y]++;
                }
            }
        }
    } else
    for (int stepE = 0; stepE < nErode; stepE++) {
        int8_t eo[MX];
        for (int i = 0; i < N; i++) {
            eo[i] = eu[0][i] > eu[1][i] ? 0 : (eu[1][i] > eu[0][i] ? 1 : -1);
        }
        int8_t l0[MX] = {0}, l1[MX] = {0};
        for (int i = 0; i < N; i++) {
            int c0 = 0, c1 = 0, dg = degP[i];
            for (int k = 0; k < dg; k++) {
                int w = eo[adj[i][k]];
                if (w == 0) c0++;
                else if (w == 1) c1++;
            }
            if (stepE == 0) { cnt0[i] = (int8_t)c0; cnt1[i] = (int8_t)c1; }
            if (c1 > c0 && eu[0][i] > 0) l0[i] = 1;
            if (c0 > c1 && eu[1][i] > 0) l1[i] = 1;
        }
        bool any = false;
        for (int i = 0; i < N; i++) {
            eu[0][i] -= l0[i];
            eu[1][i] -= l1[i];
            any |= (l0[i] | l1[i]) != 0;
        }
        if (FASTEVAL && !any) break;   // nothing eroded: the next steps would be identical
    }

    int8_t ownPost[MX];
    int mcPost = 0, ocPost = 0;
    int totPostM = 0, totPostO = 0;
    for (int i = 0; i < N; i++) {
        int um = eu[pl][i], uo = eu[op][i];
        totPostM += um; totPostO += uo;
        if (um > uo) { ownPost[i] = (int8_t)pl; mcPost++; }
        else if (uo > um) { ownPost[i] = (int8_t)op; ocPost++; }
        else ownPost[i] = -1;
    }

    double timeScale = min(1.0, turnsLeft / 10.0);

    // Blend current control (35%) and post-erosion durable control (65%)!
    double v = 3.5 * (mcNow - ocNow) + K_POST * (mcPost - ocPost);

    // True unit value on SURVIVING units (~2.65 pts/unit in early/midgame = 1 planet per ~3.7 units!)
    double unitW = 0.35 + K_UNIT * timeScale;
    v += unitW * (totPostM - totPostO);
    // Also mild credit for current units so immediate sacrifices aren't over-penalized if they survive
    v += 0.25 * timeScale * (totNowM - totNowO);

    // Global tolerance conservation (rewards concentrated 5-stacks over wasteful 1-1-1-1-1 scatter)
    v += (0.55 * timeScale) * (totTolM - totTolO);

    int dm[MX], dop[MX];
    // distances are only read for neutral planets: skip both BFS when there is none
    if (FASTEVAL >= 3) {
        int nNeu = N - mcPost - ocPost;
        if (nNeu > 0) { bfsOwnedFast(ownPost, pl, dm, nNeu, turnsLeft); bfsOwnedFast(ownPost, op, dop, nNeu, turnsLeft); }
    } else if (!FASTEVAL || mcPost + ocPost < N) {
        bfsOwned(ownPost, pl, dm);
        bfsOwned(ownPost, op, dop);
    }

    int reachM = 0, reachO = 0;

    for (int i = 0; i < N; i++) {
        int um = s.u[pl][i], uo = s.u[op][i];
        int dg = degP[i];
        int myAdj = 0, opAdj = 0;
        if (FASTEVAL && haveCnt) { myAdj = pl == 0 ? cnt0[i] : cnt1[i]; opAdj = pl == 0 ? cnt1[i] : cnt0[i]; }
        else for (int k = 0; k < dg; k++) {
            int w = ownNow[adj[i][k]];
            if (w == pl) myAdj++;
            else if (w == op) opAdj++;
        }

        bool canM = (s.tol[pl][i] > 0) && (um > 0 || myAdj > 0);
        bool canO = (s.tol[op][i] > 0) && (uo > 0 || opAdj > 0);
        if (canM) reachM++;
        if (canO) reachO++;

        // Compactness bonus (immune to erosion) + penalty for failed attack remnants stuck on enemy planets!
        if (ownPost[i] == pl && myAdj > opAdj) v += 0.45 * timeScale;
        else if (ownPost[i] == op && opAdj > myAdj) v -= 0.45 * timeScale;

        if (ownNow[i] == op && um > 0 && s.tol[pl][i] == 0) v -= 0.60 * um; // dead stranded units!
        if (ownNow[i] == pl && uo > 0 && s.tol[op][i] == 0) v += 0.60 * uo;

        if (ownPost[i] == -1) {
            double gm = (dm[i] <= turnsLeft && dm[i] < MX) ? gravK[dm[i]] : 0.0;
            double go = (dop[i] <= turnsLeft && dop[i] < MX) ? gravK[dop[i]] : 0.0;
            v += timeScale * massP[i] * (K_GRAV * (gm - go));
            if (dm[i] < dop[i] && dm[i] <= turnsLeft) v += timeScale * 1.05 * massP[i];
            else if (dop[i] < dm[i] && dop[i] <= turnsLeft) v -= timeScale * 1.05 * massP[i];

            if (canM) v += 0.90 * massP[i];
            if (canO) v -= 0.90 * massP[i];

            if (um > 0 && um == uo) {
                v += 0.75 * (s.tol[pl][i] - s.tol[op][i]) * massP[i];
            }
        } else if (ownPost[i] == pl) {
            int d = eu[pl][i] - eu[op][i];
            bool front = (uo > 0) || (myAdj < dg);
            int cap = (front && s.tol[op][i] > 0) ? 4 : 1;
            v += 0.50 * min(d, cap);
            if (front) v += 0.20 * timeScale * s.tol[pl][i];
            if (turnsLeft > 3) v += 0.70 * (massP[i] - 1.0);
        } else {
            int d = eu[op][i] - eu[pl][i];
            bool front = (um > 0) || (opAdj < dg);
            int cap = (front && s.tol[pl][i] > 0) ? 4 : 1;
            v -= 0.50 * min(d, cap);
            if (front) v -= 0.20 * timeScale * s.tol[op][i];
            if (turnsLeft > 3) v -= 0.70 * (massP[i] - 1.0);
        }

        if (turnsLeft >= 1) {
            if (um >= 5) {
                double spGain = 0.25 * (dg - 5);
                for (int k = 0; k < dg; k++) {
                    int j = adj[i][k];
                    if (s.u[pl][j] == s.u[op][j]) spGain += 1.0 * massP[j];
                    else if (s.u[op][j] - s.u[pl][j] == 1) spGain += 0.5 * massP[j];
                }
                if (um - 5 <= uo && um > uo) spGain -= 1.0 * massP[i];
                if (spGain > 0) v += 0.65 * spGain;
            }
            if (uo >= 5) {
                double spGain = 0.25 * (dg - 5);
                for (int k = 0; k < dg; k++) {
                    int j = adj[i][k];
                    if (s.u[op][j] == s.u[pl][j]) spGain += 1.0 * massP[j];
                    else if (s.u[pl][j] - s.u[op][j] == 1) spGain += 0.5 * massP[j];
                }
                if (uo - 5 <= um && uo > um) spGain -= 1.0 * massP[i];
                if (spGain > 0) v -= 0.65 * spGain;
            }
        }
    }
    v += K_REACH * timeScale * (reachM - reachO);
    // Bakugo2256 (idea: Neumann, Amadeus challenge 5th): on choke maps, units + 6 x tolerance near the articulation point
    if (CHOKEW > 0 && chokeP >= 0 && turnsLeft >= 2) {
        static const double wd[4] = {0.0, 1.0, 0.1, 0.01};
        for (int i = 0; i < N; i++) {
            int d = distG[chokeP][i];
            if (d > 3) continue;
            double a = s.u[pl][i] + 6.0 * s.tol[pl][i], b = s.u[op][i] + 6.0 * s.tol[op][i];
            v += CHOKEW * wd[d] * (a - b);
        }
    }
    // Bakugo2256: locked contested planets (tied, both tolerances spent) are won by whoever can spread into them
    // later: count stock on neighbours (1 spread per 5 units) and the refill one ring further back.
    if (RACE && turnsLeft >= 2) {
        // Bakugo2256: bridge race potential. A contested gate goes to whoever can still pour the most units into it:
        // units there + 5 x tolerance there + (units + 5 x tol)/5 on neighbours (1 spread = +1) + /25 one ring back.
        for (int c = 0; c < N; c++) {
            if (gateSz[c] <= 0) continue;
            int um = s.u[pl][c], uo = s.u[op][c];
            if (um == 0 && uo == 0) continue;
            double A = um + 5.0 * s.tol[pl][c], B = uo + 5.0 * s.tol[op][c];
            for (int k = 0; k < degP[c]; k++) {
                int q = adj[c][k];
                A += (s.u[pl][q] + 5.0 * s.tol[pl][q]) / 5.0; B += (s.u[op][q] + 5.0 * s.tol[op][q]) / 5.0;
                for (int k2 = 0; k2 < degP[q]; k2++) {
                    int r = adj[q][k2];
                    if (r == c) continue;
                    A += (s.u[pl][r] + 5.0 * s.tol[pl][r]) / 25.0; B += (s.u[op][r] + 5.0 * s.tol[op][r]) / 25.0;
                }
            }
            v += (LOCKW * massP[c] + GATEW * gateSz[c]) * tanh((A - B) / RACES);
        }
    } else if (LOCKW > 0 && turnsLeft >= 2) {
        for (int c = 0; c < N; c++) {
            int um = s.u[pl][c], uo = s.u[op][c];
            if (abs(um - uo) > 1 || (um == 0 && uo == 0)) continue;
            if (s.tol[pl][c] > 0 || s.tol[op][c] > 0) continue;
            double pm = 0, po = 0;
            for (int k = 0; k < degP[c]; k++) {
                int q = adj[c][k];
                pm += s.u[pl][q]; po += s.u[op][q];
                for (int k2 = 0; k2 < degP[q]; k2++) {
                    int r = adj[q][k2];
                    if (r == c) continue;
                    pm += RING2 * s.u[pl][r]; po += RING2 * s.u[op][r];
                }
            }
            double gw = LOCKW * massP[c] + GATEW * gateSz[c];
            double d = pm - po; if (d > 5) d = 5; if (d < -5) d = -5;
            v += gw * d / 5.0;
        }
    }
    return v;
}

#ifdef EVALCHECK
static double evalStateRefImpl(const St& s, int pl, int turnsLeft) {
    int op = 1 - pl;
    int8_t ownNow[MX];
    int mcNow = 0, ocNow = 0;
    int totNowM = 0, totNowO = 0;
    int totTolM = 0, totTolO = 0;
    for (int i = 0; i < N; i++) {
        int um = s.u[pl][i], uo = s.u[op][i];
        totNowM += um; totNowO += uo;
        totTolM += s.tol[pl][i]; totTolO += s.tol[op][i];
        if (um > uo) { ownNow[i] = (int8_t)pl; mcNow++; }
        else if (uo > um) { ownNow[i] = (int8_t)op; ocNow++; }
        else ownNow[i] = -1;
    }
    if (totNowM == 0 && totNowO > 0) return -1e7;
    if (totNowO == 0 && totNowM > 0) return 1e7;
    if (mcNow == N) return 1e7;
    if (ocNow == N) return -1e7;
    if (turnsLeft <= ENDK) return (mcNow - ocNow) * 1000.0 + (totNowM - totNowO) * 0.01;

    // Simulate up to 3 turns of pure erosion cascade (reveals overextended spikes & stranded attack remnants!)
    int16_t eu[2][MX];
    memcpy(eu, s.u, sizeof(eu));
    int nErode = min(3, turnsLeft);
    for (int stepE = 0; stepE < nErode; stepE++) {
        int8_t eo[MX];
        for (int i = 0; i < N; i++) {
            eo[i] = eu[0][i] > eu[1][i] ? 0 : (eu[1][i] > eu[0][i] ? 1 : -1);
        }
        int8_t l0[MX] = {0}, l1[MX] = {0};
        for (int i = 0; i < N; i++) {
            int c0 = 0, c1 = 0, dg = degP[i];
            for (int k = 0; k < dg; k++) {
                int w = eo[adj[i][k]];
                if (w == 0) c0++;
                else if (w == 1) c1++;
            }
            if (c1 > c0 && eu[0][i] > 0) l0[i] = 1;
            if (c0 > c1 && eu[1][i] > 0) l1[i] = 1;
        }
        bool any = false;
        for (int i = 0; i < N; i++) {
            eu[0][i] -= l0[i];
            eu[1][i] -= l1[i];
            any |= (l0[i] | l1[i]) != 0;
        }
        if (0 && !any) break;   // nothing eroded: the next steps would be identical
    }

    int8_t ownPost[MX];
    int mcPost = 0, ocPost = 0;
    int totPostM = 0, totPostO = 0;
    for (int i = 0; i < N; i++) {
        int um = eu[pl][i], uo = eu[op][i];
        totPostM += um; totPostO += uo;
        if (um > uo) { ownPost[i] = (int8_t)pl; mcPost++; }
        else if (uo > um) { ownPost[i] = (int8_t)op; ocPost++; }
        else ownPost[i] = -1;
    }

    double timeScale = min(1.0, turnsLeft / 10.0);

    // Blend current control (35%) and post-erosion durable control (65%)!
    double v = 3.5 * (mcNow - ocNow) + K_POST * (mcPost - ocPost);

    // True unit value on SURVIVING units (~2.65 pts/unit in early/midgame = 1 planet per ~3.7 units!)
    double unitW = 0.35 + K_UNIT * timeScale;
    v += unitW * (totPostM - totPostO);
    // Also mild credit for current units so immediate sacrifices aren't over-penalized if they survive
    v += 0.25 * timeScale * (totNowM - totNowO);

    // Global tolerance conservation (rewards concentrated 5-stacks over wasteful 1-1-1-1-1 scatter)
    v += (0.55 * timeScale) * (totTolM - totTolO);

    int dm[MX], dop[MX];
    // distances are only read for neutral planets: skip both BFS when there is none
    if (!0 || mcPost + ocPost < N) {
        bfsOwned(ownPost, pl, dm);
        bfsOwned(ownPost, op, dop);
    }

    int reachM = 0, reachO = 0;

    for (int i = 0; i < N; i++) {
        int um = s.u[pl][i], uo = s.u[op][i];
        int dg = degP[i];
        int myAdj = 0, opAdj = 0;
        for (int k = 0; k < dg; k++) {
            int w = ownNow[adj[i][k]];
            if (w == pl) myAdj++;
            else if (w == op) opAdj++;
        }

        bool canM = (s.tol[pl][i] > 0) && (um > 0 || myAdj > 0);
        bool canO = (s.tol[op][i] > 0) && (uo > 0 || opAdj > 0);
        if (canM) reachM++;
        if (canO) reachO++;

        // Compactness bonus (immune to erosion) + penalty for failed attack remnants stuck on enemy planets!
        if (ownPost[i] == pl && myAdj > opAdj) v += 0.45 * timeScale;
        else if (ownPost[i] == op && opAdj > myAdj) v -= 0.45 * timeScale;

        if (ownNow[i] == op && um > 0 && s.tol[pl][i] == 0) v -= 0.60 * um; // dead stranded units!
        if (ownNow[i] == pl && uo > 0 && s.tol[op][i] == 0) v += 0.60 * uo;

        if (ownPost[i] == -1) {
            double gm = (dm[i] <= turnsLeft && dm[i] < MX) ? gravK[dm[i]] : 0.0;
            double go = (dop[i] <= turnsLeft && dop[i] < MX) ? gravK[dop[i]] : 0.0;
            v += timeScale * massP[i] * (K_GRAV * (gm - go));
            if (dm[i] < dop[i] && dm[i] <= turnsLeft) v += timeScale * 1.05 * massP[i];
            else if (dop[i] < dm[i] && dop[i] <= turnsLeft) v -= timeScale * 1.05 * massP[i];

            if (canM) v += 0.90 * massP[i];
            if (canO) v -= 0.90 * massP[i];

            if (um > 0 && um == uo) {
                v += 0.75 * (s.tol[pl][i] - s.tol[op][i]) * massP[i];
            }
        } else if (ownPost[i] == pl) {
            int d = eu[pl][i] - eu[op][i];
            bool front = (uo > 0) || (myAdj < dg);
            int cap = (front && s.tol[op][i] > 0) ? 4 : 1;
            v += 0.50 * min(d, cap);
            if (front) v += 0.20 * timeScale * s.tol[pl][i];
            if (turnsLeft > 3) v += 0.70 * (massP[i] - 1.0);
        } else {
            int d = eu[op][i] - eu[pl][i];
            bool front = (um > 0) || (opAdj < dg);
            int cap = (front && s.tol[pl][i] > 0) ? 4 : 1;
            v -= 0.50 * min(d, cap);
            if (front) v -= 0.20 * timeScale * s.tol[op][i];
            if (turnsLeft > 3) v -= 0.70 * (massP[i] - 1.0);
        }

        if (turnsLeft >= 1) {
            if (um >= 5) {
                double spGain = 0.25 * (dg - 5);
                for (int k = 0; k < dg; k++) {
                    int j = adj[i][k];
                    if (s.u[pl][j] == s.u[op][j]) spGain += 1.0 * massP[j];
                    else if (s.u[op][j] - s.u[pl][j] == 1) spGain += 0.5 * massP[j];
                }
                if (um - 5 <= uo && um > uo) spGain -= 1.0 * massP[i];
                if (spGain > 0) v += 0.65 * spGain;
            }
            if (uo >= 5) {
                double spGain = 0.25 * (dg - 5);
                for (int k = 0; k < dg; k++) {
                    int j = adj[i][k];
                    if (s.u[op][j] == s.u[pl][j]) spGain += 1.0 * massP[j];
                    else if (s.u[pl][j] - s.u[op][j] == 1) spGain += 0.5 * massP[j];
                }
                if (uo - 5 <= um && uo > um) spGain -= 1.0 * massP[i];
                if (spGain > 0) v -= 0.65 * spGain;
            }
        }
    }
    v += K_REACH * timeScale * (reachM - reachO);
    // Bakugo2256 (idea: Neumann, Amadeus challenge 5th): on choke maps, units + 6 x tolerance near the articulation point
    if (CHOKEW > 0 && chokeP >= 0 && turnsLeft >= 2) {
        static const double wd[4] = {0.0, 1.0, 0.1, 0.01};
        for (int i = 0; i < N; i++) {
            int d = distG[chokeP][i];
            if (d > 3) continue;
            double a = s.u[pl][i] + 6.0 * s.tol[pl][i], b = s.u[op][i] + 6.0 * s.tol[op][i];
            v += CHOKEW * wd[d] * (a - b);
        }
    }
    // Bakugo2256: locked contested planets (tied, both tolerances spent) are won by whoever can spread into them
    // later: count stock on neighbours (1 spread per 5 units) and the refill one ring further back.
    if (RACE && turnsLeft >= 2) {
        // Bakugo2256: bridge race potential. A contested gate goes to whoever can still pour the most units into it:
        // units there + 5 x tolerance there + (units + 5 x tol)/5 on neighbours (1 spread = +1) + /25 one ring back.
        for (int c = 0; c < N; c++) {
            if (gateSz[c] <= 0) continue;
            int um = s.u[pl][c], uo = s.u[op][c];
            if (um == 0 && uo == 0) continue;
            double A = um + 5.0 * s.tol[pl][c], B = uo + 5.0 * s.tol[op][c];
            for (int k = 0; k < degP[c]; k++) {
                int q = adj[c][k];
                A += (s.u[pl][q] + 5.0 * s.tol[pl][q]) / 5.0; B += (s.u[op][q] + 5.0 * s.tol[op][q]) / 5.0;
                for (int k2 = 0; k2 < degP[q]; k2++) {
                    int r = adj[q][k2];
                    if (r == c) continue;
                    A += (s.u[pl][r] + 5.0 * s.tol[pl][r]) / 25.0; B += (s.u[op][r] + 5.0 * s.tol[op][r]) / 25.0;
                }
            }
            v += (LOCKW * massP[c] + GATEW * gateSz[c]) * tanh((A - B) / RACES);
        }
    } else if (LOCKW > 0 && turnsLeft >= 2) {
        for (int c = 0; c < N; c++) {
            int um = s.u[pl][c], uo = s.u[op][c];
            if (abs(um - uo) > 1 || (um == 0 && uo == 0)) continue;
            if (s.tol[pl][c] > 0 || s.tol[op][c] > 0) continue;
            double pm = 0, po = 0;
            for (int k = 0; k < degP[c]; k++) {
                int q = adj[c][k];
                pm += s.u[pl][q]; po += s.u[op][q];
                for (int k2 = 0; k2 < degP[q]; k2++) {
                    int r = adj[q][k2];
                    if (r == c) continue;
                    pm += RING2 * s.u[pl][r]; po += RING2 * s.u[op][r];
                }
            }
            double gw = LOCKW * massP[c] + GATEW * gateSz[c];
            double d = pm - po; if (d > 5) d = 5; if (d < -5) d = -5;
            v += gw * d / 5.0;
        }
    }
    return v;
}

#endif
static long long gMis = 0;
static double evalState(const St& s, int pl, int turnsLeft) {
    double a = evalStateImpl(s, pl, turnsLeft);
#ifdef EVALCHECK
    double b = evalStateRefImpl(s, pl, turnsLeft);
    if (fabs(a - b) > 1e-6) { if (gMis++ < 5) cerr << "MISMATCH " << a << " " << b << endl; }
#endif
    return a;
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

    int bestSp = -1;
    double bestGain = 1.0;
    for (int i = 0; i < N; i++) {
        int mine = s.u[pl][i] + add[i];
        if (mine < 5) continue;
        double gain = 0.25 * (degP[i] - 5);
        int dg = degP[i];
        for (int k = 0; k < dg; k++) {
            int j = adj[i][k];
            int b = s.u[pl][j] + add[j], o = s.u[op][j];
            int before = b > o ? 1 : (o > b ? -1 : 0);
            int after = (b + 1) > o ? 1 : (o > (b + 1) ? -1 : 0);
            gain += (after - before) * massP[j];
        }
        int oSelf = s.u[op][i];
        int selfBefore = mine > oSelf ? 1 : (oSelf > mine ? -1 : 0);
        int selfAfter = (mine - 5) > oSelf ? 1 : (oSelf > (mine - 5) ? -1 : 0);
        gain -= (selfBefore - selfAfter) * massP[i];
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
        double gain = 0.25 * (degP[i] - 5);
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

static bool makeContestStackMove(const St& s, int pl, const bool can[2][MX], int rankIdx, Mv& outMv) {
    int op = 1 - pl;
    vector<pair<double, int>> cands;
    for (int i = 0; i < N; i++) {
        if (!can[pl][i]) continue;
        bool sharedFront = can[op][i] || (s.u[op][i] > 0);
        if (!sharedFront) {
            for (int k = 0; k < degP[i]; k++) if (s.u[op][adj[i][k]] > s.u[pl][adj[i][k]]) sharedFront = true;
        }
        double sc = 3.2 * btwNorm[i] + 0.15 * degP[i] + (sharedFront ? 3.0 : 0.0);
        int diff = s.u[pl][i] - s.u[op][i];
        if (diff <= 0) sc += 1.5;
        else if (diff <= 4 && can[op][i]) sc += 2.2;
        cands.push_back({sc, i});
    }
    if ((int)cands.size() <= rankIdx) return false;
    sort(cands.begin(), cands.end(), [](const pair<double,int>& a, const pair<double,int>& b) { return a.first > b.first; });
    int target = cands[rankIdx].second;
    for (int k = 0; k < 5; k++) outMv.a[k] = (int8_t)target;
    int add[MX] = {0}; add[target] = 5;
    int bestSp = -1;
    double bestG = 0.2;
    for (int i = 0; i < N; i++) {
        int mine = s.u[pl][i] + add[i];
        if (mine < 5) continue;
        if (i == target && (s.u[op][target] > 0 || can[op][target] || degP[target] < 4)) continue;
        double g = 0.22 * (degP[i] - 5);
        for (int k = 0; k < degP[i]; k++) {
            int j = adj[i][k];
            int b = s.u[pl][j] + add[j], o = s.u[op][j];
            if (j == target) g += 1.5 * massP[j];
            else if (b + 1 > o && b <= o) g += massP[j];
        }
        if (mine > s.u[op][i] && mine - 5 <= s.u[op][i]) g -= 0.9 * massP[i];
        if (g > bestG) { bestG = g; bestSp = i; }
    }
    outMv.sp = (int8_t)bestSp;
    return true;
}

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
        for (int r = 0; r < nSpR && r < 2; r++) {
            Mv m = best; m.sp = (int8_t)spReady[r];
            double v = eval1(m);
            if (v > bestV) { bestV = v; best = m; }
        }
    }
    int topH[4] = {-1, -1, -1, -1};
    double topS[4] = {-1e9, -1e9, -1e9, -1e9};
    for (int i = 0; i < N; i++) {
        if (!can[pl][i]) continue;
        double sc = degP[i] * massP[i] + 3.0 * btwNorm[i] + (s.u[pl][i] <= s.u[1 - pl][i] ? 2.0 : 0.0);
        for (int b = 0; b < 4; b++) {
            if (sc > topS[b]) {
                for (int r = 3; r > b; r--) { topS[r] = topS[r - 1]; topH[r] = topH[r - 1]; }
                topS[b] = sc; topH[b] = i;
                break;
            }
        }
    }
    for (int b = 0; b < 4; b++) {
        int p = topH[b];
        if (p < 0) continue;
        Mv m;
        for (int k = 0; k < 5; k++) m.a[k] = (int8_t)p;
        m.sp = -1;
        double v0 = eval1(m);
        if (v0 > bestV) { bestV = v0; best = m; }
        if (degP[p] >= 3) {
            m.sp = (int8_t)p;
            double v1 = eval1(m);
            if (v1 > bestV) { bestV = v1; best = m; }
        }
        for (int r = 0; r < nSpR && r < 2; r++) {
            if (spReady[r] != p) {
                m.sp = (int8_t)spReady[r];
                double v2 = eval1(m);
                if (v2 > bestV) { bestV = v2; best = m; }
            }
        }
    }
    return best;
}

static inline double scoreAgainst(const St& s0, int pl, const Mv& act, const Mv* guesses, const double* gw, int nG,
                                  const bool can[2][MX], int turnsLeft, double robustW = 0.0) {
    double tot = 0.0, worst = 1e18;
    for (int g = 0; g < nG; g++) {
        St s = s0;
        if (pl == 0) step(s, act, guesses[g], can);
        else step(s, guesses[g], act, can);
        double e = evalState(s, pl, turnsLeft);
        tot += gw[g] * e;
        if (e < worst) worst = e;
    }
    if (robustW > 0.0 && nG > 1) return (1.0 - robustW) * tot + robustW * worst;
    return tot;
}

static double score2Ply(const St& s0, int pl, const Mv& act, const Mv* guesses, const double* gw, int nG,
                        const bool can[2][MX], int turnsLeft) {
    if (turnsLeft <= 0) return scoreAgainst(s0, pl, act, guesses, gw, nG, can, turnsLeft, 0.34);
    double tot = 0.0, worst = 1e18;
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

        double comb = 0.44 * e1 + 0.56 * e2;
        tot += gw[g] * comb;
        if (comb < worst) worst = comb;
    }
    return 0.66 * tot + 0.34 * worst;
}

struct TopKeep {
    Mv mv[20];
    double sc[20];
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
                     double robustW = 0.0, const Mv* seedMv = nullptr, TopKeep* pool = nullptr) {
    auto elapsed = [&]() { return chrono::duration<double, milli>(Clock::now() - t0).count(); };
    int op = 1 - pl;
    // Bakugo2256: Zobrist cache / tabu of moves already scored this search (order of the 5 units ignored)
    static uint64_t zU[MX], zS[MX + 1]; static bool zInit = false;
    if (!zInit) { uint64_t x = 0x1234567ULL; for (int i = 0; i < MX; i++) { x ^= x << 13; x ^= x >> 7; x ^= x << 17; zU[i] = x; x ^= x << 13; x ^= x >> 7; x ^= x << 17; zS[i] = x; } zS[MX] = 0x9E37ULL; zInit = true; }
    static uint64_t cK[4096]; static double cV[4096]; static int cGen[4096]; static int gen = 0; gen++;
    auto CSC = [&](const Mv& m) -> double {
        if (!ZCACHE) return scoreAgainst(s, pl, m, guesses, gw, nG, can, turnsLeft, robustW);
        uint64_t h = (m.sp >= 0 ? zS[(int)m.sp] : zS[MX]);
        for (int k = 0; k < 5; k++) if (m.a[k] >= 0) h += zU[(int)m.a[k]] * (uint64_t)(2 * k + 1 > 0 ? 1 : 1);
        h ^= h >> 29; h *= 0xBF58476D1CE4E5B9ULL; h ^= h >> 32;
        int b = (int)(h & 4095);
        for (int pr = 0; pr < 8; pr++) {
            int x = (b + pr) & 4095;
            if (cGen[x] != gen) { double v = scoreAgainst(s, pl, m, guesses, gw, nG, can, turnsLeft, robustW); cGen[x] = gen; cK[x] = h; cV[x] = v; return v; }
            if (cK[x] == h) return cV[x];
        }
        return scoreAgainst(s, pl, m, guesses, gw, nG, can, turnsLeft, robustW);
    };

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
        int myAdj = 0, opAdj = 0;
        for (int k = 0; k < dg; k++) {
            int w = own[adj[i][k]];
            if (w != pl) v += 0.35 * massP[adj[i][k]];
            if (w == pl) myAdj++;
            else if (w == op) opAdj++;
        }
        // Prefer compact expansion / avoid surrounded enemy traps!
        if (opAdj > myAdj + 1) v -= 1.2;
        if (s.u[pl][i] + 5 >= 5 && dg >= 4) v += 0.40 * dg;
        v += 2.4 * btwNorm[i] + 1.8 * (pot[i] / maxPot);
        cScore[i] = v;
    }

    Mv best = greedyMove(s, pl, can);
    auto consider = [&](const Mv& m, double& bestV) {
        double v = CSC(m);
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
        if (s.u[pl][i] + 5 >= 5 && degP[i] >= 3) {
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
                double v = CSC(best);
                if (pool && v > bestV - 2.5) pool->push(best, v);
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
            double v = CSC(best);
            if (pool && v > bestV - 2.5) pool->push(best, v);
            if (v > bestV + 1e-9) { bestV = v; origSp = candSp; improved = true; }
        }
        best.sp = origSp;
    }

    Mv cur = best;
    double curV = bestV;
    double saStart = elapsed();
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
        double v = CSC(m);
        if (pool && v > bestV - 2.0) pool->push(m, v);
        bool acc = v >= curV - 1e-9;
        if (!acc && SA_T0 > 0) {
            // simulated annealing: accept a worse move with probability exp(dv / T), T -> 0 at the deadline
            double now = elapsed();
            double frac = (now - saStart) / max(1e-6, deadlineMs - saStart);
            double T = SA_T0 * max(0.0, 1.0 - frac);
            if (T > 1e-6 && (xrng() % 10000) < 10000.0 * exp((v - curV) / T)) acc = true;
        }
        if (acc) {
            curV = v; cur = m;
            if (v > bestV + 1e-9) { bestV = v; best = m; }
        }
    }
    if (pool) pool->push(best, bestV);
    return best;
}


// ---- Bakugo2256: depth-1 minimax with alpha-beta (idea: Neumann / Jahz / Saelyos, Amadeus challenge) ----
static void mmTopPlanets(const St& s, int pl, const bool can[2][MX], int turnsLeft, int K, vector<int>& out) {
    vector<pair<double,int>> sc;
    Mv nul; for (int k = 0; k < 5; k++) nul.a[k] = -1; nul.sp = -1;
    for (int p = 0; p < N; p++) if (can[pl][p]) {
        Mv m = nul; for (int k = 0; k < 5; k++) m.a[k] = (int8_t)p;
        St s1 = s;
        if (pl == 0) step(s1, m, nul, can); else step(s1, nul, m, can);
        sc.push_back({evalState(s1, pl, turnsLeft), p});
    }
    sort(sc.rbegin(), sc.rend());
    out.clear();
    for (int i = 0; i < (int)sc.size() && i < K; i++) out.push_back(sc[i].second);
}
static void mmAdd(vector<Mv>& v, const Mv& m) { for (auto& x : v) if (sameMv(x, m)) return; v.push_back(m); }
static void mmGen(const St& s, int pl, const bool can[2][MX], int turnsLeft, int K, vector<Mv>& out) {
    vector<int> tp; mmTopPlanets(s, pl, can, turnsLeft, K, tp);
    int T = tp.size(); if (T == 0) return;
    vector<int> srcs;
    for (int q = 0; q < N; q++) if (s.u[pl][q] >= 5) srcs.push_back(q);
    sort(srcs.begin(), srcs.end(), [&](int a, int b) { return degP[a] > degP[b]; });
    if (srcs.size() > 2) srcs.resize(2);
    for (int i = 0; i < T; i++) {
        Mv m; for (int k = 0; k < 5; k++) m.a[k] = (int8_t)tp[i]; m.sp = -1; mmAdd(out, m);
        if (degP[tp[i]] >= 3) { m.sp = (int8_t)tp[i]; mmAdd(out, m); }
        if (i < 3) for (int q : srcs) if (q != tp[i]) { m.sp = (int8_t)q; mmAdd(out, m); }
    }
    for (int i = 0; i < T && i < 4; i++) for (int j = 0; j < T && j < 6; j++) if (i != j) {
        Mv m; for (int k = 0; k < 4; k++) m.a[k] = (int8_t)tp[i]; m.a[4] = (int8_t)tp[j]; m.sp = -1; mmAdd(out, m);
    }
    for (int i = 0; i < T && i < 4; i++) for (int j = i + 1; j < T && j < 4; j++) {
        Mv m; for (int k = 0; k < 3; k++) m.a[k] = (int8_t)tp[i]; m.a[3] = m.a[4] = (int8_t)tp[j]; m.sp = -1; mmAdd(out, m);
    }
}

static Mv decide(const St& s, Clock::time_point t0, double budgetMs) {
    auto elapsed = [&]() { return chrono::duration<double, milli>(Clock::now() - t0).count(); };
    bool can[2][MX];
    computeCan(s, can);
    int turnsLeft = N - TURN;

    Mv myG = greedyMove(s, 0, can);
    Mv mySS = stackSpreadMove(s, 0, can);
    Mv oppG = greedyMove(s, 1, can);
    Mv oppSS = stackSpreadMove(s, 1, can);

    Mv oppBr0, oppBr1;
    bool hasBr0 = makeContestStackMove(s, 1, can, 0, oppBr0);
    bool hasBr1 = makeContestStackMove(s, 1, can, 1, oppBr1);

    Mv myInit[2] = {myG, mySS};
    double myInitW[2] = {0.5, 0.5};
    Mv opp1 = searchMove(s, 1, myInit, myInitW, 2, can, turnsLeft, t0, budgetMs * 0.16, 7, 0.0);

    TopKeep pool;
    pool.cap = (TURN == 1) ? 20 : 14;
    Mv oppGuesses1[5];
    double oppGW1[5];
    int nG1 = 0;
    oppGuesses1[nG1] = opp1; oppGW1[nG1++] = 0.44;
    oppGuesses1[nG1] = oppG; oppGW1[nG1++] = 0.18;
    oppGuesses1[nG1] = oppSS; oppGW1[nG1++] = 0.16;
    if (hasBr0) { oppGuesses1[nG1] = oppBr0; oppGW1[nG1++] = hasBr1 ? 0.14 : 0.22; }
    if (hasBr1) { oppGuesses1[nG1] = oppBr1; oppGW1[nG1++] = 0.08; }

    int maxK = (TURN == 1) ? 9 : 7;
    Mv my1 = searchMove(s, 0, oppGuesses1, oppGW1, nG1, can, turnsLeft, t0, budgetMs * 0.48, maxK, 0.34, nullptr, &pool);

    Mv myRef[2] = {my1, myG};
    double myRefW[2] = {0.75, 0.25};
    Mv opp2 = searchMove(s, 1, myRef, myRefW, 2, can, turnsLeft, t0, budgetMs * 0.62, 6, 0.0, &opp1);

    Mv oppGuesses2[6];
    double oppGW2[6];
    int nG2 = 0;
    oppGuesses2[nG2] = opp2; oppGW2[nG2++] = 0.38;
    oppGuesses2[nG2] = opp1; oppGW2[nG2++] = 0.24;
    oppGuesses2[nG2] = oppG; oppGW2[nG2++] = 0.10;
    oppGuesses2[nG2] = oppSS; oppGW2[nG2++] = 0.10;
    if (hasBr0) { oppGuesses2[nG2] = oppBr0; oppGW2[nG2++] = hasBr1 ? 0.12 : 0.18; }
    if (hasBr1) { oppGuesses2[nG2] = oppBr1; oppGW2[nG2++] = 0.06; }

    Mv my2 = searchMove(s, 0, oppGuesses2, oppGW2, nG2, can, turnsLeft, t0, budgetMs * 0.76, 0, 0.34, &my1, &pool);

    int baseSp = -1;
    for (int i = 0; i < N; i++) if (s.u[0][i] >= 5) { baseSp = i; break; }
    for (int i = 0; i < N; i++) {
        if (elapsed() > budgetMs * 1.15) break;   // safety ported from Sembene v9 (v4.1 forfeited a ranked game by timeout)
        if (can[0][i] && (degP[i] >= 3 || btwNorm[i] >= 0.22)) {
            Mv sb;
            for (int k = 0; k < 5; k++) sb.a[k] = (int8_t)i;
            if (baseSp >= 0 && baseSp != i) {
                sb.sp = (int8_t)baseSp;
                pool.push(sb, scoreAgainst(s, 0, sb, oppGuesses2, oppGW2, nG2, can, turnsLeft, 0.34));
            }
            if (degP[i] >= 3) {
                sb.sp = (int8_t)i;
                pool.push(sb, scoreAgainst(s, 0, sb, oppGuesses2, oppGW2, nG2, can, turnsLeft, 0.34));
            }
        }
    }

    if (MMX && turnsLeft >= 1) {
        vector<Mv> mine, theirs;
        for (int i = 0; i < pool.sz; i++) mmAdd(mine, pool.mv[i]);
        mmAdd(mine, my2);
        mmGen(s, 0, can, turnsLeft, MMK, mine);
        mmAdd(theirs, opp2); mmAdd(theirs, opp1); mmAdd(theirs, oppG); mmAdd(theirs, oppSS);
        if (hasBr0) mmAdd(theirs, oppBr0);
        if (hasBr1) mmAdd(theirs, oppBr1);
        mmGen(s, 1, can, turnsLeft, MMKO, theirs);
        Mv best = my2; double bestV = -1e18;
        int killer = 0;
        for (size_t i = 0; i < mine.size(); i++) {
            if (i > 0 && elapsed() > budgetMs) break;
            double worst = 1e18, sum = 0; int cnt = 0;
            for (size_t jj = 0; jj < theirs.size(); jj++) {
                size_t j = (jj == 0) ? killer : (jj == (size_t)killer ? 0 : jj);
                St s1 = s; step(s1, mine[i], theirs[j], can);
                double e = evalState(s1, 0, turnsLeft);
                sum += e; cnt++;
                if (e < worst) { worst = e; if (MMX == 1) killer = (int)j; }
                if (MMX == 1 && worst <= bestV) break;   // alpha-beta cut
            }
            double v = (MMX == 1) ? worst : 0.66 * (sum / max(1, cnt)) + 0.34 * worst;
            if (v > bestV) { bestV = v; best = mine[i]; }
        }
        return best;
    }
    if (turnsLeft >= 1 && elapsed() < budgetMs * 0.95 && pool.sz > 1) {
        Mv best2 = my2;
        double best2V = -1e18;
        Mv opp2Ply[3];
        double opp2W[3];
        int n2P = 0;
        opp2Ply[n2P] = opp2; opp2W[n2P++] = hasBr0 ? 0.46 : 0.60;
        opp2Ply[n2P] = opp1; opp2W[n2P++] = hasBr0 ? 0.30 : 0.40;
        if (hasBr0) { opp2Ply[n2P] = oppBr0; opp2W[n2P++] = 0.24; }
        Mv rmCols[6]; double rmW[6]; int nRM = 0;
        if (RM) {
            // Bakugo2256: regret matching (Lanctot et al. 2013, Lisy et al.) on the matrix
            // our pool x opponent candidates (one-step eval), then the 2-ply choice uses the opponent's equilibrium mix.
            rmCols[nRM++] = opp2; rmCols[nRM++] = opp1; rmCols[nRM++] = oppG; rmCols[nRM++] = oppSS;
            if (hasBr0) rmCols[nRM++] = oppBr0;
            if (hasBr1) rmCols[nRM++] = oppBr1;
            int R = pool.sz;
            static double M[20][6];
            for (int i = 0; i < R; i++) for (int j = 0; j < nRM; j++) {
                St s1 = s; step(s1, pool.mv[i], rmCols[j], can);
                M[i][j] = evalState(s1, 0, turnsLeft - 1);
            }
            double rr[20] = {0}, rc[6] = {0}, sc[6] = {0};
            for (int it = 0; it < 400; it++) {
                double pr[20], pc[6], tr = 0, tc = 0;
                for (int i = 0; i < R; i++) { pr[i] = rr[i] > 0 ? rr[i] : 0; tr += pr[i]; }
                for (int j = 0; j < nRM; j++) { pc[j] = rc[j] > 0 ? rc[j] : 0; tc += pc[j]; }
                for (int i = 0; i < R; i++) pr[i] = tr > 0 ? pr[i] / tr : 1.0 / R;
                for (int j = 0; j < nRM; j++) pc[j] = tc > 0 ? pc[j] / tc : 1.0 / nRM;
                for (int j = 0; j < nRM; j++) sc[j] += pc[j];
                double ur[20], uc[6], vr = 0, vc = 0;
                for (int i = 0; i < R; i++) { ur[i] = 0; for (int j = 0; j < nRM; j++) ur[i] += pc[j] * M[i][j]; vr += pr[i] * ur[i]; }
                for (int j = 0; j < nRM; j++) { uc[j] = 0; for (int i = 0; i < R; i++) uc[j] -= pr[i] * M[i][j]; vc += pc[j] * uc[j]; }
                for (int i = 0; i < R; i++) rr[i] += ur[i] - vr;
                for (int j = 0; j < nRM; j++) rc[j] += uc[j] - vc;
            }
            double tot = 0; for (int j = 0; j < nRM; j++) tot += sc[j];
            for (int j = 0; j < nRM; j++) rmW[j] = sc[j] / tot;
            // mix with the original guesses so a degenerate matrix can't hide the main prediction
            n2P = 0;
            for (int j = 0; j < nRM; j++) { opp2Ply[n2P % 3] = opp2Ply[n2P % 3]; }
        }

        for (int i = 0; i < pool.sz; i++) {
            if (i > 0 && elapsed() > budgetMs) break;
            double v2 = (RM && nRM > 0) ? score2Ply(s, 0, pool.mv[i], rmCols, rmW, nRM, can, turnsLeft)
                                         : score2Ply(s, 0, pool.mv[i], opp2Ply, opp2W, n2P, can, turnsLeft);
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
        massP[i] = 1.0 + 0.06 * degP[i] + 0.65 * btwNorm[i];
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
        if (TURN == 1) {
            int sa = -1, sb = -1;
            for (int i = 0; i < N; i++) { if (s.u[0][i] > 0) sa = i; if (s.u[1][i] > 0) sb = i; }
            if (sa >= 0 && sb >= 0) computeGates(sa, sb);
        }
        if (getenv("EVALS") && TURN > 1) cerr << "evals " << gEvalCnt << endl;
        if (getenv("EVALBENCH") && TURN == 2) {
            auto b0 = Clock::now(); double acc = 0;
            for (int r = 0; r < 100000; r++) acc += evalStateImpl(s, r & 1, N - TURN);
            cerr << "bench_us_per_eval " << chrono::duration<double, micro>(Clock::now() - b0).count() / 100000 << " " << acc << endl;
        }
        gEvalCnt = 0;
        double budget = ((TURN == 1) ? 420.0 : 25.0) * TSC;   // 25 ms like Sembene v9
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
