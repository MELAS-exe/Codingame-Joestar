import sys
from collections import deque

# ===== Gravity bot v1 =====
# Potentiel gravitationnel sur graphe : F(c) = sum m(q) / (1 + d(c,q))^2

def rd():
    return sys.stdin.readline()

n, e = map(int, rd().split())
adj = [[] for _ in range(n)]
for _ in range(e):
    a, b = map(int, rd().split())
    adj[a].append(b)
    adj[b].append(a)
deg = [len(x) for x in adj]
INF = 999
dist = []
for s in range(n):
    d = [INF] * n
    d[s] = 0
    q = deque([s])
    while q:
        u = q.popleft()
        for v in adj[u]:
            if d[v] == INF:
                d[v] = d[u] + 1
                q.append(v)
    dist.append(d)
# facteur 1/(1+d)^2 precalcule
inv2 = [[1.0 / (1 + dist[i][j]) ** 2 if dist[i][j] < INF else 0.0 for j in range(n)] for i in range(n)]

owner = [0] * n  # 1 moi, -1 adversaire, 0 neutre
turn = 0

def base_val(p):
    return 1.0 + 0.15 * deg[p]

while True:
    rows = []
    for _ in range(n):
        line = rd()
        if not line:
            sys.exit(0)
        rows.append(list(map(int, line.split())))
    turn += 1
    mu = [r[0] for r in rows]
    mt = [r[1] for r in rows]
    ou = [r[2] for r in rows]
    ot = [r[3] for r in rows]
    ca = [r[4] for r in rows]
    for p in range(n):
        if mu[p] > ou[p]:
            owner[p] = 1
        elif ou[p] > mu[p]:
            owner[p] = -1
        elif mu[p] == 0:
            owner[p] = 0

    # valeur (masse) de chaque planete
    mass = [0.0] * n
    for p in range(n):
        v = base_val(p)
        if owner[p] == -1:
            mass[p] = 2.0 * v
        elif owner[p] == 0:
            mass[p] = v
        else:
            mass[p] = 0.0
    # potentiel gravitationnel
    pot = [0.0] * n
    for c in range(n):
        row = inv2[c]
        s = 0.0
        for q in range(n):
            if mass[q]:
                s += mass[q] * row[q]
        pot[c] = s
    maxpot = max(pot) or 1.0

    # l'adversaire peut-il atteindre p ?
    def opp_reach(p):
        if ot[p] <= 0:
            return False
        if ou[p] > 0:
            return True
        return any(owner[v] == -1 for v in adj[p])

    def erosion_risk(p):
        o = sum(1 for v in adj[p] if owner[v] == -1)
        m = sum(1 for v in adj[p] if owner[v] == 1)
        return o > m

    cands = [p for p in range(n) if ca[p]]
    sim = mu[:]
    out = []
    for _ in range(5):
        best, bp = -1e9, None
        for c in cands:
            m, o = sim[c], ou[c]
            v = base_val(c)
            if owner[c] == -1:
                v *= 2.0
            g = 0.0
            if m <= o:
                need = o - m + 1
                if need == 1:
                    g += v * 1.5
                else:
                    g += v * 0.6 / need
            else:
                margin = m - o
                threat = 0.0
                if opp_reach(c):
                    threat = 1.0
                if erosion_risk(c):
                    threat += 0.7
                if threat:
                    g += base_val(c) * 0.9 * threat / margin
                # preparation spread sur les hubs
                if deg[c] >= 3 and m < 5 + o:
                    g += 0.08 * deg[c]
            g += 0.6 * pot[c] / maxpot
            if g > best:
                best, bp = g, c
        if bp is None:
            out.append(0)
        else:
            out.append(bp)
            sim[bp] += 1

    # spread
    sp = "NONE"
    bestv = 0.9
    for p in range(n):
        if sim[p] < 5:
            continue
        val = 0.0
        for v in adj[p]:
            m, o = sim[v], ou[v]
            if m + 1 > o and m <= o:
                val += base_val(v) * (2.0 if owner[v] == -1 else 1.0)
            elif m == 0:
                val += 0.3
            elif m > o and m - o <= 1:
                val += 0.2
        if sim[p] > ou[p] and sim[p] - 5 <= ou[p]:
            val -= base_val(p) * 1.2
        if sim[p] - 5 <= 0:
            val -= 0.3
        if val > bestv:
            bestv, sp = val, str(p)

    print("\n".join(map(str, out)))
    print(sp)
    sys.stdout.flush()
