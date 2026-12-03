"""Reconstruit une vraie partie tour par tour avec nos règles (carte + coups des deux joueurs, tirés du log).

  python replay_log.py log.json

Affiche à chaque tour : planètes contrôlées (nous / eux), unités totales, coups joués.
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from local_ref import load_maps   # noqa: E402
from rules_check import owner, parse_act, step   # noqa: E402


def main():
    path = sys.argv[1]
    name, n, edges, s0, s1 = load_maps_one(path)
    adj = [[] for _ in range(n)]
    for a, b in edges:
        adj[a].append(b)
        adj[b].append(a)
    d = json.load(open(path, encoding="utf-8"))
    outs = [f for f in d["frames"] if "stdout" in f]
    my, ot, mt, tt = [0] * n, [0] * n, [5] * n, [5] * n
    my[s0], mt[s0], ot[s1], tt[s1] = 5, 4, 5, 4
    print(f"{name}: {n} planètes, départ nous {s0} eux {s1}, score final {d.get('scores')}")
    for t in range(0, len(outs) - 1, 2):
        a0, a1 = parse_act(outs[t]["stdout"]), parse_act(outs[t + 1]["stdout"])
        own = [owner(my[i], ot[i]) for i in range(n)]
        st = [[my[i], mt[i], ot[i], tt[i], 1 if mt[i] > 0 and (my[i] > 0 or any(own[j] == 1 for j in adj[i])) else 0]
              for i in range(n)]
        new, _ = step(n, adj, st, a0, a1, own, False, None)
        my, mt, ot, tt = ([x[k] for x in new] for k in range(4))
        own = [owner(my[i], ot[i]) for i in range(n)]
        print(f"t{t // 2 + 1:2d} planètes {own.count(1):2d}/{own.count(-1):2d}  unités {sum(my):3d}/{sum(ot):3d}  "
              f"tol {sum(mt):3d}/{sum(tt):3d}   nous {a0}  eux {a1}")


def load_maps_one(path):
    import tempfile
    import shutil
    d = tempfile.mkdtemp()
    shutil.copy(path, d)
    return load_maps(d)[0]


if __name__ == "__main__":
    main()
