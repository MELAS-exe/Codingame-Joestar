"""Where do the points go? Plays games in the simulator: how often each test is cleared (every cell eaten, which
ends the game with 152 points + 1 per turn left), how fast, and how the other games end.

Every test has a ceiling: 2 points per cell reachable from the start. The missing points are either
  - caught:   the game ended with cells left; for these we look at how it happened
              (pincer: ghosts arrived through two different neighbours of my cell; dead end: one way out;
              behind: a single ghost caught me from one side)
  - survived: turn 999 reached with cells left; for these we look at how long the bot went without a new cell

usage: python losses.py [--games 10] [--tests 1,2,...] [--set NAME=VALUE ...] [--bot file.java]
"""
import argparse, collections, concurrent.futures, json, os, shutil, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.stdout.reconfigure(encoding="utf-8")
import simulate  # noqa: E402

NEAR = 6   # a ghost this close (in steps) when I'm caught took part in the catch


def analyse(maze, r):
    W, H = maze["width"], maze["height"]
    walls = {(x, y) for y, row in enumerate(maze["rows"]) for x, c in enumerate(row) if c == "#"}
    start = tuple(maze["me"])
    ceiling = 2 * (len(simulate.bfs(start, walls, W, H)) - 1)
    frames = r["frames"]
    seen, last_new, longest_dry, dry = {start}, 0, 0, 0
    for t, f in enumerate(frames):
        if tuple(f["me"]) not in seen:
            seen.add(tuple(f["me"]))
            last_new, dry = t, 0
        else:
            dry += 1
            longest_dry = max(longest_dry, dry)
    out = {"score": r["score"], "ceiling": ceiling, "eaten": len(seen) - 1, "turns": r["turns"],
           "caught": r["caught"], "cleared": r.get("cleared", False), "last_new": last_new,
           "longest_dry": longest_dry, "how": None}
    if r["caught"]:
        # where I was just before the catch, and from which side each nearby ghost came
        me = tuple(frames[-2]["me"])
        exits = [((me[0] + dx) % W, (me[1] + dy) % H) for dx, dy in simulate.D]
        exits = [e for e in exits if e not in walls]
        sides = set()
        for g in frames[-2]["ghosts"]:
            dist = simulate.bfs(tuple(g), walls, W, H)
            if dist.get(me, 99) <= NEAR:
                sides.add(min(exits, key=lambda e: dist.get(e, 99)))   # the side it reaches me from
        if len(exits) <= 1:
            out["how"] = "dead end"
        elif len(sides) >= 2:
            out["how"] = "pincer"
        else:
            out["how"] = "one ghost"
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bot", default=simulate.latest_bot(), help="default: the newest version in ../bots/")
    ap.add_argument("--games", type=int, default=10)
    ap.add_argument("--tests", default="1,2,3,4,5,6,7,8,9,10")
    ap.add_argument("--seed", type=int, default=3)
    ap.add_argument("--set", action="append", default=[])
    ap.add_argument("--jobs", type=int, default=None)
    ap.add_argument("--variants", action="store_true",
                    help="validator-like games: more ghosts, another timer, other rules (simulate.make_variant)")
    ap.add_argument("--label", default="comparison",
                    help="name of this run in the web interface's Training tab, where its games can be watched")
    args = ap.parse_args()
    tests = [int(t) for t in args.tests.split(",")]
    mazes = simulate.load_mazes()
    tmp = tempfile.mkdtemp(prefix="loss-")
    rows = collections.defaultdict(list)
    results = collections.defaultdict(list)
    # every game is saved as it ends (moves and the bot's plans), so it can be watched in the Training tab
    os.makedirs(os.path.join(HERE, "runs"), exist_ok=True)
    run = time.strftime("%Y-%m-%d %H:%M:%S")
    games_out = os.path.join(HERE, "runs", "games-compare.jsonl")
    started = time.time()
    # the number of games planned, so the web interface can show this run's progress
    with open(os.path.join(HERE, "runs", "compare-plans.jsonl"), "a") as out:
        out.write(json.dumps({"run": run, "worker": args.label, "total": len(tests) * args.games,
                              "started": started}) + "\n")
    try:
        simulate.compile_bot(args.bot, args.set, tmp)
        work = [(t, args.seed * 100000 + t * 1000 + k) for t in tests for k in range(args.games)]
        jobs = args.jobs or max(1, (os.cpu_count() or 2) // 3)
        with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
            def maze_for(t, s):   # --variants: a validator-like version of the test (simulate.make_variant)
                return simulate.make_variant(mazes[str(t)], s) if args.variants else mazes[str(t)]
            futures = {pool.submit(simulate.play, tmp, maze_for(t, s), s, None, 999, True): t for t, s in work}
            for f in concurrent.futures.as_completed(futures):
                t = futures[f]
                r = f.result()
                m = mazes[str(t)]
                with open(games_out, "a") as out:
                    out.write(json.dumps({"run": run, "worker": args.label, "n": 1, "test": t, "seed": r["seed"],
                                          "score": r["score"], "turns": r["turns"], "caught": r["caught"], "cleared": r.get("cleared", False),
                                          "invalid": r.get("invalid", False), "variant": bool(args.variants),
                                          "slow_turns": r["slow_turns"], "moves": r["moves"],
                                          "plans": simulate.pack_plans(r["frames"], m["width"], m["height"])}) + "\n")
                results[t].append(r)
                rows[t].append(analyse(m, r))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    s = simulate.summarize(results, tests)
    with open(os.path.join(HERE, "runs", "tuning-compare.jsonl"), "a") as out:
        out.write(json.dumps({"run": run, "worker": args.label, "n": 1, "how": args.label,
                              "settings": dict(o.split("=", 1) for o in args.set), "total": s["total"],
                              "range": s["range"], "slow_turns": s["slow_turns"],
                              "seconds": round(time.time() - started)}) + "\n")

    n = args.games
    print(f"{n} games per test. Score = CodinGame's (cells, clearing bonus, +2 caught, +102 alive at 999).\n")
    print(f"{'test':>4} {'cells':>5} {'score':>6} | {'cleared':>7} {'at turn':>7} | {'caught':>6} {'at turn':>7} "
          f"{'cells left':>10} | {'alive':>5}")
    total = collections.Counter()
    for t in tests:
        g = rows[t]
        cl = [x for x in g if x["cleared"]]
        c = [x for x in g if x["caught"]]
        a = [x for x in g if not x["caught"] and not x["cleared"]]
        mean = lambda xs, k: sum(x[k] for x in xs) / len(xs) if xs else 0
        hows = collections.Counter(x["how"] for x in c)
        left = mean(c, "ceiling") / 2 - mean(c, "eaten") if c else 0
        total.update({"score": mean(g, "score"), "cleared": len(cl), "caught": len(c), "alive": len(a),
                      **{k: v for k, v in hows.items()}})
        print(f"{t:>4} {mean(g, 'ceiling') / 2:>5.0f} {mean(g, 'score'):>6.0f} | {len(cl):>3}/{n:<3} "
              f"{mean(cl, 'turns'):>7.0f} | {len(c):>2}/{n:<3} {mean(c, 'turns'):>7.0f} {left:>10.0f} | {len(a):>2}/{n:<2}")
    print(f"\ntotal:{total['score']:.0f} ± {s['range']} (95%)   cleared {total['cleared']}, caught {total['caught']} "
          f"({total['pincer']} pincers, {total['one ghost']} by one ghost, {total['dead end']} in dead ends), "
          f"alive at 999 {total['alive']}  (of {n * len(tests)} games)")
    crashed = sum(r.get("invalid", False) for rs in results.values() for r in rs)
    slow = sum(r.get("slow_turns", 0) for rs in results.values() for r in rs)
    print(f"crashed or invalid: {crashed} games; turns over 100 ms (on this machine): {slow}")

if __name__ == "__main__":
    main()
