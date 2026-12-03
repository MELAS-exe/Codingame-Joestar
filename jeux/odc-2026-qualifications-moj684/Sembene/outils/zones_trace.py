"""Tour par tour, coups des deux joueurs étiquetés par zone (H = chez soi, M = milieu, A = chez l'adversaire).

  python outils/zones_trace.py log.json [tours]
"""
import json, sys, os
from collections import deque
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rules_check import step, owner, parse_act
from standoff import load
g, n, adj, s0, s1 = load(sys.argv[1])
T = int(sys.argv[2]) if len(sys.argv) > 2 else 15
def bfs(src):
    d = [99]*n; d[src] = 0; q = deque([src])
    while q:
        x = q.popleft()
        for y in adj[x]:
            if d[y] > d[x] + 1: d[y] = d[x] + 1; q.append(y)
    return d
d0, d1 = bfs(s0), bfs(s1)
zone = [("H" if d0[i] < d1[i] else ("A" if d1[i] < d0[i] else "M")) for i in range(n)]
flip = {"H": "A", "A": "H", "M": "M"}
mid = [i for i in range(n) if zone[i] == "M"]
print(f"{n} planets, starts us {s0} him {s1}; middle {mid}")
print("middle planets: degree", {i: len(adj[i]) for i in mid})
my, ot, mt, tt = [0]*n, [0]*n, [5]*n, [5]*n
my[s0], mt[s0], ot[s1], tt[s1] = 5, 4, 5, 4
own = [owner(my[i], ot[i]) for i in range(n)]
outs = [x for x in g["frames"] if "stdout" in x]
def lab(i, p):
    if i is None: return "-"
    z = zone[i] if p == 0 else flip[zone[i]]
    return f"{i}{z}"
for t in range(0, min(len(outs) - 1, 2 * T), 2):
    A = [parse_act(outs[t]["stdout"]), parse_act(outs[t+1]["stdout"])]
    st = [[my[i], mt[i], ot[i], tt[i], 1 if mt[i] > 0 and (my[i] > 0 or any(own[j] == 1 for j in adj[i])) else 0] for i in range(n)]
    before = own[:]
    new, own = step(n, adj, st, A[0], A[1], own, False, None)
    my = [x[0] for x in new]; mt = [x[1] for x in new]; ot = [x[2] for x in new]; tt = [x[3] for x in new]
    def desc(p):
        a = A[p]; pl = [x for x in a[:5] if x is not None]
        from collections import Counter
        c = Counter(pl); s = " ".join(f"{k}x{lab(q, p)}" for q, k in c.items())
        sp = a[5] if len(a) > 5 else None
        return f"{s} sp {lab(sp, p)}"
    mm = sum(1 for i in mid if own[i] == 1); mo = sum(1 for i in mid if own[i] == -1)
    print(f"t{t//2+1:2d} us: {desc(0):28s} him: {desc(1):28s} middle {mm}-{mo} planets {sum(o==1 for o in own)}-{sum(o==-1 for o in own)}")
