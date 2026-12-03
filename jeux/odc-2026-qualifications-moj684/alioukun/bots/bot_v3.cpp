// alioukun v3 : simply_ablaye v3 + territoire gravitationnel.
// Le territoire de simply_ablaye compte +1 / -1 pour chaque planete neutre plus proche de nous / de l'adversaire,
// quelle que soit la distance. Ici chaque planete neutre attire avec la force m / (1 + d)^2 (d = distance BFS a nos
// planetes, m = 1 + 0.1 * degre), normalisee pour qu'une voisine vaille 1 : g(d) = 4 / (1 + d)^2.
//   GRAV 0 : territoire d'origine ; GRAV 1 : m * (g(d_moi) - g(d_adv)) ; GRAV 2 : signe d'origine * m * g(d le plus court)
// Base : simply_ablaye/bots/bot_v3.cpp (copie, citee dans alioukun/README.md).
#ifndef GRAV
#define GRAV 1
#endif
#ifndef WT
#define WT 0.6
#endif
// ODC 2026 v3 : v2 + contrôle du temps dans toutes les boucles (v2 a dépassé 50 ms sur une grande carte).
// v2 : simulation exacte d'un tour + recherche locale (hill climbing) sur nos 5 placements et la propagation,
// contre un coup adverse prédit ; évaluation = planètes contrôlées + territoire (planètes plus proches de nous, BFS).
#include <bits/stdc++.h>
using namespace std;
using Clock = chrono::steady_clock;
static Clock::time_point T0;
static double el() { return chrono::duration<double>(Clock::now() - T0).count(); }
static uint64_t rs = 88172645463325252ULL;
static inline uint64_t xr() { rs ^= rs << 7; rs ^= rs >> 9; return rs; }
static inline int rnd(int n) { return (int)(xr() % (uint64_t)n); }

int P, E, TURN, NT;
vector<vector<int>> adj;
struct St { int u[90][2], tol[90][2]; int own[90]; }; // own: 0 personne, 1 joueur0 (moi), 2 joueur1
struct Mv { int a[5]; int sp; };
static inline void updOwn(St& s, int p) { s.own[p] = s.u[p][0] > s.u[p][1] ? 1 : s.u[p][1] > s.u[p][0] ? 2 : 0; }
bool reach(const St& s, int p, int pl) {
    if (s.tol[p][pl] <= 0) return false;
    if (s.u[p][pl] > 0) return true;
    for (int q : adj[p]) if (s.own[q] == pl + 1) return true;
    return false;
}
void step(St& s, const Mv* m) {
    bool R[2][90];
    for (int pl = 0; pl < 2; pl++) for (int p = 0; p < P; p++) R[pl][p] = reach(s, p, pl);
    for (int pl = 0; pl < 2; pl++) {
        int cnt[90] = {0};
        for (int k = 0; k < 5; k++) if (m[pl].a[k] >= 0 && R[pl][m[pl].a[k]]) cnt[m[pl].a[k]]++;
        for (int p = 0; p < P; p++) if (cnt[p]) { s.u[p][pl] += cnt[p]; s.tol[p][pl]--; }
    }
    for (int p = 0; p < P; p++) updOwn(s, p);
    for (int pl = 0; pl < 2; pl++) { int p = m[pl].sp; if (p >= 0 && s.u[p][pl] >= 5) { s.u[p][pl] -= 5; for (int q : adj[p]) s.u[q][pl]++; } }
    for (int p = 0; p < P; p++) updOwn(s, p);
    int loss[90][2] = {{0}};
    for (int p = 0; p < P; p++) {
        int c1 = 0, c2 = 0; for (int q : adj[p]) { c1 += s.own[q] == 1; c2 += s.own[q] == 2; }
        if (c2 > c1 && s.u[p][0] > 0) loss[p][0] = 1;
        if (c1 > c2 && s.u[p][1] > 0) loss[p][1] = 1;
    }
    for (int p = 0; p < P; p++) { s.u[p][0] -= loss[p][0]; s.u[p][1] -= loss[p][1]; updOwn(s, p); }
}
// évaluation du point de vue du joueur pl
double W_TERR = WT, W_UNIT = 0.02;
double evalS(const St& s, int pl, int turnsLeft) {
    int me = pl + 1, op = 2 - pl;
    double sc = 0; int dm[90], dop[90]; int q1[90], h1 = 0, t1 = 0, q2[90], h2 = 0, t2 = 0;
    for (int p = 0; p < P; p++) {
        dm[p] = dop[p] = 1000;
        if (s.own[p] == me) { sc += 1; dm[p] = 0; q1[t1++] = p; }
        else if (s.own[p] == op) { sc -= 1; dop[p] = 0; q2[t2++] = p; }
    }
    if (turnsLeft <= 0) return sc * 100;
    while (h1 < t1) { int p = q1[h1++]; for (int q : adj[p]) if (dm[q] == 1000) { dm[q] = dm[p] + 1; q1[t1++] = q; } }
    while (h2 < t2) { int p = q2[h2++]; for (int q : adj[p]) if (dop[q] == 1000) { dop[q] = dop[p] + 1; q2[t2++] = q; } }
    double terr = 0;
    for (int p = 0; p < P; p++) if (s.own[p] == 0) {
#if GRAV == 0
        if (dm[p] < dop[p]) terr += 1; else if (dop[p] < dm[p]) terr -= 1;
#else
        {
            double m = 1.0 + 0.1 * adj[p].size();
            double gm = dm[p] >= 1000 ? 0.0 : 4.0 / ((1.0 + dm[p]) * (1.0 + dm[p]));
            double go = dop[p] >= 1000 ? 0.0 : 4.0 / ((1.0 + dop[p]) * (1.0 + dop[p]));
#if GRAV == 1
            terr += m * (gm - go);
#else
            if (dm[p] < dop[p]) terr += m * gm; else if (dop[p] < dm[p]) terr -= m * go;
#endif
        }
#endif
        // progression sur une planète disputée
        int a = s.u[p][pl], b = s.u[p][1 - pl];
        if (a == b && a > 0) terr += 0.0;
    }
    double un = 0;
    for (int p = 0; p < P; p++) {
        // unités utiles : sur planètes frontières (voisines d'autres que moi), et capacité restante (tolérance)
        bool front = false; for (int q : adj[p]) if (s.own[q] != me) front = true;
        if (s.own[p] == me && front) un += min(s.u[p][pl] - s.u[p][1 - pl], 6) + 0.3 * s.tol[p][pl];
        if (s.own[p] == op) un -= min(s.u[p][1 - pl] - s.u[p][pl], 6) + 0.3 * s.tol[p][1 - pl];
    }
    double w = min(1.0, turnsLeft / 6.0);
    return sc * 100 + W_TERR * 100 * w * terr + W_UNIT * 100 * un;
}
// coup glouton de base pour pl : chaque unité sur la meilleure planète au sens de l'évaluation (sans adversaire)
vector<int> reachList(const St& s, int pl) { vector<int> r; for (int p = 0; p < P; p++) if (reach(s, p, pl)) r.push_back(p); return r; }
Mv randomMv(const vector<int>& R) { Mv m; for (int k = 0; k < 5; k++) m.a[k] = R.empty() ? 0 : R[rnd(R.size())]; m.sp = -1; return m; }
double score(const St& s0, const Mv& mine, const Mv& his, int pl, int tl) {
    St s = s0; Mv mm[2]; mm[pl] = mine; mm[1 - pl] = his; step(s, mm); return evalS(s, pl, tl);
}
Mv climb(const St& s0, int pl, const Mv& his, double until, Mv start) {
    vector<int> R = reachList(s0, pl);
    if (R.empty()) { Mv m; for (int k = 0; k < 5; k++) m.a[k] = 0; m.sp = -1; return m; }
    vector<int> SP = {-1}; for (int p = 0; p < P; p++) if (s0.u[p][pl] >= 0 && s0.u[p][pl] + 5 >= 5 && s0.u[p][pl] > 0) SP.push_back(p);
    int tl = NT - TURN;
    Mv best = start; double bs = score(s0, best, his, pl, tl);
    // départs : tout sur une planète, pour chaque planète
    for (int p : R) { if (el() > until) return best; Mv m; for (int k = 0; k < 5; k++) m.a[k] = p; m.sp = -1; double v = score(s0, m, his, pl, tl); if (v > bs) { bs = v; best = m; } }
    // glouton unité par unité
    { Mv m = best; for (int k = 0; k < 5; k++) { if (el() > until) break; int bp = m.a[k]; double bv = -1e18; for (int p : R) { m.a[k] = p; double v = score(s0, m, his, pl, tl); if (v > bv) { bv = v; bp = p; } } m.a[k] = bp; }
      for (int sp : SP) { if (el() > until) break; m.sp = sp; double v = score(s0, m, his, pl, tl); if (v > bs) { bs = v; best = m; } } }
    Mv cur = best; double cs = bs; int it = 0;
    while (true) {
        if ((++it & 3) == 0 && el() > until) break;
        Mv m = cur; int r = rnd(10);
        if (r < 6) m.a[rnd(5)] = R[rnd(R.size())];
        else if (r < 8) { int p = R[rnd(R.size())]; int n = 1 + rnd(5); for (int k = 0; k < n; k++) m.a[rnd(5)] = p; }
        else m.sp = SP[rnd(SP.size())];
        double v = score(s0, m, his, pl, tl);
        if (v >= cs) { cs = v; cur = m; if (v > bs) { bs = v; best = m; } }
    }
    return best;
}
int main() {
    cin >> P >> E; adj.assign(P, {});
    for (int i = 0; i < E; i++) { int a, b; cin >> a >> b; adj[a].push_back(b); adj[b].push_back(a); }
    NT = P;
    St s; memset(&s, 0, sizeof s);
    for (TURN = 1;; TURN++) {
        for (int i = 0; i < P; i++) { int c; if (!(cin >> s.u[i][0] >> s.tol[i][0] >> s.u[i][1] >> s.tol[i][1] >> c)) return 0; }
        T0 = Clock::now();
        for (int p = 0; p < P; p++) updOwn(s, p);
        double budget = TURN == 1 ? 0.3 : 0.030;
        Mv none; for (int k = 0; k < 5; k++) none.a[k] = -1; none.sp = -1;
        Mv his = climb(s, 1, none, budget * 0.35, none);
        Mv mine = climb(s, 0, his, budget * 0.7, none);
        his = climb(s, 1, mine, budget * 0.8, his);
        mine = climb(s, 0, his, budget, mine);
        for (int k = 0; k < 5; k++) cout << (mine.a[k] < 0 ? 0 : mine.a[k]) << "\n";
        if (mine.sp >= 0) cout << mine.sp << "\n"; else cout << "NONE\n";
        cout.flush();
        cerr << "t=" << TURN << " ms=" << (int)(el() * 1000) << endl;
    }
}
