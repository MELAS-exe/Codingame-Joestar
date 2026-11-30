"""Fit the "mixed" ghost model from real logs, and store it in mazes.json.

Real ghosts take, at each junction, the move closest in a straight line (no wrapping) to a target, ties broken
up, left, down, right. Most chase me, but some head for a corner or a fixed spot, and the early game differs
(Pac-Man-like scatter phases). For each test, ghost and phase (before turn 50, 50 to 149, then after), this picks
the target that explains most of the ghost's decisions, among: me, 2 cells ahead of me, the 4 corners, and the
ghost's fixed spot fitted earlier (rule "target"); and how often it follows it. Stored as
behaviour[g]["mix"] = {phase: {"target": "me" | "ahead" | [x, y], "rate": r}}.

usage: python fit_mix.py ../learning/logs/*.log ../learning/logs-cg/*.log
"""
import collections, glob, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.stdout.reconfigure(encoding="utf-8")
import ghost_rules  # noqa: E402

D = ghost_rules.D
PHASES = (("early", 0, 50), ("mid", 50, 150), ("late", 150, 10 ** 9))
TIE = [0, 3, 2, 1]


def phase_of(turn):
    return next(name for name, a, b in PHASES if a <= turn < b)


def main():
    files = [p for a in sys.argv[1:] for p in glob.glob(a)]
    path = os.path.join(HERE, "mazes.json")
    mazes = json.load(open(path))
    counts = collections.defaultdict(lambda: collections.Counter())   # (test, ghost, phase) -> target -> followed
    totals = collections.Counter()                                      # (test, ghost, phase) -> decisions
    for p in files:
        test = int(re.search(r"test(\d+)", p).group(1))
        rows, W, H = ghost_rules.load(p)
        if not rows or W is None:
            continue
        maze = mazes[str(test)]
        free, walls = set(), set()
        for wa, me, gh in rows:
            free.add(me)
            free.update(gh)
            for (dx, dy), c in zip(D, wa):
                (walls if c == "#" else free).add(((me[0] + dx) % W, (me[1] + dy) % H))
        for k in range(1, len(rows) - 1):
            me, pme = rows[k][1], rows[k - 1][1]
            step = (me[0] - pme[0], me[1] - pme[1]) if abs(me[0] - pme[0]) + abs(me[1] - pme[1]) == 1 else (0, 0)
            for g in range(len(rows[k][2])):
                before, cur, after = rows[k - 1][2][g], rows[k][2][g], rows[k + 1][2][g]
                if cur == before or after == cur:
                    continue
                opts = [(d, ((cur[0] + dx) % W, (cur[1] + dy) % H)) for d, (dx, dy) in enumerate(D)]
                opts = [(d, o) for d, o in opts if o != before and o not in walls]
                if len(opts) < 2 or any(o not in free for _, o in opts) or after not in [o for _, o in opts]:
                    continue
                targets = {"me": me, "ahead": (me[0] + 2 * step[0], me[1] + 2 * step[1]),
                           "corner TL": (0, 0), "corner TR": (W - 1, 0), "corner BL": (0, H - 1), "corner BR": (W - 1, H - 1)}
                b = maze.get("behaviour", {}).get(str(g), {})
                if b.get("rule") == "target":
                    targets["fixed spot"] = tuple(b["target"])
                key = (test, g, phase_of(k + 1))
                totals[key] += 1
                for name, t in targets.items():
                    best = min(opts, key=lambda x: ((x[1][0] - t[0]) ** 2 + (x[1][1] - t[1]) ** 2, TIE.index(x[0])))
                    counts[key][name] += best[1] == after
    overall = {ph: sum(counts[k]["me"] for k in totals if k[2] == ph) / max(1, sum(v for k, v in totals.items() if k[2] == ph))
               for ph, _, _ in PHASES}
    print(f"{len(files)} games. Chasing me, all ghosts: " + ", ".join(f"{k} {v:.0%}" for k, v in overall.items()))
    for t, m in mazes.items():
        W, H = m["width"], m["height"]
        cells = {"corner TL": [0, 0], "corner TR": [W - 1, 0], "corner BL": [0, H - 1], "corner BR": [W - 1, H - 1]}
        for g in range(len(m["ghosts"])):
            b = m.setdefault("behaviour", {}).setdefault(str(g), {"rule": "chase", "follow": 0.85})
            mix, shown = {}, []
            for ph, _, _ in PHASES:
                key = (int(t), g, ph)
                n = totals.get(key, 0)
                if n >= 20:
                    name, followed = max(counts[key].items(), key=lambda kv: (kv[1], kv[0] == "me"))
                    rate = followed / n
                else:
                    name, rate = "me", overall[ph]
                target = name if name in ("me", "ahead") else cells.get(name, list(b.get("target", [0, 0])))
                mix[ph] = {"target": target, "rate": round(rate, 3)}
                shown.append(f"{ph} {name} {rate:.0%}" + ("" if n >= 20 else " (default)"))
            b["mix"] = mix
            print(f"  test {t:>2} ghost {g}: " + ", ".join(shown))
    json.dump(mazes, open(path, "w"), indent=1)
    print("written to mazes.json")


if __name__ == "__main__":
    main()
