"""Where the top players beat us: per-game measures from saved test games (logs/top3/*.json, outils/bench_top.sh).

  python outils/top_study.py [tag]          (tag = version prefix, e.g. v22; default: every log)

For each opponent, averaged over its games, us / them:
- planets at turns 5, 10, 20 and at the end; middle planets (as far from both starts, +-1) at turn 10;
- units at turn 10 and 20, units lost to erosion per turn;
- placements: planets touched per turn, turns with all 5 on one planet, spreads per turn.
"""
import glob
import json
import os
import sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from rules_check import owner, parse_act, step   # noqa: E402
from fit_weights import game_of   # noqa: E402


def bfs(n, adj, s):
    d = [99] * n
    d[s] = 0
    q = [s]
    for x in q:
        for y in adj[x]:
            if d[y] > d[x] + 1:
                d[y] = d[x] + 1
                q.append(y)
    return d


def study(n, edges, s0, s1, outs):
    adj = [[] for _ in range(n)]
    for a, b in edges:
        adj[a].append(b)
        adj[b].append(a)
    d0, d1 = bfs(n, adj, s0), bfs(n, adj, s1)
    mid = [i for i in range(n) if abs(d0[i] - d1[i]) <= 1]
    my, ot, mt, tt = [0] * n, [0] * n, [5] * n, [5] * n
    my[s0], mt[s0], ot[s1], tt[s1] = 5, 4, 5, 4
    m = defaultdict(lambda: [0.0, 0.0])
    T = 0
    for t in range(0, len(outs) - 1, 2):
        a0, a1 = parse_act(outs[t]), parse_act(outs[t + 1])
        for side, a in ((0, a0), (1, a1)):
            pl = [p for p in a[:5] if p is not None]
            m["placed planets / turn"][side] += len(set(pl))
            m["all 5 on one planet (share of turns)"][side] += 1 if len(set(pl)) == 1 else 0
            m["spreads / turn"][side] += 1 if len(a) > 5 and a[5] is not None else 0
        own = [owner(my[i], ot[i]) for i in range(n)]
        st = [[my[i], mt[i], ot[i], tt[i], 1 if mt[i] > 0 and (my[i] > 0 or any(own[j] == 1 for j in adj[i])) else 0]
              for i in range(n)]
        # erosion: units before attrition = same step without the attrition part; measure it by the drop
        new, own2 = step(n, adj, st, a0, a1, own, False, None)
        nm, nmt, no, ntt = ([x[k] for x in new] for k in range(4))
        # recompute the pre-attrition units to count erosion losses
        pre_m, pre_o = list(my), list(ot)
        can_o = [tt[i] > 0 and (ot[i] > 0 or any(own[j] == -1 for j in adj[i])) for i in range(n)]
        for acts, units, can in ((a0, pre_m, [s[4] == 1 for s in st]), (a1, pre_o, can_o)):
            for p in acts[:5]:
                if p is not None and 0 <= p < n and can[p]:
                    units[p] += 1
        for acts, units in ((a0, pre_m), (a1, pre_o)):
            s = acts[5] if len(acts) > 5 else None
            if s is not None and 0 <= s < n and units[s] >= 5:
                units[s] -= 5
                for j in adj[s]:
                    units[j] += 1
        m["units lost to erosion / turn"][0] += max(0, sum(pre_m) - sum(nm))
        m["units lost to erosion / turn"][1] += max(0, sum(pre_o) - sum(no))
        my, mt, ot, tt = nm, nmt, no, ntt
        T = t // 2 + 1
        own = [owner(my[i], ot[i]) for i in range(n)]
        for k in (5, 10, 20):
            if T == k:
                m[f"planets turn {k}"] = [own.count(1), own.count(-1)]
                m[f"units turn {k}"] = [sum(my), sum(ot)] if k != 5 else m[f"units turn {k}"]
        if T == 10:
            m["middle planets turn 10"] = [sum(own[i] == 1 for i in mid), sum(own[i] == -1 for i in mid)]
    own = [owner(my[i], ot[i]) for i in range(n)]
    m["planets end"] = [own.count(1), own.count(-1)]
    for k in ("placed planets / turn", "all 5 on one planet (share of turns)", "spreads / turn",
              "units lost to erosion / turn"):
        m[k] = [v / max(1, T) for v in m[k]]
    m.pop("units turn 5", None)
    return m


def main():
    tag = sys.argv[1] if len(sys.argv) > 1 else ""
    per = defaultdict(list)
    for f in sorted(glob.glob(os.path.join(HERE, "..", "logs", "top3", f"{tag}*.json"))):
        d = json.load(open(f, encoding="utf-8"))
        g = game_of(d)
        if not g:
            continue
        n, edges, s0, s1, outs, diff = g
        nick = os.path.basename(f).split("_")[1]
        per[nick].append((os.path.basename(f), diff, study(n, edges, s0, s1, outs)))
    for nick, games in per.items():
        print(f"\n== {nick}: {len(games)} games, total {int(sum(g[1] for g in games)):+d} "
              f"({', '.join(f'{g[0].split(chr(95))[-1][:-5]}:{int(g[1]):+d}' for g in games)})")
        keys = list(games[0][2].keys())
        for k in keys:
            vals = [g[2][k] for g in games if k in g[2]]
            a = sum(v[0] for v in vals) / len(vals)
            b = sum(v[1] for v in vals) / len(vals)
            print(f"  {k:38s} us {a:6.2f}   them {b:6.2f}")


if __name__ == "__main__":
    main()
