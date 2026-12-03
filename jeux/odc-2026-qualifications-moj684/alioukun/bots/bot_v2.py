import sys, time
from collections import deque

# ===== Gravity bot v2 =====
# Potentiel gravitationnel sur graphe : F(c) = sum m(q) / (1 + d(c,q))^2
# + evaluation de plans complets (5 placements + spread) avec simulation de l'erosion.

def rd():
    return sys.stdin.readline()

n, e = map(int, rd().split())
adj = [[] for _ in range(n)]
for _ in range(e):
    a, b = map(int, rd().split())
    if b not in adj[a]:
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
inv2 = [[1.0 / (1 + dist[i][j]) ** 2 if dist[i][j] < INF else 0.0 for j in range(n)] for i in range(n)]
BV = [1.0 + 0.1 * deg[p] for p in range(n)]

owner = [0] * n
turn = 0

def own_of(m, o, prev):
    if m > o:
        return 1
    if o > m:
        return -1
    if m == 0:
        return 0
    return prev

def contrib(p, mu, ou, prevown, pot, late):
    """Score de la planete p apres erosion (depend de p et de ses voisins)."""
    m, o = mu[p], ou[p]
    w0 = own_of(m, o, prevown[p])
    cm = co = 0
    for v in adj[p]:
        wv = own_of(mu[v], ou[v], prevown[v])
        if wv == 1:
            cm += 1
        elif wv == -1:
            co += 1
    if co > cm and m > 0:
        m -= 1
    if cm > co and o > 0:
        o -= 1
    w = own_of(m, o, w0)
    s = 0.0
    if w == 1:
        s += BV[p] + 0.12 * min(m - o, 4)
    elif w == -1:
        s -= BV[p]
    if m > 0:
        s += 0.05 * min(m, 6)
        if not late:
            s += 0.04 * pot[p]
    return s

def evaluate(mu, ou, mt, prevown, pot, late):
    return sum(contrib(p, mu, ou, prevown, pot, late) for p in range(n))

def local(c, mu, ou, prevown, pot, late):
    s = contrib(c, mu, ou, prevown, pot, late)
    for v in adj[c]:
        s += contrib(v, mu, ou, prevown, pot, late)
    return s

while True:
    rows = []
    for _ in range(n):
        line = rd()
        if not line:
            sys.exit(0)
        rows.append(list(map(int, line.split())))
    t0 = time.time()
    turn += 1
    mu = [r[0] for r in rows]
    mt = [r[1] for r in rows]
    ou = [r[2] for r in rows]
    ca = [r[4] for r in rows]
    for p in range(n):
        owner[p] = own_of(mu[p], ou[p], owner[p])
    late = turn >= n - 1

    # potentiel gravitationnel (normalise)
    mass = [0.0] * n
    for p in range(n):
        if owner[p] == -1:
            mass[p] = 2.0 * BV[p]
        elif owner[p] == 0:
            mass[p] = BV[p]
    pot = [0.0] * n
    for c in range(n):
        row = inv2[c]
        pot[c] = sum(mass[q] * row[q] for q in range(n) if mass[q])
    mx = max(pot) or 1.0
    pot = [x / mx for x in pot]

    cands = [p for p in range(n) if ca[p]]
    if not cands:
        print("\n".join(["0"] * 5))
        print("NONE")
        sys.stdout.flush()
        continue

    # placement glouton guide par l'evaluation
    def greedy(base):
        sim = base[:]
        out = []
        for _ in range(5):
            best, bp = -1e18, cands[0]
            for c in cands:
                cur = local(c, sim, ou, owner, pot, late)
                sim[c] += 1
                v = local(c, sim, ou, owner, pot, late) - cur + 0.15 * pot[c]
                sim[c] -= 1
                if v > best:
                    best, bp = v, c
            sim[bp] += 1
            out.append(bp)
        return sim, out

    def apply_spread(sim, p):
        s = sim[:]
        s[p] -= 5
        for v in adj[p]:
            s[v] += 1
        return s

    plans = []
    simg, outg = greedy(mu)
    plans.append((outg, "NONE", simg))
    for p in range(n):
        if simg[p] >= 5 and deg[p] >= 2:
            plans.append((outg, str(p), apply_spread(simg, p)))
    # combo : 5 sur un hub puis spread depuis ce hub
    for c in cands:
        if deg[c] >= 3:
            s = mu[:]
            s[c] += 5
            plans.append(([c] * 5, str(c), apply_spread(s, c)))
            if time.time() - t0 > 0.030:
                break

    best, bplan = -1e18, plans[0]
    for out, sp, sim in plans:
        v = evaluate(sim, ou, mt, owner, pot, late)
        if v > best:
            best, bplan = v, (out, sp, sim)
        if time.time() - t0 > 0.040:
            break
    out, sp, _ = bplan
    print("\n".join(map(str, out)))
    print(sp)
    sys.stdout.flush()
