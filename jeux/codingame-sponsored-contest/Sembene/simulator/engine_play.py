"""The engine plays whole games: each turn it scores the 5 moves (engine/Engine.java) and plays the best one,
survival first, then cells eaten. It knows the true maze and ghost rules, so its results show what play with
perfect knowledge achieves, and its games are the raw material for drafting rules for the bot: every position,
with the engine's verdict on every move.

Each game is saved as it ends in runs/games-compare.jsonl (watchable in the web interface's Training tab, under
--label) and, with the engine's verdict on every turn, in runs/engine-games.jsonl.

usage: python engine_play.py --games 10 --rollouts 128 --horizon 80 --jobs 12   (an overnight run: about 10 tests x
       10 games, a few hours)
"""
import argparse, concurrent.futures, json, os, subprocess, sys, threading, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.stdout.reconfigure(encoding="utf-8")
import simulate, analyze  # noqa: E402

LETTERS = ["C", "A", "D", "E", "B"]   # up, right, down, left, stay
write_lock = threading.Lock()


def play_one(test, seed, rollouts, horizon):
    maze = simulate.load_mazes()[str(test)]
    engine = subprocess.Popen(["java", "-XX:+UseSerialGC", "-cp", analyze.engine_classes(), "Engine"],
                              stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)
    engine.stdin.write(f"MAZE {maze['width']} {maze['height']} {rollouts} {horizon} {seed}\n" + "\n".join(maze["rows"]) + "\n")
    verdicts = []

    def chooser(frames):
        line = analyze.states(maze, frames + [frames[-1]])[-1]   # the state of the turn to play
        engine.stdin.write(line + "\n")
        engine.stdin.flush()
        v = engine.stdout.readline().split()[1:]
        evals = [[float(v[2 * d]), float(v[2 * d + 1])] for d in range(5)]
        legal = [d for d in range(5) if evals[d][0] >= 0]
        top = max(evals[d][0] for d in legal)
        best = max((d for d in legal if evals[d][0] >= top - 0.02), key=lambda d: (evals[d][1], evals[d][0]))
        verdicts.append([[round(e[0], 3), e[1]] for e in evals])
        return LETTERS[best]

    try:
        r = simulate.play(None, maze, seed, None, 999, record=True, chooser=chooser)
    finally:
        engine.kill()
    return r, verdicts


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--tests", default="1,2,3,4,5,6,7,8,9,10")
    ap.add_argument("--games", type=int, default=10, help="games per test")
    ap.add_argument("--seed", type=int, default=3, help="3: the same games as losses.py, to compare with the bots")
    ap.add_argument("--rollouts", type=int, default=128)
    ap.add_argument("--horizon", type=int, default=80)
    ap.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 2))
    ap.add_argument("--label", default="Engine (perfect knowledge)")
    args = ap.parse_args()
    tests = [int(t) for t in args.tests.split(",")]
    run = time.strftime("%Y-%m-%d %H:%M:%S")
    runs = os.path.join(HERE, "runs")
    os.makedirs(runs, exist_ok=True)
    work = [(t, args.seed * 100000 + t * 1000 + k) for t in tests for k in range(args.games)]
    with open(os.path.join(runs, "compare-plans.jsonl"), "a") as f:
        f.write(json.dumps({"run": run, "worker": args.label, "total": len(work), "started": time.time()}) + "\n")
    print(f"{len(work)} games, {args.jobs} at a time; rollouts {args.rollouts}, horizon {args.horizon}", flush=True)
    results, started = {}, time.time()
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        futures = {pool.submit(play_one, t, s, args.rollouts, args.horizon): (t, s) for t, s in work}
        for f in concurrent.futures.as_completed(futures):
            t, s = futures[f]
            r, verdicts = f.result()
            results[(t, s)] = r
            with write_lock:
                with open(os.path.join(runs, "games-compare.jsonl"), "a") as out:
                    out.write(json.dumps({"run": run, "worker": args.label, "n": 1, "test": t, "seed": s,
                                          "score": r["score"], "turns": r["turns"], "caught": r["caught"],
                                          "slow_turns": 0, "moves": r["moves"]}) + "\n")
                with open(os.path.join(runs, "engine-games.jsonl"), "a") as out:
                    out.write(json.dumps({"run": run, "test": t, "seed": s, "rollouts": args.rollouts,
                                          "horizon": args.horizon, "score": r["score"], "turns": r["turns"],
                                          "caught": r["caught"], "moves": r["moves"], "verdicts": verdicts}) + "\n")
            done = len(results)
            print(f"{done:>3}/{len(work)}  test {t:>2} game {s % 1000 + 1:>2}: score {r['score']:>3}, "
                  f"{'caught at ' + str(r['turns']) if r['caught'] else 'survived'}  ({(time.time() - started) / 60:.0f} min)",
                  flush=True)
    by_test = {}
    for (t, s), r in results.items():
        by_test.setdefault(t, []).append(r)
    caught = sum(r["caught"] for r in results.values())
    print(f"\nEngine: caught {caught} of {len(results)}, points {sum(r['score'] for r in results.values())}")
    for t in sorted(by_test):
        rs = by_test[t]
        print(f"  test {t:>2}: caught {sum(r['caught'] for r in rs)}/{len(rs)}, average score {sum(r['score'] for r in rs) // len(rs)}")
    s = simulate.summarize({t: rs for t, rs in by_test.items()}, sorted(by_test))
    with open(os.path.join(runs, "tuning-compare.jsonl"), "a") as out:
        out.write(json.dumps({"run": run, "worker": args.label, "n": 1, "how": args.label,
                              "settings": {"rollouts": str(args.rollouts), "horizon": str(args.horizon)},
                              "total": s["total"], "range": s["range"], "slow_turns": 0,
                              "seconds": round(time.time() - started)}) + "\n")


if __name__ == "__main__":
    main()
