"""Arbitre local générique : fait jouer deux bots (n'importe quel exécutable) sur de vraies cartes.

  python ref.py "cmdA" "cmdB" --maps maps.json [--jobs 6] [--rounds 1]

Reprend local_ref.py de Sembene (mêmes règles, importées de Sembene/outils/rules_check.py), mais :
- les bots sont des commandes (ex. "./g1", "java -cp dir Player", "python3 bot.py") ;
- les cartes viennent d'un fichier JSON [{"name", "n", "edges", "s0", "s1"}] (voir extract_maps.py).
Chaque carte est jouée aux deux places. Affiche l'écart de planètes moyen de A contre B et les victoires.
"""
import json
import os
import shlex
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "Sembene", "outils"))
from rules_check import step, owner   # noqa: E402


class Bot:
    def __init__(self, cmd):
        self.p = subprocess.Popen(shlex.split(cmd), stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                  stderr=subprocess.DEVNULL, text=True, bufsize=1)

    def send(self, s):
        self.p.stdin.write(s + "\n")
        self.p.stdin.flush()

    def read(self):
        out = []
        for _ in range(6):
            line = self.p.stdout.readline().strip()
            tok = line.split()[0] if line.split() else "NONE"
            out.append(int(tok) if tok.lstrip("-").isdigit() else None)
        return out

    def close(self):
        self.p.kill()


def play(cmds, n, edges, starts):
    """cmds[0] joue depuis starts[0]. Renvoie planètes du joueur 0 - planètes du joueur 1."""
    adj = [[] for _ in range(n)]
    for a, b in edges:
        adj[a].append(b)
        adj[b].append(a)
    my, ot = [0] * n, [0] * n
    mt, tt = [5] * n, [5] * n
    my[starts[0]], mt[starts[0]] = 5, 4
    ot[starts[1]], tt[starts[1]] = 5, 4
    bots = [Bot(c) for c in cmds]
    try:
        for b in bots:
            b.send(f"{n} {len(edges)}")
            for a, c in edges:
                b.send(f"{a} {c}")
        for turn in range(n):
            own = [owner(my[i], ot[i]) for i in range(n)]
            acts = []
            for p, b in enumerate(bots):
                u, ut, o, otl = (my, mt, ot, tt) if p == 0 else (ot, tt, my, mt)
                side = 1 if p == 0 else -1
                lines = []
                for i in range(n):
                    can = ut[i] > 0 and (u[i] > 0 or any(own[j] == side for j in adj[i]))
                    lines.append(f"{u[i]} {ut[i]} {o[i]} {otl[i]} {1 if can else 0}")
                b.send("\n".join(lines))
                acts.append(b.read())
            st = [[my[i], mt[i], ot[i], tt[i], 0] for i in range(n)]
            for i in range(n):
                st[i][4] = 1 if mt[i] > 0 and (my[i] > 0 or any(own[j] == 1 for j in adj[i])) else 0
            new, _ = step(n, adj, st, acts[0], acts[1], own, False, None)
            my = [x[0] for x in new]
            mt = [x[1] for x in new]
            ot = [x[2] for x in new]
            tt = [x[3] for x in new]
            if sum(my) == 0 or sum(ot) == 0:
                break
            own = [owner(my[i], ot[i]) for i in range(n)]
            if all(x == 1 for x in own) or all(x == -1 for x in own):
                break
        if sum(my) == 0:
            return -n
        if sum(ot) == 0:
            return n
        return sum(1 for i in range(n) if my[i] > ot[i]) - sum(1 for i in range(n) if ot[i] > my[i])
    finally:
        for b in bots:
            b.close()


def main():
    a, b = sys.argv[1], sys.argv[2]
    maps = json.load(open(sys.argv[sys.argv.index("--maps") + 1]))
    jobs = int(sys.argv[sys.argv.index("--jobs") + 1]) if "--jobs" in sys.argv else 6
    rounds = int(sys.argv[sys.argv.index("--rounds") + 1]) if "--rounds" in sys.argv else 1
    tasks = []
    for _ in range(rounds):
        for m in maps:
            n, e, s0, s1 = m["n"], m["edges"], m["s0"], m["s1"]
            tasks.append((m["name"], 0, lambda n=n, e=e, s0=s0, s1=s1: play([a, b], n, e, (s0, s1))))
            tasks.append((m["name"], 1, lambda n=n, e=e, s0=s0, s1=s1: -play([b, a], n, e, (s0, s1))))
    with ThreadPoolExecutor(jobs) as ex:
        res = list(ex.map(lambda t: (t[0], t[1], t[2]()), tasks))
    if "-v" in sys.argv:
        for name, seat, d in res:
            print(f"{name:12s} A place {seat}: {d:+d}")
    total = sum(r[2] for r in res)
    wins = sum(1 for r in res if r[2] > 0)
    draws = sum(1 for r in res if r[2] == 0)
    print(f"{a}  contre  {b} : écart moyen {total / max(1, len(res)):+.2f}, {wins}/{len(res)} gagnées, "
          f"{draws} nulles, {len(maps)} cartes")


if __name__ == "__main__":
    main()
