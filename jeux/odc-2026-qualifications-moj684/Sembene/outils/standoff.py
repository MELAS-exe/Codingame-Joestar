"""Standoffs (planète disputée, tolérance 0 des deux côtés, écart <= 2) : comment chaque joueur la ravitaille.

  python outils/standoff.py logs/wasb/*.json
"""
import json, sys, os
from collections import defaultdict
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rules_check import step, owner, parse_act

def load(f):
    g = json.load(open(f, encoding="utf-8")); err = g["frames"][0]["stderr"]
    G = [l for l in err.splitlines() if l.startswith("G ")][0].split(); P = [l for l in err.splitlines() if l.startswith("P ")][0].split()
    n = int(G[1]); adj = [[] for _ in range(n)]
    for e in G[2:]:
        a, b = map(int, e.split("-")); adj[a].append(b); adj[b].append(a)
    return g, n, adj, int(P[1]), int(P[2])

def main():
    S = [defaultdict(float), defaultdict(float)]
    res = defaultdict(int)
    for f in sys.argv[1:]:
        try:
            g, n, adj, s0, s1 = load(f)
        except (IndexError, KeyError):
            continue
        my, ot, mt, tt = [0]*n, [0]*n, [5]*n, [5]*n
        my[s0], mt[s0], ot[s1], tt[s1] = 5, 4, 5, 4
        own = [owner(my[i], ot[i]) for i in range(n)]
        outs = [x for x in g["frames"] if "stdout" in x]
        locked = {}   # planet -> first turn locked
        for t in range(0, len(outs) - 1, 2):
            T = t // 2 + 1
            A = [parse_act(outs[t]["stdout"]), parse_act(outs[t+1]["stdout"])]
            st = [[my[i], mt[i], ot[i], tt[i], 1 if mt[i] > 0 and (my[i] > 0 or any(own[j] == 1 for j in adj[i])) else 0] for i in range(n)]
            cur = [(my[i], ot[i]) for i in range(n)]
            # actions against currently locked planets
            for x, t0 in locked.items():
                ring1 = set(adj[x]); ring2 = set(j for y in adj[x] for j in adj[y]) - ring1 - {x}
                for p, (u, side) in enumerate(((my, 1), (ot, -1))):
                    a = A[p]; pl = [q for q in a[:5] if q is not None]; sp = a[5] if len(a) > 5 else None
                    S[p]["turns in a standoff"] += 1
                    S[p]["placements on the standoff planet"] += sum(1 for q in pl if q == x)
                    S[p]["placements on ring 1 (next to it)"] += sum(1 for q in pl if q in ring1)
                    S[p]["placements on ring 2"] += sum(1 for q in pl if q in ring2)
                    S[p]["placements elsewhere"] += sum(1 for q in pl if q != x and q not in ring1 and q not in ring2)
                    S[p]["spreads into it (from ring 1)"] += 1 if sp in ring1 else 0
                    S[p]["spreads from ring 2 (refill ring 1)"] += 1 if sp in ring2 else 0
                    S[p]["spreads elsewhere"] += 1 if (sp is not None and sp not in ring1 and sp not in ring2 and sp != x) else 0
                    S[p]["units on ring 1 (own planets)"] += sum(u[y] for y in ring1 if own[y] == side)
                    S[p]["tolerance left on ring 1 (own planets)"] += sum((mt if p == 0 else tt)[y] for y in ring1 if own[y] == side)
            new, own = step(n, adj, st, A[0], A[1], own, False, None)
            my = [x[0] for x in new]; mt = [x[1] for x in new]; ot = [x[2] for x in new]; tt = [x[3] for x in new]
            for i in range(n):
                lk = mt[i] == 0 and tt[i] == 0 and my[i] > 0 and ot[i] > 0 and abs(my[i] - ot[i]) <= 2
                if lk and i not in locked: locked[i] = T
                if i in locked and not lk:
                    res["won by us" if my[i] > ot[i] else ("won by him" if ot[i] > my[i] else "ended tied")] += 1
                    del locked[i]
        for i in locked: res["still locked at the end"] += 1
    print("standoffs:", dict(res))
    k0 = S[0]["turns in a standoff"] or 1; k1 = S[1]["turns in a standoff"] or 1
    print(f"{'per standoff turn':45s}   us     #1")
    for k in S[0]:
        if k == "turns in a standoff": continue
        print(f"{k:45s} {S[0][k]/k0:5.2f}  {S[1][k]/k1:5.2f}")
    print("standoff turns:", int(k0))


if __name__ == "__main__":
    main()
