"""Fit the "straight-line chase" ghost model from real logs, and store it in mazes.json.

The real ghosts mostly take, at each junction, the move that brings them closest to me in a straight line (no
wrapping around the maze's edges), ties broken up, left, down, right. They follow that rule less early in the
game (Pac-Man-like scatter phases). This measures, for each test and ghost, how often they follow it before
turn 50, from turn 50 to 149, and from turn 150 on, and stores it as behaviour[g]["euclid"] = {early, mid, late}.
Ghosts with too few decisions in a phase get the average of all ghosts for that phase.

usage: python fit_euclid.py ../learning/logs/*.log ../learning/logs-cg/*.log
"""
import collections, glob, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.stdout.reconfigure(encoding="utf-8")
import ghost_rules  # noqa: E402

D = ghost_rules.D
PHASES = (("early", 0, 50), ("mid", 50, 150), ("late", 150, 10 ** 9))


def phase_of(turn):
    return next(name for name, a, b in PHASES if a <= turn < b)


def main():
    files = [p for a in sys.argv[1:] for p in glob.glob(a)]
    counts = collections.defaultdict(lambda: [0, 0])   # (test, ghost, phase) -> [followed, decisions]
    for path in files:
        test = int(re.search(r"test(\d+)", path).group(1))
        rows, W, H = ghost_rules.load(path)
        if not rows or W is None:
            continue
        free, walls = set(), set()
        for wa, me, gh in rows:
            free.add(me)
            free.update(gh)
            for (dx, dy), c in zip(D, wa):
                (walls if c == "#" else free).add(((me[0] + dx) % W, (me[1] + dy) % H))
        for k in range(1, len(rows) - 1):
            me = rows[k][1]
            for g in range(len(rows[k][2])):
                before, cur, after = rows[k - 1][2][g], rows[k][2][g], rows[k + 1][2][g]
                if cur == before or after == cur:
                    continue
                opts = [(d, ((cur[0] + dx) % W, (cur[1] + dy) % H)) for d, (dx, dy) in enumerate(D)]
                opts = [(d, o) for d, o in opts if o != before and o not in walls]
                if len(opts) < 2 or any(o not in free for _, o in opts) or after not in [o for _, o in opts]:
                    continue
                best = min(opts, key=lambda x: ((x[1][0] - me[0]) ** 2 + (x[1][1] - me[1]) ** 2, [0, 3, 2, 1].index(x[0])))
                c = counts[(test, g, phase_of(k + 1))]
                c[0] += best[1] == after
                c[1] += 1
    overall = {}
    for name, _, _ in PHASES:
        f = sum(v[0] for (t, g, p), v in counts.items() if p == name)
        n = sum(v[1] for (t, g, p), v in counts.items() if p == name)
        overall[name] = f / n if n else 0.9
    print(f"{len(files)} games. All ghosts: " + ", ".join(f"{k} {v:.0%}" for k, v in overall.items()))
    path = os.path.join(HERE, "mazes.json")
    mazes = json.load(open(path))
    for t, m in mazes.items():
        for g in range(len(m["ghosts"])):
            fit = {}
            for name, _, _ in PHASES:
                f, n = counts.get((int(t), g, name), [0, 0])
                fit[name] = round(f / n, 3) if n >= 20 else round(overall[name], 3)
            m.setdefault("behaviour", {}).setdefault(str(g), {"rule": "chase", "follow": 0.85})["euclid"] = fit
            print(f"  test {t:>2} ghost {g}: " + ", ".join(f"{k} {v:.0%}" for k, v in fit.items()))
    json.dump(mazes, open(path, "w"), indent=1)
    print("written to mazes.json")


if __name__ == "__main__":
    main()
