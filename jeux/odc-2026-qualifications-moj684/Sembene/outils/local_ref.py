"""Arbitre local : fait jouer deux bots Java l'un contre l'autre avec nos règles vérifiées (rules_check.py).

  python local_ref.py A.java B.java [--maps ../logs] [--jobs 8]

Les cartes viennent des logs de parties (ligne `G` du stderr de v2, planètes de départ lues sur la 1re ligne `S`).
Chaque carte est jouée deux fois (on échange les places). Affiche l'écart de planètes moyen de A contre B.
"""
import glob
import json
import os
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rules_check import step, owner   # noqa: E402


def compile_bot(path):
    d = tempfile.mkdtemp(prefix="odcbot")
    shutil.copy(path, os.path.join(d, "Player.java"))
    subprocess.run(["javac", "Player.java"], cwd=d, check=True)
    return d


def load_maps(folder):
    maps = []
    for f in sorted(glob.glob(os.path.join(folder, "*.json"))):
        d = json.load(open(f, encoding="utf-8"))
        for fr in d.get("frames", []):
            err = fr.get("stderr", "")
            g = [l for l in err.splitlines() if l.startswith("G ")]
            s = [l for l in err.splitlines() if l.startswith("S ")]
            if g and fr.get("agent") == 0:
                parts = g[0].split()
                n = int(parts[1])
                edges = [tuple(map(int, e.split("-"))) for e in parts[2:]]
                pl = [l for l in err.splitlines() if l.startswith("P ")]
                me, them = 0, 1
                if pl:
                    me, them = map(int, pl[0].split()[1:3])
                else:   # older logs: the planet each player used most on turn 1 (both stack on their start)
                    from collections import Counter
                    outs = [x.get("stdout", "").split() for x in d["frames"] if "stdout" in x][:2]
                    if len(outs) == 2:
                        c0 = Counter(t for t in outs[0][:5] if t.isdigit()).most_common(1)
                        c1 = Counter(t for t in outs[1][:5] if t.isdigit()).most_common(1)
                        if c0 and c1 and c0[0][0] != c1[0][0]:
                            me, them = int(c0[0][0]), int(c1[0][0])
                if s:
                    st = [list(map(int, c.split(","))) for c in s[0].split()[1:]]
                    me = next(i for i in range(n) if st[i][0] > 0)
                    them = next(i for i in range(n) if st[i][2] > 0)
                maps.append((os.path.basename(f), n, edges, me, them))
                break
    return maps


class Bot:
    def __init__(self, d):
        self.p = subprocess.Popen(["java", "-cp", d, "Player"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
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


def play(dirs, n, edges, starts):
    """dirs[0] plays from starts[0]. Returns planets of player 0 - planets of player 1."""
    adj = [[] for _ in range(n)]
    for a, b in edges:
        adj[a].append(b)
        adj[b].append(a)
    my = [0] * n
    ot = [0] * n
    mt = [5] * n
    tt = [5] * n
    my[starts[0]], mt[starts[0]] = 5, 4
    ot[starts[1]], tt[starts[1]] = 5, 4
    bots = [Bot(d) for d in dirs]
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
            # rules_check.step wants our canAssign in st and computes the opponent's from own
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
    folder = sys.argv[sys.argv.index("--maps") + 1] if "--maps" in sys.argv else os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "logs")
    jobs = int(sys.argv[sys.argv.index("--jobs") + 1]) if "--jobs" in sys.argv else 6
    da, db = compile_bot(a), compile_bot(b)
    maps = load_maps(folder)
    tasks = []
    for name, n, edges, s0, s1 in maps:
        tasks.append((name, "A seat 0", lambda n=n, e=edges, s0=s0, s1=s1: play([da, db], n, e, (s0, s1))))
        tasks.append((name, "A seat 1", lambda n=n, e=edges, s0=s0, s1=s1: -play([db, da], n, e, (s0, s1))))
    with ThreadPoolExecutor(jobs) as ex:
        res = list(ex.map(lambda t: (t[0], t[1], t[2]()), tasks))
    total = 0
    wins = 0
    for name, seat, d in res:
        total += d
        wins += d > 0
        print(f"{name:28s} {seat}: {d:+d}")
    print(f"{os.path.basename(a)} contre {os.path.basename(b)} : écart moyen {total / max(1, len(res)):+.2f}, "
          f"{wins}/{len(res)} gagnées, {sum(1 for r in res if r[2] == 0)} nulles, sur {len(maps)} cartes")


if __name__ == "__main__":
    main()
