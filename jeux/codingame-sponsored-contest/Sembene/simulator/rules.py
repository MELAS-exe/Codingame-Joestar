"""Draft rules from the engine's games (runs/engine-games.jsonl, written by engine_play.py).

For every position the engine played and every legal move, features the bot itself could compute (from what it
has seen: its cells, the cells around them, the ghosts' cells), and the engine's verdict on the move. A small
decision tree then finds which features make a move a blunder (30% less chance to survive than the best move).

usage: python rules.py               (prints the tree and how well it predicts blunders on games it didn't learn from)
"""
import collections, json, os, random, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.stdout.reconfigure(encoding="utf-8")
import simulate  # noqa: E402

D = [(0, -1), (1, 0), (0, 1), (-1, 0), (0, 0)]   # up, right, down, left, stay
NAMES = ["up", "right", "down", "left", "stay"]
FEATURES = ["nearest ghost now", "nearest ghost after", "ghosts within 3 after", "ghost coming at the cell",
            "room after (cells I reach first, max 40)", "exits of the cell", "a wait", "unseen cell"]


def bfs(starts, open_cell, W, H, first_block=None):
    """Distances from several starts; first_block[i]: a cell start i may not step into first (where it came from)."""
    dist = {}
    queue = collections.deque()
    for i, s in enumerate(starts):
        dist[s] = 0
        queue.append((s, first_block[i] if first_block else None))
    while queue:
        c, block = queue.popleft()
        for dx, dy, in D[:4]:
            n = ((c[0] + dx) % W, (c[1] + dy) % H)
            if n == block or n in dist or not open_cell(n):
                continue
            dist[n] = dist[c] + 1
            queue.append((n, None))
    return dist


def positions(maze, moves, seed):
    """Replays a game and yields, for each turn: the frame, the previous ghost cells, and what the bot had seen."""
    W, H = maze["width"], maze["height"]
    walls = {(x, y) for y, row in enumerate(maze["rows"]) for x, ch in enumerate(row) if ch == "#"}
    r = simulate.play(None, maze, seed, None, 999, record=True, moves=moves)
    frames = r["frames"]
    seen_free, seen_wall = set(), set()
    for i, f in enumerate(frames[:-1]):
        me = tuple(f["me"])
        seen_free.add(me)
        seen_free.update(tuple(g) for g in f["ghosts"])
        for dx, dy in D[:4]:
            n = ((me[0] + dx) % W, (me[1] + dy) % H)
            (seen_wall if n in walls else seen_free).add(n)
        prev = frames[i - 1]["ghosts"] if i else f["ghosts"]
        yield f, [tuple(p) for p in prev], seen_free, seen_wall


def features(f, prev, seen_free, seen_wall, W, H):
    """For each move (up, right, down, left, stay): the features, or None for a known wall."""
    me = tuple(f["me"])
    ghosts = [tuple(g) for g in f["ghosts"]]
    open_cell = lambda c: c not in seen_wall               # unseen cells may be open, for the ghosts
    blocks = [p if p != g else None for p, g in zip(prev, ghosts)]
    ghost_dist = bfs(ghosts, open_cell, W, H, blocks)     # the ghosts can't turn back on their first step
    to_me = bfs([me], open_cell, W, H)
    near_now = min((to_me.get(g, 99) for g in ghosts), default=99)
    out = []
    for d, (dx, dy) in enumerate(D):
        c = ((me[0] + dx) % W, (me[1] + dy) % H)
        if c in seen_wall:
            out.append(None)
            continue
        from_c = bfs([c], open_cell, W, H)
        dists = [from_c.get(g, 99) for g in ghosts]
        # a ghost coming at the cell: its next step (not back) brings it closer to the cell
        coming = 0
        for g, p in zip(ghosts, prev):
            if g == p:
                continue
            ahead = ((2 * g[0] - p[0]) % W, (2 * g[1] - p[1]) % H)
            if from_c.get(ahead, 99) < from_c.get(g, 99) and from_c.get(g, 99) <= 6:
                coming = 1
        # room: cells I reach (through cells I have seen) before any ghost, starting from c
        mine = {c: 1}
        queue = collections.deque([c])
        while queue and len(mine) < 40:
            x = queue.popleft()
            for ex, ey in D[:4]:
                n = ((x[0] + ex) % W, (x[1] + ey) % H)
                if n in mine or n not in seen_free or mine[x] + 1 >= ghost_dist.get(n, 99):
                    continue
                mine[n] = mine[x] + 1
                queue.append(n)
        exits = sum(((c[0] + ex) % W, (c[1] + ey) % H) not in seen_wall for ex, ey in D[:4])
        out.append([near_now, min(dists), sum(x <= 3 for x in dists), coming, len(mine) if ghost_dist.get(c, 99) > 1 else 0,
                    exits, 1 if d == 4 else 0, 0 if c in seen_free else 1])
    return out


def dataset(path):
    mazes = simulate.load_mazes()
    rows = []
    for line in open(path):
        g = json.loads(line)
        maze = mazes[str(g["test"])]
        W, H = maze["width"], maze["height"]
        for (f, prev, sf, sw), verdict in zip(positions(maze, g["moves"], g["seed"]), g["verdicts"]):
            legal = [d for d in range(5) if verdict[d][0] >= 0]
            best = max(verdict[d][0] for d in legal)
            if best < 0.5:
                continue   # nothing good to compare with
            for d, feats in enumerate(features(f, prev, sf, sw, W, H)):
                if feats is None or verdict[d][0] < 0:
                    continue
                rows.append((feats, 1 if verdict[d][0] <= best - 0.3 else 0, g["test"], g["seed"]))
    return rows


def gini(rows):
    n = len(rows)
    if not n:
        return 0
    p = sum(r[1] for r in rows) / n
    return 2 * p * (1 - p)


def grow(rows, depth, min_leaf=40):
    """A small classification tree: each split is 'feature <= threshold'."""
    p = sum(r[1] for r in rows) / max(1, len(rows))
    node = {"n": len(rows), "blunder": p}
    if depth == 0 or len(rows) < 2 * min_leaf or p in (0, 1):
        return node
    best = None
    for j in range(len(FEATURES)):
        for t in sorted({r[0][j] for r in rows})[:-1]:
            left = [r for r in rows if r[0][j] <= t]
            right = [r for r in rows if r[0][j] > t]
            if len(left) < min_leaf or len(right) < min_leaf:
                continue
            cost = (len(left) * gini(left) + len(right) * gini(right)) / len(rows)
            if best is None or cost < best[0]:
                best = (cost, j, t, left, right)
    if best is None or best[0] >= gini(rows) - 1e-4:
        return node
    _, j, t, left, right = best
    node.update(feature=j, threshold=t, left=grow(left, depth - 1, min_leaf), right=grow(right, depth - 1, min_leaf))
    return node


def show(node, indent=""):
    if "feature" not in node:
        print(f"{indent}-> {node['blunder']:.0%} blunders ({node['n']} moves)")
        return
    print(f"{indent}{FEATURES[node['feature']]} <= {node['threshold']}:")
    show(node["left"], indent + "    ")
    print(f"{indent}{FEATURES[node['feature']]} > {node['threshold']}:")
    show(node["right"], indent + "    ")


def predict(node, x):
    while "feature" in node:
        node = node["left"] if x[node["feature"]] <= node["threshold"] else node["right"]
    return node["blunder"]


def main():
    rows = dataset(os.path.join(HERE, "runs", "engine-games.jsonl"))
    games = sorted({(r[2], r[3]) for r in rows})
    random.Random(1).shuffle(games)
    held = set(games[: max(1, len(games) // 4)])   # a quarter of the games are kept aside to check the rules
    train = [r for r in rows if (r[2], r[3]) not in held]
    test = [r for r in rows if (r[2], r[3]) in held]
    print(f"{len(rows)} moves from {len(games)} games; blunders: {sum(r[1] for r in rows)} "
          f"({100 * sum(r[1] for r in rows) / len(rows):.1f}%)")
    tree = grow(train, depth=4)
    show(tree)
    for name, part in (("learned from", train), ("kept aside", test)):
        flagged = [r for r in part if predict(tree, r[0]) >= 0.5]
        caught = sum(r[1] for r in flagged)
        print(f"{name}: rules flag {len(flagged)} moves, {caught} of them real blunders "
              f"({100 * caught / max(1, len(flagged)):.0f}%), {caught} of {sum(r[1] for r in part)} blunders found")


if __name__ == "__main__":
    main()
