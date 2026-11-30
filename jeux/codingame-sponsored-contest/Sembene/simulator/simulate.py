"""Local simulator for the CodinGame Sponsored Contest.

Plays a Java bot against the 10 rebuilt test mazes (mazes.json), many games each, with ghosts that
behave the way we measured: they start moving at the observed turn, never turn back (except in a
dead end), and follow their own rule fitted from the logs (fit_ghosts.py): chase you, flee from you, or
head for a fixed cell, as often as the real ghost did (otherwise they take one of their other moves).
--chase P replaces every ghost's rule with "chase you with probability P".

usage:
  python simulate.py                              # the newest bot in ../bots/, 10 games per test
  python simulate.py --games 30 --set STRATEGY=3  # override a 'static final' constant of the bot
  python simulate.py --bot other.java --tests 1,4,10 --chase 0.95

Score: 2 points per cell where you end a turn for the first time. The extra ~100 points seen on
CodinGame are not simulated (their cause is unknown). Cells never seen in our logs are walls here.
"""
import argparse, collections, concurrent.futures, json, os, random, re, shutil, statistics
import subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
D = [(0, -1), (1, 0), (0, 1), (-1, 0)]   # up, right, down, left: the order of the inputs
MOVES = {"C": 0, "A": 1, "D": 2, "E": 3, "B": None}
# The ghosts' model. "fitted": each ghost's rule fitted on our first logs (chase / flee / fixed target, along the
# maze's paths). "euclid": measured on real CodinGame games, 27 November: at each junction a ghost takes the move
# closest to me in a straight line (no wrapping around the edges), ties broken up, left, down, right, and follows
# that rule more as the game goes on (its rate before turn 50, 50 to 149, then after: behaviour[g]["euclid"]).
# "mix" (the default since 27 November): each ghost heads for its own target per phase (fit_mix.py), and the
# late ghosts leave after I have eaten a set number of cells. Choose with the environment variable SIM_GHOSTS.
GHOST_MODEL = os.environ.get("SIM_GHOSTS", "exact")   # exact: timer + per-ghost rules (ghost_exact.py)
TIE_ORDER = [0, 3, 2, 1]   # up, left, down, right (as indexes of D)
EXACT_NOISE = float(os.environ.get("SIM_NOISE", "0.02"))   # exact model: chance a ghost strays at a junction


def latest_bot():
    """The newest version of the bot: sponsored-contest/bots/Player_vN.java with the highest N."""
    folder = os.path.join(HERE, "..", "bots")
    versions = [f for f in os.listdir(folder) if re.fullmatch(r"Player_v\d+\.java", f)]
    return os.path.join(folder, max(versions, key=lambda f: int(re.search(r"\d+", f).group())))


def compile_bot(source, overrides, tmp):
    code = open(source, encoding="utf-8").read()
    code = re.sub(r"^\s*printMaze\(.*\);\s*$", "", code, flags=re.M)   # the map is only for humans
    for item in overrides:
        key, value = item.split("=", 1)
        code, n = re.subn(r"(static final \w+ %s = )[^;]+;" % re.escape(key), r"\g<1>%s;" % value, code)
        if n != 1:
            sys.exit(f"constant {key} not found in {source}")
    path = os.path.join(tmp, "Player.java")
    open(path, "w", encoding="utf-8").write(code)
    subprocess.run(["javac", "-encoding", "UTF-8", "-nowarn", "-d", tmp, path], check=True)


def bfs(start, walls, W, H):
    dist = {start: 0}
    queue = collections.deque([start])
    while queue:
        c = queue.popleft()
        for dx, dy in D:
            n = ((c[0] + dx) % W, (c[1] + dy) % H)
            if n not in dist and n not in walls:
                dist[n] = dist[c] + 1
                queue.append(n)
    return dist


def play(classdir, maze, seed, chase, max_turns, record=False, moves=None, chooser=None, err_file=None):
    """One game. With record=True, the result also holds 'frames': the positions at the start of each turn,
    the bot's answer, and a last frame with the final positions. The result's 'moves' (one letter per turn)
    replays the game exactly, without the bot: play(None, maze, seed, chase, 999, record=True, moves=...).
    With chooser (and record=True), no bot either: chooser(frames) picks each move, frames[-1] being the turn
    to play ({"me", "ghosts"}); the engine plays this way (engine_play.py)."""
    rng = random.Random(seed)
    frames = []
    W, H = maze["width"], maze["height"]
    walls = {(x, y) for y, row in enumerate(maze["rows"]) for x, c in enumerate(row) if c == "#"}
    me = tuple(maze["me"])
    ghosts = [tuple(g) for g in maze["ghosts"]]
    previous = [None] * len(ghosts)
    release, rules = [], []
    for g in range(len(ghosts)):
        seen = [v for v in maze["release"].get(str(g), []) if v]
        release.append(round(statistics.mean(seen)) if seen else 10 ** 9)
        b = maze.get("behaviour", {}).get(str(g), {"rule": "chase", "follow": 0.85})
        if chase is not None:
            b = {"rule": "chase", "follow": chase}
        target_dist = bfs(tuple(b["target"]), walls, W, H) if b["rule"] == "target" else None
        rules.append((b["rule"], b["follow"], target_dist))

    # one thread for garbage collection and compilation, so parallel games don't starve each other
    jvm = ["java", "-XX:+UseSerialGC", "-XX:CICompilerCount=2", "-XX:TieredStopAtLevel=4", "-Xmx256m"]
    bot, err = None, None
    if moves is None and chooser is None:
        # when recording, keep the bot's messages: its "PATH" line each turn gives the path it planned
        err = err_file or (tempfile.TemporaryFile("w+", encoding="utf-8", errors="replace") if record else subprocess.DEVNULL)
        bot = subprocess.Popen(jvm + ["-cp", classdir, "Player"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                               stderr=err, text=True, bufsize=1)
    eaten, slow, slowest, caught, turn, answers = set(), 0, 0.0, False, 0, []
    # eating every cell ends the game (measured on CodinGame, 27 November: the clearing bonus)
    cells_to_eat = len(bfs(me, walls, W, H)) - 1
    cleared = False
    invalid = False   # the bot crashed or answered something invalid (CodinGame: the game is lost, 0 points)
    before_me = me
    try:
        if bot:
            bot.stdin.write(f"{H}\n{W}\n{len(ghosts) + 1}\n")
        for turn in range(1, max_turns + 1):
            around = "".join("#" if ((me[0] + dx) % W, (me[1] + dy) % H) in walls else "_" for dx, dy in D)
            lines = list(around) + [f"{x} {y}" for x, y in ghosts] + [f"{me[0]} {me[1]}"]
            start = time.perf_counter()
            if bot:
                bot.stdin.write("\n".join(lines) + "\n")
                bot.stdin.flush()
                answer = bot.stdout.readline().strip()
            elif chooser:
                answer = chooser(frames + [{"me": me, "ghosts": list(ghosts)}])
            elif turn - 1 < len(moves):
                answer = moves[turn - 1]
            else:
                turn -= 1
                break   # the recorded game ends here
            spent = (time.perf_counter() - start) * 1000 if bot else 0
            answers.append(answer if answer in MOVES else "?")
            if turn > 1:
                slowest = max(slowest, spent)
                slow += spent > 100
            if record:
                frames.append({"me": me, "ghosts": list(ghosts), "move": answer, "ms": round(spent)})
            if answer not in MOVES:
                caught = True   # a crash or an invalid output loses the game
                invalid = True
                break
            # I move
            old_me = me
            d = MOVES[answer]
            if d is not None:
                n = ((me[0] + D[d][0]) % W, (me[1] + D[d][1]) % H)
                if n not in walls:
                    me = n
            # the ghosts move at the same time, towards where I was
            my_step = next((d for d in D if ((before_me[0] + d[0]) % W, (before_me[1] + d[1]) % H) == old_me), (0, 0))
            before_me = old_me
            to_me = bfs(old_me, walls, W, H)
            old_ghosts = list(ghosts)
            for g, pos in enumerate(ghosts):
                cells_needed = maze.get("release_cells", {}).get(str(g))
                if GHOST_MODEL in ("mix", "exact") and cells_needed is not None:
                    if len(eaten) < cells_needed:
                        continue   # Pac-Man-like: this ghost leaves once I have eaten that many cells
                elif turn + 1 < release[g]:
                    continue
                options = [((pos[0] + dx) % W, (pos[1] + dy) % H) for dx, dy in D]
                options = [o for o in options if o not in walls]
                forward = [o for o in options if o != previous[g]] or options
                if not forward:
                    continue
                rule, follow, target_dist = rules[g]
                ex = maze.get("exact", {}).get("ghosts", {}).get(str(g)) if GHOST_MODEL == "exact" else None
                if ex:
                    # the real rule (ghost_exact.py): a timer switches every ghost between its corner (scatter) and
                    # its own chase target; always the move closest in a straight line, never back
                    scatter = sum(turn >= sw for sw in maze["exact"]["switch"]) % 2 == 0
                    # its scatter target: 1 cell in from its corner horizontally, 2 vertically
                    corner = {"TL": (1, 2), "TR": (W - 2, 2), "BL": (1, H - 3), "BR": (W - 2, H - 3)}[ex["corner"]]
                    r = ex["rule"]
                    if scatter:
                        tgt = corner
                    elif r == "me":
                        tgt = old_me
                    elif r.startswith("ahead"):
                        k = int(r[5:])
                        tgt = (old_me[0] + k * my_step[0], old_me[1] + k * my_step[1])
                    elif r == "clyde":
                        far = (pos[0] - old_me[0]) ** 2 + (pos[1] - old_me[1]) ** 2 > 16
                        tgt = old_me if far else corner
                    else:   # inkyJ: from ghost J through the cell 2 ahead of me, doubled
                        a = (old_me[0] + 2 * my_step[0], old_me[1] + 2 * my_step[1])
                        gp = old_ghosts[int(r[4:])]
                        tgt = (2 * a[0] - gp[0], 2 * a[1] - gp[1])
                    dirs = {o: next(d for d, (dx, dy) in enumerate(D) if ((pos[0] + dx) % W, (pos[1] + dy) % H) == o)
                            for o in forward}
                    best = min(forward, key=lambda o: ((o[0] - tgt[0]) ** 2 + (o[1] - tgt[1]) ** 2, TIE_ORDER.index(dirs[o])))
                    others = [o for o in forward if o != best]
                    if others and rng.random() < EXACT_NOISE:   # what the model doesn't explain (~1.6% of choices)
                        best = rng.choice(others)
                    previous[g] = pos
                    ghosts[g] = best
                    continue
                if GHOST_MODEL in ("mix", "exact") and "mix" in maze["behaviour"].get(str(g), {}):
                    # each ghost heads for its own target (me, 2 cells ahead of me, a corner or a fixed spot),
                    # which can change with the phase of the game (fit_mix.py)
                    phase = maze["behaviour"][str(g)]["mix"]["early" if turn < 50 else "mid" if turn < 150 else "late"]
                    tgt = phase["target"]
                    if tgt == "me":
                        tgt = old_me
                    elif tgt == "ahead":
                        tgt = (old_me[0] + 2 * my_step[0], old_me[1] + 2 * my_step[1])
                    dirs = {o: next(d for d, (dx, dy) in enumerate(D) if ((pos[0] + dx) % W, (pos[1] + dy) % H) == o)
                            for o in forward}
                    best = min(forward, key=lambda o: ((o[0] - tgt[0]) ** 2 + (o[1] - tgt[1]) ** 2, TIE_ORDER.index(dirs[o])))
                    others = [o for o in forward if o != best]
                    pick = best if not others or rng.random() < phase["rate"] else rng.choice(others)
                    previous[g] = pos
                    ghosts[g] = pick
                    continue
                if GHOST_MODEL == "euclid":
                    fit = maze["behaviour"][str(g)].get("euclid", {"early": 0.5, "mid": 0.8, "late": 0.94})
                    rate = fit["early"] if turn < 50 else fit["mid"] if turn < 150 else fit["late"]
                    dirs = {o: next(d for d, (dx, dy) in enumerate(D) if ((pos[0] + dx) % W, (pos[1] + dy) % H) == o)
                            for o in forward}
                    best = min(forward, key=lambda o: ((o[0] - old_me[0]) ** 2 + (o[1] - old_me[1]) ** 2,
                                                       TIE_ORDER.index(dirs[o])))
                    others = [o for o in forward if o != best]
                    pick = best if not others or rng.random() < rate else rng.choice(others)
                    previous[g] = pos
                    ghosts[g] = pick
                    continue
                if rule == "flee":
                    value = {o: -to_me.get(o, 10 ** 6) for o in forward}
                elif rule == "target":
                    value = {o: target_dist.get(o, 10 ** 6) for o in forward}
                else:
                    value = {o: to_me.get(o, 10 ** 6) for o in forward}
                best = min(value.values())
                closest = [o for o in forward if value[o] == best]
                others = [o for o in forward if o not in closest]
                pick = rng.choice(closest) if not others or rng.random() < follow else rng.choice(others)
                previous[g] = pos
                ghosts[g] = pick
            if me != old_me or turn == 1:
                eaten.add(me) if me != tuple(maze["me"]) else None
            if any(g == me or (g == old_me and og == me) for g, og in zip(ghosts, old_ghosts)):
                caught = True
                break
            if len(eaten) >= cells_to_eat:
                cleared = True
                break
    finally:
        if bot:
            bot.kill()
    # CodinGame's score: 2 per cell; caught: +2; alive at turn 999: +102; every cell eaten: +152 + 1 per turn left
    score = 2 * len(eaten) + (2 if caught else 0) + (152 + 999 - turn if cleared else 0)         + (102 if not caught and not cleared and turn >= max_turns == 999 else 0)
    if invalid:
        score = 0
    result = {"score": score, "turns": turn, "caught": caught, "cleared": cleared, "invalid": invalid, "slow_turns": slow,
              "slowest_ms": round(slowest), "seed": seed, "moves": "".join(answers)}
    if record:
        frames.append({"me": me, "ghosts": list(ghosts), "move": None, "ms": 0})
        if bot and err is not subprocess.DEVNULL:
            bot.wait()
            err.seek(0)
            lines = err.read().splitlines()
            err.close()
            plans = [line.split()[1:] for line in lines if line.startswith("PATH ")]
            # SYM: the symmetries the bot trusts this turn (it fills its unseen cells with them)
            symmetries = [line[3:].strip() for line in lines if line.startswith("SYM")]
            for f, plan in zip(frames, plans):   # one PATH line per turn, in order
                f["safety"] = plan[0] if plan else None
                f["path"] = [(int(c) % W, int(c) // W) for c in plan[1:]]
            for f, s in zip(frames, symmetries):
                f["symmetry"] = s.split() if s else []
            # GHOSTS: where the bot's plan expects each ghost to go (one list of cells per ghost)
            ghost_lines = [line.split()[1:] for line in lines if line.startswith("GHOSTS")]
            for f, groups in zip(frames, ghost_lines):
                f["ghost_paths"] = [[(int(c) % W, int(c) // W) for c in g.split(",") if c] for g in groups]
            # ESCAPE (V27+): the escape route the bot's safety check found for its move, then each ghost's
            # projection along it (ghosts moving exactly by the rule)
            escape_lines = [line.split()[1:] for line in lines if line.startswith("ESCAPE")]
            for f, parts in zip(frames, escape_lines):
                if parts:
                    cells = lambda g: [(int(c) % W, int(c) // W) for c in g.split(",") if c]
                    f["escape"] = cells(parts[0])
                    f["escape_ghosts"] = [cells(g) for g in parts[1:]]
        result["frames"] = frames
        result["release"] = release
    return result


SYM_CODES = {"left-right": "L", "top-bottom": "T", "rotation": "R", "diagonal": "D", "anti-diagonal": "A"}
STEP_CODES = {(0, -1): "C", (1, 0): "A", (0, 1): "D", (-1, 0): "E", (0, 0): "B"}


def pack_plans(frames, W, H):
    """What the bot said each turn (how sure, symmetries, planned path, the ghosts' predicted paths), in a few
    characters per turn: 'safety,symmetry codes,moves of the path,ghost moves/ghost moves/...' separated by ';'.
    unpack_plans puts it back on replayed frames."""
    def moves(start, cells):
        x, y = start
        steps = []
        for px, py in cells:
            steps.append(STEP_CODES.get(((px - x + 1) % W - 1, (py - y + 1) % H - 1), "?"))
            x, y = px, py
        return "".join(steps)

    out = []
    for f in frames[:-1]:
        sym = "".join(SYM_CODES.get(s, "") for s in f.get("symmetry") or [])
        ghosts = "/".join(moves(g, p) for g, p in zip(f["ghosts"], f.get("ghost_paths") or []))
        line = f"{f.get('safety') or ''},{sym},{moves(f['me'], f.get('path') or [])},{ghosts}"
        if f.get("escape"):
            esc_ghosts = "/".join(moves(g, p) for g, p in zip(f["ghosts"], f.get("escape_ghosts") or []))
            line += f",{moves(f['me'], f['escape'])},{esc_ghosts}"
        out.append(line)
    return ";".join(out)


def unpack_plans(packed, frames, W, H):
    names = {v: k for k, v in SYM_CODES.items()}
    moves = {v: k for k, v in STEP_CODES.items()}
    def cells(start, steps):
        x, y = start
        out = []
        for c in steps:
            dx, dy = moves.get(c, (0, 0))
            x, y = (x + dx) % W, (y + dy) % H
            out.append((x, y))
        return out

    for f, turn in zip(frames, packed.split(";")):
        parts = turn.split(",")
        safety, sym, steps = parts[:3]
        f["safety"] = safety or None
        f["symmetry"] = [names[c] for c in sym]
        f["path"] = cells(f["me"], steps)
        if len(parts) > 3 and parts[3]:
            f["ghost_paths"] = [cells(g, p) for g, p in zip(f["ghosts"], parts[3].split("/"))]
        if len(parts) > 4 and parts[4]:
            f["escape"] = cells(f["me"], parts[4])
            f["escape_ghosts"] = [cells(g, p) for g, p in zip(f["ghosts"], parts[5].split("/"))] if len(parts) > 5 else []


CORNER_NAMES = ["TL", "TR", "BL", "BR"]
CHASE_RULES = ["me", "ahead1", "ahead2", "ahead3", "clyde"]


def make_variant(maze, seed):
    """A validator-like version of a test maze, the same for the same seed: the hidden validators have ghosts
    unlike the tests (sometimes 5 or more of them, probably another timer or other rules). Changes: 0 to 2 extra ghosts near
    the others' starts (random corner and chase rule, half of them waiting for a number of cells eaten); the timer
    shifted by -10 to +10 turns and sometimes stretched; 30% of the ghosts with another chase rule; the release
    counts scaled. The maze itself is unchanged."""
    import copy
    rng = random.Random(seed * 7919 + 13)
    m = copy.deepcopy(maze)
    W, H = m["width"], m["height"]
    walls = {(x, y) for y, row in enumerate(m["rows"]) for x, c in enumerate(row) if c == "#"}
    ex = m.setdefault("exact", {"switch": [21, 32, 52, 72, 82, 102, 107, 147, 152], "ghosts": {}})
    shift, stretch = rng.randint(-10, 10), rng.choice([1, 1, 0.8, 1.25])
    ex["switch"] = sorted({max(2, int(round(t * stretch)) + shift) for t in ex["switch"]})
    for g in list(ex["ghosts"]):
        if rng.random() < 0.3:
            ex["ghosts"][g] = dict(ex["ghosts"][g], rule=rng.choice(CHASE_RULES))
    rc = m.setdefault("release_cells", {})
    for g in list(rc):
        rc[g] = max(10, int(rc[g] * rng.choice([0.7, 1, 1.3])))
    starts = [tuple(g) for g in m["ghosts"]]
    taken = set(starts) | {tuple(m["me"])}
    # extra ghosts are rare: only 1 of the 9 real validators crashed V34/V35, which fail from 5 ghosts
    for _ in range(rng.choices([0, 1, 2], weights=[85, 10, 5])[0]):
        bx, by = rng.choice(starts)
        near = [((bx + dx) % W, (by + dy) % H) for dx in range(-2, 3) for dy in range(-2, 3)]
        near = [c for c in near if c not in walls and c not in taken]
        pos = rng.choice(near) if near else (bx, by)
        taken.add(pos)
        g = str(len(m["ghosts"]))
        m["ghosts"].append(list(pos))
        ex["ghosts"][g] = {"corner": rng.choice(CORNER_NAMES), "rule": rng.choice(CHASE_RULES)}
        m.setdefault("release", {})[g] = [2]
        if rng.random() < 0.5:
            rc[g] = rng.choice([30, 50, 90, 120])
    m["variant"] = seed
    return m


def load_mazes():
    mazes = json.load(open(os.path.join(HERE, "mazes.json")))
    # the exact ghost model (ghost_exact.py): the timer, and each ghost's corner and chase rule. Test 4's ghost 1
    # fits no rule (54%): it keeps the older fitted model.
    path = os.path.join(HERE, "ghost_exact.json")
    if os.path.exists(path):
        ex = json.load(open(path))
        for key, corner in ex["corner"].items():
            test, g = key.split(",")
            if (test, g) == ("4", "1") or test not in mazes:
                continue
            # SIM_SWITCH: another timer (comma-separated switch turns), to test how a bot copes with ghosts unlike
            # the ones measured (the hidden validators may differ)
            switch = [int(v) for v in os.environ["SIM_SWITCH"].split(",")] if os.environ.get("SIM_SWITCH") else ex["switch"]
            e = mazes[test].setdefault("exact", {"switch": switch, "ghosts": {}})
            e["ghosts"][g] = {"corner": corner, "rule": ex["rule"][key]}
    return mazes


def run_batch(bot, overrides, tests, games, seed=1, chase=None, max_turns=999, jobs=None, progress=None,
              stop=None, on_result=None):
    """Plays `games` games on each test. progress(done, total) is called after each game, and
    on_result(test, result) with each finished game; when stop() returns True, the remaining games are
    skipped. Returns {test: [results]}."""
    mazes = load_mazes()
    jobs = jobs or max(1, (os.cpu_count() or 2) // 3)
    tmp = tempfile.mkdtemp(prefix="sim-")
    results = collections.defaultdict(list)
    try:
        compile_bot(bot, overrides, tmp)
        work = [(t, seed * 100000 + t * 1000 + k) for t in tests for k in range(games)]

        def one(t, s):
            if stop and stop():
                return None
            return play(tmp, mazes[str(t)], s, chase, max_turns)

        with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
            futures = {pool.submit(one, t, s): t for t, s in work}
            for done, f in enumerate(concurrent.futures.as_completed(futures), 1):
                r = f.result()
                if r is not None:
                    results[futures[f]].append(r)
                    if on_result:
                        on_result(futures[f], r)
                if progress:
                    progress(done, len(work))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return results


def summarize(results, tests):
    """Per-test means and the total, with a 95% range for the total's mean."""
    rows, total, slow, variance = [], 0.0, 0, 0.0
    for t in tests:
        r = results.get(t, [])
        if not r:
            continue
        scores = [x["score"] for x in r]
        mean = statistics.mean(scores)
        total += mean
        slow += sum(x["slow_turns"] for x in r)
        variance += statistics.pvariance(scores) / len(scores)
        rows.append({"test": t, "mean": round(mean), "min": min(scores), "max": max(scores),
                     "survived": sum(not x["caught"] for x in r), "games": len(r),
                     "turns": round(statistics.mean(x["turns"] for x in r)),
                     "slow_turns": sum(x["slow_turns"] for x in r),
                     "slowest_ms": max(x["slowest_ms"] for x in r)})
    return {"rows": rows, "total": round(total), "range": round(2 * variance ** 0.5), "slow_turns": slow}


def bot_constants(bot):
    """The bot's 'static final' numbers and booleans, for a settings form: [(name, type, value, comment)]."""
    out = []
    pattern = r"static final (int|long|double|boolean) (\w+) = ([^;]+);(?:\s*//\s*(.*))?"
    for m in re.finditer(pattern, open(bot, encoding="utf-8").read()):
        out.append({"name": m.group(2), "type": m.group(1), "value": m.group(3).strip(),
                    "comment": (m.group(4) or "").strip()})
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bot", default=latest_bot(), help="default: the newest version in ../bots/")
    ap.add_argument("--tests", default="1,2,3,4,5,6,7,8,9,10")
    ap.add_argument("--games", type=int, default=10, help="games per test")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--chase", type=float, default=None,
                    help="make every ghost chase you with this probability, instead of its fitted rule")
    ap.add_argument("--turns", type=int, default=999)
    ap.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 3),
                    help="games at once (too many slows the bots down and changes how they play)")
    ap.add_argument("--set", action="append", default=[], metavar="NAME=VALUE", help="override a bot constant")
    args = ap.parse_args()

    tests = [int(t) for t in args.tests.split(",")]
    results = run_batch(args.bot, args.set, tests, args.games, args.seed, args.chase, args.turns, args.jobs)
    s = summarize(results, tests)

    ghosts = f"all chase {args.chase}" if args.chase is not None else "fitted ghosts"
    print(f"bot {os.path.basename(args.bot)} {' '.join(args.set)} | {ghosts} | {args.games} games per test")
    print(" test  mean score  (min-max)   survived  mean turns  turns >100 ms (slowest)")
    for r in s["rows"]:
        print(f" {r['test']:>4}  {r['mean']:>10}  ({r['min']}-{r['max']})  {r['survived']:>4}/{r['games']:<3}"
              f"  {r['turns']:>10}  {r['slow_turns']:>5} ({r['slowest_ms']} ms)")
    print(f" total {s['total']}  (+/- {s['range']}, 95% range of the mean)  turns over 100 ms: {s['slow_turns']}")


if __name__ == "__main__":
    main()
