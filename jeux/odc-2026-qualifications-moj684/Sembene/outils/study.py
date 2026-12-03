"""Étudie des parties réelles : ce que fait chaque joueur, tour par tour, avec nos règles exactes.

  python study.py log1.json [log2.json ...] [--turns]

Pour chaque joueur (0 = nous, 1 = l'adversaire) : où vont ses unités posées (planète libre, la sienne, celle de
l'adversaire, une égalité), combien de planètes par tour il touche, ses propagations et ce qu'elles rapportent,
les unités perdues par érosion (règle « planète entourée »), la tolérance dépensée, et le nombre de planètes et
d'unités au fil de la partie.
"""
import json
import os
import sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from local_ref import load_maps   # noqa: E402
from rules_check import owner, parse_act   # noqa: E402


def load(path):
    import shutil
    import tempfile
    d = tempfile.mkdtemp()
    shutil.copy(path, d)
    return load_maps(d)[0]


def play(path, verbose):
    name, n, edges, s0, s1 = load(path)
    adj = [[] for _ in range(n)]
    for a, b in edges:
        adj[a].append(b)
        adj[b].append(a)
    d = json.load(open(path, encoding="utf-8"))
    outs = [f for f in d["frames"] if "stdout" in f]
    u = [[0] * n, [0] * n]
    tol = [[5] * n, [5] * n]
    u[0][s0], tol[0][s0], u[1][s1], tol[1][s1] = 5, 4, 5, 4
    st = [defaultdict(float) for _ in range(2)]
    curve = []
    from collections import deque

    def bfs(src):
        dd = [10 ** 9] * n
        dd[src] = 0
        q = deque([src])
        while q:
            x = q.popleft()
            for y in adj[x]:
                if dd[y] > dd[x] + 1:
                    dd[y] = dd[x] + 1
                    q.append(y)
        return dd
    d0, d1 = bfs(s0), bfs(s1)
    zone = ["chez nous" if d0[i] < d1[i] else ("chez eux" if d1[i] < d0[i] else "milieu (même distance)")
            for i in range(n)]
    home = [[i for i in range(n) if zone[i] == z] for z in ("chez nous", "chez eux")]
    wall = [[i for i in home[p] if any(j not in home[p] for j in adj[i])] for p in range(2)]
    st[0]["mur : planètes du mur défensif"] += len(wall[0])
    st[1]["mur : planètes du mur défensif"] += len(wall[1])
    first_in = [None, None]
    for t in range(0, len(outs) - 1, 2):
        acts = [parse_act(outs[t]["stdout"]), parse_act(outs[t + 1]["stdout"])]
        own = [owner(u[0][i], u[1][i]) for i in range(n)]
        side = [1, -1]
        can = [[tol[p][i] > 0 and (u[p][i] > 0 or any(own[j] == side[p] for j in adj[i])) for i in range(n)]
               for p in range(2)]
        before_own = own[:]
        # placements
        for p in range(2):
            done = set()
            for x in acts[p][:5]:
                if x is None or not (0 <= x < n) or not can[p][x]:
                    st[p]["unités perdues (coup invalide)"] += 1
                    continue
                o = own[x] * side[p]   # 1 = ours, -1 = theirs, 0 = nobody
                kind = {1: "sur sa planète", -1: "sur planète adverse", 0: "sur planète libre/égale"}[o]
                st[p]["posées " + kind] += 1
                u[p][x] += 1
                done.add(x)
            for x in done:
                tol[p][x] -= 1
            st[p]["planètes touchées"] += len(done)
            st[p]["tours"] += 1
            if len(done) == 1:
                st[p]["tours tout sur 1 planète"] += 1
                x = next(iter(done))
                st[p]["  dont sur " + {1: "sa planète", -1: "planète adverse", 0: "planète libre/égale"}[own[x] * side[p]]] += 1
                sp = acts[p][5] if len(acts[p]) > 5 else None
                if sp == x:
                    st[p]["  dont propagée le même tour"] += 1
        # spreads
        mid_own = [owner(u[0][i], u[1][i]) for i in range(n)]
        for p in range(2):
            sp = acts[p][5] if len(acts[p]) > 5 else None
            if sp is not None and 0 <= sp < n and u[p][sp] >= 5:
                u[p][sp] -= 5
                for j in adj[sp]:
                    u[p][j] += 1
                st[p]["propagations"] += 1
                st[p]["voisines par propagation"] += len(adj[sp])
        own2 = [owner(u[0][i], u[1][i]) for i in range(n)]
        for p in range(2):
            gain = sum(1 for i in range(n) if own2[i] == side[p] and mid_own[i] != side[p])
            st[p]["planètes prises par propagation"] += gain if (len(acts[p]) > 5 and acts[p][5] is not None) else 0
        # erosion
        loss = [[], []]
        for i in range(n):
            mine = sum(1 for j in adj[i] if own2[j] == 1)
            theirs = sum(1 for j in adj[i] if own2[j] == -1)
            if theirs > mine and u[0][i] > 0:
                loss[0].append(i)
            if mine > theirs and u[1][i] > 0:
                loss[1].append(i)
        for p in range(2):
            for i in loss[p]:
                o = own2[i] * side[p]
                st[p]["érosion sur " + {1: "sa planète", -1: "planète adverse", 0: "planète à égalité"}[o]] += 1
                u[p][i] -= 1
            st[p]["unités perdues par érosion"] += len(loss[p])
            placed = [a for a in acts[p][:5] if a is not None and 0 <= a < n and can[p][a]]
            st[p]["posées sur une planète érodée ce tour"] += sum(1 for a in placed if a in loss[p])
            ph = "début (t1-10)" if t // 2 < 10 else ("fin (5 derniers)" if t // 2 >= len(outs) // 2 - 5 else "milieu")
            st[p]["érosion " + ph] += len(loss[p])
            st[p]["tours " + ph] += 1
        # attacks: placements on an opponent planet that did not take it this turn
        for p in range(2):
            for x in set(a for a in acts[p][:5] if a is not None and 0 <= a < n and can[p][a]):
                if before_own[x] == -side[p]:
                    took = own2[x] == side[p]
                    st[p]["attaques réussies" if took else "attaques ratées"] += 1
                    if not took:
                        st[p]["unités dans attaques ratées"] += acts[p][:5].count(x)
        own = [owner(u[0][i], u[1][i]) for i in range(n)]
        for p in range(2):
            st[p]["planètes prises au total"] += sum(1 for i in range(n) if own[i] == side[p] and before_own[i] != side[p])
            st[p]["planètes perdues au total"] += sum(1 for i in range(n) if own[i] != side[p] and before_own[i] == side[p])
        curve.append((own.count(1), own.count(-1), sum(u[0]), sum(u[1]), sum(tol[0]), sum(tol[1])))
        for p in range(2):
            if first_in[p] is None and any(own[i] == -side[p] for i in home[p]):
                first_in[p] = t // 2 + 1
                via = [i for i in home[p] if own[i] == -side[p]]
                st[p]["mur : première planète perdue chez soi était du mur"] += all(i in wall[p] for i in via)
        if t // 2 + 1 in (10, 20):
            for p in range(2):
                o = 1 - p
                st[p][f"mur : tolérance à soi restante sur son mur au tour {t // 2 + 1:2d}"] += sum(tol[p][i] for i in wall[p])
                st[p][f"mur : tolérance de l'autre restante sur son mur au tour {t // 2 + 1:2d}"] += sum(tol[o][i] for i in wall[p])
                st[p][f"mur : planètes du mur tenues et définitives au tour {t // 2 + 1:2d}"] += sum(
                    1 for i in wall[p] if own[i] == side[p] and (tol[o][i] == 0 or u[p][i] - u[o][i] >= 5 * tol[o][i] + 2))
        if t // 2 + 1 in (5, 10, 20):
            for p in range(2):
                st[p][f"mur : planètes du mur tenues au tour {t // 2 + 1:2d}"] += sum(own[i] == side[p] for i in wall[p])
                st[p][f"mur : planètes du mur prises par l'autre au tour {t // 2 + 1:2d}"] += sum(own[i] == -side[p] for i in wall[p])
        if t // 2 + 1 in (3, 5, 10, 15, 20, 25, 30):
            for p in range(2):
                st[p][f"unités au tour {t // 2 + 1:2d}"] += sum(u[p])
                st[p][f"chez nous tenu au tour {t // 2 + 1:2d}"] += sum(1 for i in range(n) if own[i] == side[p] and zone[i] == ("chez nous" if p == 0 else "chez eux"))
                st[p][f"chez l'autre tenu au tour {t // 2 + 1:2d}"] += sum(1 for i in range(n) if own[i] == side[p] and zone[i] == ("chez eux" if p == 0 else "chez nous"))
                st[p][f"parties encore en cours au tour {t // 2 + 1:2d}"] += 1
                st[p][f"milieu tenu au tour {t // 2 + 1:2d}"] += sum(1 for i in range(n) if own[i] == side[p] and zone[i].startswith("milieu"))
                st[p][f"planètes au tour {t // 2 + 1:2d}"] += own.count(side[p])
        for p in range(2):
            mine = [i for i in range(n) if own[i] == side[p]]
            front = sum(1 for i in mine if any(own[j] == -side[p] for j in adj[i]))
            st[p]["frontière : planètes à nous touchant l'adversaire"] += front
            st[p]["intérieur : planètes à nous sans voisine adverse"] += len(mine) - front
        if verbose:
            mz = [i for i in range(n) if zone[i].startswith("milieu")]
            print(f"t{t // 2 + 1:2d} milieu {sum(own[i] == 1 for i in mz):2d}/{sum(own[i] == -1 for i in mz):2d} de {len(mz):2d}  "
                  f"{own.count(1):2d}/{own.count(-1):2d} unités {sum(u[0]):3d}/{sum(u[1]):3d} "
                  f"érosion {len(loss[0])}/{len(loss[1])}  nous {acts[0]}  eux {acts[1]}")
    for p in range(2):
        st[p]["mur : parties où l'autre entre chez soi"] += first_in[p] is not None
        st[p]["mur : tour moyen où l'autre entre (somme)"] += first_in[p] or 0
    # who holds what at the end, by zone (zones seen from player 0 = us)
    for p in range(2):
        for i in range(n):
            z = zone[i] if p == 0 else {"chez nous": "chez eux", "chez eux": "chez nous"}.get(zone[i], zone[i])
            if own[i] == side[p]:
                st[p]["fin : planètes tenues " + z] += 1
    for i in range(n):
        st[0]["fin : planètes de la zone " + zone[i]] += 1
        st[1]["fin : planètes de la zone " + {"chez nous": "chez eux", "chez eux": "chez nous"}.get(zone[i], zone[i])] += 1
    return name, n, st, curve, d.get("scores")


def main():
    paths = [p for p in sys.argv[1:] if not p.startswith("--")]
    total = [Counter(), Counter()]
    for path in paths:
        name, n, st, curve, scores = play(path, "--turns" in sys.argv)
        mid = curve[min(9, len(curve) - 1)]
        print(f"{os.path.basename(path)}: {n} planètes, score {scores}, au tour 10 : planètes {mid[0]}/{mid[1]}, "
              f"unités {mid[2]}/{mid[3]}")
        for p in range(2):
            total[p].update(st[p])
    print("\nTotal sur", len(paths), "parties          nous      eux")
    keys = sorted(set(total[0]) | set(total[1]))
    for k in keys:
        a, b = total[0][k], total[1][k]
        ta, tb = total[0]["tours"] or 1, total[1]["tours"] or 1
        print(f"{k:38s} {a:7.0f} {b:7.0f}   (par tour {a / ta:5.2f} {b / tb:5.2f})")


if __name__ == "__main__":
    main()
