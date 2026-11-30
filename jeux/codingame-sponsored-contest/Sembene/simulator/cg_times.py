"""Turn times of a bot on CodinGame's 10 tests: the bot prints 'MS turn microseconds work [CUT]' each turn."""
import json, re, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cg_tests
code = open(sys.argv[1], encoding="utf-8").read()
for t in range(1, 11):
    d = cg_tests.call("POST", f"/puzzles/{cg_tests.PUZZLE}/test-games?wait=30&format=json", {"language": "Java", "code": code, "testcase": t})
    if d.get("status") not in ("done", "failed") or isinstance(d.get("log"), str):
        d = cg_tests.wait_done(d["test_game_id"])
    rows = [(int(a), int(b) / 1000, int(c), bool(x)) for f in d["log"]["frames"]
            for a, b, c, x in re.findall(r"^MS (\d+) (\d+) (\d+)( CUT)?$", f.get("stderr") or "", re.M)]
    later = sorted(ms for turn, ms, w, cut in rows if turn > 1)
    if not later:
        print(f"test {t}: no timing"); continue
    p = lambda q: later[min(len(later) - 1, int(q * len(later)))]
    first = next((ms for turn, ms, w, cut in rows if turn == 1), 0)
    print(f"test {t:2}: score {d['log'].get('metadata', {}).get('score')}, turn 1 {first:.0f} ms; later turns median {p(.5):.0f} ms, "
          f"99% {p(.99):.0f} ms, worst {later[-1]:.0f} ms; cut by the clock {sum(c for *_, c in rows)}", flush=True)
