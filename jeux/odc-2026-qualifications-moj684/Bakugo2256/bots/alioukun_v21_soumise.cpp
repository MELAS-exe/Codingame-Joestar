#pragma GCC optimize("O3,unroll-loops")
// alioukun v21 (C++) = Hybride Ultime :
//  1. Gate Feeder Overcharge (OVER calibre >=6 unites vs 5 unites : garde la planete nourrisseuse vivante 6-5=1 apres spread !)
//  2. Correction du bug multi-nourrisseurs dans decide() et fastPolicy() + portes simples & doubles symetriques (effGate) + GW/NW
//  3. Double Arbitrage Final : Equilibre de Nash simultane a 2 tours (Regret Matching LAD=1 avec politique de porte rapide)
//     qui extrait la vraie distribution mixte adverse de Nash sans cyclage best-response, couple a score2Ply (fastPolicy) !
// alioukun v19 (C++) = v17 + Decoded Top-3 Strategy :
// 1. Gate Feeder Overcharge (OVER) : detecte les portes simples (gateSz) et doubles symetriques (effGate), et valorise
//    le pre-chargement d'un nourrisseur voisin a >= 5 unites ([F,F,F,F,F, spread(start)] au tour 1 -> [G,G,G,G,G, spread(F)]
//    au tour 2 = injection de 6 unites en un tour contre 5 max sans nourrisseur, retourne les poches graines 55 et 99).
// 2. Correction du bug multi-nourrisseurs dans decide() et fastPolicy() : v17 s'arretait au premier indice >= 5 unites
//    (souvent le depart) et ne testait pas la propagation depuis le vrai voisin nourrisseur de la porte visee.
// 3. Controle des portes (GW=2.5) + voisinage des noeuds disputes (NW=1.5) (+1.27 vs v17 sur 180 parties).
// 4. Wave-Surfing Leapfrog & Economie Texel : W_SPR=0.95, W_TOL=0.72, decote des unites zombies isolees chez l'ennemi (ZOMBIE=0.45),
//    et vision 2-ply renforcee sur les cartes a poche (P_W_E1=0.65 au lieu de 0.85).
// alioukun v17 (C++) = v16 (bandit) + evaluation acceleree de Bakugo2256 v4.4 (erosion incrementale, comptes de
//  voisines reutilises, BFS arretes tot) : meme resultat (verifie par -DEVALCHECK), plus de recherche sur CodinGame.
// alioukun v16 (C++) = v13 + bandit sur le modele adverse (guide, section 5 « Contextual Bandits ») :
//  au tour t+1, la tolerance adverse dit exactement sur quelles planetes il a pose au tour t. On compare cet ensemble a
//  chacune de nos 6 hypotheses (recherche miroir opp1/opp2, glouton, empile+propage, pile disputee 0/1) par Jaccard,
//  moyenne glissante, et on repondere les hypotheses : le bot s'adapte au style de chaque adversaire.
// alioukun v13 (C++) = v12 + strategie selon le type de carte, detecte au tour 1 :
//  - « poche » : une zone sans depart, fermee par 1 ou 2 portes, fait au moins 20 % de la carte (49 cartes sur 90) ;
//  - « ouverte » : le reste. Chaque type a son jeu de parametres (variables O_* pour les cartes ouvertes en arene).
// Pourquoi : v12 contre Bakugo2256 v4.1 (38,50 pts) en arene : poches 69 V / 21 D (+6,57), ouvertes 38 V / 36 D (+0,46).
// Mesures v13 (avant 1er tour 0,85 sur poches) contre v4.1, 90 cartes x 2 places x 2 : 207 V / 116 D / 37 N (+3,70),
// poches 143 V / 36 D (+7,63), ouvertes 63 V / 77 D (-0,84) ; en ligne contre le top 10 (graines 11-44) :
// 20 V / 11 D / 7 N (+56), dont Insomniacc (n. 1) 2 V / 1 N / 1 D (v4.1 : 1 V / 3 D).
// alioukun v12 (C++) = v10 (37,38 pts) + garde-fous de temps + terme « planete verrouillee » (Bakugo2256 v4).
// + tolerance sur le mur (Sembene v9, WT) + pragma O3 (CodinGame compile sans -O, trouve par Sembene).
// Horloge verifiee a chaque iteration (un tour a 55 ms vu sur CG avec la verification toutes les 16 iterations).
// Pourquoi : 3 des 26 defaites de v10 au classement sont des timeouts (tours 14-25). Budget 25 ms (arret a 28) au lieu de 28,
// (18 ms coutait -2,12 planetes / partie : test local 9 ms contre 14 ms, CodinGame etant ~1,8 x plus lent),
// Tolerance gardee sur une egalite W_TIE 2,0 au lieu de 0,75 (le n. 1 tient les egalites par propagation au lieu de
// bruler sa tolerance) : contre v4.1, 225 V / 96 D (+5,08) au lieu de 207 V / 116 D ; ouvertes 76 V / 65 D au lieu de 63 / 77.
// Reglages (arene locale, 180 parties chacun) : verrou 6 (+2,33 vs 3), unites 1,6 (+1,28), portes 1,5, prudence 0,55 ;
// combinaison C1 : +1,98 vs (verrou 6 + unites 1,6). v12 (verrou 3) vs v10 : 101 V / 48 D (+3,72) ; vs Sembene v9 : +3,17.
// Essais rejetes : simulation 3 tours (-3,17), porte de poche (bruit), poids 2e tour 0,25 (-3,10), budget 48 ms (0).
// horloge verifiee dans toutes les boucles (reservoir, 2-ply), arret d'urgence. Parametres lisibles en variables
// d'environnement (arene locale uniquement ; sur CodinGame : valeurs par defaut).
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
#include <cstdlib>

using namespace std;
using Clock = chrono::steady_clock;

static const int MX = 96;
static int N, E, TURN;
static double envd(const char* k, double d) { const char* v = getenv(k); return v ? atof(v) : d; }
static double P_BUDGET = envd("BUDGET", 23.0);
static double P_LOCKW = envd("LOCKW", 6.0);
static double P_GATEW = envd("GATEW", 1.5);
static double P_RING2 = envd("RING2", 0.03);
static int P_LOCKD = (int)envd("LOCKD", 1), P_LOCKT = (int)envd("LOCKT", 0);
static double W_NOW = envd("W_NOW", 3.5), W_POST = envd("W_POST", 6.5);
static double W_UNIT0 = envd("W_UNIT0", 0.35), W_UNIT1 = envd("W_UNIT1", 1.6), W_UNOW = envd("W_UNOW", 0.25);
static double W_TOL = envd("W_TOL", 0.72), W_COMP = envd("W_COMP", 0.45), W_STRAND = envd("W_STRAND", 0.65);
static double W_GRAV = envd("W_GRAV", 2.6), W_VOR = envd("W_VOR", 1.05), W_CAN = envd("W_CAN", 0.90);
static double W_MARG = envd("W_MARG", 0.50), W_FTOL = envd("W_FTOL", 0.20), W_MASS = envd("W_MASS", 0.70);
static double W_SPR = envd("W_SPR", 0.95), W_REACH = envd("W_REACH", 1.45), W_ROB = envd("W_ROB", 0.55);
static double W_GW = envd("GW", 2.5), W_NW = envd("NW", 1.5), W_OVER = envd("OVER", 2.1), W_ZOMBIE = envd("ZOMBIE", 0.45);
static double W_E1 = envd("W_E1", 0.44), W_TIE = envd("W_TIE", 2.0);
static int P_NERODE = (int)envd("NERODE", 3);
static double W_WT = envd("WT", 3.0);
static double W_POCK = envd("POCKW", 0.0);
static double P_BANDIT = envd("BANDIT", 1.0);   // force de la repondération (0 = poids fixes de v13)
static double P_BALPHA = envd("BALPHA", 0.3);   // vitesse de la moyenne glissante
static int P_ROLLD = (int)envd("ROLLD", 1);
static int P_POCKMIN = (int)envd("POCKMIN", 3);
static bool gWall[2][MX];
static int gMapClass = 0;      // 0 = ouverte, 1 = poche
static int gPocketMax = 0;
static void applyClassParams() {
    if (gMapClass == 1) {         // poche : valeurs par defaut (reglees sur les poches) + 1er tour 0,85
        W_E1 = envd("P_W_E1", 0.65);
        return;
    }
    W_E1 = envd("O_W_E1", 0.44);       // ouvertes : 0,85 y perd (-2,68)
    // cartes ouvertes (arene, contre Bakugo2256 v4.1, 41 cartes x 2 places x 2) : portes 0,6 + mur 5 + unites 2,3
    // + prudence 0,34 : +1,76 (82 V / 64 D) contre -0,49 (78 V / 74 D) avec les reglages des poches.
    P_LOCKW = envd("O_LOCKW", P_LOCKW); P_GATEW = envd("O_GATEW", 0.6);
    W_UNIT1 = envd("O_W_UNIT1", 2.3); W_ROB = envd("O_W_ROB", 0.34); W_WT = envd("O_WT", 5.0);
    W_GRAV = envd("O_W_GRAV", W_GRAV); W_VOR = envd("O_W_VOR", W_VOR);
    W_REACH = envd("O_W_REACH", W_REACH); W_COMP = envd("O_W_COMP", W_COMP); W_TOL = envd("O_W_TOL", W_TOL);
    W_SPR = envd("O_W_SPR", W_SPR); W_MARG = envd("O_W_MARG", W_MARG); W_UNIT0 = envd("O_W_UNIT0", W_UNIT0);
}
static Clock::time_point G_T0;
static double G_HARD = 1e9;
static inline bool hardStop() { return chrono::duration<double, milli>(Clock::now() - G_T0).count() > G_HARD; }
static int degP[MX];
static int adj[MX][MX];
static int distG[MX][MX];
static double massP[MX];
static double btwNorm[MX];
static double gravK[MX];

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
// hypotheses : 0 opp1, 1 opp2, 2 glouton, 3 empile+propage, 4 pile disputee 0, 5 pile disputee 1
static Mv gHyp[6];
static bool gHypOk[6];
static double gAcc[6] = {0.5, 0.5, 0.5, 0.5, 0.5, 0.5};
static int8_t gPrevTol[96];
static bool gPrevCan[96];
static Mv gPrevHyp[6];
static bool gPrevHypOk[6];
static inline double banditMul(int h) {
    if (P_BANDIT <= 0) return 1.0;
    double m = 0; for (int k = 0; k < 6; k++) m += gAcc[k]; m /= 6.0;
    double r = (0.25 + gAcc[h]) / (0.25 + m);
    return pow(r, P_BANDIT);
}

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
static double effGate[MX];
// Type de carte : plus grande zone sans depart separee des deux departs par 1 planete (gateSz) ou 2 planetes.
static void classifyMap(int sa, int sb) {
    int best = 0;
    for (int p = 0; p < N; p++) {
        effGate[p] = (double)gateSz[p];
        if (gateSz[p] > best) best = gateSz[p];
    }
    int comp[MX], q[MX];
    for (int p = 0; p < N; p++) {
        if (p == sa || p == sb) continue;
        for (int r = p + 1; r < N; r++) {
            if (r == sa || r == sb) continue;
            for (int i = 0; i < N; i++) comp[i] = 0;
            comp[p] = comp[r] = 2;
            int h = 0, t = 0;
            q[t++] = sa; comp[sa] = 1;
            if (comp[sb] == 0) { q[t++] = sb; comp[sb] = 1; }
            while (h < t) { int x = q[h++]; for (int k = 0; k < degP[x]; k++) { int w = adj[x][k]; if (comp[w] == 0) { comp[w] = 1; q[t++] = w; } } }
            int sz = N - t - 2;
            if (sz > best) best = sz;
            if (sz >= 4 && gateSz[p] == 0 && gateSz[r] == 0 &&
                abs(distG[sa][p] - distG[sb][p]) <= 1 && abs(distG[sa][r] - distG[sb][r]) <= 1) {
                bool sub1 = false;
                for (int i = 0; i < N; i++) if (comp[i] == 0 && gateSz[i] >= sz - 1) { sub1 = true; break; }
                if (!sub1) {
                    if (0.55 * sz > effGate[p]) effGate[p] = 0.55 * sz;
                    if (0.55 * sz > effGate[r]) effGate[r] = 0.55 * sz;
                }
            }
        }
    }
    gPocketMax = best;
    gMapClass = (best * 5 >= N) ? 1 : 0;
}

// Sembene v9 : zones fixees au tour 1 par distance aux departs ; le mur d'un joueur = ses planetes de zone qui
// touchent le milieu ou la zone adverse.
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

#ifdef EVALCHECK
static double evalStateRef(const St& s, int pl, int turnsLeft) {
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
    int nErode = min(P_NERODE, turnsLeft);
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
    double v = W_NOW * (mcNow - ocNow) + W_POST * (mcPost - ocPost);

    // True unit value on SURVIVING units (~2.65 pts/unit in early/midgame = 1 planet per ~3.7 units!)
    double unitW = W_UNIT0 + W_UNIT1 * timeScale;
    v += unitW * (totPostM - totPostO);
    // Also mild credit for current units so immediate sacrifices aren't over-penalized if they survive
    v += W_UNOW * timeScale * (totNowM - totNowO);

    // Global tolerance conservation (rewards concentrated 5-stacks over wasteful 1-1-1-1-1 scatter)
    v += (W_TOL * timeScale) * (totTolM - totTolO);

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
        if (ownPost[i] == pl && myAdj > opAdj) v += W_COMP * timeScale;
        else if (ownPost[i] == op && opAdj > myAdj) v -= W_COMP * timeScale;

        if (ownNow[i] == op && um > 0 && s.tol[pl][i] == 0) v -= W_STRAND * um; // dead stranded units!
        if (ownNow[i] == pl && uo > 0 && s.tol[op][i] == 0) v += W_STRAND * uo;

        if (ownPost[i] == -1) {
            double gm = (dm[i] <= turnsLeft && dm[i] < MX) ? gravK[dm[i]] : 0.0;
            double go = (dop[i] <= turnsLeft && dop[i] < MX) ? gravK[dop[i]] : 0.0;
            v += timeScale * massP[i] * (W_GRAV * (gm - go));
            if (dm[i] < dop[i] && dm[i] <= turnsLeft) v += timeScale * W_VOR * massP[i];
            else if (dop[i] < dm[i] && dop[i] <= turnsLeft) v -= timeScale * W_VOR * massP[i];

            if (canM) v += W_CAN * massP[i];
            if (canO) v -= W_CAN * massP[i];

            if (um > 0 && um == uo) {
                v += W_TIE * (s.tol[pl][i] - s.tol[op][i]) * massP[i];
            }
        } else if (ownPost[i] == pl) {
            int d = eu[pl][i] - eu[op][i];
            bool front = (uo > 0) || (myAdj < dg);
            int cap = (front && s.tol[op][i] > 0) ? 4 : 1;
            v += W_MARG * min(d, cap);
            if (front) v += W_FTOL * timeScale * s.tol[pl][i];
            if (turnsLeft > 3) v += W_MASS * (massP[i] - 1.0);
        } else {
            int d = eu[op][i] - eu[pl][i];
            bool front = (um > 0) || (opAdj < dg);
            int cap = (front && s.tol[pl][i] > 0) ? 4 : 1;
            v -= W_MARG * min(d, cap);
            if (front) v -= W_FTOL * timeScale * s.tol[op][i];
            if (turnsLeft > 3) v -= W_MASS * (massP[i] - 1.0);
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
                if (spGain > 0) v += W_SPR * spGain;
            }
            if (uo >= 5) {
                double spGain = 0.25 * (dg - 5);
                for (int k = 0; k < dg; k++) {
                    int j = adj[i][k];
                    if (s.u[op][j] == s.u[pl][j]) spGain += 1.0 * massP[j];
                    else if (s.u[pl][j] - s.u[op][j] == 1) spGain += 0.5 * massP[j];
                }
                if (uo - 5 <= um && uo > um) spGain -= 1.0 * massP[i];
                if (spGain > 0) v -= W_SPR * spGain;
            }
        }
    }
    v += W_REACH * timeScale * (reachM - reachO);
    // porte de poche : tenir (apres erosion) une planete qui ferme une zone sans depart = la zone a venir
    if (W_POCK > 0) for (int i = 0; i < N; i++) if (gateSz[i] >= P_POCKMIN) {
        if (ownPost[i] == pl) v += W_POCK * timeScale * gateSz[i];
        else if (ownPost[i] == op) v -= W_POCK * timeScale * gateSz[i];
    }
    if (W_WT > 0) for (int i = 0; i < N; i++) if (gWall[0][i] || gWall[1][i]) v += W_WT * timeScale * (s.tol[pl][i] - s.tol[op][i]);
    // Bakugo2256 v4 : planete disputee a egalite (+-1) dont les deux tolerances sont a 0 : seule la propagation
    // la fera basculer ; on compte le stock d'unites des voisines (+ RING2 x l'anneau suivant).
    if (P_LOCKW > 0 && turnsLeft >= 2) {
        for (int c = 0; c < N; c++) {
            int um = s.u[pl][c], uo = s.u[op][c];
            if (abs(um - uo) > P_LOCKD || (um == 0 && uo == 0)) continue;
            if (s.tol[pl][c] > P_LOCKT || s.tol[op][c] > P_LOCKT) continue;
            double pm = 0, po = 0;
            for (int k = 0; k < degP[c]; k++) {
                int q = adj[c][k];
                pm += s.u[pl][q]; po += s.u[op][q];
                for (int k2 = 0; k2 < degP[q]; k2++) {
                    int r = adj[q][k2];
                    if (r == c) continue;
                    pm += P_RING2 * s.u[pl][r]; po += P_RING2 * s.u[op][r];
                }
            }
            double gw = P_LOCKW * massP[c] + P_GATEW * gateSz[c];
            double d = pm - po; if (d > 5) d = 5; if (d < -5) d = -5;
            v += gw * d / 5.0;
        }
    }
    return v;
}

#endif
static double evalStateFast(const St& s, int pl, int turnsLeft) {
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
    int nErode = min(P_NERODE, turnsLeft);
    // Bakugo2256 v4.4 : cascade d'erosion incrementale (comptes de voisines tenus a jour, arret si rien ne tombe) ;
    // cnt0/cnt1 = comptes avant erosion, reutilises plus bas (resultat identique, ~1,8 x plus rapide).
    int8_t cnt0[MX], cnt1[MX], postC0[MX], postC1[MX];
    {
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
        memcpy(postC0, c0, N); memcpy(postC1, c1, N);
    }

    int8_t ownPost[MX];
    int mcPost = 0, ocPost = 0;
    int totPostM = 0, totPostO = 0;
    double zombM = 0.0, zombO = 0.0;
    for (int i = 0; i < N; i++) {
        int um = eu[pl][i], uo = eu[op][i];
        totPostM += um; totPostO += uo;
        if (um > uo) {
            ownPost[i] = (int8_t)pl; mcPost++;
            if (W_ZOMBIE > 0 && uo > 0) {
                int mA = pl == 0 ? postC0[i] : postC1[i], oA = pl == 0 ? postC1[i] : postC0[i];
                int g = um - uo;
                if (s.tol[op][i] == 0 || g >= 5 || (mA > oA && g >= 2)) zombO += uo;
                else if (g >= 3) zombO += 0.5 * uo;
            }
        } else if (uo > um) {
            ownPost[i] = (int8_t)op; ocPost++;
            if (W_ZOMBIE > 0 && um > 0) {
                int mA = pl == 0 ? postC0[i] : postC1[i], oA = pl == 0 ? postC1[i] : postC0[i];
                int g = uo - um;
                if (s.tol[pl][i] == 0 || g >= 5 || (oA > mA && g >= 2)) zombM += um;
                else if (g >= 3) zombM += 0.5 * um;
            }
        } else ownPost[i] = -1;
    }

    double timeScale = min(1.0, turnsLeft / 10.0);

    // Blend current control (35%) and post-erosion durable control (65%)!
    double v = W_NOW * (mcNow - ocNow) + W_POST * (mcPost - ocPost);

    // True unit value on SURVIVING units (~2.65 pts/unit in early/midgame = 1 planet per ~3.7 units!)
    double unitW = W_UNIT0 + W_UNIT1 * timeScale;
    v += unitW * ((totPostM - totPostO) - W_ZOMBIE * (zombM - zombO));
    // Also mild credit for current units so immediate sacrifices aren't over-penalized if they survive
    v += W_UNOW * timeScale * (totNowM - totNowO);

    // Global tolerance conservation (rewards concentrated 5-stacks over wasteful 1-1-1-1-1 scatter)
    v += (W_TOL * timeScale) * (totTolM - totTolO);

    int dm[MX], dop[MX];
    // distances lues seulement pour les planetes neutres et jusqu'aux tours restants (Bakugo2256 v4.4)
    { int nNeu = N - mcPost - ocPost; if (nNeu > 0) { bfsOwnedFast(ownPost, pl, dm, nNeu, turnsLeft); bfsOwnedFast(ownPost, op, dop, nNeu, turnsLeft); } }

    int reachM = 0, reachO = 0;

    for (int i = 0; i < N; i++) {
        int um = s.u[pl][i], uo = s.u[op][i];
        int dg = degP[i];
        int myAdj = pl == 0 ? cnt0[i] : cnt1[i], opAdj = pl == 0 ? cnt1[i] : cnt0[i];

        bool canM = (s.tol[pl][i] > 0) && (um > 0 || myAdj > 0);
        bool canO = (s.tol[op][i] > 0) && (uo > 0 || opAdj > 0);
        if (canM) reachM++;
        if (canO) reachO++;

        // Compactness bonus (immune to erosion) + penalty for failed attack remnants stuck on enemy planets!
        if (ownPost[i] == pl && myAdj > opAdj) v += W_COMP * timeScale;
        else if (ownPost[i] == op && opAdj > myAdj) v -= W_COMP * timeScale;

        if (ownNow[i] == op && um > 0 && s.tol[pl][i] == 0) v -= W_STRAND * um; // dead stranded units!
        if (ownNow[i] == pl && uo > 0 && s.tol[op][i] == 0) v += W_STRAND * uo;

        if (ownPost[i] == -1) {
            double gm = (dm[i] <= turnsLeft && dm[i] < MX) ? gravK[dm[i]] : 0.0;
            double go = (dop[i] <= turnsLeft && dop[i] < MX) ? gravK[dop[i]] : 0.0;
            v += timeScale * massP[i] * (W_GRAV * (gm - go));
            if (dm[i] < dop[i] && dm[i] <= turnsLeft) v += timeScale * W_VOR * massP[i];
            else if (dop[i] < dm[i] && dop[i] <= turnsLeft) v -= timeScale * W_VOR * massP[i];

            if (canM) v += W_CAN * massP[i];
            if (canO) v -= W_CAN * massP[i];

            if (um > 0 && um == uo) {
                v += W_TIE * (s.tol[pl][i] - s.tol[op][i]) * massP[i];
            }
        } else if (ownPost[i] == pl) {
            int d = eu[pl][i] - eu[op][i];
            bool front = (uo > 0) || (myAdj < dg);
            int cap = (front && s.tol[op][i] > 0) ? 4 : 1;
            v += W_MARG * min(d, cap);
            if (front) v += W_FTOL * timeScale * s.tol[pl][i];
            if (turnsLeft > 3) v += W_MASS * (massP[i] - 1.0);
        } else {
            int d = eu[op][i] - eu[pl][i];
            bool front = (um > 0) || (opAdj < dg);
            int cap = (front && s.tol[pl][i] > 0) ? 4 : 1;
            v -= W_MARG * min(d, cap);
            if (front) v -= W_FTOL * timeScale * s.tol[op][i];
            if (turnsLeft > 3) v -= W_MASS * (massP[i] - 1.0);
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
                if (spGain > 0) v += W_SPR * spGain;
            }
            if (uo >= 5) {
                double spGain = 0.25 * (dg - 5);
                for (int k = 0; k < dg; k++) {
                    int j = adj[i][k];
                    if (s.u[op][j] == s.u[pl][j]) spGain += 1.0 * massP[j];
                    else if (s.u[pl][j] - s.u[op][j] == 1) spGain += 0.5 * massP[j];
                }
                if (uo - 5 <= um && uo > um) spGain -= 1.0 * massP[i];
                if (spGain > 0) v -= W_SPR * spGain;
            }
        }
    }
    v += W_REACH * timeScale * (reachM - reachO);
    // porte de poche : tenir (apres erosion) une planete qui ferme une zone sans depart = la zone a venir
    if (W_POCK > 0) for (int i = 0; i < N; i++) if (gateSz[i] >= P_POCKMIN) {
        if (ownPost[i] == pl) v += W_POCK * timeScale * gateSz[i];
        else if (ownPost[i] == op) v -= W_POCK * timeScale * gateSz[i];
    }
    if (W_WT > 0) for (int i = 0; i < N; i++) if (gWall[0][i] || gWall[1][i]) v += W_WT * timeScale * (s.tol[pl][i] - s.tol[op][i]);
    // Bakugo2256 v4 : planete disputee a egalite (+-1) dont les deux tolerances sont a 0 : seule la propagation
    // la fera basculer ; on compte le stock d'unites des voisines (+ RING2 x l'anneau suivant).
    if (P_LOCKW > 0 && turnsLeft >= 2) {
        for (int c = 0; c < N; c++) {
            int um = s.u[pl][c], uo = s.u[op][c];
            if (abs(um - uo) > P_LOCKD || (um == 0 && uo == 0)) continue;
            if (s.tol[pl][c] > P_LOCKT || s.tol[op][c] > P_LOCKT) continue;
            double pm = 0, po = 0;
            for (int k = 0; k < degP[c]; k++) {
                int q = adj[c][k];
                pm += s.u[pl][q]; po += s.u[op][q];
                for (int k2 = 0; k2 < degP[q]; k2++) {
                    int r = adj[q][k2];
                    if (r == c) continue;
                    pm += P_RING2 * s.u[pl][r]; po += P_RING2 * s.u[op][r];
                }
            }
            double gw = P_LOCKW * massP[c] + P_GATEW * effGate[c];
            double d = pm - po; if (d > 5) d = 5; if (d < -5) d = -5;
            v += gw * d / 5.0;
        }
    }
    if (W_GW > 0 && turnsLeft >= 2) {
        for (int c = 0; c < N; c++) {
            if (effGate[c] <= 0.0) continue;
            int dlt = s.u[pl][c] - s.u[op][c];
            if (dlt == 0) continue;
            double st = 0.5 + 0.5 * min(abs(dlt) - 1, 2) / 2.0;
            v += W_GW * timeScale * effGate[c] * st * (dlt > 0 ? 1.0 : -1.0);
        }
    }
    if (W_NW > 0 && turnsLeft >= 2) {
        for (int c = 0; c < N; c++) {
            int um = s.u[pl][c], uo = s.u[op][c];
            if (um == 0 || uo == 0 || abs(um - uo) > 5) continue;
            double h0 = 0, h1 = 0;
            for (int k = 0; k < degP[c]; k++) {
                int y = adj[c][k];
                int a = s.u[pl][y], b = s.u[op][y];
                if (a > b) h0 += 1.0 + 0.2 * min(a, 15) + 0.5 * min((int)s.tol[pl][y], turnsLeft);
                else if (b > a) h1 += 1.0 + 0.2 * min(b, 15) + 0.5 * min((int)s.tol[op][y], turnsLeft);
            }
            double d = max(-6.0, min(6.0, h0 - h1));
            v += W_NW * (P_LOCKW * massP[c] + P_GATEW * effGate[c]) * d / 6.0;
        }
    }
    // Gate Feeder Overcharge : avoir un nourrisseur voisin >= 5 unites pret a injecter 6 unites (5 + spread) sur une porte ouverte !
    if (W_OVER > 0 && turnsLeft >= 2) {
        for (int g = 0; g < N; g++) {
            if (effGate[g] < 3.0) continue;
            int um = s.u[pl][g], uo = s.u[op][g];
            if (abs(um - uo) > 1 || s.tol[pl][g] <= 0 || s.tol[op][g] <= 0) continue;
            int myAdj = pl == 0 ? cnt0[g] : cnt1[g], opAdj = pl == 0 ? cnt1[g] : cnt0[g];
            bool canM = (um > 0 || myAdj > 0);
            bool canO = (uo > 0 || opAdj > 0);
            if (!canM && !canO) continue;
            double rdyM = 0.0, rdyO = 0.0;
            int dg = degP[g];
            if (canM) for (int k = 0; k < dg; k++) {
                int f = adj[g][k];
                if (s.u[pl][f] >= 5 && s.u[pl][f] > s.u[op][f]) {
                    rdyM = max(rdyM, (s.u[pl][f] >= 6 && s.u[pl][f] - 5 > s.u[op][f]) ? 1.0 : 0.38);
                }
            }
            if (canO) for (int k = 0; k < dg; k++) {
                int f = adj[g][k];
                if (s.u[op][f] >= 5 && s.u[op][f] > s.u[pl][f]) {
                    rdyO = max(rdyO, (s.u[op][f] >= 6 && s.u[op][f] - 5 > s.u[pl][f]) ? 1.0 : 0.38);
                }
            }
            if (rdyM != rdyO) {
                double ov = min(27.0, W_OVER * effGate[g]) * timeScale;
                v += (rdyM - rdyO) * ov;
            }
        }
    }
    return v;
}

#ifdef EVALCHECK
static long long gChk = 0, gBad = 0;
#endif
static double evalState(const St& s, int pl, int turnsLeft) {
#ifdef EVALCHECK
    double a = evalStateFast(s, pl, turnsLeft), b = evalStateRef(s, pl, turnsLeft);
    gChk++;
    if (fabs(a - b) > 1e-6 * (1 + fabs(b))) { gBad++; if (gBad < 5) cerr << "EVALCHECK mismatch " << a << " " << b << endl; }
    return b;
#else
    return evalStateFast(s, pl, turnsLeft);
#endif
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
        double sc = 3.2 * btwNorm[i] + 0.45 * effGate[i] + 0.15 * degP[i] + (sharedFront ? 3.0 : 0.0);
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
        double sc = degP[i] * massP[i] + 3.0 * btwNorm[i] + 0.50 * effGate[i] + (s.u[pl][i] <= s.u[1 - pl][i] ? 2.0 : 0.0);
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
        for (int k = 0; k < degP[p]; k++) {
            int f = adj[p][k];
            if (s.u[pl][f] >= 5) {
                m.sp = (int8_t)f;
                double vf = eval1(m);
                if (vf > bestV) { bestV = vf; best = m; }
            }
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
    if (turnsLeft <= 0) return scoreAgainst(s0, pl, act, guesses, gw, nG, can, turnsLeft, W_ROB);
    double tot = 0.0, worst = 1e18;
    for (int g = 0; g < nG; g++) {
        if (g > 0 && hardStop()) { return -1e17; }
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
        // ROLLD > 1 : on prolonge la simulation de quelques tours avec les politiques rapides des deux joueurs
        for (int k = 2; k <= P_ROLLD && turnsLeft - k >= 1; k++) {
            if (hardStop()) break;
            bool canK[2][MX];
            computeCan(s2, canK);
            Mv mb = greedyMove(s2, pl, canK);
            Mv ok = fastPolicy(s2, 1 - pl, mb, canK, turnsLeft - k);
            Mv mk = fastPolicy(s2, pl, ok, canK, turnsLeft - k);
            if (pl == 0) step(s2, mk, ok, canK);
            else step(s2, ok, mk, canK);
            e2 = 0.5 * e2 + 0.5 * evalState(s2, pl, turnsLeft - k);
        }

        double comb = W_E1 * e1 + (1.0 - W_E1) * e2;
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
        v += 2.4 * btwNorm[i] + 0.35 * effGate[i] + 1.8 * (pot[i] / maxPot);
        cScore[i] = v;
    }

    Mv best = greedyMove(s, pl, can);
    auto consider = [&](const Mv& m, double& bestV) {
        if (hardStop() || elapsed() > deadlineMs * 1.08) return -1e18;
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
            if (elapsed() > deadlineMs) break;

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
                if (elapsed() > deadlineMs) break;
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
            if (elapsed() > deadlineMs) break;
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
        if (elapsed() > deadlineMs) break;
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

static Mv fastRollMove(const St& s, int pl, const bool can[2][MX]) {
    int op = 1 - pl;
    int bestG = -1;
    double bestGSc = 2.5;
    for (int i = 0; i < N; i++) {
        if (!can[pl][i]) continue;
        if (effGate[i] >= 3.0 && abs(s.u[pl][i] - s.u[op][i]) <= 2) {
            double sc = effGate[i] + (can[op][i] ? 3.0 : 0.0);
            if (sc > bestGSc) { bestGSc = sc; bestG = i; }
        }
    }
    if (bestG >= 0) {
        Mv m;
        for (int k = 0; k < 5; k++) m.a[k] = (int8_t)bestG;
        m.sp = -1;
        for (int k = 0; k < degP[bestG]; k++) {
            int f = adj[bestG][k];
            if (s.u[pl][f] >= 5 && (s.u[pl][f] - 5 > s.u[op][f] || effGate[bestG] >= 6.0)) {
                m.sp = (int8_t)f;
                break;
            }
        }
        return m;
    }
    return stackSpreadMove(s, pl, can);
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
    TopKeep oppPool; oppPool.cap = 10;
    Mv opp1 = searchMove(s, 1, myInit, myInitW, 2, can, turnsLeft, t0, budgetMs * 0.15, 7, 0.0, nullptr, &oppPool);

    TopKeep pool;
    pool.cap = (TURN == 1) ? 20 : 14;
    Mv oppGuesses1[5];
    double oppGW1[5];
    int nG1 = 0;
    gHyp[0] = opp1; gHypOk[0] = true; gHyp[2] = oppG; gHypOk[2] = true; gHyp[3] = oppSS; gHypOk[3] = true;
    gHypOk[4] = hasBr0; if (hasBr0) gHyp[4] = oppBr0; gHypOk[5] = hasBr1; if (hasBr1) gHyp[5] = oppBr1;
    oppGuesses1[nG1] = opp1; oppGW1[nG1++] = 0.44 * banditMul(0);
    oppGuesses1[nG1] = oppG; oppGW1[nG1++] = 0.18 * banditMul(2);
    oppGuesses1[nG1] = oppSS; oppGW1[nG1++] = 0.16 * banditMul(3);
    if (hasBr0) { oppGuesses1[nG1] = oppBr0; oppGW1[nG1++] = (hasBr1 ? 0.14 : 0.22) * banditMul(4); }
    if (hasBr1) { oppGuesses1[nG1] = oppBr1; oppGW1[nG1++] = 0.08 * banditMul(5); }
    { double sm = 0; for (int g = 0; g < nG1; g++) sm += oppGW1[g]; for (int g = 0; g < nG1; g++) oppGW1[g] /= sm; }

    int maxK = (TURN == 1) ? 9 : 7;
    Mv my1 = searchMove(s, 0, oppGuesses1, oppGW1, nG1, can, turnsLeft, t0, budgetMs * 0.43, maxK, W_ROB, nullptr, &pool);

    Mv myRef[2] = {my1, myG};
    double myRefW[2] = {0.75, 0.25};
    Mv opp2 = searchMove(s, 1, myRef, myRefW, 2, can, turnsLeft, t0, budgetMs * 0.55, 6, 0.0, &opp1, &oppPool);

    Mv oppGuesses2[6];
    double oppGW2[6];
    int nG2 = 0;
    gHyp[1] = opp2; gHypOk[1] = true;
    oppGuesses2[nG2] = opp2; oppGW2[nG2++] = 0.38 * banditMul(1);
    oppGuesses2[nG2] = opp1; oppGW2[nG2++] = 0.24 * banditMul(0);
    oppGuesses2[nG2] = oppG; oppGW2[nG2++] = 0.10 * banditMul(2);
    oppGuesses2[nG2] = oppSS; oppGW2[nG2++] = 0.10 * banditMul(3);
    if (hasBr0) { oppGuesses2[nG2] = oppBr0; oppGW2[nG2++] = (hasBr1 ? 0.12 : 0.18) * banditMul(4); }
    if (hasBr1) { oppGuesses2[nG2] = oppBr1; oppGW2[nG2++] = 0.06 * banditMul(5); }
    { double sm = 0; for (int g = 0; g < nG2; g++) sm += oppGW2[g]; for (int g = 0; g < nG2; g++) oppGW2[g] /= sm; }

    Mv my2 = searchMove(s, 0, oppGuesses2, oppGW2, nG2, can, turnsLeft, t0, budgetMs * 0.67, 0, W_ROB, &my1, &pool);

    int baseSp = -1;
    for (int i = 0; i < N; i++) if (s.u[0][i] >= 5 && (baseSp < 0 || degP[i] > degP[baseSp])) baseSp = i;
    for (int i = 0; i < N; i++) {
        if (elapsed() > budgetMs * 0.74) break;
        if (can[0][i] && (degP[i] >= 3 || btwNorm[i] >= 0.22 || effGate[i] >= 2.0)) {
            Mv sb;
            for (int k = 0; k < 5; k++) sb.a[k] = (int8_t)i;
            if (effGate[i] >= 2.0) {
                sb.sp = -1;
                pool.push(sb, scoreAgainst(s, 0, sb, oppGuesses2, oppGW2, nG2, can, turnsLeft, W_ROB));
            }
            for (int k = 0; k < degP[i]; k++) {
                int f = adj[i][k];
                if (s.u[0][f] >= 5) {
                    sb.sp = (int8_t)f;
                    pool.push(sb, scoreAgainst(s, 0, sb, oppGuesses2, oppGW2, nG2, can, turnsLeft, W_ROB));
                }
            }
            if (baseSp >= 0 && baseSp != i) {
                sb.sp = (int8_t)baseSp;
                pool.push(sb, scoreAgainst(s, 0, sb, oppGuesses2, oppGW2, nG2, can, turnsLeft, W_ROB));
            }
            if (degP[i] >= 3) {
                sb.sp = (int8_t)i;
                pool.push(sb, scoreAgainst(s, 0, sb, oppGuesses2, oppGW2, nG2, can, turnsLeft, W_ROB));
            }
        }
    }

    if (turnsLeft >= 1 && elapsed() < budgetMs * 0.95 && pool.sz > 1) {
        Mv opp2Ply[3];
        double opp2W[3];
        int n2P = 0;
        double nashE[20] = {0};
        bool hasNash = false;

        if (elapsed() < budgetMs * 0.82) {
            vector<Mv> O;
            auto addO = [&](const Mv& m) { for (auto& x : O) if (sameMv(x, m)) return; O.push_back(m); };
            addO(opp2); addO(opp1); addO(oppG); addO(oppSS); if (hasBr0) addO(oppBr0); if (hasBr1) addO(oppBr1);
            for (int i = 0; i < N && (int)O.size() < 9; i++) {
                if (can[1][i] && effGate[i] >= 3.0) {
                    Mv sb; for (int k = 0; k < 5; k++) sb.a[k] = (int8_t)i;
                    sb.sp = -1; addO(sb);
                    for (int k = 0; k < degP[i]; k++) {
                        int f = adj[i][k];
                        if (s.u[1][f] >= 5) { sb.sp = (int8_t)f; addO(sb); break; }
                    }
                }
            }
            for (int j = 0; j < oppPool.sz && (int)O.size() < 10; j++) addO(oppPool.mv[j]);
            int nm = min(pool.sz, 14), no = (int)O.size();
            static double A[16][12];
            bool okN = (no > 0);
            for (int i = 0; i < nm && okN; i++) {
                for (int j = 0; j < no; j++) {
                    if (hardStop() || elapsed() > budgetMs * 0.86) { okN = false; break; }
                    St t = s;
                    step(t, pool.mv[i], O[j], can);
                    double e1 = evalState(t, 0, turnsLeft);
                    if (turnsLeft >= 2) {
                        bool c2[2][MX];
                        computeCan(t, c2);
                        Mv a2 = fastRollMove(t, 0, c2);
                        Mv b2 = fastRollMove(t, 1, c2);
                        step(t, a2, b2, c2);
                        double e2 = evalState(t, 0, turnsLeft - 1);
                        A[i][j] = W_E1 * e1 + (1.0 - W_E1) * e2;
                    } else {
                        A[i][j] = e1;
                    }
                }
            }
            if (okN) {
                hasNash = true;
                double rx[16] = {0}, ry[12] = {0}, sy[12] = {0}, x[16], y[12];
                for (int it = 0; it < 2000; it++) {
                    double px = 0, py = 0;
                    for (int i = 0; i < nm; i++) px += max(0.0, rx[i]);
                    for (int j = 0; j < no; j++) py += max(0.0, ry[j]);
                    for (int i = 0; i < nm; i++) x[i] = px > 0 ? max(0.0, rx[i]) / px : 1.0 / nm;
                    for (int j = 0; j < no; j++) y[j] = py > 0 ? max(0.0, ry[j]) / py : 1.0 / no;
                    double ux[16], uy[12], vx = 0, vy = 0;
                    for (int i = 0; i < nm; i++) { ux[i] = 0; for (int j = 0; j < no; j++) ux[i] += y[j] * A[i][j]; vx += x[i] * ux[i]; }
                    for (int j = 0; j < no; j++) { uy[j] = 0; for (int i = 0; i < nm; i++) uy[j] -= x[i] * A[i][j]; vy += y[j] * uy[j]; }
                    for (int i = 0; i < nm; i++) rx[i] += ux[i] - vx;
                    for (int j = 0; j < no; j++) { ry[j] += uy[j] - vy; sy[j] += y[j]; }
                }
                double tY = 0; for (int j = 0; j < no; j++) tY += sy[j];
                for (int i = 0; i < nm; i++) {
                    double e = 0; for (int j = 0; j < no; j++) e += (sy[j] / tY) * A[i][j];
                    nashE[i] = e;
                }
                vector<int> oj(no); for (int j = 0; j < no; j++) oj[j] = j;
                sort(oj.begin(), oj.end(), [&](int a, int b) { return sy[a] > sy[b]; });
                double wSum = 0;
                for (int r = 0; r < min(3, no); r++) {
                    if (r > 0 && sy[oj[r]] < 0.10 * sy[oj[0]]) break;
                    opp2Ply[n2P] = O[oj[r]];
                    opp2W[n2P] = sy[oj[r]];
                    wSum += opp2W[n2P];
                    n2P++;
                }
                if (n2P > 0 && wSum > 0) for (int r = 0; r < n2P; r++) opp2W[r] /= wSum;
            }
        }
        if (n2P == 0) {
            opp2Ply[n2P] = opp2; opp2W[n2P++] = hasBr0 ? 0.46 : 0.60;
            opp2Ply[n2P] = opp1; opp2W[n2P++] = hasBr0 ? 0.30 : 0.40;
            if (hasBr0) { opp2Ply[n2P] = oppBr0; opp2W[n2P++] = 0.24; }
        }

        Mv best2 = my2;
        double best2V = -1e18;
        int lim = hasNash ? min(pool.sz, 14) : pool.sz;
        int evalCnt = 0;
        for (int i = 0; i < lim; i++) {
            if (i > 0 && elapsed() > budgetMs) break;
            double v2 = score2Ply(s, 0, pool.mv[i], opp2Ply, opp2W, n2P, can, turnsLeft);
            if (v2 < -1e16) break;
            evalCnt++;
            double comb = hasNash ? (0.45 * nashE[i] + 0.55 * v2) : v2;
            if (comb > best2V) {
                best2V = comb;
                best2 = pool.mv[i];
            }
        }
        if (evalCnt == 0 && hasNash) {
            int bi = 0;
            for (int i = 1; i < min(pool.sz, 14); i++) if (nashE[i] > nashE[bi]) bi = i;
            return pool.mv[bi];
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
            if (sa >= 0 && sb >= 0) { computeGates(sa, sb); initZones(sa, sb); classifyMap(sa, sb); applyClassParams(); }
            cerr << "CLASS " << gMapClass << " pocket " << gPocketMax << endl;
            // la carte sur stderr (format de Bakugo2256/outils/replay.py) pour rejouer les parties de test
            { int ue = 0; for (int i = 0; i < N; i++) ue += degP[i]; cerr << "MAP " << N << " " << ue / 2; }
            for (int i = 0; i < N; i++) for (int k = 0; k < degP[i]; k++) if (adj[i][k] > i) cerr << " " << i << " " << adj[i][k];
            cerr << " " << sa << " " << sb << endl;
        }
        // bandit : planetes ou l'adversaire a pose au tour precedent = tolerance adverse diminuee
        if (TURN > 1 && P_BANDIT > 0) {
            static bool placed[MX];
            int nA = 0;
            for (int i = 0; i < N; i++) { placed[i] = (s.tol[1][i] < gPrevTol[i]); if (placed[i]) nA++; }
            if (nA > 0) for (int h = 0; h < 6; h++) if (gPrevHypOk[h]) {
                bool inH[MX]; for (int i = 0; i < N; i++) inH[i] = false;
                for (int k = 0; k < 5; k++) { int p = gPrevHyp[h].a[k]; if (p >= 0 && p < N && gPrevCan[p]) inH[p] = true; }
                int inter = 0, uni = 0;
                for (int i = 0; i < N; i++) { if (placed[i] && inH[i]) inter++; if (placed[i] || inH[i]) uni++; }
                double jac = uni ? (double)inter / uni : 0.0;
                gAcc[h] = (1 - P_BALPHA) * gAcc[h] + P_BALPHA * jac;
            }
        }
        double budget = (TURN == 1) ? 420.0 : P_BUDGET;
        G_T0 = t0;
        G_HARD = budget + 3.0;
        Mv act = decide(s, t0, budget);
        for (int i = 0; i < N; i++) gPrevTol[i] = s.tol[1][i];
        { bool cn[2][MX]; computeCan(s, cn); for (int i = 0; i < N; i++) gPrevCan[i] = cn[1][i]; }
        for (int h = 0; h < 6; h++) { gPrevHyp[h] = gHyp[h]; gPrevHypOk[h] = gHypOk[h]; gHypOk[h] = false; }
        cerr << "T" << TURN << " " << (int)chrono::duration<double, milli>(Clock::now() - t0).count() << "ms" << endl;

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
