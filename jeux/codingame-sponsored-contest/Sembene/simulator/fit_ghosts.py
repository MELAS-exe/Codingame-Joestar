"""Fit each ghost's behaviour from game logs and store it in mazes.json.

For every test and ghost, at each junction it reached (two or more ways forward), we compare its choice with
three rules, using the rebuilt maze for distances:
  chase:  the move closest to you
  flee:   the move furthest from you
  target: the move closest to one fixed cell (the cell that explains its choices best)
The rule that matches most often becomes the ghost's behaviour, and how often it matched becomes the chance
that the simulated ghost follows it (otherwise it takes one of its other moves).

usage: python fit_ghosts.py <log files...>     (logs with one 'LOG turn walls myX myY gX gY ...' line per turn)
"""
import collections, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
D = [(0, -1), (1, 0), (0, 1), (-1, 0)]
MIN_DECISIONS = 25
DEFAULT = {"rule": "chase", "follow": 0.85}


def load(path):
    text = open(path, encoding="utf-8").read()
    rows = []
    for m in re.finditer(r"LOG (\d+) ([#_]{4}) ((?:-?\d+ ?)+?)(?: SIZE (\d+) (\d+))?\s*$", text, re.M):
        n = list(map(int, m.group(3).split()))
        rows.append(((n[0], n[1]), [(n[i], n[i + 1]) for i in range(2, len(n), 2)]))
    return rows


def bfs(start, walls, W, H):
    dist = {start: 0}
    queue = collections.deque([start])
    while queue:
        c = queue.popleft()
        for dx, dy in D:
            n = ((c[0] + dx) % W, (c[1] + dy) % H)
            if n not in dist and n not in walls:
                dist[n] = dist[c] + 1
                queue.append(n)
    return dist


def main():
    mazes = json.load(open(os.path.join(HERE, "mazes.json")))
    decisions = collections.defaultdict(list)   # (test, ghost) -> [(options, choice, my position)]
    for path in sys.argv[1:]:
        m = re.search(r"(\d+)\.log$", path)
        if not m or m.group(1) not in mazes:
            continue
        t = m.group(1)
        maze = mazes[t]
        W, H = maze["width"], maze["height"]
        walls = {(x, y) for y, r in enumerate(maze["rows"]) for x, c in enumerate(r) if c == "#"}
        rows = load(path)
        for g in range(len(rows[0][1]) if rows else 0):
            for k in range(1, len(rows) - 1):
                prev, cur, nxt = rows[k - 1][1][g], rows[k][1][g], rows[k + 1][1][g]
                if cur == prev or nxt == cur:
                    continue
                opts = [((cur[0] + dx) % W, (cur[1] + dy) % H) for dx, dy in D]
                opts = [o for o in opts if o not in walls and o != prev]
                if len(opts) >= 2 and nxt in opts:
                    decisions[(t, g)].append((opts, nxt, rows[k][0]))

    for t, maze in mazes.items():
        W, H = maze["width"], maze["height"]
        walls = {(x, y) for y, r in enumerate(maze["rows"]) for x, c in enumerate(r) if c == "#"}
        free = [(x, y) for x in range(W) for y in range(H) if (x, y) not in walls]
        dist = {}
        behaviour = {}
        for g in range(len(maze["ghosts"])):
            dec = decisions.get((t, g), [])
            if len(dec) < MIN_DECISIONS:
                behaviour[str(g)] = dict(DEFAULT, decisions=len(dec))
                continue
            for c in {me for _, _, me in dec} | set(free):
                if c not in dist:
                    dist[c] = bfs(c, walls, W, H)

            def rate(target_of, furthest=False):
                score = 0.0
                for opts, nxt, me in dec:
                    d = dist[target_of(me)]
                    key = [d.get(o, 10 ** 6) for o in opts]
                    best = max(key) if furthest else min(key)
                    winners = [o for o, v in zip(opts, key) if v == best]
                    if nxt in winners:
                        score += 1 / len(winners)
                return score / len(dec)

            chase = rate(lambda me: me)
            flee = rate(lambda me: me, furthest=True)
            target = max(free, key=lambda c: rate(lambda me, c=c: c))
            fixed = rate(lambda me: target)
            rule, follow = max((("chase", chase), ("flee", flee), ("target", fixed)), key=lambda x: x[1])
            behaviour[str(g)] = {"rule": rule, "follow": round(min(follow, 0.98), 2), "decisions": len(dec),
                                 "rates": {"chase": round(chase, 2), "flee": round(flee, 2), "target": round(fixed, 2)}}
            if rule == "target":
                behaviour[str(g)]["target"] = target
            print(f"test {t} ghost {g}: {rule} {follow:.0%} ({len(dec)} decisions; chase {chase:.0%}, "
                  f"flee {flee:.0%}, target {target} {fixed:.0%})")
        maze["behaviour"] = behaviour
    json.dump(mazes, open(os.path.join(HERE, "mazes.json"), "w"), indent=1)


if __name__ == "__main__":
    main()
