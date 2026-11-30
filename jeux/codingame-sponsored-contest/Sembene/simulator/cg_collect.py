"""Collect real games from CodinGame's test cases: plays logging copies of the bots (each prints one
'LOG turn walls myX myY gX gY ...' line per turn) and saves those lines, one file per game, in
../learning/logs-cg/, for extract_maps.py (the mazes) and fit_ghosts.py (the ghosts' behaviour).

usage: python cg_collect.py runs/log-v4.java:1 runs/log-v10.java:2 ...     (file:rounds)
"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.stdout.reconfigure(encoding="utf-8")
import cg_tests  # noqa: E402

OUT = os.path.join(HERE, "..", "learning", "logs-cg")


def main():
    os.makedirs(OUT, exist_ok=True)
    for spec in sys.argv[1:]:
        path, rounds = spec.rsplit(":", 1)
        code = open(path, encoding="utf-8").read()
        name = os.path.basename(path).replace("log-", "").replace(".java", "")
        for r in range(1, int(rounds) + 1):
            for t in range(1, 11):
                target = os.path.join(OUT, f"{name}r{r}-test{t}.log")
                if os.path.exists(target):
                    continue
                d = cg_tests.call("POST", f"/puzzles/{cg_tests.PUZZLE}/test-games?wait=30&format=json",
                                  {"language": "Java", "code": code, "testcase": t})
                if d.get("status") not in ("done", "failed") or isinstance(d.get("log"), str):
                    d = cg_tests.wait_done(d["test_game_id"])
                if d.get("status") == "failed":
                    print(f"{name} round {r} test {t}: failed {d.get('hint')}", flush=True)
                    continue
                frames = d["log"]["frames"]
                lines = [l for f in frames for l in (f.get("stderr") or "").splitlines() if l.startswith("LOG ")]
                open(target, "w").write("\n".join(lines) + "\n")
                score = d["log"].get("metadata", {}).get("score")
                print(f"{name} round {r} test {t}: {len(lines)} turns logged, score {score}", flush=True)


if __name__ == "__main__":
    main()
