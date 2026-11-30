"""Analyse a game with the engine (engine/Engine.java), like a chess engine: for each turn, every move's chance to
survive the next HORIZON turns (and the cells it eats), the best move, and how the bot's move compares.

The engine knows what the bot doesn't: the true maze and the true ghost rules, and it has no time limit. It
scores a move by playing it, then playing out the next turns many times with the simulator's ghosts and a simple
fleeing policy for me. Its scores are a lower bound: a smarter policy in the playouts could only survive more.

usage: python analyze.py --test 1 --seed 301000 --moves CCAD...     (or from a saved run, see analyze_saved)
"""
import argparse, os, queue, shutil, statistics, subprocess, sys, tempfile, threading

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import simulate  # noqa: E402

D = simulate.D
MOVE_INDEX = {"C": 0, "A": 1, "D": 2, "E": 3, "B": 4}
MOVE_NAMES = ["up", "right", "down", "left", "stay"]
RULES = {"chase": 0, "flee": 1, "target": 2}
_compiled = None
_lock = threading.Lock()


def engine_classes():
    """Compiles the engine once per run of Python."""
    global _compiled
    with _lock:
        if _compiled is None:
            tmp = tempfile.mkdtemp(prefix="engine-")
            subprocess.run(["javac", "-encoding", "UTF-8", "-d", tmp, os.path.join(HERE, "engine", "Engine.java")],
                           check=True)
            _compiled = tmp
    return _compiled


def states(maze, frames):
    """The engine's STATE line for the start of every turn of a replayed game."""
    W, H = maze["width"], maze["height"]
    cell = lambda p: p[1] * W + p[0]
    start = tuple(maze["me"])
    release, rules = [], []
    for g in range(len(maze["ghosts"])):
        seen = [v for v in maze["release"].get(str(g), []) if v]
        release.append(round(statistics.mean(seen)) if seen else 10 ** 9)
        b = maze.get("behaviour", {}).get(str(g), {"rule": "chase", "follow": 0.85})
        target = cell(b["target"]) if b["rule"] == "target" else 0
        rules.append((RULES[b["rule"]], b["follow"], target))
    # the real ghosts' model (simulate.py, SIM_GHOSTS=mix): targets per phase, release by cells eaten
    mixed = simulate.GHOST_MODEL == "mix" and all("mix" in maze.get("behaviour", {}).get(str(g), {})
                                                    for g in range(len(maze["ghosts"])))
    extra = []
    for g in range(len(maze["ghosts"])):
        if not mixed:
            break
        fields = [maze.get("release_cells", {}).get(str(g), -1)]
        for ph in ("early", "mid", "late"):
            m = maze["behaviour"][str(g)]["mix"][ph]
            t = m["target"]
            fields += [0, 0, m["rate"]] if t == "me" else [1, 0, m["rate"]] if t == "ahead" else [2, cell(t), m["rate"]]
        extra.append(fields)
    prev = [-1] * len(maze["ghosts"])
    eaten = []
    out = []
    for i, f in enumerate(frames[:-1]):
        if i > 0:
            for g, (a, b) in enumerate(zip(frames[i - 1]["ghosts"], f["ghosts"])):
                if tuple(a) != tuple(b):
                    prev[g] = cell(a)   # where it came from: it can't go straight back
            me = tuple(f["me"])
            if (me != tuple(frames[i - 1]["me"]) or i == 1) and me != start and cell(me) not in eaten:
                eaten.append(cell(me))
        step = (0, 0)
        if i > 0:
            a, b = frames[i - 1]["me"], f["me"]
            one = lambda d, n: -1 if d == n - 1 else 1 if d == -(n - 1) else d if abs(d) <= 1 else 0
            step = (one(b[0] - a[0], W), one(b[1] - a[1], H))
        parts = ["STATE2" if mixed else "STATE", i + 1, cell(start), cell(f["me"]), len(eaten), *eaten]
        parts += [step[0], step[1]] if mixed else []
        parts += [len(f["ghosts"])]
        for g, p in enumerate(f["ghosts"]):
            rule, follow, target = rules[g]
            parts += [cell(p), prev[g], release[g], rule, follow, target] + (extra[g] if mixed else [])
        out.append(" ".join(map(str, parts)))
    return out


def analyze(test, seed, moves, turns=None, rollouts=64, horizon=60, jobs=4, progress=None, stop=None, partial=None):
    """[{turn, evals: [[survival, points] x5 (up, right, down, left, stay; survival None for a wall)], best, bot,
    loss}] for the given turns (default: all). loss = best survival - the bot's move's survival.
    With `partial` (a dict), partial["results"] is kept up to date as turns are analysed."""
    maze = simulate.load_mazes()[str(test)]
    game = simulate.play(None, maze, seed, None, 999, record=True, moves=moves)
    frames = game["frames"]
    lines = states(maze, frames)
    wanted = list(range(len(lines))) if turns is None else [i for i in turns if 0 <= i < len(lines)]
    header = f"MAZE {maze['width']} {maze['height']} {rollouts} {horizon} {seed}\n" + "\n".join(maze["rows"]) + "\n"
    work = queue.Queue()
    for i in wanted:
        work.put(i)
    results, done = {}, [0]

    def worker():
        p = subprocess.Popen(["java", "-XX:+UseSerialGC", "-cp", engine_classes(), "Engine"], stdin=subprocess.PIPE,
                             stdout=subprocess.PIPE, text=True, bufsize=1)
        p.stdin.write(header)
        try:
            while not (stop and stop()):
                try:
                    i = work.get_nowait()
                except queue.Empty:
                    break
                p.stdin.write(lines[i] + "\n")
                p.stdin.flush()
                values = p.stdout.readline().split()[1:]
                evals = [[None if float(values[2 * d]) < 0 else float(values[2 * d]), float(values[2 * d + 1])]
                         for d in range(5)]
                results[i] = evals
                done[0] += 1
                if partial is not None:
                    partial["results"] = rate(results, frames)
                if progress:
                    progress(done[0], len(wanted))
        finally:
            p.kill()

    threads = [threading.Thread(target=worker) for _ in range(jobs)]
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    return rate(results, frames)


def rate(results, frames):
    """Each analysed turn: its evals, the best move, the bot's move, and how much survival the bot's move lost."""
    out = []
    for i in sorted(dict(results)):
        evals = results[i]
        legal = [d for d in range(5) if evals[d][0] is not None]
        # the best move: survival first, then points (a 2% survival difference is within the playouts' noise)
        top = max(evals[d][0] for d in legal)
        best = max((d for d in legal if evals[d][0] >= top - 0.02), key=lambda d: (evals[d][1], evals[d][0]))
        bot = MOVE_INDEX.get(frames[i]["move"], 4)
        if evals[bot][0] is None:
            bot = 4   # bumping into a wall is staying
        out.append({"turn": i + 1, "evals": evals, "best": best, "bot": bot,
                    "loss": round(evals[best][0] - evals[bot][0], 4)})
    return out


def verdict(loss):
    return "blunder" if loss >= 0.3 else "mistake" if loss >= 0.15 else "inaccuracy" if loss >= 0.05 else "ok"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--test", type=int, required=True)
    ap.add_argument("--seed", type=int, required=True)
    ap.add_argument("--moves", required=True)
    ap.add_argument("--from-turn", type=int, default=1)
    ap.add_argument("--to-turn", type=int, default=999)
    ap.add_argument("--rollouts", type=int, default=64)
    ap.add_argument("--horizon", type=int, default=60)
    args = ap.parse_args()
    res = analyze(args.test, args.seed, args.moves, range(args.from_turn - 1, args.to_turn), args.rollouts, args.horizon)
    for r in res:
        surv = " ".join(f"{MOVE_NAMES[d]} {'—' if e[0] is None else f'{e[0]:.0%}'}" for d, e in enumerate(r["evals"]))
        print(f"turn {r['turn']:>4}: bot {MOVE_NAMES[r['bot']]:<5} best {MOVE_NAMES[r['best']]:<5} "
              f"{verdict(r['loss']):<10} | {surv}")


if __name__ == "__main__":
    main()
