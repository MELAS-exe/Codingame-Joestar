"""Play a bot on CodinGame's 10 test cases and keep each game's whole log (every frame's stderr and stdout, the
score) as JSON in ../learning/logs-full/<name>-test<N>.json, for analysis.

usage: python cg_full.py runs/log-v22.java
"""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cg_tests

OUT = os.path.join(HERE, "..", "learning", "logs-full")


def main():
    os.makedirs(OUT, exist_ok=True)
    path = sys.argv[1]
    code = open(path, encoding="utf-8").read()
    name = os.path.basename(path).replace("log-", "").replace(".java", "")
    for t in range(1, 11):
        d = cg_tests.call("POST", f"/puzzles/{cg_tests.PUZZLE}/test-games?wait=30&format=json",
                          {"language": "Java", "code": code, "testcase": t})
        if d.get("status") not in ("done", "failed") or isinstance(d.get("log"), str):
            d = cg_tests.wait_done(d["test_game_id"])
        if d.get("status") == "failed":
            print(f"test {t}: failed {d.get('hint')}", flush=True)
            continue
        log = d["log"]
        json.dump({"test": t, "score": log.get("metadata", {}).get("score"), "frames": log["frames"]},
                  open(os.path.join(OUT, f"{name}-test{t}.json"), "w"))
        print(f"test {t}: score {log.get('metadata', {}).get('score')}, {len(log['frames']) - 1} turns", flush=True)


if __name__ == "__main__":
    main()
