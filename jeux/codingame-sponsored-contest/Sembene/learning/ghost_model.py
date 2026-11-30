"""Learn how ghosts choose their move, from the logged CodinGame games (logs/*.log, one 'LOG' line per turn).

For each ghost leaving a junction, every possible move gets a few features, computed from what the bot knew at
that moment (its partial map, not the whole maze), so the model can be used by the bot itself. A softmax model
gives each move the probability exp(weights · features), normalised over the moves. It is trained by gradient
descent on tests 1 to 5, 8 and 9, and checked on tests 6, 7 and 10, which it never sees.

usage: python ghost_model.py        (prints the results and the Java weights)
"""
import collections, glob, math, os, random, re, sys

sys.stdout.reconfigure(encoding="utf-8")
HERE = os.path.dirname(os.path.abspath(__file__))
D = [(0, -1), (1, 0), (0, 1), (-1, 0)]   # up, right, down, left
HOLDOUT = {6, 7, 10}
FEATURES = [
    "step closer to me",            # change of my distance (unknown cells open): -1, 0 or +1
    "closest to me",                # the move closest to me among the options
    "furthest from me",
    "closest to me (known cells)",  # same, with distances through known free cells only
    "furthest from me (known cells)",
    "straight on",
    "goes up", "goes right", "goes down", "goes left",
    "step towards its start",       # change of distance to where it started the game
    "step away from other ghosts",  # change of the distance to the nearest other ghost
    "closest x its chase rate",     # 'closest to me' times how much it has chased so far (-1 to 1)
    "furthest x its flee rate",
    "into an unknown cell",
]
JAVA_NAMES = ["STEP_CLOSER", "CLOSEST", "FURTHEST", "CLOSEST_KNOWN", "FURTHEST_KNOWN", "STRAIGHT", "UP", "RIGHT",
              "DOWN", "LEFT", "TO_START", "FROM_GHOSTS", "CLOSEST_CHASER", "FURTHEST_FLEER", "UNKNOWN"]


def bfs(start, ok, W, H):
    dist = {start: 0}
    queue = collections.deque([start])
    while queue:
        c = queue.popleft()
        for dx, dy in D:
            n = ((c[0] + dx) % W, (c[1] + dy) % H)
            if n not in dist and ok(n):
                dist[n] = dist[c] + 1
                queue.append(n)
    return dist


def torus(a, b, W, H):
    dx, dy = abs(a[0] - b[0]), abs(a[1] - b[1])
    return min(dx, W - dx) + min(dy, H - dy)


def decisions_of(path):
    """[(features of each option, index of the chosen one, the ghost's past chase/flee counts)] for one game."""
    rows, W, H = [], None, None
    for line in open(path):
        m = re.match(r"LOG (\d+) ([#_]{4}) ((?:-?\d+ ?)+?)(?: SIZE (\d+) (\d+))?\s*$", line)
        if not m:
            continue
        n = list(map(int, m.group(3).split()))
        if m.group(4):
            W, H = int(m.group(4)), int(m.group(5))
        rows.append((m.group(2), (n[0], n[1]), [(n[i], n[i + 1]) for i in range(2, len(n), 2)]))
    if not rows:
        return []
    walls, free = set(), set()
    G = len(rows[0][2])
    starts = rows[0][2]
    counts = [[0, 0, 0] for _ in range(G)]   # decisions, chased, fled (judged on known cells, like the bot)
    out = []
    to_start = [None] * G
    for k, (around, me, ghosts) in enumerate(rows):
        free.add(me)
        free.update(ghosts)
        for (dx, dy), c in zip(D, around):
            n = ((me[0] + dx) % W, (me[1] + dy) % H)
            (walls if c == "#" else free).add(n)
        if k == 0 or k + 1 >= len(rows):
            continue
        open_cell = lambda c: c not in walls
        d_open = bfs(me, open_cell, W, H)
        d_known = bfs(me, lambda c: c in free, W, H)
        if k % 25 == 1:
            to_start = [bfs(s, open_cell, W, H) for s in starts]
        for g in range(G):
            prev, cur, nxt = rows[k - 1][2][g], ghosts[g], rows[k + 1][2][g]
            if cur == prev or cur == nxt:
                continue
            opts = []
            for d, (dx, dy) in enumerate(D):
                o = ((cur[0] + dx) % W, (cur[1] + dy) % H)
                if o not in walls and o != prev:
                    opts.append((d, o))
            if len(opts) < 2 or nxt not in [o for _, o in opts]:
                continue
            others = [h for i, h in enumerate(ghosts) if i != g]
            du = [d_open.get(o, 999) for _, o in opts]
            dk = [d_known.get(o) for _, o in opts]
            judgeable = all(v is not None for v in dk) and all(o in free for _, o in opts) and min(dk) != max(dk)
            n_dec, n_chase, n_flee = counts[g]
            chase_rate = (n_chase + 2) / (n_dec + 4) * 2 - 1      # -1 (never) to 1 (always)
            flee_rate = (n_flee + 1) / (n_dec + 4) * 2 - 1
            heading = (cur[0] - prev[0], cur[1] - prev[1])
            feats = []
            for (d, o), u, kd in zip(opts, du, dk):
                near_now = min((torus(cur, h, W, H) for h in others), default=0)
                near_next = min((torus(o, h, W, H) for h in others), default=0)
                closest, furthest = u == min(du), u == max(du)
                feats.append([
                    max(-1, min(1, d_open.get(cur, 999) - u)),
                    1.0 if closest else 0.0,
                    1.0 if furthest else 0.0,
                    1.0 if judgeable and kd == min(dk) else 0.0,
                    1.0 if judgeable and kd == max(dk) else 0.0,
                    1.0 if (D[d] == heading or (abs(heading[0]) > 1 or abs(heading[1]) > 1)) and D[d] == heading else 0.0,
                    *(1.0 if d == j else 0.0 for j in range(4)),
                    max(-1, min(1, to_start[g].get(cur, 999) - to_start[g].get(o, 999))),
                    max(-1, min(1, near_next - near_now)),
                    (1.0 if closest else 0.0) * chase_rate,
                    (1.0 if furthest else 0.0) * flee_rate,
                    0.0 if o in free else 1.0,
                ])
            choice = [o for _, o in opts].index(nxt)
            out.append((feats, choice, judgeable))
            if judgeable:   # update the ghost's counts after the decision, as the bot would
                counts[g][0] += 1
                counts[g][1] += dk[choice] == min(dk)
                counts[g][2] += dk[choice] == max(dk)
    return out


def probabilities(w, feats):
    scores = [sum(a * b for a, b in zip(w, f)) for f in feats]
    top = max(scores)
    e = [math.exp(s - top) for s in scores]
    total = sum(e)
    return [x / total for x in e]


def train(data, steps=300, rate=0.5, l2=1e-3):
    w = [0.0] * len(FEATURES)
    for step in range(steps):
        grad = [0.0] * len(w)
        for feats, choice, _ in data:
            p = probabilities(w, feats)
            for f, pi in zip(feats, p):
                for j, v in enumerate(f):
                    grad[j] -= pi * v
            for j, v in enumerate(feats[choice]):
                grad[j] += v
        w = [wi + rate * (g / len(data) - l2 * wi) for wi, g in zip(w, grad)]
    return w


def score(w, data):
    """Accuracy (most likely move = real move, ties shared) and average log-likelihood."""
    acc, ll = 0.0, 0.0
    for feats, choice, _ in data:
        p = probabilities(w, feats)
        best = max(p)
        winners = [i for i, x in enumerate(p) if x >= best - 1e-12]
        acc += (1 / len(winners)) if choice in winners else 0
        ll += math.log(max(p[choice], 1e-9))
    return acc / len(data), ll / len(data)


def rule_accuracy(data, feature):
    """Accuracy of 'take the move with this feature set' (ties shared, no such move: random)."""
    acc = 0.0
    for feats, choice, _ in data:
        winners = [i for i, f in enumerate(feats) if f[feature] > 0] or list(range(len(feats)))
        acc += (1 / len(winners)) if choice in winners else 0
    return acc / len(data)


def main():
    games = sorted(glob.glob(os.path.join(HERE, "logs", "*.log")))
    train_data, test_data = [], []
    per_test = collections.defaultdict(list)
    for path in games:
        t = int(re.search(r"test(\d+)", path).group(1))
        d = decisions_of(path)
        (test_data if t in HOLDOUT else train_data).extend(d)
        per_test[t].extend(d)
    print(f"{len(train_data)} ghost choices to learn from, {len(test_data)} kept aside (tests {sorted(HOLDOUT)})")
    w = train(train_data)
    print("\nWeights (positive: ghosts prefer moves with this feature):")
    for name, wi in sorted(zip(FEATURES, w), key=lambda x: -abs(x[1])):
        print(f"  {wi:+.2f}  {name}")
    print("\nHow often the most likely move is the real one:")
    print(f"{'':32}{'training tests':>16}{'kept aside':>12}")
    for label, fn in (("random", None), ("always chase (closest to me)", 1), ("model", "model")):
        if fn is None:
            a1 = sum(1 / len(f) for f, _, _ in train_data) / len(train_data)
            a2 = sum(1 / len(f) for f, _, _ in test_data) / len(test_data)
        elif fn == "model":
            a1, a2 = score(w, train_data)[0], score(w, test_data)[0]
        else:
            a1, a2 = rule_accuracy(train_data, fn), rule_accuracy(test_data, fn)
        print(f"  {label:<30}{a1:>15.0%}{a2:>12.0%}")
    # unknown cells next to a ghost are often walls, which makes "never into an unknown cell" an easy win:
    # also compare on the choices where every move is known to be free
    known = lambda data: [x for x in data if all(f[14] == 0 for f in x[0])]
    k1, k2 = known(train_data), known(test_data)
    print(f"\nOnly choices where every move is known to be free ({len(k1)} and {len(k2)}):")
    for label, fn in (("random", None), ("always chase (closest to me)", 1), ("model", "model")):
        if fn is None:
            a1 = sum(1 / len(f) for f, _, _ in k1) / len(k1)
            a2 = sum(1 / len(f) for f, _, _ in k2) / len(k2)
        elif fn == "model":
            a1, a2 = score(w, k1)[0], score(w, k2)[0]
        else:
            a1, a2 = rule_accuracy(k1, fn), rule_accuracy(k2, fn)
        print(f"  {label:<30}{a1:>15.0%}{a2:>12.0%}")
    print("\nPer test (model, then always chase):")
    for t in sorted(per_test):
        d = per_test[t]
        print(f"  test {t:>2}{' (kept aside)' if t in HOLDOUT else '':<13} {score(w, d)[0]:>5.0%}  "
              f"{rule_accuracy(d, 1):>5.0%}  ({len(d)} choices)")
    print("\nJava (paste into the bot):")
    print("    static final double[] GHOST_WEIGHTS = {" + ", ".join(f"{x:.4f}" for x in w) + "};")
    print("    // " + ", ".join(JAVA_NAMES))


if __name__ == "__main__":
    main()
