"""Case study of the catches: replay caught games, classify each catch, and test the "escape" check.

At a turn, an escape exists if some sequence of my moves (any first move, then branching only at junctions, never
turning back in a corridor) survives the next HORIZON turns against ghosts that move exactly by the rule (their
phase's target, straight line, no wrapping, ties up/left/down/right, never back; waiting ghosts leave at their
release_cells). For each catch: the last turn an escape existed (the point of no return) and how many turns before
the catch that was. For turns of games that survived: how often the check says "no escape" (false alarms).

usage: python casestudy.py --worker "big500 big-v23.java " --games 120
"""
import argparse, collections, json, multiprocessing as mp, os, statistics as st, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import simulate

D = [(0, -1), (1, 0), (0, 1), (-1, 0)]   # up, right, down, left
TIE = [0, 3, 2, 1]                        # tie rank of up, right, down, left
HORIZON = 15
MAZES = simulate.load_mazes()


class Model:
    def __init__(self, maze):
        self.W, self.H = maze["width"], maze["height"]
        self.walls = {(x, y) for y, row in enumerate(maze["rows"]) for x, c in enumerate(row) if c == "#"}
        self.beh = maze["behaviour"]
        self.release = {int(k): v for k, v in maze.get("release_cells", {}).items()}
        self.start = tuple(maze["me"])

    def nb(self, c, d):
        return ((c[0] + D[d][0]) % self.W, (c[1] + D[d][1]) % self.H)

    def free_dirs(self, c):
        return [d for d in range(4) if self.nb(c, d) not in self.walls]

    def ghost_step(self, g, pos, prev, turn, me, step, eaten):
        """The rule's move (deterministic: always the move towards the target)."""
        if g in self.release and eaten < self.release[g]:
            return pos
        opts = [self.nb(pos, d) for d in range(4) if self.nb(pos, d) not in self.walls]
        fwd = [o for o in opts if o != prev] or opts
        if not fwd:
            return pos
        ph = self.beh[str(g)]["mix"]["early" if turn < 50 else "mid" if turn < 150 else "late"]
        t = ph["target"]
        if t == "me":
            t = me
        elif t == "ahead":
            t = (me[0] + 2 * step[0], me[1] + 2 * step[1])
        def key(o):
            d = next(d for d in range(4) if self.nb(pos, d) == o)
            return ((o[0] - t[0]) ** 2 + (o[1] - t[1]) ** 2, TIE.index(d))
        return min(fwd, key=key)


def escape(m, turn, me, before, ghosts, prev, eaten_set, depth=0, came=None, budget=None):
    """True if some move sequence survives HORIZON turns from here (DFS, junction branching)."""
    if depth == HORIZON:
        return True
    budget[0] -= 1
    if budget[0] < 0:
        return True   # too big to search: count it as an escape (no false alarm from the cap)
    dirs = m.free_dirs(me)
    if depth == 0:
        moves = dirs + [None]   # first move: anything, staying too
    else:
        back = (came + 2) % 4 if came is not None else None
        moves = [d for d in dirs if d != back] or dirs
    step = (me[0] - before[0], me[1] - before[1]) if before and abs(me[0] - before[0]) + abs(me[1] - before[1]) == 1 else (0, 0)
    for d in moves:
        to = me if d is None else m.nb(me, d)
        eaten = len(eaten_set) + (1 if to not in eaten_set and to != m.start else 0)
        ng = [m.ghost_step(g, ghosts[g], prev[g], turn, me, step, len(eaten_set)) for g in range(len(ghosts))]
        if any(n == to or (o == to and n == me) for n, o in zip(ng, ghosts)):
            continue
        added = to not in eaten_set and to != m.start
        if added:
            eaten_set.add(to)
        ok = escape(m, turn + 1, to, me, ng, ghosts, eaten_set, depth + 1, d if d is not None else came, budget)
        if added:
            eaten_set.discard(to)
        if ok:
            return True
    return False


def replay(g):
    maze = MAZES[str(g["test"])]
    r = simulate.play(None, maze, g["seed"], None, 999, record=True, moves=g["moves"])
    return maze, r["frames"]


def states(maze, frames):
    """Per turn: (turn, me, before, ghosts, previous ghost cells, eaten set)."""
    out, eaten, before = [], set(), None
    prev = [None] * len(maze["ghosts"])
    for i, f in enumerate(frames):
        me = tuple(f["me"])
        ghosts = [tuple(x) for x in f["ghosts"]]
        out.append((i + 1, me, before, ghosts, list(prev), set(eaten)))
        if i + 1 < len(frames):
            nxt = [tuple(x) for x in frames[i + 1]["ghosts"]]
            prev = [p if n == c else c for p, c, n in zip(prev, ghosts, nxt)]
            nme = tuple(frames[i + 1]["me"])
            if nme != me or i == 0:
                if nme != tuple(maze["me"]):
                    eaten.add(nme)
        before = me
    return out


def check(maze, s):
    m = Model(maze)
    turn, me, before, ghosts, prev, eaten = s
    return escape(m, turn, me, before, ghosts, prev, set(eaten), budget=[20000])


def kind(maze, frames):
    m = Model(maze)
    last = frames[-1]
    me = tuple(last["me"])
    deg = len(m.free_dirs(me))
    return "dead end" if deg == 1 else "corridor" if deg == 2 else "junction"


def study_caught(g):
    maze, frames = replay(g)
    st_ = states(maze, frames)
    n = len(st_)
    flags = {}
    for back in range(1, 31):
        i = n - back
        if i < 0:
            break
        flags[back] = check(maze, st_[i])
    # point of no return: the smallest 'back' with an escape
    ret = next((b for b in sorted(flags) if flags[b]), None)
    return {"test": g["test"], "turn": n, "kind": kind(maze, frames), "no_return": ret,
            "flags": [flags[b] for b in sorted(flags)]}


def study_alive(g):
    maze, frames = replay(g)
    st_ = states(maze, frames)
    picks = st_[60::30]
    return {"test": g["test"], "alarms": sum(not check(maze, s) for s in picks), "checked": len(picks)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--worker", default="big500 big-v23.java ")
    ap.add_argument("--games", type=int, default=120)
    args = ap.parse_args()
    games = [json.loads(l) for l in open(os.path.join(HERE, "runs", "games-compare.jsonl"))]
    games = [g for g in games if g["worker"] == args.worker]
    caught = [g for g in games if g["caught"]][:args.games]
    alive = [g for g in games if not g["caught"]][:40]
    with mp.Pool(6) as pool:
        c = pool.map(study_caught, caught)
        a = pool.map(study_alive, alive)
    json.dump({"caught": c, "alive": a}, open(os.path.join(HERE, "runs", "casestudy.json"), "w"))
    print(f"{len(c)} catches")
    print("kind of cell where caught:", dict(collections.Counter(x["kind"] for x in c)))
    nr = [x["no_return"] for x in c]
    print("point of no return, turns before the catch:", dict(sorted(collections.Counter(
        "none in 30" if v is None else v for v in nr).items(), key=lambda kv: (isinstance(kv[0], str), kv[0]))))
    known = [v for v in nr if v is not None]
    if known:
        print(f"  median {st.median(known)}, mean {st.mean(known):.1f}")
    # does the check say 'no escape' continuously from the point of no return? (stable warning)
    unstable = sum(1 for x in c if x["no_return"] and any(x["flags"][x["no_return"]:]) is False)
    al, ck = sum(x["alarms"] for x in a), sum(x["checked"] for x in a)
    print(f"false alarms in games that survived: {al} of {ck} turns checked ({100 * al / max(1, ck):.1f}%)")


if __name__ == "__main__":
    main()
