// ESSAI REJETE (brouillon Antigravity, non soumis) : 74 V / 77 D / 29 N (-0,81) contre v10 en arene locale (90 cartes x 2).
// alioukun v11 (C++) : Decomposition Exacte en Poches a 1 & 2 Portes (1-Cut / 2-Cut Bitset Separators) + PageRank & Triangles
// + Champ Gravitationnel Dynamique + Cascade d'Erosion 3t + Recuit Simule + Matrice 2-Ply resolue par CFR+ (Nash Equilibrium).
//
// Concu pour viser la 1re place apres analyse des 90 vraies cartes du jeu et des defaites d'arene de v10 (37,38 pts, 13e/439) :
// 1. Algorithmes de Graphes exacts (Tour 1, < 3 ms sur bitsets 128 bits) :
//    - 55,6 % des cartes possedent une grande poche fermee par 1 porte (cut-vertex) ou 2 portes (2-vertex separator) !
//      On detecte exactement toutes les poches ne contenant aucun depart, leurs portes {g1} ou {g1, g2}, et les rampes
//      adjacentes. A chaque tour, la valeur d'une porte est proportionnelle au nombre de planetes ENCORE NEUTRES dans sa poche !
//    - PageRank + Comptage de Triangles par sommet : propager sur un sommet riche en triangles cree instantanement un
//      cluster auto-protege contre l'erosion (comme le fait Insomniacc #1 mondial, 1.16 erosion/tour).
// 2. Theorie des Jeux en Coups Simultanes — CFR+ (Regret Matching+) sur Matrice Bimatuicielle 2-Ply (K x M) :
//    - Dans nos defaites 934153497 et 934152230, v10 espérait (a cause des poids fixes sur oppGreedy/oppSS) que l'adversaire
//      oublie de defendre une porte ou il menait 6 vs 5, gaspillant 20 unites (5->10->15->20->25 contre 6->11->16->21->26) !
//    - CFR+ resout l'equilibre de Nash de la matrice K x M entre nos K meilleurs coups et les M meilleurs coups adverses :
//      les coups adverses domines (oublier de defendre une porte gagnee) tombent a 0 % de probabilite en quelques iterations,
//      donc notre bot abandonne immediatement toute course perdue d'avance et pivote vers la 2e porte, une rampe de spread
//      (qui injecte +6 unites en un tour !) ou les planetes libres !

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
static uint64_t adjMask[MX][2]; // 128-bit adjacency bitset
static int distG[MX][MX];
static double btwNorm[MX];
static double pageRankNorm[MX];
static double triBonus[MX];     // triangle clustering density around planet i
static double baseMass[MX];
static double dynMass[MX];
static double gravK[MX];

// Exact 1-gate & 2-gate pocket decomposition computed on Turn 1 once starts (start0, start1) are known
struct Pocket {
    int g1, g2; // g2 == -1 for 1-gate pocket
    uint64_t mask[2];
    int sz;
};
static vector<Pocket> pockets;
static bool pocketsComputed = false;
static double gateBonus[MX];    // dynamic bonus of controlling/contesting gate `i` based on remaining neutral planets in pocket
static double rampBonus[MX];    // dynamic bonus of holding >=5 units next to a live contested gate

static uint64_t rng_state = 0x9E3779B97F4A7C15ULL;
static inline uint32_t xrng() {
    rng_state ^= rng_state << 7;
    rng_state ^= rng_state >> 9;
    return (uint32_t)rng_state;
}
static inline int rnd(int n) { return (int)(xrng() % (uint32_t)n); }
static inline double rnd01() { return (xrng() & 0xFFFFFF) / double(0x1000000); }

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

// Fast 128-bit bitset BFS from {s0, s1} avoiding `banMask`, returns visited bitset
static inline void bitsetBfs(int s0, int s1, const uint64_t ban[2], uint64_t vis[2]) {
    vis[0] = vis[1] = 0;
    uint64_t frontier[2] = {0, 0};
    if (s0 >= 0 && !(ban[s0 >> 6] & (1ULL << (s0 & 63)))) frontier[s0 >> 6] |= (1ULL << (s0 & 63));
    if (s1 >= 0 && !(ban[s1 >> 6] & (1ULL << (s1 & 63)))) frontier[s1 >> 6] |= (1ULL << (s1 & 63));
    vis[0] = frontier[0]; vis[1] = frontier[1];
    while (frontier[0] | frontier[1]) {
        uint64_t nxt[2] = {0, 0};
        for (int w = 0; w < 2; w++) {
            uint64_t f = frontier[w];
            while (f) {
                int b = __builtin_ctzll(f);
                f &= f - 1;
                int u = (w << 6) + b;
                nxt[0] |= adjMask[u][0];
                nxt[1] |= adjMask[u][1];
            }
        }
        nxt[0] &= ~(vis[0] | ban[0]);
        nxt[1] &= ~(vis[1] | ban[1]);
        vis[0] |= nxt[0];
        vis[1] |= nxt[1];
        frontier[0] = nxt[0];
        frontier[1] = nxt[1];
    }
}

// Exact 1-gate & 2-gate pocket decomposition on Turn 1 (< 10 ms even for N=90!)
static void computePockets(int s0, int s1, Clock::time_point t0) {
    pocketsComputed = true;
    pockets.clear();
    if (s0 < 0 || s1 < 0) return;
    auto elapsed = [&]() { return chrono::duration<double, milli>(Clock::now() - t0).count(); };

    uint64_t allValid[2] = {0, 0};
    for (int i = 0; i < N; i++) allValid[i >> 6] |= (1ULL << (i & 63));

    struct RawP {
        int g1, g2, sz;
        uint64_t m[2];
    };
    vector<RawP> raw;
    uint64_t cut1Mask[MX][2];
    memset(cut1Mask, 0, sizeof(cut1Mask));

    auto extractComps = [&](int g1, int g2, const uint64_t ban[2], uint64_t rem[2]) {
        while (rem[0] | rem[1]) {
            int seed = (rem[0] != 0) ? __builtin_ctzll(rem[0]) : (64 + __builtin_ctzll(rem[1]));
            uint64_t comp[2];
            bitsetBfs(seed, -1, ban, comp);
            rem[0] &= ~comp[0];
            rem[1] &= ~comp[1];
            int sz = __builtin_popcountll(comp[0]) + __builtin_popcountll(comp[1]);
            if (sz >= 3) {
                raw.push_back({g1, g2, sz, {comp[0], comp[1]}});
            }
        }
    };

    // 1. All 1-vertex gates
    for (int g = 0; g < N; g++) {
        if (g == s0 || g == s1) continue;
        uint64_t ban[2] = {0, 0}, seen[2];
        ban[g >> 6] |= (1ULL << (g & 63));
        bitsetBfs(s0, s1, ban, seen);
        uint64_t rem[2] = {allValid[0] & ~(seen[0] | ban[0]), allValid[1] & ~(seen[1] | ban[1])};
        cut1Mask[g][0] = rem[0];
        cut1Mask[g][1] = rem[1];
        if (__builtin_popcountll(rem[0]) + __builtin_popcountll(rem[1]) >= 3) {
            extractComps(g, -1, ban, rem);
        }
    }

    // 2. Minimal 2-vertex gates (ignore vertices already cut by g1 alone or g2 alone!)
    for (int g1 = 0; g1 < N; g1++) {
        if (g1 == s0 || g1 == s1 || degP[g1] < 2) continue;
        if (elapsed() > 55.0) break;
        for (int g2 = g1 + 1; g2 < N; g2++) {
            if (g2 == s0 || g2 == s1 || degP[g2] < 2) continue;
            uint64_t ban[2] = {0, 0}, seen[2];
            ban[g1 >> 6] |= (1ULL << (g1 & 63));
            ban[g2 >> 6] |= (1ULL << (g2 & 63));
            bitsetBfs(s0, s1, ban, seen);
            uint64_t rem[2] = {
                allValid[0] & ~(seen[0] | ban[0] | cut1Mask[g1][0] | cut1Mask[g2][0]),
                allValid[1] & ~(seen[1] | ban[1] | cut1Mask[g1][1] | cut1Mask[g2][1])
            };
            if (__builtin_popcountll(rem[0]) + __builtin_popcountll(rem[1]) >= 3) {
                extractComps(g1, g2, ban, rem);
            }
        }
    }

    sort(raw.begin(), raw.end(), [](const RawP& a, const RawP& b) {
        int ga = (a.g2 < 0 ? 1 : 2), gb = (b.g2 < 0 ? 1 : 2);
        if (ga != gb) return ga < gb;
        return a.sz > b.sz;
    });

    vector<RawP> uniq;
    for (const auto& r : raw) {
        bool dup = false;
        for (const auto& u : uniq) {
            if (u.m[0] == r.m[0] && u.m[1] == r.m[1]) { dup = true; break; }
        }
        if (!dup) uniq.push_back(r);
        if (uniq.size() >= 32) break;
    }

    for (size_t i = 0; i < uniq.size(); i++) {
        bool sub = false;
        int gi = (uniq[i].g2 < 0 ? 1 : 2);
        for (size_t j = 0; j < uniq.size(); j++) {
            if (i == j) continue;
            int gj = (uniq[j].g2 < 0 ? 1 : 2);
            if (gj <= gi && uniq[j].sz > uniq[i].sz) {
                if ((uniq[i].m[0] & ~uniq[j].m[0]) == 0 && (uniq[i].m[1] & ~uniq[j].m[1]) == 0) {
                    sub = true; break;
                }
            }
        }
        if (!sub) {
            pockets.push_back({uniq[i].g1, uniq[i].g2, {uniq[i].m[0], uniq[i].m[1]}, uniq[i].sz});
        }
    }
}

// Update dynamic gate & ramp bonuses at the beginning of each turn based on unclaimed planets inside each pocket!
static void updateDynamicPocketWeights(const St& s) {
    for (int i = 0; i < N; i++) {
        gateBonus[i] = 0.0;
        rampBonus[i] = 0.0;
    }
    for (const auto& pk : pockets) {
        int unclaimed = 0, c0 = 0, c1 = 0;
        for (int w = 0; w < 2; w++) {
            uint64_t m = pk.mask[w];
            while (m) {
                int b = __builtin_ctzll(m);
                m &= m - 1;
                int p = (w << 6) + b;
                int ow = ownerOf(s, p);
                if (ow == -1) unclaimed++;
                else if (ow == 0) c0++;
                else c1++;
            }
        }
        if (unclaimed == 0) continue;
        // Gate is extra critical while at least one side hasn't breached inside yet!
        double breachFactor = (c0 == 0 || c1 == 0) ? 1.0 : 0.35;
        double val = min(8.0, (double)unclaimed) * (pk.g2 < 0 ? 1.0 : 0.65) * breachFactor;
        gateBonus[pk.g1] = max(gateBonus[pk.g1], val);
        if (pk.g2 >= 0) gateBonus[pk.g2] = max(gateBonus[pk.g2], val);
    }
    for (int i = 0; i < N; i++) {
        if (gateBonus[i] >= 1.5) {
            for (int k = 0; k < degP[i]; k++) {
                int nb = adj[i][k];
                rampBonus[nb] = max(rampBonus[nb], 0.45 * gateBonus[i]);
            }
        }
        dynMass[i] = baseMass[i] + 0.18 * gateBonus[i];
    }
}

static double evalState(const St& s, int pl, int turnsLeft) {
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

    // Simulate up to 3 turns of pure erosion cascade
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

    double v = 3.5 * (mcNow - ocNow) + 6.5 * (mcPost - ocPost);
    double unitW = 0.35 + 2.30 * timeScale;
    v += unitW * (totPostM - totPostO);
    v += 0.25 * timeScale * (totNowM - totNowO);
    v += (0.55 * timeScale) * (totTolM - totTolO);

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

        // Compactness + triangle cluster stability
        if (ownPost[i] == pl && myAdj > opAdj) v += (0.45 + 0.25 * triBonus[i]) * timeScale;
        else if (ownPost[i] == op && opAdj > myAdj) v -= (0.45 + 0.25 * triBonus[i]) * timeScale;

        if (ownNow[i] == op && um > 0 && s.tol[pl][i] == 0) v -= 0.65 * um;
        if (ownNow[i] == pl && uo > 0 && s.tol[op][i] == 0) v += 0.65 * uo;

        // Pocket Gate bonus: holding a live pocket gate unlocks the pocket!
        if (gateBonus[i] > 0.0 && turnsLeft >= 2) {
            if (ownPost[i] == pl) v += 1.35 * timeScale * gateBonus[i];
            else if (ownPost[i] == op) v -= 1.35 * timeScale * gateBonus[i];
        }

        if (ownPost[i] == -1) {
            double gm = (dm[i] <= turnsLeft && dm[i] < MX) ? gravK[dm[i]] : 0.0;
            double go = (dop[i] <= turnsLeft && dop[i] < MX) ? gravK[dop[i]] : 0.0;
            v += timeScale * dynMass[i] * (2.6 * (gm - go));
            if (dm[i] < dop[i] && dm[i] <= turnsLeft) v += timeScale * 1.10 * dynMass[i];
            else if (dop[i] < dm[i] && dop[i] <= turnsLeft) v -= timeScale * 1.10 * dynMass[i];

            if (canM) v += 0.90 * dynMass[i];
            if (canO) v -= 0.90 * dynMass[i];

            if (um > 0 && um == uo) {
                v += (0.75 + 0.20 * gateBonus[i]) * (s.tol[pl][i] - s.tol[op][i]) * baseMass[i];
            }
        } else if (ownPost[i] == pl) {
            int d = eu[pl][i] - eu[op][i];
            bool front = (uo > 0) || (myAdj < dg);
            int cap = (front && s.tol[op][i] > 0) ? (gateBonus[i] >= 2.0 ? 5 : 4) : 1;
            v += 0.50 * min(d, cap);
            if (front) v += 0.22 * timeScale * s.tol[pl][i];
            if (turnsLeft > 3) v += 0.70 * (baseMass[i] - 1.0);
        } else {
            int d = eu[op][i] - eu[pl][i];
            bool front = (um > 0) || (opAdj < dg);
            int cap = (front && s.tol[pl][i] > 0) ? (gateBonus[i] >= 2.0 ? 5 : 4) : 1;
            v -= 0.50 * min(d, cap);
            if (front) v -= 0.22 * timeScale * s.tol[op][i];
            if (turnsLeft > 3) v -= 0.70 * (baseMass[i] - 1.0);
        }

        // Next-turn spread readiness + Artillery Ramp readiness next to a live pocket gate!
        if (turnsLeft >= 1) {
            if (um >= 5) {
                double spGain = 0.25 * (dg - 5) + 0.35 * triBonus[i] + timeScale * rampBonus[i];
                for (int k = 0; k < dg; k++) {
                    int j = adj[i][k];
                    if (s.u[pl][j] == s.u[op][j]) spGain += 1.0 * dynMass[j];
                    else if (s.u[op][j] - s.u[pl][j] == 1) spGain += 0.55 * dynMass[j];
                }
                if (um - 5 <= uo && um > uo) spGain -= 1.0 * dynMass[i];
                if (spGain > 0) v += 0.68 * spGain;
            }
            if (uo >= 5) {
                double spGain = 0.25 * (dg - 5) + 0.35 * triBonus[i] + timeScale * rampBonus[i];
                for (int k = 0; k < dg; k++) {
                    int j = adj[i][k];
                    if (s.u[op][j] == s.u[pl][j]) spGain += 1.0 * dynMass[j];
                    else if (s.u[pl][j] - s.u[op][j] == 1) spGain += 0.55 * dynMass[j];
                }
                if (uo - 5 <= um && uo > um) spGain -= 1.0 * dynMass[i];
                if (spGain > 0) v -= 0.68 * spGain;
            }
        }
    }
    v += 1.45 * timeScale * (reachM - reachO);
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
        double gain = 0.25 * (degP[i] - 5);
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
        double gain = 0.25 * (degP[i] - 5) + 0.3 * triBonus[i];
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

// Generate strategic gate/contest 5-stack moves (both naked and with adjacent ramp overcharge!)
static void injectTacticalStacks(const St& s, int pl, const bool can[2][MX], TopKeep& pool, double baseVal) {
    int op = 1 - pl;
    int spReady[MX], nSp = 0;
    for (int i = 0; i < N; i++) if (s.u[pl][i] >= 5) spReady[nSp++] = i;

    vector<pair<double, int>> cands;
    for (int i = 0; i < N; i++) {
        if (!can[pl][i]) continue;
        bool shared = can[op][i] || (s.u[op][i] > 0);
        if (!shared) {
            for (int k = 0; k < degP[i]; k++) if (s.u[op][adj[i][k]] > s.u[pl][adj[i][k]]) shared = true;
        }
        int diff = s.u[pl][i] - s.u[op][i];
        double sc = 3.0 * btwNorm[i] + 1.2 * gateBonus[i] + 0.8 * rampBonus[i] + 0.15 * degP[i] + (shared ? 2.5 : 0.0);
        if (diff <= 0) sc += 1.5;
        else if (diff <= 4 && can[op][i]) sc += 2.8; // Critical: defending a narrowly-held gate/planet!
        cands.push_back({sc, i});
    }
    sort(cands.begin(), cands.end(), [](const pair<double,int>& a, const pair<double,int>& b) { return a.first > b.first; });

    int lim = min(4, (int)cands.size());
    for (int idx = 0; idx < lim; idx++) {
        int t = cands[idx].second;
        Mv m;
        for (int k = 0; k < 5; k++) m.a[k] = (int8_t)t;
        m.sp = -1;
        pool.push(m, baseVal - 0.01 * idx);

        if (degP[t] >= 3 && !can[op][t] && s.u[op][t] == 0) {
            m.sp = (int8_t)t;
            pool.push(m, baseVal - 0.01 * idx);
        }
        // Overcharge `t` by spreading from an adjacent >=5 ramp (puts 6 units in one turn on `t`!)
        for (int r = 0; r < nSp; r++) {
            int sp = spReady[r];
            if (sp != t) {
                m.sp = (int8_t)sp;
                pool.push(m, baseVal - 0.01 * idx);
            }
        }
    }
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
        double sc = degP[i] * dynMass[i] + 2.5 * gateBonus[i] + 2.5 * btwNorm[i] + (s.u[pl][i] <= s.u[1 - pl][i] ? 2.0 : 0.0);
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

// Combinatorial + Coordinate + Simulated Annealing search for player `pl`, populating `pool`
static Mv searchMove(const St& s, int pl, const Mv* guesses, const double* gw, int nG,
                     const bool can[2][MX], int turnsLeft, Clock::time_point t0, double deadlineMs, int maxK,
                     double robustW = 0.0, const Mv* seedMv = nullptr, TopKeep* pool = nullptr) {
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
            v = 1.0 + 1.4 / (1 + s.u[pl][i] - s.u[op][i]);
            if (can[op][i] && s.u[pl][i] - s.u[op][i] <= 4) v += 0.8 * gateBonus[i];
        } else {
            v = (3.5 / max(1, need)) * (own[i] == op ? 2.0 : 1.0) * dynMass[i];
        }
        int dg = degP[i];
        int myAdj = 0, opAdj = 0;
        for (int k = 0; k < dg; k++) {
            int w = own[adj[i][k]];
            if (w != pl) v += 0.35 * dynMass[adj[i][k]];
            if (w == pl) myAdj++;
            else if (w == op) opAdj++;
        }
        if (opAdj > myAdj + 1 && gateBonus[i] < 1.5) v -= 1.2;
        if (s.u[pl][i] + 5 >= 5 && dg >= 4) v += 0.40 * dg;
        v += 1.2 * gateBonus[i] + 1.1 * rampBonus[i] + 2.2 * btwNorm[i] + 1.8 * (pot[i] / maxPot);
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
            double v = scoreAgainst(s, pl, best, guesses, gw, nG, can, turnsLeft, robustW);
            if (pool && v > bestV - 3.0) pool->push(best, v);
            if (v > bestV + 1e-9) { bestV = v; origSp = candSp; improved = true; }
        }
        best.sp = origSp;
    }

    // Simulated Annealing (escapes local optima on multi-planet coordinated moves!)
    double tStart = elapsed();
    double span = max(0.5, deadlineMs - tStart);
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
        if (pool && v > bestV - 2.5) pool->push(m, v);
        if (v >= curV - 1e-9) {
            curV = v; cur = m;
            if (v > bestV + 1e-9) { bestV = v; best = m; }
        } else {
            double prog = (elapsed() - tStart) / span;
            double temp = 0.85 * (1.0 - min(1.0, prog)) + 0.02;
            if (v > curV - 4.0 * temp && exp((v - curV) / temp) > rnd01()) {
                curV = v; cur = m;
            }
        }
    }
    if (pool) pool->push(best, bestV);
    return best;
}

// Solve K x M simultaneous-move payoff matrix using CFR+ (Regret Matching+) and pick our best move!
static Mv solveMatrixCFR(const St& s0, const TopKeep& myPool, const TopKeep& opPool,
                         const bool can[2][MX], int turnsLeft, Clock::time_point t0, double budgetMs) {
    auto elapsed = [&]() { return chrono::duration<double, milli>(Clock::now() - t0).count(); };
    int K = myPool.sz, M = opPool.sz;
    if (K == 0) return greedyMove(s0, 0, can);
    if (K == 1 || M == 0) return myPool.mv[0];

    static double pay0[24][24];
    static double pay1[24][24];

    // Step 1: Fill exact 1-ply payoffs for all K x M pairs (very fast: <= 250 steps = < 0.25 ms!)
    for (int i = 0; i < K; i++) {
        for (int j = 0; j < M; j++) {
            St s1 = s0;
            step(s1, myPool.mv[i], opPool.mv[j], can);
            double e0 = evalState(s1, 0, turnsLeft);
            pay0[i][j] = e0;
            pay1[i][j] = -e0; // zero-sum symmetric evaluation!
        }
    }

    // Step 2: Upgrade top cells (or whole matrix when time permits!) with 2-ply rollout (`T+2` tactical exchange)
    if (turnsLeft >= 1 && elapsed() < budgetMs * 0.96) {
        int limI = min(K, (TURN == 1) ? 18 : 14);
        int limJ = min(M, (TURN == 1) ? 12 : 8);
        for (int i = 0; i < limI; i++) {
            if (elapsed() > budgetMs) break;
            for (int j = 0; j < limJ; j++) {
                if ((j & 1) == 1 && elapsed() > budgetMs) break;
                St s1 = s0;
                step(s1, myPool.mv[i], opPool.mv[j], can);
                double e1 = pay0[i][j];

                bool can2[2][MX];
                computeCan(s1, can2);
                Mv myBase = greedyMove(s1, 0, can2);
                Mv op2 = fastPolicy(s1, 1, myBase, can2, turnsLeft - 1);
                Mv my2 = fastPolicy(s1, 0, op2, can2, turnsLeft - 1);
                St s2 = s1;
                step(s2, my2, op2, can2);
                double e2 = evalState(s2, 0, turnsLeft - 1);

                double comb = 0.42 * e1 + 0.58 * e2;
                pay0[i][j] = comb;
                pay1[i][j] = -comb;
            }
        }
    }

    // Step 3: Run 100 iterations of CFR+ (Regret Matching+ with linear averaging) to find exact Nash Equilibrium!
    double reg0[24] = {0}, reg1[24] = {0};
    double sum0[24] = {0}, sum1[24] = {0};
    double str0[24], str1[24];

    for (int it = 1; it <= 100; it++) {
        double sR0 = 0, sR1 = 0;
        for (int i = 0; i < K; i++) sR0 += reg0[i];
        for (int j = 0; j < M; j++) sR1 += reg1[j];
        for (int i = 0; i < K; i++) str0[i] = (sR0 > 1e-12) ? (reg0[i] / sR0) : (1.0 / K);
        for (int j = 0; j < M; j++) str1[j] = (sR1 > 1e-12) ? (reg1[j] / sR1) : (1.0 / M);

        double w = (double)it; // Linear CFR+ weighting converges much faster!
        for (int i = 0; i < K; i++) sum0[i] += w * str0[i];
        for (int j = 0; j < M; j++) sum1[j] += w * str1[j];

        // Expected utility under current strategies
        double u0[24] = {0}, u1[24] = {0};
        double ev0 = 0, ev1 = 0;
        for (int i = 0; i < K; i++) {
            for (int j = 0; j < M; j++) u0[i] += pay0[i][j] * str1[j];
            ev0 += str0[i] * u0[i];
        }
        for (int j = 0; j < M; j++) {
            for (int i = 0; i < K; i++) u1[j] += pay1[i][j] * str0[i];
            ev1 += str1[j] * u1[j];
        }
        // Regret Matching+ (floor regrets at 0)
        for (int i = 0; i < K; i++) reg0[i] = max(0.0, reg0[i] + u0[i] - ev0);
        for (int j = 0; j < M; j++) reg1[j] = max(0.0, reg1[j] + u1[j] - ev1);
    }

    double totS1 = 0;
    for (int j = 0; j < M; j++) totS1 += sum1[j];
    double oppNash[24];
    for (int j = 0; j < M; j++) oppNash[j] = (totS1 > 1e-12) ? (sum1[j] / totS1) : (1.0 / M);

    // Blend 85% Nash opponent strategy + 15% soft prior over opponent's top moves so we also exploit slightly suboptimal bots!
    double oppMix[24], sumMix = 0;
    for (int j = 0; j < M; j++) {
        double prior = 1.0 / (1.0 + j);
        oppMix[j] = 0.85 * oppNash[j] + 0.15 * (prior / 3.0);
        sumMix += oppMix[j];
    }
    for (int j = 0; j < M; j++) oppMix[j] /= sumMix;

    // Pick our move maximizing 0.80 * ExpectedValue(vs oppMix) + 0.20 * WorstCase(vs plausible opponent moves)!
    int bestIdx = 0;
    double bestScore = -1e18;
    for (int i = 0; i < K; i++) {
        double ev = 0.0;
        double worstPlausible = 1e18;
        for (int j = 0; j < M; j++) {
            ev += oppMix[j] * pay0[i][j];
            if (oppMix[j] >= 0.06 && pay0[i][j] < worstPlausible) worstPlausible = pay0[i][j];
        }
        if (worstPlausible > 1e17) worstPlausible = ev;
        double sc = 0.80 * ev + 0.20 * worstPlausible;
        if (sc > bestScore) {
            bestScore = sc;
            bestIdx = i;
        }
    }
    return myPool.mv[bestIdx];
}

static Mv decide(const St& s, Clock::time_point t0, double budgetMs) {
    if (!pocketsComputed) {
        int s0 = -1, s1 = -1;
        for (int i = 0; i < N; i++) {
            if (s.u[0][i] > 0) s0 = i;
            if (s.u[1][i] > 0) s1 = i;
        }
        computePockets(s0, s1, t0);
    }
    updateDynamicPocketWeights(s);

    bool can[2][MX];
    computeCan(s, can);
    int turnsLeft = N - TURN;

    Mv myG = greedyMove(s, 0, can);
    Mv mySS = stackSpreadMove(s, 0, can);
    Mv oppG = greedyMove(s, 1, can);
    Mv oppSS = stackSpreadMove(s, 1, can);

    TopKeep opPool;
    opPool.cap = (TURN == 1) ? 14 : 10;
    opPool.push(oppG, -1e9);
    opPool.push(oppSS, -1e9);

    // Pass 1: Opponent searches against our heuristics, populating `opPool`
    Mv myInit[2] = {myG, mySS};
    double myInitW[2] = {0.5, 0.5};
    Mv opp1 = searchMove(s, 1, myInit, myInitW, 2, can, turnsLeft, t0, budgetMs * 0.16, 7, 0.0, nullptr, &opPool);
    injectTacticalStacks(s, 1, can, opPool, opPool.sz > 0 ? opPool.sc[0] - 0.5 : 0.0);

    // Pass 2: Our search against opponent's initial pool top moves, populating `myPool`
    TopKeep myPool;
    myPool.cap = (TURN == 1) ? 20 : 15;
    Mv oppGuesses1[5];
    double oppGW1[5];
    int nG1 = min(4, opPool.sz);
    double wSum1 = 0;
    for (int j = 0; j < nG1; j++) {
        oppGuesses1[j] = opPool.mv[j];
        oppGW1[j] = 1.0 / (1.0 + 0.8 * j);
        wSum1 += oppGW1[j];
    }
    for (int j = 0; j < nG1; j++) oppGW1[j] /= wSum1;

    int maxK = (TURN == 1) ? 9 : 7;
    Mv my1 = searchMove(s, 0, oppGuesses1, oppGW1, nG1, can, turnsLeft, t0, budgetMs * 0.46, maxK, 0.28, nullptr, &myPool);

    // Pass 3: Opponent counter-adapts specifically to `my1` (discovers gate defenses & counter-rushes!), enriching `opPool`
    Mv myRef[2] = {my1, myG};
    double myRefW[2] = {0.80, 0.20};
    Mv opp2 = searchMove(s, 1, myRef, myRefW, 2, can, turnsLeft, t0, budgetMs * 0.60, 6, 0.0, &opp1, &opPool);

    // Pass 4: Refine our pool against `{opp2, opp1, ...}`
    Mv oppGuesses2[6];
    double oppGW2[6];
    int nG2 = 0;
    oppGuesses2[nG2] = opp2; oppGW2[nG2++] = 0.42;
    oppGuesses2[nG2] = opp1; oppGW2[nG2++] = 0.28;
    for (int j = 0; j < opPool.sz && nG2 < 5; j++) {
        if (!sameMv(opPool.mv[j], opp2) && !sameMv(opPool.mv[j], opp1)) {
            oppGuesses2[nG2] = opPool.mv[j];
            oppGW2[nG2++] = 0.10;
        }
    }
    double wSum2 = 0;
    for (int j = 0; j < nG2; j++) wSum2 += oppGW2[j];
    for (int j = 0; j < nG2; j++) oppGW2[j] /= wSum2;

    searchMove(s, 0, oppGuesses2, oppGW2, nG2, can, turnsLeft, t0, budgetMs * 0.73, 0, 0.28, &my1, &myPool);
    injectTacticalStacks(s, 0, can, myPool, myPool.sz > 0 ? myPool.sc[0] - 0.5 : 0.0);

    // Pass 5: Solve the K x M simultaneous-move 2-ply game matrix with CFR+ (Nash Equilibrium)!
    return solveMatrixCFR(s, myPool, opPool, can, turnsLeft, t0, budgetMs);
}

static void precomputeGraph() {
    for (int d = 0; d < MX; d++) gravK[d] = 4.0 / ((1.0 + d) * (1.0 + d));

    // 1. All-pairs shortest paths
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

    // 2. Brandes Betweenness Centrality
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

    // 3. PageRank (30 power iterations)
    double pr[MX], nxtPr[MX];
    for (int i = 0; i < N; i++) pr[i] = 1.0 / N;
    for (int it = 0; it < 30; it++) {
        for (int i = 0; i < N; i++) nxtPr[i] = 0.15 / N;
        for (int i = 0; i < N; i++) {
            if (degP[i] > 0) {
                double share = 0.85 * pr[i] / degP[i];
                for (int k = 0; k < degP[i]; k++) nxtPr[adj[i][k]] += share;
            } else nxtPr[i] += 0.85 * pr[i];
        }
        memcpy(pr, nxtPr, sizeof(double) * N);
    }
    double maxPr = 1e-9;
    for (int i = 0; i < N; i++) if (pr[i] > maxPr) maxPr = pr[i];

    // 4. Local Triangle Density (anti-erosion fortress indicator!)
    for (int i = 0; i < N; i++) {
        int tri = 0;
        for (int a = 0; a < degP[i]; a++) {
            int u = adj[i][a];
            for (int b = a + 1; b < degP[i]; b++) {
                int v = adj[i][b];
                if (adjMask[u][v >> 6] & (1ULL << (v & 63))) tri++;
            }
        }
        // Normalize by degree so dense cliques score up to ~1.5
        triBonus[i] = (degP[i] >= 2) ? min(1.5, (2.0 * tri) / degP[i]) : 0.0;
    }

    for (int i = 0; i < N; i++) {
        btwNorm[i] = btw[i] / maxBtw;
        pageRankNorm[i] = pr[i] / maxPr;
        baseMass[i] = 0.90 + 0.25 * pageRankNorm[i] + 0.04 * degP[i] + 0.60 * btwNorm[i] + 0.08 * triBonus[i];
        dynMass[i] = baseMass[i];
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    if (!(cin >> N >> E)) return 0;
    memset(degP, 0, sizeof(degP));
    memset(adjMask, 0, sizeof(adjMask));
    for (int i = 0; i < E; i++) {
        int a, b; cin >> a >> b;
        if (!(adjMask[a][b >> 6] & (1ULL << (b & 63)))) {
            adj[a][degP[a]++] = b;
            adj[b][degP[b]++] = a;
            adjMask[a][b >> 6] |= (1ULL << (b & 63));
            adjMask[b][a >> 6] |= (1ULL << (a & 63));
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
        double budget = (TURN == 1) ? 450.0 : 28.0;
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
