"""Play a bot on CodinGame's 10 test cases (through the API) and sum the scores: a check before submitting.
Reads the token from ~/.config/codingame/token. Each test game counts against CodinGame's limits (300 per hour).

usage: python cg_tests.py runs/submit-v10.java [--tests 1,2,...]
"""
import re, argparse, json, os, sys, time, urllib.request, urllib.error

API = "https://www.codingame.com/api/v1"
PUZZLE = "codingame-sponsored-contest"
sys.stdout.reconfigure(encoding="utf-8")


def call(method, path, body=None):
    token = open(os.path.expanduser("~/.config/codingame/token")).read().strip()
    data = json.dumps(body).encode() if body is not None else None
    req = urllib.request.Request(API + path, data=data, method=method,
                                 headers={"Authorization": f"Bearer {token}", "Content-Type": "application/json"})
    for attempt in range(6):
        try:
            with urllib.request.urlopen(req, timeout=60) as r:
                return json.loads(r.read().decode())
        except urllib.error.HTTPError as e:
            problem = json.loads(e.read().decode() or "{}")
            if e.code == 429:
                time.sleep(float(problem.get("retry_after_seconds", 30)) + 1)
                continue
            if e.code == 409 and problem.get("test_game_id"):   # one test game at a time: wait for the other
                wait_done(problem["test_game_id"])
                continue
            raise RuntimeError(f"{e.code}: {problem.get('hint') or problem}")
        except (urllib.error.URLError, TimeoutError):
            time.sleep(10)
    raise RuntimeError("CodinGame does not answer")


def wait_done(game_id):
    while True:
        d = call("GET", f"/test-games/{game_id}?wait=30&format=json")
        if d.get("status") in ("done", "failed"):
            return d


def play(code, testcase):
    d = call("POST", f"/puzzles/{PUZZLE}/test-games?wait=30&format=json", {"language": "Java", "code": code, "testcase": testcase})
    if d.get("status") not in ("done", "failed"):
        d = wait_done(d["test_game_id"])
    if d.get("status") == "failed":
        return {"testcase": testcase, "score": None, "problem": d.get("hint")}
    log = d["log"]
    if isinstance(log, str) and d.get("test_game_id"):   # a text log: ask for it again as JSON
        log = wait_done(d["test_game_id"])["log"]
    frames = log.get("frames", [])
    problems = [f.get("referee", "") for f in frames
                if any(w in (f.get("referee", "") + f.get("summary", "")).lower()
                       for w in ("in time", "timeout", "timed out", "invalid", "error"))]
    # deterministic bots (V18+) print "CLOCK:" when the clock, not the work budget, cut a turn
    clock = [m for f in frames for m in re.findall(r"CLOCK: turn \d+ cut by the clock after \d+ work", json.dumps(f))]
    return {"testcase": testcase, "score": log.get("metadata", {}).get("score"), "turns": len(frames) - 1,
            "problem": problems[0][:120] if problems else None, "clock": len(clock), "clock_lines": clock}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("bot")
    ap.add_argument("--tests", default="1,2,3,4,5,6,7,8,9,10")
    ap.add_argument("--clock", action="store_true", help="list the turns the clock cut (deterministic bots)")
    args = ap.parse_args()
    code = open(args.bot, encoding="utf-8").read()
    total, results = 0, []
    for t in map(int, args.tests.split(",")):
        r = play(code, t)
        results.append(r)
        total += r["score"] or 0
        print(f"test {t:>2}: score {r['score']}, {r.get('turns')} turns"
              + (f", {r['clock']} turns cut by the clock" if r.get("clock") else "") + (f"  PROBLEM: {r['problem']}" if r["problem"] else ""),
              flush=True)
    if "--clock" in sys.argv:
        for r in results:
            print(r["testcase"], [c.replace("CLOCK: turn ", "").replace(" cut by the clock after", ":") for c in r.get("clock_lines", [])])
    print(f"total {total}  ({os.path.basename(args.bot)})")


if __name__ == "__main__":
    main()
