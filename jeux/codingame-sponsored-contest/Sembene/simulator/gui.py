"""Web interface for the simulator: watch a game, compare bot settings over many games, or run a training
(tune.py) and watch any of its games.

usage: python gui.py [--port 8770] [--bot ../bots/Player_v8.java]   (default: the newest version in ../bots/)
Then open http://127.0.0.1:8770 in a browser. Only this computer can reach it.
"""
import argparse, collections, glob, hashlib, json, os, re, subprocess, sys, tempfile, threading, time, uuid, webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import simulate  # noqa: E402
import analyze  # noqa: E402
TEST_NAMES = ["M1L1", "M2L1", "M2L3", "M3L1", "M4L2", "M5L1", "M5L3", "M6L1", "M6L2", "M7L2"]
VALUE_PATTERNS = {   # what a setting may contain, so nothing else can reach the Java source
    "int": r"-?\d{1,9}",
    "long": r"-?[\d_]{1,19}L?",
    "double": r"-?\d{1,9}(\.\d{1,9})?",
    "boolean": r"true|false",
}
BOT = simulate.latest_bot()
CLASSES = {}          # compiled bots, by settings
CLASSES_LOCK = threading.Lock()
BATCHES = {}          # running and finished comparisons, by id


def overrides_from(settings):
    """Checks the settings sent by the page and returns them as NAME=VALUE overrides."""
    known = {c["name"]: c for c in simulate.bot_constants(BOT)}
    out = []
    for name, value in (settings or {}).items():
        value = str(value).strip()
        c = known.get(name)
        if c is None:
            raise ValueError(f"unknown setting {name}")
        if not re.fullmatch(VALUE_PATTERNS[c["type"]], value):
            raise ValueError(f"{name} must be a {c['type']}, not {value!r}")
        if value != c["value"]:
            out.append(f"{name}={value}")
    return sorted(out)


def compiled(overrides):
    key = hashlib.sha1((open(BOT, encoding="utf-8").read() + "|".join(overrides)).encode()).hexdigest()
    with CLASSES_LOCK:
        if key not in CLASSES:
            folder = tempfile.mkdtemp(prefix="sim-gui-")
            simulate.compile_bot(BOT, overrides, folder)
            CLASSES[key] = folder
        return CLASSES[key]


def info():
    mazes = simulate.load_mazes()
    tests = []
    for t in sorted(mazes, key=int):
        m = mazes[t]
        tests.append({"id": int(t), "name": TEST_NAMES[int(t) - 1], "width": m["width"], "height": m["height"],
                      "ghosts": len(m["ghosts"]),
                      "behaviour": [m.get("behaviour", {}).get(str(g), {"rule": "chase", "follow": 0.85})
                                    for g in range(len(m["ghosts"]))]})
    return {"constants": simulate.bot_constants(BOT), "tests": tests, "bot": os.path.abspath(BOT)}


def game(body):
    t = int(body["test"])
    seed = int(body.get("seed", 1))
    chase = body.get("chase")
    chase = None if chase in (None, "") else float(chase)
    overrides = overrides_from(body.get("settings"))
    maze = simulate.load_mazes()[str(t)]
    result = simulate.play(compiled(overrides), maze, seed, chase, int(body.get("turns", 999)), record=True)
    result["rows"] = maze["rows"]
    result["width"], result["height"] = maze["width"], maze["height"]
    result["start"] = maze["me"]
    result["overrides"] = overrides
    return result


def start_batch(body):
    tests = [int(t) for t in body["tests"]]
    games = max(1, min(int(body.get("games", 10)), 200))
    chase = body.get("chase")
    chase = None if chase in (None, "") else float(chase)
    configs = [{"label": c.get("label") or f"Settings {i + 1}", "overrides": overrides_from(c.get("settings"))}
               for i, c in enumerate(body["configs"])]
    batch_id = uuid.uuid4().hex[:8]
    state = {"id": batch_id, "status": "running", "done": 0, "total": games * len(tests) * len(configs),
             "results": [], "stop": False, "error": None}
    BATCHES[batch_id] = state

    def work():
        try:
            for c in configs:
                if state["stop"]:
                    break
                base = state["done"]

                def progress(done, total):
                    state["done"] = base + done

                results = simulate.run_batch(BOT, c["overrides"], tests, games, int(body.get("seed", 1)), chase,
                                             progress=progress, stop=lambda: state["stop"])
                summary = simulate.summarize(results, tests)
                summary.update(label=c["label"], overrides=c["overrides"])
                state["results"].append(summary)
            state["status"] = "stopped" if state["stop"] else "done"
        except Exception as e:   # shown on the page
            state["status"], state["error"] = "error", str(e)

    threading.Thread(target=work, daemon=True).start()
    return {"id": batch_id}


# ---------- training (tune.py): start or stop a run, list its candidates and games, replay any game
RUNS = os.path.join(HERE, "runs")
TRAINING = {"process": None, "log": collections.deque(maxlen=200), "args": None}
FILE_CACHE = {}       # path -> (size, rows), so the page can poll without re-reading big files


def read_jsonl(path):
    size = os.path.getsize(path)
    cached = FILE_CACHE.get(path)
    if cached and cached[0] == size:
        return cached[1]
    rows = []
    with open(path) as f:
        for line in f:
            try:
                rows.append(json.loads(line))
            except ValueError:
                pass   # a line being written right now
    FILE_CACHE[path] = (size, rows)
    return rows


def training_state():
    p = TRAINING["process"]
    running = p is not None and p.poll() is None
    runs = {}
    for path in glob.glob(os.path.join(RUNS, "tuning-*.jsonl")):
        for r in read_jsonl(path):
            key = (r.get("run", "before replays were saved"), r["worker"])
            runs.setdefault(key, {"candidates": {}, "games": collections.Counter()})["candidates"][r["n"]] = r
    for path in glob.glob(os.path.join(RUNS, "games-*.jsonl")):
        for g in read_jsonl(path):
            runs.setdefault((g["run"], g["worker"]), {"candidates": {}, "games": collections.Counter()})
            runs[(g["run"], g["worker"])]["games"][g["n"]] += 1
    out = []
    # newest first; results from before games were saved (no run id) last
    for (run, worker), v in sorted(runs.items(), key=lambda kv: (kv[0][0][:1].isdigit(), kv[0][0], str(kv[0][1])), reverse=True):
        numbers = sorted(set(v["candidates"]) | set(v["games"]))
        base = next((c for c in v["candidates"].values() if c["how"] == "current file"), None)
        cands = []
        for n in numbers:
            c = v["candidates"].get(n)
            cands.append({"n": n, "games": v["games"][n], "finished": c is not None,
                          **({k: c[k] for k in ("how", "total", "range", "slow_turns", "seconds")} if c else {}),
                          "changed": {k: x for k, x in c["settings"].items()
                                      if not base or x != base["settings"].get(k)} if c else {}})
        out.append({"run": run, "worker": worker, "candidates": cands,
                    "base": base["total"] if base else None})
    return {"running": running, "args": TRAINING["args"], "log": list(TRAINING["log"])[-30:], "runs": out,
            "progress": progress(runs, running)}


def progress(runs, running):
    """What is playing right now, and how far it is: the newest comparison run still writing games
    (games-compare.jsonl), and a training started from this page (by time: it runs for a set number of hours)."""
    out = []
    path = os.path.join(RUNS, "games-compare.jsonl")
    if os.path.exists(path) and time.time() - os.path.getmtime(path) < 180:
        games = read_jsonl(path)
        if games:
            key = (games[-1]["run"], games[-1]["worker"])   # the run that wrote last
            v = runs.get(key)
            if v is not None and not v["candidates"]:      # no result yet: still playing
                played = [g for g in games if (g["run"], g["worker"]) == key]
                plans = os.path.join(RUNS, "compare-plans.jsonl")
                plan = next((p for p in (read_jsonl(plans) if os.path.exists(plans) else [])
                             if (p["run"], p["worker"]) == key), None)
                # without a written plan: runs play test by test, so the games per test show early (all 10 tests)
                total = plan["total"] if plan else 10 * (1 + max(g["seed"] % 1000 for g in played))
                out.append({"label": key[1], "run": key[0], "unit": "games", "done": len(played),
                            "total": max(total, len(played)), "started": plan["started"] if plan else None})
    if running and TRAINING.get("started"):
        hours = TRAINING["args"]["hours"]
        out.append({"label": f"Training (worker {TRAINING['args']['worker']})", "unit": "seconds",
                    "done": round(time.time() - TRAINING["started"]), "total": round(hours * 3600),
                    "started": TRAINING["started"]})
    return out


def saved_games(run, worker, n):
    """The saved games of one candidate: training runs (games-worker*.jsonl) and comparisons (games-compare.jsonl)."""
    return [g for path in glob.glob(os.path.join(RUNS, "games-*.jsonl")) for g in read_jsonl(path)
            if g["run"] == run and str(g["worker"]) == str(worker) and g["n"] == int(n)]


def training_games(run, worker, n):
    return [{k: g.get(k) for k in ("test", "seed", "score", "turns", "caught", "cleared", "slow_turns")}
            for g in saved_games(run, worker, n)]


def training_replay(body):
    g = next((g for g in saved_games(body["run"], body["worker"], body["n"])
              if g["test"] == int(body["test"]) and g["seed"] == int(body["seed"])), None)
    if g is None:
        raise ValueError("this game isn't saved")
    maze = simulate.load_mazes()[str(g["test"])]
    if g.get("variant"):   # a validator-like game (losses.py --variants): the same variant again
        maze = simulate.make_variant(maze, g["seed"])
    noise = simulate.EXACT_NOISE
    if g.get("noise") is not None:   # e.g. the solver's perfect games are played without ghost noise
        simulate.EXACT_NOISE = g["noise"]
    try:
        result = simulate.play(None, maze, g["seed"], None, 999, record=True, moves=g["moves"])
    finally:
        simulate.EXACT_NOISE = noise
    if g.get("plans"):   # comparisons also save what the bot planned each turn
        simulate.unpack_plans(g["plans"], result["frames"], maze["width"], maze["height"])
    result.update(rows=maze["rows"], width=maze["width"], height=maze["height"], start=maze["me"],
                  test=g["test"], replay=True)
    return result


def patterns_data():
    """The catch patterns (patterns.py analyse), grouped, with their examples."""
    path = os.path.join(HERE, "runs", "patterns.json")
    if not os.path.exists(path):
        return {"patterns": [], "catches": 0, "games": 0}
    d = json.load(open(path))
    groups = {}
    for c in d["catches"]:
        p = groups.setdefault(c["pattern"], {"name": c["pattern"], "cause": c.get("cause", "?"), "examples": []})
        p["examples"].append(c)
    out = sorted(groups.values(), key=lambda p: -len(p["examples"]))
    for p in out:
        tb = sorted(e.get("turns_before") or 0 for e in p["examples"])
        p["count"] = len(tb)
        p["median_before"] = tb[len(tb) // 2]
    causes = {}
    for c in d["catches"]:
        causes[c.get("cause", "?")] = causes.get(c.get("cause", "?"), 0) + 1
    return {"patterns": out, "catches": len(d["catches"]), "games": d.get("games", 0), "causes": causes}


def patterns_replay(body):
    """A caught game of patterns.py, replayed exactly, with what the bot said each turn."""
    path = os.path.join(HERE, "runs", "patterns-games.jsonl")
    for line in open(path):
        g = json.loads(line)
        if g["label"] == body["label"] and g["test"] == int(body["test"]) and g["seed"] == int(body["seed"]):
            break
    else:
        raise ValueError("this game isn't saved")
    maze = simulate.load_mazes()[str(g["test"])]
    result = simulate.play(None, maze, g["seed"], None, 999, record=True, moves=g["moves"])
    for f, saved in zip(result["frames"], g["frames"]):
        for k in ("safety", "escape", "rules"):
            if saved.get(k) is not None:
                f[k] = saved[k]
        if saved.get("escape"):
            f["escape"] = [tuple(c) for c in saved["escape"]]
    result.update(rows=maze["rows"], width=maze["width"], height=maze["height"], start=maze["me"],
                  test=g["test"], replay=True)
    return result


def training_start(body):
    p = TRAINING["process"]
    if p is not None and p.poll() is None:
        raise ValueError("a training run is already going")
    hours = float(body.get("hours", 1))
    games = int(body.get("games", 6))
    worker = int(body.get("worker", 1))
    if not (0 < hours <= 48 and 1 <= games <= 50 and 1 <= worker <= 99):
        raise ValueError("hours 0-48, games 1-50, worker 1-99")
    cmd = [sys.executable, "-I", os.path.join(HERE, "tune.py"), "--hours", str(hours), "--games", str(games),
           "--worker", str(worker), "--bot", BOT]
    TRAINING["log"].clear()
    TRAINING["args"] = {"hours": hours, "games": games, "worker": worker}
    TRAINING["started"] = time.time()
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8",
                         errors="replace", bufsize=1)
    TRAINING["process"] = p

    def read():
        for line in p.stdout:
            TRAINING["log"].append(line.rstrip())
    threading.Thread(target=read, daemon=True).start()
    return {"ok": True}


def training_stop():
    p = TRAINING["process"]
    if p is not None and p.poll() is None:
        p.terminate()   # the bots it started end when their input closes
    return {"ok": True}


# ---------- the engine: analyse a game (analyze.py), in the background, results as they come
ANALYSES = {}   # by id: the job's state; also by (test, seed, moves): the id, so a game is analysed once


def start_analysis(body):
    test, seed, moves = int(body["test"]), int(body["seed"]), str(body["moves"])
    if not re.fullmatch(r"[A-E?]{1,999}", moves):
        raise ValueError("moves must be letters A to E")
    key = (test, seed, moves)
    if key in ANALYSES:
        return {"id": ANALYSES[key]}
    job = uuid.uuid4().hex[:8]
    state = {"status": "running", "done": 0, "total": len(moves), "results": [], "error": None, "stop": False}
    ANALYSES[job], ANALYSES[key] = state, job

    def progress(done, total):
        state["done"], state["total"] = done, total

    def work():
        try:
            state["results"] = analyze.analyze(test, seed, moves, progress=progress, stop=lambda: state["stop"],
                                               partial=state)
            state["status"] = "stopped" if state["stop"] else "done"
        except Exception as e:
            state["status"], state["error"] = "error", str(e)

    threading.Thread(target=work, daemon=True).start()
    return {"id": job}


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def send(self, code, body, kind="application/json"):
        data = body if isinstance(body, bytes) else json.dumps(body).encode()
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        try:
            if self.path in ("/", "/index.html"):
                self.send(200, open(os.path.join(HERE, "gui.html"), "rb").read(), "text/html; charset=utf-8")
            elif self.path == "/api/info":
                self.send(200, info())
            elif self.path == "/api/patterns":
                self.send(200, patterns_data())
            elif self.path == "/api/training":
                self.send(200, training_state())
            elif self.path.startswith("/api/analyze/"):
                state = ANALYSES.get(self.path.rsplit("/", 1)[1])
                if not isinstance(state, dict):
                    self.send(404, {"error": "unknown analysis"})
                else:
                    self.send(200, {k: v for k, v in state.items() if k not in ("stop", "partial_results")})
            elif self.path.startswith("/api/batch/"):
                state = BATCHES.get(self.path.rsplit("/", 1)[1])
                if state is None:
                    self.send(404, {"error": "unknown comparison"})
                else:
                    self.send(200, {k: v for k, v in state.items() if k != "stop"})
            else:
                self.send(404, {"error": "not found"})
        except Exception as e:
            self.send(500, {"error": str(e)})

    def do_POST(self):
        try:
            length = int(self.headers.get("Content-Length", 0))
            body = json.loads(self.rfile.read(length) or b"{}")
            if self.path == "/api/game":
                self.send(200, game(body))
            elif self.path == "/api/batch":
                self.send(200, start_batch(body))
            elif self.path == "/api/analyze":
                self.send(200, start_analysis(body))
            elif self.path == "/api/training/games":
                self.send(200, training_games(body["run"], body["worker"], body["n"]))
            elif self.path == "/api/patterns/replay":
                self.send(200, patterns_replay(body))
            elif self.path == "/api/training/replay":
                self.send(200, training_replay(body))
            elif self.path == "/api/training/start":
                self.send(200, training_start(body))
            elif self.path == "/api/training/stop":
                self.send(200, training_stop())
            elif self.path.startswith("/api/batch/") and self.path.endswith("/stop"):
                state = BATCHES.get(self.path.split("/")[3])
                if state:
                    state["stop"] = True
                self.send(200, {"ok": True})
            else:
                self.send(404, {"error": "not found"})
        except ValueError as e:
            self.send(400, {"error": str(e)})
        except Exception as e:
            self.send(500, {"error": str(e)})


def main():
    global BOT
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", type=int, default=8770)
    ap.add_argument("--bot", default=BOT)
    ap.add_argument("--no-browser", action="store_true")
    args = ap.parse_args()
    BOT = os.path.abspath(args.bot)
    server = ThreadingHTTPServer(("127.0.0.1", args.port), Handler)
    url = f"http://127.0.0.1:{args.port}"
    print(f"Simulator interface on {url}  (bot: {BOT})  Ctrl+C to stop")
    if not args.no_browser:
        threading.Timer(0.5, lambda: webbrowser.open(url)).start()
    try:
        server.serve_forever()
    finally:
        training_stop()   # don't leave a training running without its page


if __name__ == "__main__":
    main()
