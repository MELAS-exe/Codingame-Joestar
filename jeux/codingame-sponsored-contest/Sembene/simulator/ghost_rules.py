"""Which rule do the real ghosts follow? Test candidate rules on logged real games (LOG lines).

At each decision (a ghost with two or more ways forward, never back), every candidate rule names the move it
would take; a rule that explains 100% of a ghost's decisions is deterministic. Candidate targets: me (where I am
now, or where I was last turn), measured along the maze's paths (BFS, through cells seen as free) or in a
straight line (Euclidean, Manhattan; with or without wrapping around the torus).

usage: python ghost_rules.py ../learning/logs/*.log ../learning/logs-cg/*.log
"""
import collections, glob, math, os, re, sys

sys.stdout.reconfigure(encoding="utf-8")
D = [(0, -1), (1, 0), (0, 1), (-1, 0)]   # up, right, down, left
TIE_ORDERS = {"up,right,down,left": [0, 1, 2, 3], "up,left,down,right": [0, 3, 2, 1]}


def load(path):
    rows, W, H = [], None, None
    for m in re.finditer(r"LOG (\d+) ([#_]{4}) ((?:-?\d+ ?)+?)(?: SIZE (\d+) (\d+))?\s*$", open(path).read(), re.M):
        n = list(map(int, m.group(3).split()))
        if m.group(4):
            W, H = int(m.group(4)), int(m.group(5))
        rows.append((m.group(2), (n[0], n[1]), [(n[i], n[i + 1]) for i in range(2, len(n), 2)]))
    return rows, W, H


def main():
    files = [p for a in sys.argv[1:] for p in glob.glob(a)]
    stats = collections.defaultdict(lambda: [0, 0])   # (rule, test, ghost) -> [explained, decisions]
    for path in files:
        test = int(re.search(r"test(\d+)", path).group(1))
        rows, W, H = load(path)
        if not rows or W is None:
            continue
        free, walls = set(), set()
        for walls_around, me, ghosts in rows:   # the maze as far as this game saw it
            free.add(me)
            free.update(ghosts)
            for (dx, dy), c in zip(D, walls_around):
                ((walls if c == "#" else free)).add(((me[0] + dx) % W, (me[1] + dy) % H))
        for k in range(1, len(rows) - 1):
            me, prev_me = rows[k][1], rows[k - 1][1]
            for g in range(len(rows[k][2])):
                before, cur, after = rows[k - 1][2][g], rows[k][2][g], rows[k + 1][2][g]
                if cur == before or after == cur:
                    continue
                opts = []
                for d, (dx, dy) in enumerate(D):
                    o = ((cur[0] + dx) % W, (cur[1] + dy) % H)
                    if o != before and o not in walls:
                        opts.append((d, o))
                if len(opts) < 2 or any(o not in free for _, o in opts) or after not in [o for _, o in opts]:
                    continue   # only decisions where every option is known to be free
                for target_name, target in (("me now", me), ("me last turn", prev_me)):
                    def torus(a, b):
                        dx, dy = abs(a[0] - b[0]), abs(a[1] - b[1])
                        return min(dx, W - dx), min(dy, H - dy)
                    metrics = {
                        "euclid": lambda o: (o[0] - target[0]) ** 2 + (o[1] - target[1]) ** 2,
                        "euclid torus": lambda o: sum(v * v for v in torus(o, target)),
                        "manhattan torus": lambda o: sum(torus(o, target)),
                    }
                    for mname, metric in metrics.items():
                        for tname, order in TIE_ORDERS.items():
                            ranked = sorted(opts, key=lambda x: (metric(x[1]), order.index(x[0])))
                            rule = f"{mname} to {target_name}, ties {tname}"
                            s = stats[(rule, test, g)]
                            s[0] += ranked[0][1] == after
                            s[1] += 1
    rules = sorted({r for r, _, _ in stats})
    print(f"{len(files)} games. Share of decisions each rule explains, per ghost (test.ghost):")
    for rule in rules:
        per = {(t, g): v for (r, t, g), v in stats.items() if r == rule and v[1] >= 20}
        total = sum(v[0] for v in per.values()), sum(v[1] for v in per.values())
        perfect = sum(1 for v in per.values() if v[0] == v[1])
        print(f"  {rule:<48} {100 * total[0] / max(1, total[1]):5.1f}% overall; ghosts explained 100%: {perfect} of {len(per)}")
    best = max(rules, key=lambda r: sum(v[0] for (rr, _, _), v in stats.items() if rr == r))
    print(f"\nBest rule: {best}. Per ghost:")
    for (r, t, g), v in sorted(stats.items(), key=lambda x: (x[0][1], x[0][2])):
        if r == best and v[1] >= 20:
            print(f"  test {t:>2} ghost {g}: {100 * v[0] / v[1]:5.1f}% of {v[1]} decisions")


if __name__ == "__main__":
    main()
