"""All ranking games of a submission: where the losses come from.

  python outils/loss_study.py <submission_id>      (games from outils/battles.py fetch <id>)

Per game: result, opponent rank, map size, seat, turn-1 spread, bridge (a planet 2 steps from both starts) and
whether a planet next to it held 5 after our turn 1, planet gap at turns 5 / 10 / 20 / end, erosion, timeouts.
Then: losses grouped by phase where the gap opened, by map size, by opponent rank, by seat, by bridge opening.
"""
import glob
import json
import os
import sys
from collections import defaultdict, deque

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from fit_weights import game_of   # noqa: E402
from rules_check import owner, parse_act, step   # noqa: E402


def bfs(n, adj, s):
    d = [99] * n
    d[s] = 0
    q = deque([s])
    while q:
        x = q.popleft()
        for y in adj[x]:
            if d[y] > d[x] + 1:
                d[y] = d[x] + 1
                q.append(y)
    return d


def one(n, edges, s0, s1, outs):
    adj = [[] for _ in range(n)]
    for a, b in edges:
        adj[a].append(b)
        adj[b].append(a)
    da, db = bfs(n, adj, s0), bfs(n, adj, s1)
    bridges = [b for b in range(n) if da[b] == 2 and db[b] == 2]
    my, ot, mt, tt = [0] * n, [0] * n, [5] * n, [5] * n
    my[s0], mt[s0], ot[s1], tt[s1] = 5, 4, 5, 4
    r = {"gap": {}, "ero": 0, "turns": 0}
    a1 = parse_act(outs[0]) if outs else []
    r["t1spread"] = len(a1) > 5 and a1[5] is not None
    for t in range(0, len(outs) - 1, 2):
        a0, b0 = parse_act(outs[t]), parse_act(outs[t + 1])
        own = [owner(my[i], ot[i]) for i in range(n)]
        st = [[my[i], mt[i], ot[i], tt[i], 1 if mt[i] > 0 and (my[i] > 0 or any(own[j] == 1 for j in adj[i])) else 0]
              for i in range(n)]
        before = sum(my) + 5
        new, _ = step(n, adj, st, a0, b0, own, False, None)
        my, mt, ot, tt = ([x[k] for x in new] for k in range(4))
        T = t // 2 + 1
        own = [owner(my[i], ot[i]) for i in range(n)]
        if T == 1:
            r["bridge"] = bool(bridges)
            r["bridge_ready"] = any(my[p] >= 5 for b in bridges for p in adj[b] if da[p] == 1)
        if T in (5, 10, 20):
            r["gap"][T] = own.count(1) - own.count(-1)
        r["turns"] = T
    own = [owner(my[i], ot[i]) for i in range(n)]
    r["gap"]["end"] = own.count(1) - own.count(-1)
    return r


def main():
    sub = sys.argv[1]
    folder = os.path.join(HERE, "..", "logs", f"battles_{sub}")
    board = {}
    try:
        for row in json.load(open(os.path.join(folder, "_leaderboard.json"), encoding="utf-8")):
            board[row.get("agent_id")] = row.get("rank")
            board[row.get("nickname")] = row.get("rank")
    except Exception:
        pass
    rows = []
    for f in sorted(glob.glob(os.path.join(folder, "*.json"))):
        if os.path.basename(f).startswith("_"):
            continue
        d = json.load(open(f, encoding="utf-8"))
        g = game_of(d)
        if not g:
            continue
        n, edges, s0, s1, outs, diff = g
        r = one(n, edges, s0, s1, outs)
        r.update(n=n, diff=diff, seat=d.get("seat"), opp=d.get("opponent"),
                 rank=board.get(d.get("opp_agent"), board.get(d.get("opponent"))),
                 timeout=d.get("turns_us", 0) < d.get("turns_them", 0))
        rows.append(r)
    W = sum(r["diff"] > 0 for r in rows)
    L = sum(r["diff"] < 0 for r in rows)
    print(f"{len(rows)} games: {W} W / {len(rows) - W - L} D / {L} L, planets {sum(r['diff'] for r in rows):+.0f}")
    print(f"timeouts (we stopped before them): {sum(r['timeout'] for r in rows)}")

    def group(name, key):
        g = defaultdict(list)
        for r in rows:
            g[key(r)].append(r)
        print(f"\n{name}")
        for k in sorted(g, key=str):
            v = g[k]
            w = sum(r["diff"] > 0 for r in v)
            l = sum(r["diff"] < 0 for r in v)
            print(f"  {str(k):28s} {len(v):3d} games  {w:3d} W {l:3d} L  planets {sum(r['diff'] for r in v):+5.0f}"
                  f"  ({sum(r['diff'] for r in v) / len(v):+.2f} / game)")

    def phase(r):
        if r["diff"] >= 0:
            return "not a loss"
        g10 = r["gap"].get(10, r["gap"]["end"])
        g20 = r["gap"].get(20, r["gap"]["end"])
        if g10 <= -3:
            return "a. behind by turn 10"
        if g20 <= -3:
            return "b. falls behind turns 10-20"
        return "c. falls behind after turn 20"

    group("Losses by the phase where the gap opened (gap <= -3)", phase)
    group("By map size", lambda r: "small <= 30" if r["n"] <= 30 else ("medium 31-60" if r["n"] <= 60 else "large > 60"))
    group("By opponent rank", lambda r: "?" if r["rank"] is None else
          ("top 10" if r["rank"] <= 10 else "11-30" if r["rank"] <= 30 else "31-100" if r["rank"] <= 100 else "> 100"))
    group("By seat", lambda r: f"seat {r['seat']}")
    group("Bridge opening (planet 2 steps from both starts)",
          lambda r: "no bridge" if not r.get("bridge") else ("bridge, stack ready" if r.get("bridge_ready")
                                                             else "bridge, NO stack next to it"))
    group("Turn-1 spread", lambda r: "spread" if r["t1spread"] else "no spread")
    print("\nWorst losses:")
    for r in sorted(rows, key=lambda r: r["diff"])[:12]:
        print(f"  {r['diff']:+4.0f} vs {r['opp']} (rank {r['rank']}), {r['n']} planets, gap t5/t10/t20/end "
              f"{r['gap'].get(5)}/{r['gap'].get(10)}/{r['gap'].get(20)}/{r['gap']['end']}, bridge "
              f"{'-' if not r.get('bridge') else ('ready' if r.get('bridge_ready') else 'NOT ready')}")


if __name__ == "__main__":
    main()
