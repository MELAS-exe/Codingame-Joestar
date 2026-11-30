"""Catch patterns: why the bot gets caught, from simulated games with the exact ghosts.

1. play: a logging copy of a bot (prints RULES: what it believes about each ghost) plays N games per test; every
   game is saved with its frames, the bot's safety verdict and its beliefs (runs/patterns-games.jsonl).
2. analyse: for every catch, the point of no return (the last turn some move sequence escapes for HORIZON turns
   against the exact ghosts), and what made the bot take the fatal move: the phase and mode switches, the ghosts
   that closed the trap (their true kind and what the bot believed), the fatal move, the bot's verdict. Catches
   are grouped into patterns (runs/patterns.json), which the web interface shows (Patterns tab).

usage: python patterns.py play --bot ../bots/Player_v31.java --games 10
       python patterns.py analyse
"""
import argparse, collections, concurrent.futures, json, os, re, shutil, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import simulate, maze_graph
from exact_model import Exact

GAMES = os.path.join(HERE, "runs", "patterns-games.jsonl")
OUT = os.path.join(HERE, "runs", "patterns.json")
HORIZON = 15
CORNERS = ["TL", "TR", "BL", "BR"]
RULES = ["me", "ahead1", "ahead2", "ahead3", "clyde"]
RULES_LINE = '''
            { StringBuilder rb = new StringBuilder("RULES");
              for (int g = 0; g < ghostCount; g++) rb.append(" ").append(ghostCorner[g]).append("/").append(ghostRule[g]).append(confident(g, turnNow) ? "c" : "u");
              System.err.println(rb); }'''


def play(args):
    src = open(args.bot, encoding="utf-8").read()
    anchor = '            System.err.println("turn " + count + ", me: " + myX + " " + myY);'
    assert anchor in src
    src = src.replace(anchor, anchor + RULES_LINE)
    tmp = tempfile.mkdtemp(prefix="pat-")
    path = os.path.join(tmp, "Bot.java")
    open(path, "w", encoding="utf-8").write(src)
    classdir = os.path.join(tmp, "c")
    os.makedirs(classdir)
    simulate.compile_bot(path, ["SAFETY_NS=100_000_000_000L"], classdir)
    mazes = simulate.load_mazes()
    label = args.label or os.path.basename(args.bot)

    def one(test, seed):
        # keep the bot's messages: RULES lines go with the frames
        log = os.path.join(tmp, f"err-{test}-{seed}.txt")
        f = open(log, "w+", encoding="utf-8")
        real = simulate.tempfile.TemporaryFile
        r = simulate.play(classdir, mazes[str(test)], seed, None, 999, record=True, err_file=f)
        rules = [l.split()[1:] for l in open(log, encoding="utf-8") if l.startswith("RULES")]
        for fr, ru in zip(r["frames"], rules):
            fr["rules"] = ru
        return test, seed, r

    work = [(t, args.seed * 100000 + t * 1000 + k) for t in range(1, 11) for k in range(args.games)]
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool, open(GAMES, "a") as out:
        for test, seed, r in pool.map(lambda w: one(*w), work):
            frames = [{k: f.get(k) for k in ("me", "ghosts", "move", "safety", "rules", "escape")} for f in r["frames"]]
            out.write(json.dumps({"label": label, "test": test, "seed": seed, "score": r["score"], "turns": r["turns"],
                                  "caught": r["caught"], "cleared": r.get("cleared"), "moves": r["moves"],
                                  "frames": frames}) + "\n")
    shutil.rmtree(tmp, ignore_errors=True)


def escape(ex, turn, me, before, ghosts, prev, eaten, depth=0, came=None, budget=None, first=None):
    """Does some move sequence survive HORIZON turns from here against the exact ghosts? (any first move, then
    branching at junctions, never back in a corridor)"""
    if depth == HORIZON:
        return True
    budget[0] -= 1
    if budget[0] < 0:
        return True
    step = next((d for d in maze_graph.D if ((before[0] + d[0]) % ex.W, (before[1] + d[1]) % ex.H) == me), (0, 0)) if before else (0, 0)
    ng = ex.step_ghosts(turn, ghosts, prev, me, step, len(eaten))
    dirs = [d for d in range(4) if ex.free(ex.nb(me, d))]
    if depth == 0:
        moves = [first] if first is not None else dirs + [None]
    else:
        back = (came + 2) % 4 if came is not None else None
        moves = [d for d in dirs if d != back] or dirs
    for d in moves:
        to = me if d is None else ex.nb(me, d)
        if any(n == to or (o == to and n == me) for n, o in zip(ng, ghosts)):
            continue
        added = to not in eaten and to != ex.start
        if added:
            eaten.add(to)
        nprev = [o if n != o else p for o, n, p in zip(ghosts, ng, prev)]
        ok = escape(ex, turn + 1, to, me, ng, nprev, eaten, depth + 1, d if d is not None else came, budget)
        if added:
            eaten.discard(to)
        if ok:
            return True
    return False


def states(ex, frames):
    out, eaten, before = [], set(), None
    prev = [None] * len(frames[0]["ghosts"])
    for i, f in enumerate(frames):
        me = tuple(f["me"])
        ghosts = [tuple(x) for x in f["ghosts"]]
        out.append((i + 1, me, before, ghosts, list(prev), set(eaten)))
        if i + 1 < len(frames):
            nxt = [tuple(x) for x in frames[i + 1]["ghosts"]]
            prev = [p if n == c else c for p, c, n in zip(prev, ghosts, nxt)]
            nme = tuple(frames[i + 1]["me"])
            if nme != me and nme != ex.start:
                eaten.add(nme)
        before = me
    return out


def belief(tok):
    c, rest = tok.split("/")
    return CORNERS[int(c)], RULES[int(rest[:-1])], rest[-1] == "c"


def pattern_name(cause, wrong_detail, who):
    if cause == "wrong ghost model":
        conf = sorted({f"{w['truth'] or 'the odd ghost of test 4'} taken for {w['believed']}" for w in wrong_detail})
        return "Wrong ghost model: " + ", ".join(conf)
    return f"{cause[0].upper()}{cause[1:]}: {who}"


def analyse_game(g):
    ex = Exact(g["test"])
    graph = maze_graph.Graph(ex.m["rows"])
    frames = g["frames"]
    st = states(ex, frames)
    n = len(st) - 1   # st[n] = the final positions (caught)
    # the point of no return: the last state (before the catch) with an escape
    nr = None
    for i in range(n - 1, max(-1, n - 40), -1):
        if escape(ex, *st[i], budget=[30000]):
            nr = i
            break
    if nr is None:
        return {"test": g["test"], "seed": g["seed"], "label": g["label"], "turn": n, "no_return": None,
                "pattern": "no escape in the last 40 turns"}
    turn, me, before, ghosts, prev, eaten = st[nr]
    fatal = frames[nr]["move"]
    nxt = tuple(frames[nr + 1]["me"])
    # the ghosts that closed the trap: those within 6 steps of me at the catch
    final_me = tuple(frames[n]["me"]) if n < len(frames) else nxt
    dist_end = graph.bfs(tuple(frames[n - 1]["me"]))
    closers = [k for k, gp in enumerate(frames[n - 1]["ghosts"]) if dist_end.get(tuple(gp), 99) <= 6]
    kinds_true = sorted({ex.kind(k, turn + 3) for k in closers})
    rules = frames[nr].get("rules") or []
    wrong, wrong_detail = [], []
    for k in closers:
        if k < len(rules):
            corner, rule, sure = belief(rules[k])
            truth = ex.ghosts.get(str(k), {})
            mode = "scatter" if ex.scatter(turn) else "chase"
            right = corner == truth.get("corner") if mode == "scatter" else rule == truth.get("rule")
            if not right:
                wrong.append(k)
                wrong_detail.append({"ghost": k, "mode": mode, "sure": sure,
                                     "believed": corner if mode == "scatter" else rule,
                                     "truth": truth.get("corner") if mode == "scatter" else truth.get("rule")})
    switch_soon = any(turn <= s < turn + HORIZON for s in ex.switch)
    into_chase = any(turn <= s < turn + HORIZON and not ex.scatter(s) for s in ex.switch)
    w = graph.where.get(nxt, ("?",))
    place = "junction" if w[0] == "node" else "corridor"
    safety = (frames[nr].get("safety") or "?").split("+")[0]
    # the pattern: what the bot got wrong
    if wrong:
        cause = "wrong ghost model"
    elif into_chase:
        cause = "chase starts during the trap"
    elif safety in ("trapped", "none", "v3"):
        cause = "no safe move left (decided earlier)"
    else:
        cause = "model right, search said safe"
    who = "+".join(sorted(ex.kind(k, turn + 3) for k in closers)) or "?"
    return {"test": g["test"], "seed": g["seed"], "label": g["label"], "turn": n, "no_return": turn,
            "turns_before": n - turn, "fatal_move": fatal, "place": place, "safety": safety,
            "closers": closers, "kinds": who, "wrong": wrong, "wrong_detail": wrong_detail,
            "frame": nr, "switch_soon": switch_soon,
            "cause": cause, "pattern": pattern_name(cause, wrong_detail, who)}


def analyse(args):
    games = [json.loads(l) for l in open(GAMES)]
    caught = [g for g in games if g["caught"] and (not args.label or g["label"] == args.label)]
    with concurrent.futures.ProcessPoolExecutor(args.jobs) as pool:
        res = list(pool.map(analyse_game, caught))
    by = collections.defaultdict(list)
    for r in res:
        by[r["pattern"]].append(r)
    causes = collections.Counter(r.get("cause", r["pattern"]) for r in res)
    print(f"{len(res)} catches")
    print("causes:", dict(causes.most_common()))
    for p, rs in sorted(by.items(), key=lambda kv: -len(kv[1]))[:15]:
        tb = sorted(r.get("turns_before") or 0 for r in rs)
        print(f"  {len(rs):3}  {p}   (point of no return a median {tb[len(tb) // 2]} turns before)")
    json.dump({"catches": res, "games": len(games)}, open(OUT, "w"))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("what", choices=["play", "analyse"])
    ap.add_argument("--bot", default=os.path.join(HERE, "..", "bots", "Player_v31.java"))
    ap.add_argument("--games", type=int, default=10)
    ap.add_argument("--seed", type=int, default=7)
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--label", default=None)
    args = ap.parse_args()
    play(args) if args.what == "play" else analyse(args)


if __name__ == "__main__":
    main()
