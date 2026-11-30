"""Tune the bot's settings automatically with the simulator, on one or several computers.

Search: random settings first, then small changes around the best found so far. Every candidate plays the same
games (same tests and random seeds), so differences between candidates come from the settings, not from luck.
Tests 6, 7 and 10 are kept aside: the best candidates are checked on them at the end, to see whether the gain
holds on mazes the search never saw.

One computer:
  python tune.py --hours 3
Several computers (each needs the repository, Python 3 and a JDK; give each a different --worker):
  python tune.py --hours 3 --worker 1     (on laptop 1)
  python tune.py --hours 3 --worker 2     (on laptop 2) ...
  then copy every tuning-*.jsonl into one folder and run:
  python tune.py --report tuning-*.jsonl --validate 3
"""
import argparse, glob, json, os, random, shutil, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.stdout.reconfigure(encoding="utf-8")
import simulate  # noqa: E402
TRAIN_TESTS = [1, 2, 3, 4, 5, 8, 9]
HOLDOUT_TESTS = [6, 7, 10]
SPACE = {   # name: (type, low, high)
    "SURVIVAL_WEIGHT": ("double", 10, 150),
    "ROOM_WEIGHT": ("double", 0, 20),
    "ZONE_WEIGHT": ("double", 0, 15),
    "MARGIN_WEIGHT": ("double", 0, 20),
    "CHASE": ("double", 0.7, 1.0),
    "UNKNOWN_DOT": ("double", 0, 1),
    "ENOUGH_ROOM": ("int", 20, 120),
    "ZONE_SIZE": ("int", 4, 10),
    "HORIZON": ("int", 6, 12),
}


def as_value(name, x):
    kind, low, high = SPACE[name]
    x = min(high, max(low, x))
    return str(int(round(x))) if kind == "int" else f"{x:.3f}"


def random_settings(rng):
    return {n: as_value(n, rng.uniform(lo, hi)) for n, (_, lo, hi) in SPACE.items()}


def nearby(settings, rng, scale):
    """A copy with 1 to 3 settings moved by up to `scale` of their range."""
    out = dict(settings)
    for name in rng.sample(list(SPACE), rng.randint(1, 3)):
        _, lo, hi = SPACE[name]
        out[name] = as_value(name, float(out[name]) + rng.gauss(0, scale * (hi - lo)))
    return out


def evaluate(bot, settings, tests, games, seed, on_result=None):
    overrides = [f"{k}={v}" for k, v in sorted(settings.items())]
    results = simulate.run_batch(bot, overrides, tests, games, seed, on_result=on_result)
    return simulate.summarize(results, tests)


def search(args):
    rng = random.Random(1000 + args.worker)
    os.makedirs(args.out, exist_ok=True)
    out = os.path.join(args.out, f"tuning-worker{args.worker}.jsonl")
    # every game, as soon as it ends: its moves are enough to replay it (simulate.play with moves=...)
    games_out = os.path.join(args.out, f"games-worker{args.worker}.jsonl")
    run = time.strftime("%Y-%m-%d %H:%M:%S")
    # work on a frozen copy, so editing the bot during a run doesn't mix two versions of it
    frozen = os.path.join(args.out, f"bot-worker{args.worker}.java")
    shutil.copyfile(args.bot, frozen)
    args.bot = frozen
    print(f"worker {args.worker}: writing {out}; tests {TRAIN_TESTS}, {args.games} games each, {args.hours} h")
    deadline = time.time() + args.hours * 3600
    best, best_score, n = None, None, 0
    base = {c["name"]: c["value"] for c in simulate.bot_constants(args.bot) if c["name"] in SPACE}
    while time.time() < deadline:
        if n == 0:
            settings, how = base, "current file"
        elif best is None or rng.random() < args.explore:
            settings, how = random_settings(rng), "random"
        else:
            settings, how = nearby(best, rng, 0.15 if rng.random() < 0.5 else 0.05), "near best"
        start = time.time()
        n += 1

        def save_game(test, r, n=n):
            with open(games_out, "a") as f:
                f.write(json.dumps({"run": run, "worker": args.worker, "n": n, "test": test, "seed": r["seed"],
                                    "score": r["score"], "turns": r["turns"], "caught": r["caught"],
                                    "slow_turns": r["slow_turns"], "moves": r["moves"]}) + "\n")

        s = evaluate(args.bot, settings, TRAIN_TESTS, args.games, args.seed, on_result=save_game)
        record = {"run": run, "worker": args.worker, "n": n, "how": how, "settings": settings, "total": s["total"],
                  "range": s["range"], "slow_turns": s["slow_turns"], "seconds": round(time.time() - start)}
        with open(out, "a") as f:
            f.write(json.dumps(record) + "\n")
        if s["slow_turns"] <= args.max_slow and (best_score is None or s["total"] > best_score):
            best, best_score = settings, s["total"]
            mark = "  <- best so far"
        else:
            mark = ""
        print(f"#{n:<4} {how:<12} total {s['total']:>5} (± {s['range']}) slow {s['slow_turns']:>3} "
              f"{record['seconds']:>4}s{mark}", flush=True)


def report(args):
    rows = [json.loads(line) for path in args.report for p in glob.glob(path) for line in open(p)]
    if not rows:
        sys.exit("no results found")
    ok, seen = [], set()
    for r in sorted(rows, key=lambda r: -r["total"]):   # best first, each set of settings once
        key = tuple(sorted(r["settings"].items()))
        if r["slow_turns"] <= args.max_slow and key not in seen:
            seen.add(key)
            ok.append(r)
    base = next((r for r in rows if r["how"] == "current file"), None)
    print(f"{len(rows)} candidates, {len(ok)} without too many slow turns")
    if base:
        print(f"current file: {base['total']} on the training tests")
    for r in ok[:10]:
        changed = {k: v for k, v in r["settings"].items() if not base or v != base["settings"].get(k)}
        print(f"  {r['total']:>5} (± {r['range']})  {changed}")
    if args.validate:
        print(f"\nChecking the top {args.validate} and the current file on all tests, {args.validate_games} games each:")
        tests = TRAIN_TESTS + HOLDOUT_TESTS
        candidates = ([("current file", base["settings"])] if base else []) + \
                     [(f"candidate {i + 1}", r["settings"]) for i, r in enumerate(ok[:args.validate])]
        for label, settings in candidates:
            s = evaluate(args.bot, settings, tests, args.validate_games, args.seed + 1)
            held = sum(r["mean"] for r in s["rows"] if r["test"] in HOLDOUT_TESTS)
            train = sum(r["mean"] for r in s["rows"] if r["test"] in TRAIN_TESTS)
            print(f"  {label:<13} total {s['total']:>5} (± {s['range']})  training tests {train:>5}  "
                  f"kept-aside tests {held:>5}  slow {s['slow_turns']}  {settings}", flush=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bot", default=simulate.latest_bot(), help="default: the newest version in ../bots/")
    ap.add_argument("--hours", type=float, default=2)
    ap.add_argument("--games", type=int, default=6, help="games per training test for each candidate")
    ap.add_argument("--worker", type=int, default=1, help="a different number on each computer")
    ap.add_argument("--seed", type=int, default=7, help="the same on every computer, so all play the same games")
    ap.add_argument("--explore", type=float, default=0.35, help="share of fully random candidates")
    ap.add_argument("--max-slow", type=int, default=5, help="candidates with more turns over 100 ms are rejected")
    ap.add_argument("--out", default=os.path.join(HERE, "runs"), help="folder for the results (ignored by git)")
    ap.add_argument("--report", nargs="+", help="result files to summarize instead of searching")
    ap.add_argument("--validate", type=int, default=0, help="also replay the best N on every test")
    ap.add_argument("--validate-games", type=int, default=20)
    args = ap.parse_args()
    if args.report:
        report(args)
    else:
        search(args)


if __name__ == "__main__":
    main()
