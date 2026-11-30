"""Perfect games: the offline solver (engine/Solver.java) clears each test maze with the exact ghosts and full
knowledge; the moves are checked by replaying them in simulate.py (ghost noise off) and saved for the viewer's
Training tab (worker "solver"). usage: python solve.py --tests 1,2,3 --width 1000 --per-cell 3"""
import argparse, json, os, subprocess, sys, time
os.environ["SIM_NOISE"] = "0"
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import simulate

CORNER = {"TL": 0, "TR": 1, "BL": 2, "BR": 3}
RULE = {"me": 0, "ahead1": 1, "ahead2": 2, "ahead3": 3, "clyde": 4}


def solver_input(m, width, per_cell, max_turns):
    lines = [f"{m['width']} {m['height']}", *m["rows"], f"{m['me'][0]} {m['me'][1]}", str(len(m["ghosts"]))]
    ex = m["exact"]
    for g, (x, y) in enumerate(m["ghosts"]):
        e = ex["ghosts"][str(g)]
        rel = m.get("release_cells", {}).get(str(g), -1)
        lines.append(f"{x} {y} {CORNER[e['corner']]} {RULE[e['rule']]} {rel}")
    lines.append(" ".join(map(str, [len(ex["switch"])] + ex["switch"])))
    lines.append(f"{width} {per_cell} {max_turns}")
    return "\n".join(lines) + "\n"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tests", default="1,2,3,5,6,7,8,9,10")
    ap.add_argument("--width", type=int, default=1000)
    ap.add_argument("--per-cell", type=int, default=3)
    ap.add_argument("--turns", type=int, default=999)
    args = ap.parse_args()
    cls = os.path.join(HERE, "runs", "solver-classes")
    os.makedirs(cls, exist_ok=True)
    subprocess.run(["javac", "-d", cls, os.path.join(HERE, "engine", "Solver.java")], check=True)
    mazes = simulate.load_mazes()
    run = time.strftime("%Y-%m-%d %H:%M:%S")
    for t in map(int, args.tests.split(",")):
        m = mazes[str(t)]
        if any(str(g) not in m["exact"]["ghosts"] for g in range(len(m["ghosts"]))):
            print(f"test {t}: a ghost without an exact model, skipped")
            continue
        t0 = time.time()
        out = subprocess.run(["java", "-Xss64m", "-cp", cls, "Solver"], input=solver_input(m, args.width, args.per_cell, args.turns),
                             capture_output=True, text=True).stdout
        moves = next(l.split()[1] if len(l.split()) > 1 else "" for l in out.splitlines() if l.startswith("MOVES"))
        end = next(l for l in out.splitlines() if l.startswith("END"))
        score = int(next(l.split()[1] for l in out.splitlines() if l.startswith("SCORE")))
        r = simulate.play(None, m, 1, None, 999, record=True, moves=moves)
        ok = "checked" if r["score"] == score else f"MISMATCH: the simulator says {r['score']}"
        print(f"test {t}: {end}, score {score} ({ok}), {time.time() - t0:.0f} s", flush=True)
        with open(os.path.join(HERE, "runs", "games-compare.jsonl"), "a") as f:
            f.write(json.dumps({"run": run, "worker": "solver", "n": 1, "test": t, "seed": 1, "score": r["score"],
                                "turns": r["turns"], "caught": r["caught"], "cleared": r.get("cleared", False),
                                "slow_turns": 0, "moves": moves, "plans": "", "noise": 0}) + "\n")
        with open(os.path.join(HERE, "runs", "solved.jsonl"), "a") as f:
            f.write(json.dumps({"run": run, "test": t, "width": args.width, "per_cell": args.per_cell, "end": end,
                                "score": score, "checked": r["score"] == score, "moves": moves}) + "\n")


if __name__ == "__main__":
    main()
