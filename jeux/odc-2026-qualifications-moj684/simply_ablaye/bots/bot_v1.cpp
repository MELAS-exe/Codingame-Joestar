// ODC 2026 qualif v1 : glouton. Projets = prendre une planète (neutre/ennemie) ou défendre une des nôtres,
// coût = unités nécessaires, valeur = gain en planètes ; sac à dos sur les 5 unités, puis meilleure propagation.
#include <bits/stdc++.h>
using namespace std;
using Clock = chrono::steady_clock;
int P, E;
vector<vector<int>> adj;
int mu[100], mt[100], ou[100], ot[100], can_[100], owner[100]; // owner: 1 moi, -1 lui, 0 personne
int main() {
    cin >> P >> E; adj.assign(P, {});
    for (int i = 0; i < E; i++) { int a, b; cin >> a >> b; adj[a].push_back(b); adj[b].push_back(a); }
    for (int turn = 1;; turn++) {
        for (int i = 0; i < P; i++) if (!(cin >> mu[i] >> mt[i] >> ou[i] >> ot[i] >> can_[i])) return 0;
        auto T0 = Clock::now();
        for (int i = 0; i < P; i++) { if (mu[i] > ou[i]) owner[i] = 1; else if (ou[i] > mu[i]) owner[i] = -1; else if (mu[i] == 0) owner[i] = 0; }
        auto nb = [&](int p, int who) { int c = 0; for (int q : adj[p]) c += owner[q] == who; return c; };
        // projets
        struct Pr { int p, cost; double val; };
        vector<Pr> pr;
        for (int p = 0; p < P; p++) {
            if (!can_[p]) continue;
            int en = nb(p, -1), me = nb(p, 1);
            double deg = adj[p].size() * 0.05;
            if (owner[p] != 1) {
                int c = ou[p] - mu[p] + 1; if (c < 1) c = 1;
                if (en > me) c++;            // l'attrition va nous retirer une unité
                if (ou[p] > 0 && ot[p] > 0) c++; // il peut renforcer
                double v = (owner[p] == -1 ? 2.0 : 1.0) + deg + 0.1 * en;
                if (c <= 5) pr.push_back({p, c, v});
            } else {
                // défense : planète menacée (l'adversaire peut la rejoindre)
                bool threatened = ot[p] > 0 && (ou[p] > 0 || en > 0);
                int margin = mu[p] - ou[p];
                if (threatened && margin <= 2) { int c = 3 - margin; if (c < 1) c = 1; if (c <= 5) pr.push_back({p, c, 1.5 + deg}); }
            }
        }
        // sac à dos 0/1 sur 5 unités
        int n = pr.size();
        vector<array<double,6>> dp(n + 1); vector<array<int,6>> take(n + 1);
        for (int u = 0; u <= 5; u++) dp[0][u] = 0;
        for (int i = 1; i <= n; i++) for (int u = 0; u <= 5; u++) {
            dp[i][u] = dp[i-1][u]; take[i][u] = 0;
            if (pr[i-1].cost <= u && dp[i-1][u - pr[i-1].cost] + pr[i-1].val > dp[i][u]) { dp[i][u] = dp[i-1][u - pr[i-1].cost] + pr[i-1].val; take[i][u] = 1; }
        }
        vector<int> out; int u = 5;
        for (int i = n; i >= 1; i--) if (take[i][u]) { for (int k = 0; k < pr[i-1].cost; k++) out.push_back(pr[i-1].p); u -= pr[i-1].cost; }
        // unités restantes : sur notre planète accessible la plus utile pour une future propagation (beaucoup de voisins non contrôlés)
        int bestP = -1; double bs = -1e9;
        for (int p = 0; p < P; p++) if (can_[p] && owner[p] == 1) {
            double s = 0; for (int q : adj[p]) s += owner[q] != 1 ? 1 : 0.1;
            s += mu[p] * 0.01;
            if (s > bs) { bs = s; bestP = p; }
        }
        if (bestP < 0) for (int p = 0; p < P; p++) if (can_[p]) { bestP = p; break; }
        if (bestP < 0) bestP = 0;
        while ((int)out.size() < 5) out.push_back(bestP);
        // propagation : planète avec >=5 unités après affectation, qui garde le contrôle et capture des voisins
        int add[100] = {0}; for (int p : out) if (can_[p]) add[p]++;
        int spread = -1; double sb = 0;
        for (int p = 0; p < P; p++) {
            int m = mu[p] + add[p]; if (m < 5) continue;
            double g = 0;
            if (m - 5 <= ou[p]) g -= (owner[p] == 1 ? 1.0 : 0) + 1.0; // on perdrait la planète
            for (int q : adj[p]) {
                int mq = mu[q] + add[q];
                if (owner[q] != 1 && mq + 1 > ou[q]) g += owner[q] == -1 ? 2 : 1;
                else if (owner[q] == 1 && mq <= ou[q] + 1) g += 0.3;
            }
            if (g > sb + 1.5) { sb = g; spread = p; }
        }
        for (int p : out) cout << p << "\n";
        if (spread >= 0) cout << spread << "\n"; else cout << "NONE\n";
        cout.flush();
        cerr << "t=" << turn << " proj=" << n << " ms=" << chrono::duration<double, milli>(Clock::now() - T0).count() << endl;
    }
}
