"""How a player deals with ghosts up close: every encounter (a ghost comes within 3 steps of walking, until it is
more than 5 away again) in a set of saved games, classified by the relative motion when it starts and by how it ends.

Relative motion, from my last step and the ghost's last step when it comes close:
  chased      the ghost moves the way I do and is behind me (it follows my trail)
  following   the ghost moves the way I do and is ahead of me (I follow it)
  head-on     we move towards each other
  crossing    our moves are perpendicular
  standing    one of us did not move
Resolution (what changed the most during the encounter):
  I turned    I left the line at a junction (my direction changed, the ghost's did not)
  it turned   the ghost left the line on its own (its direction changed, mine did not)
  both turned, I turned back (I reversed), it passed (we crossed paths without either turning), caught

usage: python encounters.py --worker solver --noise 0      (or --worker "v42 normal" --noise 0.02)"""
import argparse, collections, json, os
import simulate
from exact_model import Exact

ap = argparse.ArgumentParser()
ap.add_argument("--worker", default="solver")
ap.add_argument("--noise", type=float, default=0)
ap.add_argument("--since", default="2026-11-28")
ap.add_argument("--examples", type=int, default=0)
args = ap.parse_args()
simulate.EXACT_NOISE = args.noise
M = simulate.load_mazes()
NEAR, FAR = 3, 5   # an encounter: a ghost within NEAR steps (walking), until it is more than FAR away


PATHS = {}


def dist(a, b, W, H):   # walking distance through the maze (cached per maze and cell)
    key = (CUR["test"], a)
    if key not in PATHS:
        PATHS[key] = simulate.bfs(a, CUR["walls"], W, H)
    return PATHS[key].get(b, 99)


CUR = {}


def step(a, b, W, H):
    for d in simulate.D:
        if ((a[0] + d[0]) % W, (a[1] + d[1]) % H) == b:
            return d
    return (0, 0)


games = []
for l in open(os.path.join("runs", "games-compare.jsonl")):
    try:
        g = json.loads(l)
    except ValueError:
        continue
    if g["worker"] == args.worker and g.get("run", "") >= args.since and g["test"] != 4:
        games.append(g)

table = collections.Counter()
by_kind = collections.Counter()
examples = collections.defaultdict(list)
total_turns = 0
for g in games:
    m = M[str(g["test"])]
    ex = Exact(g["test"])
    W, H = m["width"], m["height"]
    CUR["test"], CUR["walls"] = g["test"], {(x, y) for y, row in enumerate(m["rows"]) for x, c in enumerate(row) if c == "#"}
    fr = simulate.play(None, m, g["seed"], None, 999, record=True, moves=g["moves"])["frames"]
    total_turns += len(fr)
    active = {}   # ghost -> encounter start info
    for i in range(1, len(fr)):
        me, me0 = tuple(fr[i]["me"]), tuple(fr[i - 1]["me"])
        for k, gp in enumerate(fr[i]["ghosts"]):
            gp, gp0 = tuple(gp), tuple(fr[i - 1]["ghosts"][k])
            d = dist(me, gp, W, H)
            if k not in active and d <= NEAR:
                ms, gs = step(me0, me, W, H), step(gp0, gp, W, H)
                if ms == (0, 0) or gs == (0, 0):
                    rel = "standing"
                elif ms == gs:
                    # ahead or behind: is the ghost on my side of the move?
                    ahead = dist(((me[0] + ms[0]) % W, (me[1] + ms[1]) % H), gp, W, H) < d
                    rel = "following" if ahead else "chased"
                elif ms == (-gs[0], -gs[1]):
                    rel = "head-on"
                else:
                    rel = "crossing"
                active[k] = {"turn": i + 1, "rel": rel, "ms": ms, "gs": gs, "min": d,
                             "kind": ex.kind(k, i + 1), "i": i}
            elif k in active:
                a = active[k]
                a["min"] = min(a["min"], d)
                if d > FAR or i == len(fr) - 1:
                    # how did it end? compare directions at the end with the start
                    ms, gs = step(me0, me, W, H), step(gp0, gp, W, H)
                    if i == len(fr) - 1 and g.get("caught"):
                        how = "caught"
                    elif ms == (-a["ms"][0], -a["ms"][1]) and a["ms"] != (0, 0):
                        how = "I turned back"
                    elif ms != a["ms"] and gs != a["gs"]:
                        how = "both turned"
                    elif ms != a["ms"]:
                        how = "I turned"
                    elif gs != a["gs"]:
                        how = "it turned"
                    else:
                        how = "it passed"
                    table[(a["rel"], how)] += 1
                    by_kind[(a["kind"], a["rel"])] += 1
                    if len(examples[(a["rel"], how)]) < 3:
                        examples[(a["rel"], how)].append((g["test"], a["turn"], k, a["kind"], a["min"]))
                    del active[k]

enc = sum(table.values())
print(f"{args.worker}: {len(games)} games, {total_turns} turns, {enc} encounters (one per {total_turns / max(1, enc):.1f} turns)")
rels = ["chased", "following", "head-on", "crossing", "standing"]
hows = ["I turned", "it turned", "both turned", "I turned back", "it passed", "caught"]
print(f"{'':10}" + "".join(f"{h:>14}" for h in hows) + f"{'total':>8}")
for r in rels:
    row = [table[(r, h)] for h in hows]
    if sum(row):
        print(f"{r:10}" + "".join(f"{v:>14}" for v in row) + f"{sum(row):>8}")
print("by the ghost's mode/rule when it comes close:")
for kind in sorted({k for k, _ in by_kind}):
    print(f"  {kind:8}", {r: by_kind[(kind, r)] for r in rels if by_kind[(kind, r)]})
if args.examples:
    for key, ex_ in examples.items():
        print(key, ex_)
