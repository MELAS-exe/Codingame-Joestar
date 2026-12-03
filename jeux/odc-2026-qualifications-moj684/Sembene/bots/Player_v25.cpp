#pragma GCC optimize("O3,unroll-loops")   // CodinGame compiles C++ without -O : 5 883 evaluations / tour au lieu de 4 146
// Sembene v25 = v24 + résolution exacte de la porte bloquée (gatewayRule) : jeu simultané réduit (écart sur la porte,
//  les deux nourrisseurs, les propagations disponibles derrière eux, jusqu'à 6 tours), résolu par induction arrière avec
//  un équilibre 3x3 à chaque tour ; le bot change sa propagation quand tirer / remplir / rien vaut GTM de plus.
// Sembene v24 = v23 avec 1 tour d'avance (LAD 1) + multiplicateurs des parties du score à mi-chemin entre 1 et
//  l'ajustement sur 304 vraies parties (outils/fit_weights.py, régression logistique sur le vainqueur : 84,8 % de
//  vainqueurs prédits sur des parties tenues à part, contre 81,7 % avec v22). Arène contre v22 : +4,05 / partie.
// Sembene v23 = v22 + coup d'avance dans la matrice de Nash : avec NASH = 1, v19-v22 rendent l'équilibre calculé sur
//  l'évaluation à 1 tour (score2Ply ne tourne jamais). Ici chaque case (notre coup, son coup) est complétée par LAD tours
//  où chacun joue son plan (empiler 5 et propager, sinon glouton), érosion comprise, puis évaluée (poids LAMIX).
// Sembene v22 = v19 + territoire (Voronoi, comme les bots de Tron) : chaque planète libre compte pour le camp qui
//  l'atteint en moins de sauts, sans traverser les planètes adverses, VW par planète (x massP x timeScale).
//  Pourquoi : le n° 1 prend le milieu dans l'ouverture (49 planètes contre 13 au tour 10) ; v19 ne compte une planète
//  libre « à moi » que pour ~0,1 planète et mesure ses distances à travers le territoire adverse.
// Sembene v17 = v16 + contrôle des passages : tenir une planète qui ferme une zone (gateSz > 0) vaut GW par planète
//  derrière, selon la marge (1 unité : moitié). Partie test 934443506 contre le n° 1 : la planète 12 est le seul passage
//  vers 15 planètes du milieu ; égalité 5 contre 5 pendant 4 tours, puis au dernier tour de tolérance nous en posons 4 et
//  lui 5 : il prend 12 puis tout le milieu (15-0 au tour 12). Notre bot la comptait comme une planète.
// Sembene v16 = Bakugo2256 v4.1 + voisinage des planètes disputées, copié du n° 1 (We are soo back).
//  20 standoffs contre lui (planète à tolérance 0 des deux côtés) : il en gagne 15, nous 0. Au moment du blocage il tient
//  2,6 voisines de la planète (nous 0,75), avec 14 unités (4,9) et 6,7 de tolérance (1,7) : il entoure la planète avant
//  qu'elle se bloque, puis la ravitaille par propagations. Terme : pour chaque planète disputée (les deux y ont des unités,
//  écart de 5 ou moins), NW x poids de v4.1 (LOCKW x massP + GATEW x zone fermée) x [voisines tenues + 0,2 x unités sur
//  les voisines tenues + 0,5 x tolérance sur ces voisines], nous moins lui, borné. Le reste = v4.1 tel quel.
// Bakugo2256 v4.1 = v4 + pragma O3 (aucun autre changement)
// Bakugo2256 v4 = alioukun v10 (jeux/odc-2026-qualifications-moj684/alioukun/bots/bot_v10.cpp, 37,38 pts, 13e/439)
//  + terme « planète verrouillée » : une planète disputée à égalité (±1) dont les deux tolérances sont à 0 ne peut
//    plus changer que par propagation ; on compte le stock d'unités sur ses voisines (+ 0,03 x l'anneau suivant),
//    pondéré par massP + 0,6 x taille de la zone qu'elle ferme (points d'articulation calculés au tour 1).
//  Pourquoi : contre « We are soo back » (carte 222), le pont 12 finit 25-25 puis il recharge sa voisine 9 en
//  propageant depuis 7 et gagne le pont au tour 17 ; aucun bot de l'équipe ne voyait ce plan.
//  Mesures : local 119-51 (+1172, 194 parties) contre v10 ; contre We are soo back 9 graines : -88 (v10 : -171).
// alioukun v10 (C++) : Gravitation Universelle & Ponts + Cascade d'Erosion a 3 tours + Vraie Economie d'Unites (2.85 pt/u)
// + Conservation de Tolerance & Portee + Recherche Hybride 4-passes Nash & 2-Ply Robuste.
//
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
#include <cstdlib>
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
#ifndef GATEW
#define GATEW 0.6
#endif
#ifndef LOCKW
#define LOCKW 3.0
#endif
static bool gWall[2][MX];
static double WT = 0.0, TS = 1.0;
static double RW = 0.0;
static double TW = 0.0;
static double NW = 2.0;
static double GW = 3.0;   // v17: gateway control, per planet behind the gateway
static int NASH = 1;        // v19: Sy Ndaw's v13 (simply_ablaye/bots/bot_v13_nash.cpp): equilibrium over our best moves x his likely moves
static double NASHMIX = 1.0;
static double VW = 2.0;   // v22: territory (Voronoi through non-enemy planets), per free planet
static int LAD = 1;         // v23: look-ahead turns after each move pair of the equilibrium matrix (0 = v22)
static int LAP = 1;         // v23: look-ahead plan, 1 = stack 5 and spread (else greedy), 0 = greedy
static double LAMIX = 0.5;  // v23: weight of the look-ahead value in the matrix
static double FW = 0.0;   // v18: focus, penalty per extra enemy planet attacked in the same turn (off in v19: v18 did -150 vs -104 for v17 against the top player)
static void initZones(int s0, int s1) {
    int st[2] = {s0, s1}, d[2][MX];
    for (int q = 0; q < 2; q++) {
        for (int i = 0; i < N; i++) d[q][i] = 999;
        int qu[MX], h = 0, t = 0; d[q][st[q]] = 0; qu[t++] = st[q];
        while (h < t) { int x = qu[h++]; for (int k = 0; k < degP[x]; k++) { int w = adj[x][k]; if (d[q][w] > d[q][x] + 1) { d[q][w] = d[q][x] + 1; qu[t++] = w; } } }
    }
    for (int q = 0; q < 2; q++) for (int i = 0; i < N; i++) {
        gWall[q][i] = false;
        if (d[q][i] < d[1 - q][i])
            for (int k = 0; k < degP[i]; k++) { int w = adj[i][k]; if (!(d[q][w] < d[1 - q][w])) { gWall[q][i] = true; break; } }
    }
}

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

// v22: like bfsOwned, but the search never enters a planet the other side controls
static void bfsBlocked(const int8_t* own, int side, int* d) {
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
            if (own[y] == 1 - side || d[y] <= nd) continue;
            d[y] = nd; q[t++] = y;
        }
    }
}

static long long gEvals = 0, gE0 = 0;   // SIMTIME builds: time = evaluations x SIMTIME ms (deterministic tests)
static int gateSz[MX];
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
}

// v23: the score is a sum of NTERM parts, each with a multiplier KT (1 = v22); gT keeps the last parts (FEAT dump).
static const int NTERM = 14;
static double KT[NTERM] = {1.0,0.505,1.845,0.5,1.235,0.91,0.5,2.605,0.5,0.58,0.865,0.5,0.615,1.0};   // v24: halfway between 1 and the fit (outils/fit_weights.py)
static double gT[NTERM];
static double evalState(const St& s, int pl, int turnsLeft) {
    gEvals++;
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
    if (turnsLeft <= 0) return (mcNow - ocNow) * 1000.0 + (totNowM - totNowO) * 0.01;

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
        for (int i = 0; i < N; i++) {
            eu[0][i] -= l0[i];
            eu[1][i] -= l1[i];
        }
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
    double T[NTERM] = {0}; T[0] += 3.5 * (mcNow - ocNow) + 6.5 * (mcPost - ocPost);

    // True unit value on SURVIVING units (~2.65 pts/unit in early/midgame = 1 planet per ~3.7 units!)
    double unitW = 0.35 + 2.30 * timeScale;
    T[1] += unitW * (totPostM - totPostO);
    // Also mild credit for current units so immediate sacrifices aren't over-penalized if they survive
    T[1] += 0.25 * timeScale * (totNowM - totNowO);

    // Global tolerance conservation (rewards concentrated 5-stacks over wasteful 1-1-1-1-1 scatter)
    T[2] += (0.55 * timeScale) * (totTolM - totTolO);
    // v9: tolerance advantage on both walls (wear theirs out on our wall, keep ours)

    int dm[MX], dop[MX];
    bfsOwned(ownPost, pl, dm);
    bfsOwned(ownPost, op, dop);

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
        if (ownPost[i] == pl && myAdj > opAdj) T[3] += 0.45 * timeScale;
        else if (ownPost[i] == op && opAdj > myAdj) T[3] -= 0.45 * timeScale;

        if (ownNow[i] == op && um > 0 && s.tol[pl][i] == 0) T[4] -= 0.60 * um; // dead stranded units!
        if (ownNow[i] == pl && uo > 0 && s.tol[op][i] == 0) T[4] += 0.60 * uo;

        if (ownPost[i] == -1) {
            double gm = (dm[i] <= turnsLeft && dm[i] < MX) ? gravK[dm[i]] : 0.0;
            double go = (dop[i] <= turnsLeft && dop[i] < MX) ? gravK[dop[i]] : 0.0;
            T[5] += timeScale * massP[i] * (2.6 * (gm - go));
            if (dm[i] < dop[i] && dm[i] <= turnsLeft) T[5] += timeScale * 1.05 * massP[i];
            else if (dop[i] < dm[i] && dop[i] <= turnsLeft) T[5] -= timeScale * 1.05 * massP[i];

            if (canM) T[5] += 0.90 * massP[i];
            if (canO) T[5] -= 0.90 * massP[i];

            if (um > 0 && um == uo) {
                T[5] += 0.75 * (s.tol[pl][i] - s.tol[op][i]) * massP[i];
            }
        } else if (ownPost[i] == pl) {
            int d = eu[pl][i] - eu[op][i];
            bool front = (uo > 0) || (myAdj < dg);
            int cap = (front && s.tol[op][i] > 0) ? 4 : 1;
            T[6] += 0.50 * min(d, cap);
            if (front) T[6] += 0.20 * timeScale * s.tol[pl][i];
            if (turnsLeft > 3) T[6] += 0.70 * (massP[i] - 1.0);
        } else {
            int d = eu[op][i] - eu[pl][i];
            bool front = (um > 0) || (opAdj < dg);
            int cap = (front && s.tol[pl][i] > 0) ? 4 : 1;
            T[6] -= 0.50 * min(d, cap);
            if (front) T[6] -= 0.20 * timeScale * s.tol[op][i];
            if (turnsLeft > 3) T[6] -= 0.70 * (massP[i] - 1.0);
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
                if (spGain > 0) T[7] += 0.65 * spGain;
            }
            if (uo >= 5) {
                double spGain = 0.25 * (dg - 5);
                for (int k = 0; k < dg; k++) {
                    int j = adj[i][k];
                    if (s.u[op][j] == s.u[pl][j]) spGain += 1.0 * massP[j];
                    else if (s.u[pl][j] - s.u[op][j] == 1) spGain += 0.5 * massP[j];
                }
                if (uo - 5 <= um && uo > um) spGain -= 1.0 * massP[i];
                if (spGain > 0) T[7] -= 0.65 * spGain;
            }
        }
    }
    T[8] += 1.45 * timeScale * (reachM - reachO);
    // v22: territory (see header)
    if (VW > 0 && turnsLeft >= 2) {
        int bm[MX], bo[MX];
        bfsBlocked(ownPost, pl, bm);
        bfsBlocked(ownPost, op, bo);
        double tv = 0;
        for (int i = 0; i < N; i++) {
            if (ownPost[i] != -1) continue;
            if (bm[i] < bo[i] && bm[i] <= turnsLeft) tv += massP[i];
            else if (bo[i] < bm[i] && bo[i] <= turnsLeft) tv -= massP[i];
        }
        T[9] += VW * timeScale * tv;
    }
    // Bakugo2256: locked contested planets (tied, both tolerances spent) are won by whoever can spread into them
    // later: count stock on neighbours (1 spread per 5 units) and the refill one ring further back.
    if (LOCKW > 0 && turnsLeft >= 2) {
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
            T[10] += gw * d / 5.0;
        }
    }
    // v17: gateway control (see header)
    if (GW > 0 && turnsLeft >= 2) for (int c = 0; c < N; c++) {
        if (gateSz[c] <= 0) continue;
        int dlt = s.u[pl][c] - s.u[op][c];
        if (dlt == 0) continue;
        double st = 0.5 + 0.5 * min(abs(dlt) - 1, 2) / 2.0;
        T[11] += GW * timeScale * gateSz[c] * st * (dlt > 0 ? 1 : -1);
    }
    // v16: neighbourhood of contested nodes (see header)
    if (NW > 0 && turnsLeft >= 2) for (int c = 0; c < N; c++) {
        int um = s.u[pl][c], uo = s.u[op][c];
        if (um == 0 || uo == 0 || abs(um - uo) > 5) continue;
        double h[2] = {0, 0};
        for (int k = 0; k < degP[c]; k++) {
            int y = adj[c][k];
            int a = s.u[pl][y], b = s.u[op][y];
            if (a > b) h[0] += 1.0 + 0.2 * min(a, 15) + 0.5 * min((int)s.tol[pl][y], turnsLeft);
            else if (b > a) h[1] += 1.0 + 0.2 * min(b, 15) + 0.5 * min((int)s.tol[op][y], turnsLeft);
        }
        double d = h[0] - h[1]; if (d > 6) d = 6; if (d < -6) d = -6;
        T[12] += NW * (LOCKW * massP[c] + GATEW * gateSz[c]) * d / 6.0;
    }
    // v15: tolerance war (see header)
    if (TW > 0) for (int c = 0; c < N; c++) {
        int um = s.u[pl][c], uo = s.u[op][c];
        if (um == 0 || uo == 0 || abs(um - uo) > 5) continue;
        T[13] += TW * timeScale * (min((int)s.tol[pl][c], turnsLeft) - min((int)s.tol[op][c], turnsLeft));
    }
    // v13: exact door race (see header), from before the lock: tolerance on the door, then refills next to it.
    if (RW > 0 && turnsLeft >= 2) {
        for (int c = 0; c < N; c++) {
            if (gateSz[c] <= 0) continue;
            int um = s.u[pl][c], uo = s.u[op][c];
            if (um == 0 && uo == 0) continue;
            double inj[2] = {0, 0};
            for (int q = 0; q < 2; q++) {
                int me = q == 0 ? pl : op, ot = 1 - me;
                for (int k = 0; k < degP[c]; k++) {
                    int y = adj[c][k];
                    if (s.u[me][y] <= s.u[ot][y]) continue;
                    double a = min((int)s.tol[me][y], turnsLeft) + s.u[me][y] / 5.0, b = 0;
                    for (int k2 = 0; k2 < degP[y]; k2++) {
                        int z = adj[y][k2];
                        if (z == c || s.u[me][z] <= s.u[ot][z]) continue;
                        b += min((int)s.tol[me][z], turnsLeft) + s.u[me][z] / 5.0;
                    }
                    inj[q] += a + 0.2 * b;
                }
                inj[q] = min(inj[q], (double)turnsLeft);
            }
            double d = (um - uo) + 5.0 * (min((int)s.tol[pl][c], turnsLeft) - min((int)s.tol[op][c], turnsLeft)) + inj[0] - inj[1];
            if (abs(d) > 8) continue;   // not a race any more: control terms already count it
            double gw = LOCKW * massP[c] + GATEW * gateSz[c];
            T[13] += RW * gw * max(-2.0, min(2.0, d)) / 2.0;
        }
    }
    double v = 0;
    for (int g = 0; g < NTERM; g++) { v += KT[g] * T[g]; gT[g] = T[g]; }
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
    // v18: focus. #2 beat #1 by putting all its placements on one enemy planet per turn, the same one until it fell;
    // v17 split them over several enemy planets and took none. Penalise each extra enemy-held planet attacked.
    double pen = 0.0;
    if (FW > 0) {
        int op = 1 - pl, tg[5], nt = 0;
        for (int k = 0; k < 5; k++) {
            int p = act.a[k];
            if (p < 0 || s0.u[op][p] <= s0.u[pl][p]) continue;
            bool seen = false;
            for (int j = 0; j < nt; j++) if (tg[j] == p) seen = true;
            if (!seen) tg[nt++] = p;
        }
        if (nt > 1) pen = FW * (nt - 1);
    }
    if (robustW > 0.0 && nG > 1) return (1.0 - robustW) * tot + robustW * worst - pen;
    return tot - pen;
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
    #ifdef SIMTIME
    auto elapsed = [&]() { return (gEvals - gE0) * (double)SIMTIME; };
#else
    auto elapsed = [&]() { return chrono::duration<double, milli>(Clock::now() - t0).count(); };
#endif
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
        double v = scoreAgainst(s, pl, m, guesses, gw, nG, can, turnsLeft, robustW);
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
                double v = scoreAgainst(s, pl, best, guesses, gw, nG, can, turnsLeft, robustW);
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
            double v = scoreAgainst(s, pl, best, guesses, gw, nG, can, turnsLeft, robustW);
            if (pool && v > bestV - 2.5) pool->push(best, v);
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
        double v = scoreAgainst(s, pl, m, guesses, gw, nG, can, turnsLeft, robustW);
        if (pool && v > bestV - 2.0) pool->push(m, v);
        if (v >= curV - 1e-9) {
            curV = v; cur = m;
            if (v > bestV + 1e-9) { bestV = v; best = m; }
        }
    }
    if (pool) pool->push(best, bestV);
    return best;
}

// v23: look-ahead. From a position after one move pair, both sides play their plan (LAP 1: stack 5 and spread, which
// falls back to greedy; LAP 0: greedy) for LAD more turns, with erosion, and the end position is scored.
static Mv rollPolicy(const St& s, int pl, const bool can[2][MX]) {
    return LAP ? stackSpreadMove(s, pl, can) : greedyMove(s, pl, can);
}
static double lookAhead(St t, int turnsLeft) {
    int d = 0;
    for (; d < LAD && turnsLeft - d > 0; d++) {
        bool c2[2][MX];
        computeCan(t, c2);
        Mv a = rollPolicy(t, 0, c2), b = rollPolicy(t, 1, c2);
        step(t, a, b, c2);
#ifdef SIMTIME
        gEvals++;   // a rollout turn costs about one evaluation: keep simulated time honest
#endif
    }
    return evalState(t, 0, turnsLeft - d);
}

static Mv decide(const St& s, Clock::time_point t0, double budgetMs) {
    gE0 = gEvals;
    #ifdef SIMTIME
    auto elapsed = [&]() { return (gEvals - gE0) * (double)SIMTIME; };
#else
    auto elapsed = [&]() { return chrono::duration<double, milli>(Clock::now() - t0).count(); };
#endif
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
    TopKeep oppPool; oppPool.cap = 12;   // v19: his candidate moves for the Nash matrix
    Mv opp1 = searchMove(s, 1, myInit, myInitW, 2, can, turnsLeft, t0, budgetMs * 0.16, 7, 0.0, nullptr, NASH ? &oppPool : nullptr);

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
    Mv opp2 = searchMove(s, 1, myRef, myRefW, 2, can, turnsLeft, t0, budgetMs * 0.62, 6, 0.0, &opp1, NASH ? &oppPool : nullptr);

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

    if (NASH && pool.sz > 1 && elapsed() < budgetMs * 0.9) {
        // jeu à coups simultanés : matrice nos coups x ses coups, équilibre par regret matching, puis meilleure réponse
        vector<Mv> O;
        auto addO = [&](const Mv& m) { for (auto& x : O) if (sameMv(x, m)) return; O.push_back(m); };
        addO(opp2); addO(opp1); addO(oppG); addO(oppSS); if (hasBr0) addO(oppBr0); if (hasBr1) addO(oppBr1);
        for (int j = 0; j < oppPool.sz && (int)O.size() < 12; j++) addO(oppPool.mv[j]);
        int nm = pool.sz, no = O.size();
        static double A[20][16];
        bool done = true;
        for (int i = 0; i < nm && done; i++) for (int j = 0; j < no; j++) {
            if (elapsed() > budgetMs * 1.05) { done = false; break; }
            St t = s; step(t, pool.mv[i], O[j], can); A[i][j] = evalState(t, 0, turnsLeft);
            if (LAD > 0 && turnsLeft >= 2) A[i][j] = (1 - LAMIX) * A[i][j] + LAMIX * lookAhead(t, turnsLeft - 1);
        }
        if (done) {
            double rx[20] = {0}, ry[16] = {0}, sx[20] = {0}, sy[16] = {0}, x[20], y[16];
            for (int it = 0; it < 3000; it++) {
                double px = 0, py = 0; for (int i = 0; i < nm; i++) px += max(0.0, rx[i]); for (int j = 0; j < no; j++) py += max(0.0, ry[j]);
                for (int i = 0; i < nm; i++) x[i] = px > 0 ? max(0.0, rx[i]) / px : 1.0 / nm;
                for (int j = 0; j < no; j++) y[j] = py > 0 ? max(0.0, ry[j]) / py : 1.0 / no;
                double ux[20], uy[16], vx = 0, vy = 0;
                for (int i = 0; i < nm; i++) { ux[i] = 0; for (int j = 0; j < no; j++) ux[i] += y[j] * A[i][j]; vx += x[i] * ux[i]; }
                for (int j = 0; j < no; j++) { uy[j] = 0; for (int i = 0; i < nm; i++) uy[j] -= x[i] * A[i][j]; vy += y[j] * uy[j]; }
                for (int i = 0; i < nm; i++) { rx[i] += ux[i] - vx; sx[i] += x[i]; }
                for (int j = 0; j < no; j++) { ry[j] += uy[j] - vy; sy[j] += y[j]; }
            }
            double tY = 0; for (int j = 0; j < no; j++) tY += sy[j];
            int bi = 0; double bv = -1e18;
            for (int i = 0; i < nm; i++) {
                double e = 0; for (int j = 0; j < no; j++) e += sy[j] / tY * A[i][j];
                double v = NASHMIX * e + (1 - NASHMIX) * pool.sc[i];
                if (v > bv) { bv = v; bi = i; }
            }
            if (NASH == 1) return pool.mv[bi];
        }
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

        for (int i = 0; i < pool.sz; i++) {
            if (i > 0 && elapsed() > budgetMs) break;
            double v2 = score2Ply(s, 0, pool.mv[i], opp2Ply, opp2W, n2P, can, turnsLeft);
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

// v25: locked-gateway solver. A gateway (gateSz >= GMIN2) with both tolerances spent is decided only by +1 spreads:
// each turn each side spends its one spread on Fire (feeder >= 5: feeder -5, gateway +1), Refill (a spread from the
// planet behind the feeder: feeder +1) or Nothing. That small simultaneous game (gateway lead, both feeders, spreads
// left behind each feeder, turns left <= GTT) is solved exactly by backward induction, with each stage's 3x3 matrix
// game solved by regret matching; the bot then overrides its spread when Fire or Refill is worth GTM more than the
// search's choice (outcome scale: +1 we hold the gateway at the horizon, -1 he does).
static int GTB = 1, GMIN2 = 3, GTT = 6;
static double GTM = 0.15;
static const int GD = 4;
static float gV[2 * GD + 1][10][10][4][4][7];
static int gStamp[2 * GD + 1][10][10][4][4][7], gCur = 0;
static void gNext(int a, int b, int& d, int& f, int& g, int& bm, int& bh) {
    if (a == 1 && f >= 5) { f -= 5; d++; }
    else if (a == 2 && bm > 0) { bm--; if (f < 9) f++; }
    if (b == 1 && g >= 5) { g -= 5; d--; }
    else if (b == 2 && bh > 0) { bh--; if (g < 9) g++; }
    if (d > GD) d = GD; if (d < -GD) d = -GD;
}
static void gSolve(const double M[3][3], double* x, double* y) {   // zero-sum, row player maximises
    double rx[3] = {0}, ry[3] = {0}, sx[3] = {0}, sy[3] = {0};
    for (int it = 0; it < 80; it++) {
        double px = 0, py = 0, cx[3], cy[3];
        for (int i = 0; i < 3; i++) { px += max(0.0, rx[i]); py += max(0.0, ry[i]); }
        for (int i = 0; i < 3; i++) { cx[i] = px > 0 ? max(0.0, rx[i]) / px : 1.0 / 3; cy[i] = py > 0 ? max(0.0, ry[i]) / py : 1.0 / 3; }
        double ux[3], uy[3], vx = 0, vy = 0;
        for (int i = 0; i < 3; i++) { ux[i] = 0; uy[i] = 0; for (int j = 0; j < 3; j++) { ux[i] += cy[j] * M[i][j]; uy[i] -= cx[j] * M[j][i]; } }
        for (int i = 0; i < 3; i++) { vx += cx[i] * ux[i]; vy += cy[i] * uy[i]; }
        for (int i = 0; i < 3; i++) { rx[i] += ux[i] - vx; ry[i] += uy[i] - vy; sx[i] += cx[i]; sy[i] += cy[i]; }
    }
    double tx = sx[0] + sx[1] + sx[2], ty = sy[0] + sy[1] + sy[2];
    for (int i = 0; i < 3; i++) { x[i] = sx[i] / tx; y[i] = sy[i] / ty; }
}
static double gVal(int d, int f, int g, int bm, int bh, int T);
static void gMatrix(int d, int f, int g, int bm, int bh, int T, double M[3][3]) {
    for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) {
        int d2 = d, f2 = f, g2 = g, bm2 = bm, bh2 = bh;
        gNext(a, b, d2, f2, g2, bm2, bh2);
        M[a][b] = gVal(d2, f2, g2, bm2, bh2, T - 1);
    }
}
static double gVal(int d, int f, int g, int bm, int bh, int T) {
    if (T <= 0) return d > 0 ? 1.0 : (d < 0 ? -1.0 : 0.0);
    if (gStamp[d + GD][f][g][bm][bh][T] == gCur) return gV[d + GD][f][g][bm][bh][T];
    double M[3][3], x[3], y[3];
    gMatrix(d, f, g, bm, bh, T, M);
    double lo = -1e9, hi = 1e9;   // pure saddle point first (most stages have one)
    for (int i = 0; i < 3; i++) { double m = 1e9; for (int j = 0; j < 3; j++) m = min(m, M[i][j]); lo = max(lo, m); }
    for (int j = 0; j < 3; j++) { double m = -1e9; for (int i = 0; i < 3; i++) m = max(m, M[i][j]); hi = min(hi, m); }
    double v = lo;
    if (hi - lo > 1e-9) {
        gSolve(M, x, y);
        v = 0;
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) v += x[i] * y[j] * M[i][j];
    }
    gStamp[d + GD][f][g][bm][bh][T] = gCur;
    gV[d + GD][f][g][bm][bh][T] = (float)v;
    return v;
}
static Mv gatewayRule(const St& s, Mv act) {
    if (!GTB) return act;
    int turnsLeft = N - TURN;
    if (turnsLeft < 2) return act;
    bool can[2][MX];
    computeCan(s, can);
    int c = -1;
    for (int p = 0; p < N; p++) {
        if (gateSz[p] < GMIN2 || can[0][p] || can[1][p]) continue;
        int um = s.u[0][p], uo = s.u[1][p];
        if (um <= 0 || uo <= 0 || abs(um - uo) >= GD) continue;
        if (c < 0 || gateSz[p] > gateSz[c]) c = p;
    }
    if (c < 0) return act;
    int myF = -1, hisF = -1;
    for (int k = 0; k < degP[c]; k++) {
        int y = adj[c][k];
        if (s.u[0][y] > s.u[1][y] && (myF < 0 || s.u[0][y] > s.u[0][myF])) myF = y;
        if (s.u[1][y] > s.u[0][y] && (hisF < 0 || s.u[1][y] > s.u[1][hisF])) hisF = y;
    }
    if (myF < 0 || can[0][myF] || (hisF >= 0 && can[1][hisF])) return act;   // feeders still placeable: search decides
    auto back = [&](int pl, int f, int& z) {
        z = -1;
        if (f < 0) return 0;
        for (int k = 0; k < degP[f]; k++) {
            int y = adj[f][k];
            if (y == c || s.u[pl][y] < 5 || s.u[pl][y] <= s.u[1 - pl][y]) continue;
            if (z < 0 || s.u[pl][y] > s.u[pl][z]) z = y;
        }
        return z < 0 ? 0 : min(3, s.u[pl][z] / 5);
    };
    int zm, zh;
    int bm = back(0, myF, zm), bh = back(1, hisF, zh);
    int d = s.u[0][c] - s.u[1][c];
    int f = min(9, (int)s.u[0][myF]), g = hisF >= 0 ? min(9, (int)s.u[1][hisF]) : 0;
    int T = min(min(GTT, 6), turnsLeft);
    gCur++;
    double M[3][3], x[3], y[3];
    gMatrix(d, f, g, bm, bh, T, M);
    gSolve(M, x, y);
    double u[3];
    for (int a = 0; a < 3; a++) { u[a] = 0; for (int b = 0; b < 3; b++) u[a] += y[b] * M[a][b]; }
    int cur = (act.sp == myF) ? 1 : (zm >= 0 && act.sp == zm) ? 2 : 0;
    int best = cur;
    for (int a = 0; a < 3; a++) if (u[a] > u[best] + GTM) best = a;
    if (best == cur) return act;
    if (best == 1 && f >= 5) act.sp = (int8_t)myF;
    else if (best == 2 && zm >= 0) act.sp = (int8_t)zm;
    else if (best == 0) act.sp = -1;
    return act;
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
    if (const char* e = getenv("WT")) WT = atof(e);
    if (const char* e = getenv("TS")) TS = atof(e);
    if (const char* e = getenv("RW")) RW = atof(e);
    if (const char* e = getenv("TW")) TW = atof(e);
    if (const char* e = getenv("NW")) NW = atof(e);
    if (const char* e = getenv("GW")) GW = atof(e);
    if (const char* e = getenv("FW")) FW = atof(e);
    if (const char* e = getenv("VW")) VW = atof(e);
    if (const char* e = getenv("LAD")) LAD = atoi(e);
    if (const char* e = getenv("GTB")) GTB = atoi(e);
    if (const char* e = getenv("GTM")) GTM = atof(e);
    if (const char* e = getenv("GTT")) GTT = atoi(e);
    if (const char* e = getenv("GMIN2")) GMIN2 = atoi(e);
    if (const char* e = getenv("LAP")) LAP = atoi(e);
    if (const char* e = getenv("LAMIX")) LAMIX = atof(e);
    if (const char* e = getenv("NASH")) NASH = atoi(e);
    if (const char* e = getenv("KT")) {   // v23: comma-separated multipliers of the score parts
        const char* q = e;
        for (int g = 0; g < NTERM && *q; g++) { KT[g] = atof(q); while (*q && *q != ',') q++; if (*q == ',') q++; }
    }
    if (getenv("FEAT")) {   // v23: offline dump of the score parts. Input after the graph: "sa sb", then positions
        int sa, sb;         // "turnsLeft u0 tol0 u1 tol1" (x N); prints the NTERM parts from player 0's side
        if (!(cin >> sa >> sb)) return 0;
        computeGates(sa, sb);
        int tl;
        while (cin >> tl) {
            St s;
            for (int i = 0; i < N; i++) {
                int a, b, c, d; cin >> a >> b >> c >> d;
                s.u[0][i] = (int16_t)a; s.tol[0][i] = (int8_t)b; s.u[1][i] = (int16_t)c; s.tol[1][i] = (int8_t)d;
            }
            for (int g = 0; g < NTERM; g++) gT[g] = 0;
            evalState(s, 0, tl);
            for (int g = 0; g < NTERM; g++) cout << gT[g] << (g + 1 < NTERM ? ' ' : '\n');
        }
        return 0;
    }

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
            int a = -1, b = -1;
            for (int i = 0; i < N; i++) { if (s.u[0][i] > 0) a = i; if (s.u[1][i] > 0) b = i; }
            if (a >= 0 && b >= 0) initZones(a, b);
            // v9: the map and the starts on stderr, so ranking games can be rebuilt (Sembene/outils/study.py)
            cerr << "G " << N;
            for (int i = 0; i < N; i++) for (int k = 0; k < degP[i]; k++) if (adj[i][k] > i) cerr << " " << i << "-" << adj[i][k];
            cerr << "\nP " << a << " " << b << endl;
        }
        if (TURN == 1) {
            int sa = -1, sb = -1;
            for (int i = 0; i < N; i++) { if (s.u[0][i] > 0) sa = i; if (s.u[1][i] > 0) sb = i; }
            if (sa >= 0 && sb >= 0) computeGates(sa, sb);
        }
        double budget = ((TURN == 1) ? 420.0 : 28.0) * TS;
        Mv act = gatewayRule(s, decide(s, t0, budget));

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
        if (getenv("EVALS")) cerr << "evals " << (gEvals - gE0) << " ms " << chrono::duration<double, milli>(Clock::now() - t0).count() << endl;
    }
    return 0;
}
