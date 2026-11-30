"""When the bot is caught, when did it lose its last real escape, and why?

For each caught game, going back from the catch: the last turn when some move was sure to survive SAFE turns in
the REAL maze, whatever the ghosts did (they never stop and never turn back, except in a dead end). On that turn:
  - did the bot take a sure move? If not, how sure did it think its move was (its PATH line), and did its
    planned path go through cells that are really walls?
  - loops: the shortest loop through the bot's cell in the real maze, and in the part of the maze it had seen.

usage: python escapes.py [--games 6] [--tests 1,3,5,6] [--set NAME=VALUE ...]
"""
import argparse, collections, concurrent.futures, os, shutil, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.stdout.reconfigure(encoding="utf-8")
import simulate  # noqa: E402

D = simulate.D
MOVE_DIR = {"C": 0, "A": 1, "D": 2, "E": 3, "B": 4}


def neighbours(c, free, W, H):
    return [n for n in (((c[0] + dx) % W, (c[1] + dy) % H) for dx, dy in D) if n in free]


def ghost_reach(free, W, H, ghosts, previous, turns):
    """reach[t]: cells some ghost may be on after t turns."""
    reach = [set(ghosts)]
    states = set()
    for g, p in zip(ghosts, previous):
        states.add((g, None if p is None or p == g else p))   # (cell, cell it came from) or not moving yet
    for _ in range(turns):
        nxt = set()
        for c, came in states:
            if came is None:
                nxt.add((c, None))   # may still be waiting
            options = [n for n in neighbours(c, free, W, H) if n != came]
            if not options and came is not None:
                options = [came]
            nxt.update((n, c) for n in options)
        states = nxt
        reach.append({c for c, _ in states})
    return reach


def sure_moves(free, W, H, me, ghosts, previous, turns):
    """The first moves (0-3, 4 = stay) sure to survive `turns` turns."""
    reach = ghost_reach(free, W, H, ghosts, previous, turns)
    step = lambda c, d: c if d == 4 else ((c[0] + D[d][0]) % W, (c[1] + D[d][1]) % H)
    safe = {c for c in free if c not in reach[turns]}
    for t in range(turns - 1, 0, -1):
        safe = {c for c in free if c not in reach[t] and any(
            step(c, d) in free and step(c, d) in safe and not (step(c, d) in reach[t] and c in reach[t + 1])
            for d in range(5))}
    out = []
    for d in range(5):
        n = step(me, d)
        if n in free and n in safe and not (n in reach[0] and me in reach[1]):
            out.append(d)
    return out


def shortest_loop(c, free, W, H):
    """Length of the shortest loop through c (None if c is on no loop)."""
    best = None
    for start in neighbours(c, free, W, H):
        # shortest way back to c from this neighbour without using the edge c-start
        dist = {start: 1}
        queue = collections.deque([start])
        while queue:
            x = queue.popleft()
            for n in neighbours(x, free, W, H):
                if n == c and x != start:
                    best = dist[x] + 1 if best is None else min(best, dist[x] + 1)
                    queue.clear()
                    break
                if n != c and n not in dist:
                    dist[n] = dist[x] + 1
                    queue.append(n)
    return best


def analyse(maze, r, turns):
    W, H = maze["width"], maze["height"]
    free = {(x, y) for y, row in enumerate(maze["rows"]) for x, ch in enumerate(row) if ch != "#"}
    frames = r["frames"]
    seen = set()
    seen_at = []
    for f in frames:   # what the bot has seen: its cells, the cells around them, where ghosts walked
        me = tuple(f["me"])
        seen.add(me)
        seen.update(tuple(g) for g in f["ghosts"])
        seen.update(n for n in neighbours(me, free, W, H))
        seen_at.append(set(seen))
    last = len(frames) - 2   # the turn the catching move was decided
    for i in range(last, -1, -1):
        prev = frames[i - 1]["ghosts"] if i > 0 else [None] * len(frames[i]["ghosts"])
        ghosts = [tuple(g) for g in frames[i]["ghosts"]]
        prev = [tuple(p) if p else None for p in prev]
        sure = sure_moves(free, W, H, tuple(frames[i]["me"]), ghosts, prev, turns)
        if sure:
            f = frames[i]
            took = MOVE_DIR.get(f["move"])
            path = [tuple(p) for p in f.get("path") or []]
            return {"turn": i + 1, "before_catch": last - i + 1, "took_sure": took in sure,
                    "safety": f.get("safety"), "path_through_walls": sum(p not in free for p in path),
                    "loop_real": shortest_loop(tuple(f["me"]), free, W, H),
                    "loop_seen": shortest_loop(tuple(f["me"]), seen_at[i] & free, W, H)}
    return {"turn": 0, "before_catch": last + 1, "took_sure": None, "safety": None, "path_through_walls": 0,
            "loop_real": None, "loop_seen": None}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bot", default=simulate.latest_bot(), help="default: the newest version in ../bots/")
    ap.add_argument("--games", type=int, default=6)
    ap.add_argument("--tests", default="1,3,5,6")
    ap.add_argument("--seed", type=int, default=3)
    ap.add_argument("--safe", type=int, default=12, help="turns an escape must be sure for")
    ap.add_argument("--set", action="append", default=[])
    args = ap.parse_args()
    tests = [int(t) for t in args.tests.split(",")]
    mazes = simulate.load_mazes()
    tmp = tempfile.mkdtemp(prefix="esc-")
    games = []
    try:
        simulate.compile_bot(args.bot, args.set, tmp)
        work = [(t, args.seed * 100000 + t * 1000 + k) for t in tests for k in range(args.games)]
        jobs = max(1, (os.cpu_count() or 2) // 3)
        with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
            futures = {pool.submit(simulate.play, tmp, mazes[str(t)], s, None, 999, True): (t, s) for t, s in work}
            for f in concurrent.futures.as_completed(futures):
                games.append((*futures[f], f.result()))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print(f"Caught games: the last turn with a real escape (sure for {args.safe} turns in the real maze)\n")
    print(f"{'test':>4} {'game':>4} {'caught':>6} {'last escape':>11} {'turns before':>12} {'took it':>7} "
          f"{'bot thought':>11} {'plan thru walls':>15} {'loop real':>9} {'loop seen':>9}")
    rows = []
    for t, s, r in sorted(games):
        if not r["caught"]:
            continue
        a = analyse(mazes[str(t)], r, args.safe)
        rows.append(a)
        print(f"{t:>4} {s % 1000 + 1:>4} {r['turns']:>6} {a['turn']:>11} {a['before_catch']:>12} "
              f"{str(a['took_sure']):>7} {str(a['safety']):>11} {a['path_through_walls']:>15} "
              f"{str(a['loop_real']):>9} {str(a['loop_seen']):>9}")
    if rows:
        n = len(rows)
        print(f"\n{n} catches. The bot passed up a real escape in {sum(a['took_sure'] is False for a in rows)}; "
              f"its plan went through real walls in {sum(a['path_through_walls'] > 0 for a in rows)}; "
              f"no loop it had seen in {sum(a['loop_seen'] is None for a in rows)}.")
        print("What it thought on that turn:", dict(collections.Counter(a["safety"] for a in rows)))


if __name__ == "__main__":
    main()
