"""How long the simulator's ghosts stay identical to the real ones, replaying my real moves (noise off)."""
import os
os.environ["SIM_NOISE"] = "0"
import collections, ghost_study as G, simulate
M = simulate.load_mazes()
STEP = {(0, -1): "C", (1, 0): "A", (0, 1): "D", (-1, 0): "E", (0, 0): "B"}
res = collections.defaultdict(list)
firsts = []
for g in G.load():
    m = M[str(g["test"])]; W, H = m["width"], m["height"]; T = g["turns"]
    if T[0]["me"] != tuple(m["me"]) or len(T[0]["ghosts"]) != len(m["ghosts"]):
        continue
    moves = "".join(STEP.get((((T[i + 1]["me"][0] - T[i]["me"][0] + 1) % W) - 1,
                             ((T[i + 1]["me"][1] - T[i]["me"][1] + 1) % H) - 1), "B") for i in range(len(T) - 1))
    fr = simulate.play(None, m, 1, None, 999, record=True, moves=moves)["frames"]
    n = min(len(fr), len(T))
    first = next((i for i in range(n) if [tuple(x) for x in fr[i]["ghosts"]] != T[i]["ghosts"]), n)
    res[g["test"]].append((first, n))
    if first < n:
        firsts.append((g["test"], g["file"], first + 1, T[first - 1]["ghosts"], T[first]["ghosts"], [tuple(x) for x in fr[first]["ghosts"]]))
for t in sorted(res):
    v = res[t]
    full = sum(f == n for f, n in v)
    med = sorted(f for f, n in v)[len(v) // 2]
    print(f"test {t:2}: identical until turn (median) {med:4}, whole game identical in {full} of {len(v)}")
import json
json.dump(firsts, open("runs/replay-divergences.json", "w"))
