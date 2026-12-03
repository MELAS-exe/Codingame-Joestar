"""Catalogue des cartes : les rassemble (logs de parties de test + maps.txt de Bakugo2256), retire les doublons et
les analyse.

  python maps.py [--save cartes.txt]

Pour chaque carte : planètes, liens, départs, partie « miroir » (i <-> i^1), et les **poches** : zones qui ne
contiennent aucun départ et qu'on ne peut atteindre que par une porte (1 planète, ou 2 planètes). Pour chaque poche :
sa taille, sa porte, la distance de chaque joueur à la porte. Puis un classement des cartes et leurs proportions.
"""
import glob
import json
import os
import sys
from collections import Counter, deque

HERE = os.path.dirname(os.path.abspath(__file__))
TEAM = os.path.join(HERE, "..", "..")


def from_logs():
    maps = []
    for f in glob.glob(os.path.join(HERE, "..", "logs", "*.json")):
        try:
            d = json.load(open(f, encoding="utf-8"))
        except (ValueError, OSError):
            continue
        for fr in d.get("frames", []):
            err = fr.get("stderr", "")
            g = [l for l in err.splitlines() if l.startswith("G ")]
            if not g:
                continue
            parts = g[0].split()
            n = int(parts[1])
            edges = [tuple(sorted(map(int, e.split("-")))) for e in parts[2:]]
            p = [l for l in err.splitlines() if l.startswith("P ")]
            s = [l for l in err.splitlines() if l.startswith("S ")]
            starts = None
            if p:
                starts = tuple(map(int, p[0].split()[1:3]))
            elif s:
                st = [list(map(int, c.split(","))) for c in s[0].split()[1:]]
                starts = (next(i for i in range(n) if st[i][0] > 0), next(i for i in range(n) if st[i][2] > 0))
            maps.append((n, edges, starts, os.path.basename(f)))
            break
    return maps


def from_bakugo():
    maps = []
    path = os.path.join(TEAM, "Bakugo2256", "outils", "maps.txt")
    if not os.path.exists(path):
        return maps
    for line in open(path, encoding="utf-8"):
        t = list(map(int, line.split()))
        if len(t) < 2:
            continue
        n, e = t[0], t[1]
        ed = [tuple(sorted((t[2 + 2 * k], t[3 + 2 * k]))) for k in range(e)]
        starts = tuple(t[2 + 2 * e:4 + 2 * e]) if len(t) >= 4 + 2 * e else None
        maps.append((n, ed, starts, "Bakugo2256/maps.txt"))
    return maps


def adjacency(n, edges):
    adj = [[] for _ in range(n)]
    for a, b in edges:
        adj[a].append(b)
        adj[b].append(a)
    return adj


def bfs(adj, src, banned=()):
    d = [-1] * len(adj)
    q = deque()
    for s in ([src] if isinstance(src, int) else src):
        if s not in banned:
            d[s] = 0
            q.append(s)
    while q:
        x = q.popleft()
        for y in adj[x]:
            if d[y] < 0 and y not in banned:
                d[y] = d[x] + 1
                q.append(y)
    return d


def pockets(n, adj, starts, max_gate=2):
    """Zones without a start, cut off by removing a gate of 1 (then 2) planets."""
    found = {}
    nodes = range(n)
    gates = [(g,) for g in nodes] + ([(a, b) for a in nodes for b in adj[a] if a < b] if max_gate >= 2 else [])
    # 2-gates: only pairs of neighbors or pairs sharing... too many otherwise; also any pair (n <= 90)
    if max_gate >= 2:
        gates += [(a, b) for a in nodes for b in nodes if a < b and b not in adj[a]]
    for gate in gates:
        if any(s in gate for s in starts):
            continue
        seen = bfs(adj, list(starts), banned=set(gate))
        rest = [i for i in nodes if seen[i] < 0 and i not in gate]
        if not rest:
            continue
        # split the rest in components
        comp_of = {}
        for i in rest:
            if i in comp_of:
                continue
            d = bfs(adj, i, banned=set(gate))
            comp = frozenset(j for j in rest if d[j] >= 0)
            for j in comp:
                comp_of[j] = comp
        for comp in set(comp_of.values()):
            # keep the smallest gate for each pocket (a 1-gate beats a 2-gate)
            if comp not in found or len(gate) < len(found[comp]):
                found[comp] = gate
    # keep maximal pockets only for each gate size, drop pockets inside a bigger pocket with the same gate size
    out = []
    for comp, gate in found.items():
        if any(comp < other and len(found[other]) <= len(gate) for other in found):
            continue
        d0 = bfs(adj, starts[0])
        d1 = bfs(adj, starts[1])
        gd0 = min(d0[g] for g in gate)
        gd1 = min(d1[g] for g in gate)
        out.append({"size": len(comp), "gate": gate, "d0": gd0, "d1": gd1, "nodes": sorted(comp)})
    out.sort(key=lambda p: -p["size"])
    return out


def mirror_part(n, edges):
    es = set(edges)
    ok = [True] * n
    for a, b in edges:
        m = tuple(sorted((a ^ 1, b ^ 1)))
        if m not in es or a ^ 1 >= n or b ^ 1 >= n:
            ok[a] = ok[b] = False
    return sum(ok)


def classify(n, pk):
    big = [p for p in pk if p["size"] >= max(3, 0.15 * n)]
    if not big:
        return "ouverte"
    p = big[0]
    kind = "poche-1-porte" if len(p["gate"]) == 1 else "poche-2-portes"
    if p["d0"] == p["d1"]:
        return kind + " à égale distance"
    return kind + " plus proche d'un joueur"


def main():
    maps = from_logs() + from_bakugo()
    uniq = {}
    for n, edges, starts, src in maps:
        key = (n, tuple(sorted(set(edges))))
        if key not in uniq or (uniq[key][1] is None and starts):
            uniq[key] = (n, starts, src)
    print(f"{len(maps)} cartes lues, {len(uniq)} différentes\n")
    kinds = Counter()
    rows = []
    for (n, edges), (_, starts, src) in uniq.items():
        adj = adjacency(n, edges)
        if not starts:
            continue
        pk = pockets(n, adj, starts)
        kind = classify(n, pk)
        kinds[kind] += 1
        dstart = bfs(adj, starts[0])[starts[1]]
        top = pk[0] if pk else None
        one = pockets(n, adj, starts, max_gate=1)
        top1 = one[0] if one else None
        rows.append((n, len(edges), starts, dstart, mirror_part(n, list(edges)), kind, top, len(pk), top1))
    rows.sort()
    print("planètes liens départs dist miroir | type | plus grande poche (taille, porte, distances des joueurs)")
    for n, e, st, ds, mir, kind, top, npk, top1 in rows:
        t = f"{top['size']:2d} pl. ({100 * top['size'] // n}%) porte {top['gate']} d={top['d0']}/{top['d1']}" if top else "-"
        t1 = f"{top1['size']:2d} pl. ({100 * top1['size'] // n}%) porte {top1['gate'][0]} d={top1['d0']}/{top1['d1']}" if top1 else "-"
        print(f"{n:3d} {e:4d} {str(st):9s} {ds:3d} {mir:3d}/{n:<3d} | {kind:38s} | {t:38s} | 1 porte : {t1}")
    print()
    total = sum(kinds.values())
    for k, c in kinds.most_common():
        print(f"{k:40s} {c:3d}  ({100 * c / total:.0f} %)")
    if "--save" in sys.argv:
        with open(sys.argv[sys.argv.index("--save") + 1], "w", encoding="utf-8") as f:
            for (n, edges), (_, starts, src) in uniq.items():
                if starts:
                    f.write(f"{n} {len(edges)} " + " ".join(f"{a} {b}" for a, b in edges) + f" {starts[0]} {starts[1]}\n")


if __name__ == "__main__":
    main()
