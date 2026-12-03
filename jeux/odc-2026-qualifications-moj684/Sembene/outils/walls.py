"""Le « mur » sur les cartes connues : où le construire, combien de planètes il faut tenir, s'il résiste à l'érosion.

  python walls.py [cartes.txt]

Zones (par distance aux départs) : A = plus proche de nous, M = même distance (le milieu), B = plus proche d'eux.
Deux murs possibles :
- mur défensif : les planètes de A qui touchent M ou B. Tenu, il protège toute notre moitié.
- mur offensif : les planètes de A ∪ M qui touchent B. Tenu, il nous donne A + M : on gagne la partie.
Une planète du mur « résiste à l'érosion » si, quand tout notre côté est à nous et tout le leur à eux, elle a au
moins autant de voisines à nous que de voisines à eux (l'érosion demande strictement plus de voisines adverses).
Coupe minimale : le plus petit nombre de planètes qui sépare les deux départs (flot max, capacité 1 par planète).
"""
import os
import sys
from collections import deque

HERE = os.path.dirname(os.path.abspath(__file__))


def bfs(adj, s):
    d = [10 ** 9] * len(adj)
    d[s] = 0
    q = deque([s])
    while q:
        x = q.popleft()
        for y in adj[x]:
            if d[y] > d[x] + 1:
                d[y] = d[x] + 1
                q.append(y)
    return d


def min_vertex_cut(adj, s, t):
    """Max flow with node splitting: node v -> (2v in, 2v+1 out), capacity 1 except s and t."""
    n = len(adj)
    cap = {}
    g = [[] for _ in range(2 * n)]

    def add(a, b, c):
        if (a, b) not in cap:
            g[a].append(b)
            g[b].append(a)
            cap.setdefault((b, a), 0)
        cap[(a, b)] = cap.get((a, b), 0) + c

    big = 10 ** 6
    for v in range(n):
        add(2 * v, 2 * v + 1, big if v in (s, t) else 1)
        for w in adj[v]:
            add(2 * v + 1, 2 * w, big)
    flow = 0
    src, snk = 2 * s + 1, 2 * t
    while True:
        par = {src: None}
        q = deque([src])
        while q and snk not in par:
            x = q.popleft()
            for y in g[x]:
                if y not in par and cap[(x, y)] > 0:
                    par[y] = x
                    q.append(y)
        if snk not in par:
            break
        y = snk
        while par[y] is not None:
            x = par[y]
            cap[(x, y)] -= 1
            cap[(y, x)] += 1
            y = x
        flow += 1
        if flow > 40:
            break
    return flow


def analyse(n, edges, s0, s1):
    adj = [[] for _ in range(n)]
    for a, b in edges:
        adj[a].append(b)
        adj[b].append(a)
    d0, d1 = bfs(adj, s0), bfs(adj, s1)
    A = {i for i in range(n) if d0[i] < d1[i]}
    M = {i for i in range(n) if d0[i] == d1[i]}
    B = {i for i in range(n) if d1[i] < d0[i]}

    def wall(ours):
        w = [i for i in ours if any(j not in ours for j in adj[i])]
        solid = 0
        for i in w:
            mine = sum(1 for j in adj[i] if j in ours)
            theirs = sum(1 for j in adj[i] if j not in ours)
            solid += mine >= theirs
        far = max((d0[i] for i in w), default=0)
        return len(w), solid, far

    wd = wall(A)
    wo = wall(A | M)
    cut = min_vertex_cut(adj, s0, s1)
    return {"n": n, "A": len(A), "M": len(M), "B": len(B), "def": wd, "off": wo, "cut": cut, "dist": d0[s1]}


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "cartes.txt")
    rows = []
    for line in open(path, encoding="utf-8"):
        t = list(map(int, line.split()))
        if len(t) < 4:
            continue
        n, e = t[0], t[1]
        edges = [(t[2 + 2 * k], t[3 + 2 * k]) for k in range(e)]
        s0, s1 = t[2 + 2 * e], t[3 + 2 * e]
        rows.append(analyse(n, edges, s0, s1))
    rows.sort(key=lambda r: r["n"])
    print("plan. dist | A  M  B | mur défensif (taille, résistent, dist. max) | mur offensif A+M | coupe min")
    for r in rows:
        print(f"{r['n']:4d} {r['dist']:3d}  | {r['A']:2d} {r['M']:2d} {r['B']:2d} | "
              f"{r['def'][0]:2d} planètes, {r['def'][1]:2d} résistent, à {r['def'][2]} cases     | "
              f"{r['off'][0]:2d} pl., {r['off'][1]:2d} résist., à {r['off'][2]} | {r['cut']}")
    k = len(rows)
    avg = lambda f: sum(f(r) for r in rows) / k
    print(f"\n{k} cartes. Moyennes : milieu {avg(lambda r: r['M'] / r['n']) * 100:.0f} % des planètes ; "
          f"mur défensif {avg(lambda r: r['def'][0]):.1f} planètes ({avg(lambda r: r['def'][1] / max(1, r['def'][0])) * 100:.0f} % résistent) ; "
          f"mur offensif {avg(lambda r: r['off'][0]):.1f} planètes ({avg(lambda r: r['off'][1] / max(1, r['off'][0])) * 100:.0f} % résistent) ; "
          f"coupe minimale {avg(lambda r: r['cut']):.1f}")
    print("Part du milieu qui décide : si on tient A + M, on a "
          f"{avg(lambda r: (r['A'] + r['M']) / r['n']) * 100:.0f} % des planètes ; A seul : {avg(lambda r: r['A'] / r['n']) * 100:.0f} %")


if __name__ == "__main__":
    main()
