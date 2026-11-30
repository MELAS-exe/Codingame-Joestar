"""The ghosts' timer: turn by turn, does a ghost at a junction chase (its chase rule) or head for its scatter corner?
Only junctions where the two would differ count. One line per level (L1, L2, L3 from the test names).
S = corner, C = chase, ? = mixed, . = no data.

usage: python ghost_schedule.py [--to 280]"""
import argparse, collections
import ghost_study as G

CLYDES = {(4, 0), (5, 0), (6, 0), (7, 0), (8, 0), (9, 0), (3, 3), (10, 1)}
LEVEL = {1: "L1", 2: "L1", 4: "L1", 6: "L1", 8: "L1", 5: "L2", 9: "L2", 10: "L2", 3: "L3", 7: "L3"}


def chase_target(x):
    m, me, p = x["maze"], x["me"], x["pos"]
    if (x["test"], x["ghost"]) in CLYDES:
        return me if (p[0] - me[0]) ** 2 + (p[1] - me[1]) ** 2 > 16 else (0, m.H - 1)
    return me


CORNER_IN = (1, 2)   # a ghost's scatter target: 1 cell in from its corner horizontally, 2 vertically (99% fit)


def corners(m):
    ix, iy = CORNER_IN
    return {"TL": (ix, iy), "TR": (m.W - 1 - ix, iy), "BL": (ix, m.H - 1 - iy), "BR": (m.W - 1 - ix, m.H - 1 - iy)}


def scatter_corners(dec):
    """Each ghost's corner: the one that best explains its choices before turn 20."""
    out = {}
    for key in set((x["test"], x["ghost"]) for x in dec):
        sc = collections.Counter()
        for x in dec:
            if (x["test"], x["ghost"]) == key and (x["turn"] < 21 or 32 <= x["turn"] < 52):
                for n, c in corners(x["maze"]).items():
                    sc[n] += G.pick(x["maze"], x["pos"], x["options"], c) == x["went"]
        if sc:
            out[key] = sc.most_common(1)[0][0]
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--to", type=int, default=280)
    args = ap.parse_args()
    dec = G.decisions(G.load())
    bc = scatter_corners(dec)
    print("scatter corners:", dict(sorted(bc.items())))
    tl = collections.defaultdict(collections.Counter)
    for x in dec:
        key = (x["test"], x["ghost"])
        if key not in bc or key == (4, 1):
            continue
        m = x["maze"]
        a = G.pick(m, x["pos"], x["options"], chase_target(x))
        b = G.pick(m, x["pos"], x["options"], corners(m)[bc[key]])
        if a == b:
            continue
        c = tl[(LEVEL[x["test"]], x["turn"])]
        c["n"] += 1
        c["c"] += x["went"] == a
    for lv in ("L1", "L2", "L3"):
        line = []
        for t in range(1, args.to + 1):
            c = tl[(lv, t)]
            line.append("." if not c["n"] else "C" if c["c"] / c["n"] > .8 else "S" if c["c"] / c["n"] < .2 else "?")
        s = "".join(line)
        print(lv)
        for i in range(0, len(s), 70):
            print(f"{i + 1:4}: {s[i:i + 70]}")


if __name__ == "__main__":
    main()
