"""How a player eats (full knowledge of the maze, for the analysis): per move, is it towards the nearest uneaten
cell (greedy), does it pass next to an uneaten cell without taking it (a skip: a trip back later), how many moves
go over eaten cells; and cells left alone (uneaten with no uneaten neighbour) over time.
usage: python routes.py --worker solver --noise 0"""
import argparse, json, statistics as st
import simulate
ap = argparse.ArgumentParser()
ap.add_argument("--worker", default="solver")
ap.add_argument("--noise", type=float, default=0)
ap.add_argument("--since", default="2026-11-28")
args = ap.parse_args()
simulate.EXACT_NOISE = args.noise
M = simulate.load_mazes()
games = []
for l in open("runs/games-compare.jsonl"):
    try:
        g = json.loads(l)
    except ValueError:
        continue
    if g["worker"] == args.worker and g.get("run", "") >= args.since and g["test"] != 4:
        games.append(g)
greedy, skip, empty, lone = [], [], [], []
for g in games:
    m = M[str(g["test"])]
    W, H = m["width"], m["height"]
    walls = {(x, y) for y, row in enumerate(m["rows"]) for x, c in enumerate(row) if c == "#"}
    free = {(x, y) for y in range(H) for x in range(W) if (x, y) not in walls}
    start = tuple(m["me"])
    nb = lambda c: [((c[0] + dx) % W, (c[1] + dy) % H) for dx, dy in simulate.D if ((c[0] + dx) % W, (c[1] + dy) % H) in free]
    fr = simulate.play(None, m, g["seed"], None, 999, record=True, moves=g["moves"])["frames"]
    eaten = {start}
    gr = sk = em = moves = 0
    lone_counts = []
    for i in range(len(fr) - 1):
        a, b = tuple(fr[i]["me"]), tuple(fr[i + 1]["me"])
        if a == b:
            continue
        moves += 1
        left = free - eaten
        if left:
            da = simulate.bfs(a, walls, W, H)
            near = min(da.get(c, 999) for c in left)
            db = simulate.bfs(b, walls, W, H)
            gr += min(db.get(c, 999) for c in left) < near
        # skipping: an uneaten neighbour of a that I neither take now nor next
        if any(n in left and n != b for n in nb(a)):
            sk += 1
        em += b in eaten
        eaten.add(b)
        if i % 50 == 0:
            lone_counts.append(sum(1 for c in free - eaten if not any(n in free - eaten for n in nb(c))))
    greedy.append(gr / max(1, moves)); skip.append(sk / max(1, moves)); empty.append(em / max(1, moves))
    lone.append(st.mean(lone_counts) if lone_counts else 0)
print(f"{args.worker} ({len(games)} games): moves towards the nearest food {100 * st.mean(greedy):.0f}%, "
      f"moves passing an uneaten neighbour {100 * st.mean(skip):.0f}%, moves over eaten cells {100 * st.mean(empty):.0f}%, "
      f"lone uneaten cells (mean) {st.mean(lone):.1f}")
