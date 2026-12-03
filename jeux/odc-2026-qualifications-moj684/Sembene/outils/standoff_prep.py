"""Avant chaque standoff (voir standoff.py) : ce que chaque joueur a posé sur la planète, sur l'anneau 1, et d'où.

  python outils/standoff_prep.py logs/wasb/*.json
"""
import json, sys, os
from collections import defaultdict
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rules_check import step, owner, parse_act
from standoff import load

S = [defaultdict(float), defaultdict(float)]
nst = 0
for f in sys.argv[1:]:
    try:
        g, n, adj, s0, s1 = load(f)
    except (IndexError, KeyError):
        continue
    my, ot, mt, tt = [0]*n, [0]*n, [5]*n, [5]*n
    my[s0], mt[s0], ot[s1], tt[s1] = 5, 4, 5, 4
    own = [owner(my[i], ot[i]) for i in range(n)]
    outs = [x for x in g["frames"] if "stdout" in x]
    hist = []
    seen = set()
    from collections import deque
    def bfs(src):
        d = [99]*n; d[src] = 0; q = deque([src])
        while q:
            x = q.popleft()
            for y in adj[x]:
                if d[y] > d[x] + 1: d[y] = d[x] + 1; q.append(y)
        return d
    d0, d1 = bfs(s0), bfs(s1)
    for t in range(0, len(outs) - 1, 2):
        A = [parse_act(outs[t]["stdout"]), parse_act(outs[t+1]["stdout"])]
        st = [[my[i], mt[i], ot[i], tt[i], 1 if mt[i] > 0 and (my[i] > 0 or any(own[j] == 1 for j in adj[i])) else 0] for i in range(n)]
        hist.append(A)
        new, own = step(n, adj, st, A[0], A[1], own, False, None)
        my = [x[0] for x in new]; mt = [x[1] for x in new]; ot = [x[2] for x in new]; tt = [x[3] for x in new]
        for x in range(n):
            lk = mt[x] == 0 and tt[x] == 0 and my[x] > 0 and ot[x] > 0 and abs(my[x] - ot[x]) <= 2
            if not lk or x in seen: continue
            seen.add(x); nst += 1
            ring1 = set(adj[x])
            for p, (u, tl, side, dd) in enumerate(((my, mt, 1, d0), (ot, tt, -1, d1))):
                pl_x = pl_r1 = sp_in = sp_r1 = 0; first = None
                for k, H in enumerate(hist):
                    a = H[p]
                    for q in a[:5]:
                        if q == x: pl_x += 1
                        elif q in ring1: pl_r1 += 1
                    sp = a[5] if len(a) > 5 else None
                    if sp in ring1: sp_in += 1
                    if sp is not None and any(y in ring1 for y in adj[sp]) and sp != x and sp not in ring1: sp_r1 += 1
                    if first is None and (x in a[:5] or sp in ring1): first = k + 1
                S[p]["turn the planet locked"] += len(hist)
                S[p]["first turn acting on it"] += first or len(hist)
                S[p]["placements on it before the lock"] += pl_x
                S[p]["placements next to it (ring 1) before the lock"] += pl_r1
                S[p]["spreads into it before the lock"] += sp_in
                S[p]["spreads that refill ring 1 before the lock"] += sp_r1
                S[p]["units on own ring-1 planets at the lock"] += sum(u[y] for y in ring1 if own[y] == side)
                S[p]["tolerance on own ring-1 planets at the lock"] += sum(tl[y] for y in ring1 if own[y] == side)
                S[p]["own planets next to it at the lock"] += sum(1 for y in ring1 if own[y] == side)
                S[p]["distance of the planet from own start"] += dd[x]
print("standoffs:", nst)
print(f"{'average per standoff':52s}   us     #1")
for k in S[0]:
    print(f"{k:52s} {S[0][k]/nst:5.2f}  {S[1][k]/nst:5.2f}")
