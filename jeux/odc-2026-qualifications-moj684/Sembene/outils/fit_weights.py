"""Fits the multipliers of the score parts of Player_v23 on real games (Texel tuning: predict who wins).

  python outils/fit_weights.py <feat.exe> [logs folder]

feat.exe = Player_v23 compiled normally; run with FEAT=1 it prints the 14 score parts of each position it is given.
Each saved game (logs/**/*.json, test games and ranking games) is rebuilt turn by turn with rules_check.step, every
position is scored from both sides, and a logistic regression on the parts predicts the final winner.
Prints the fitted multipliers (relative to part 0, planet control) and the log-loss with all multipliers at 1.
"""
import glob
import json
import os
import subprocess
import sys

import math
import random

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from rules_check import owner, parse_act, step   # noqa: E402
import battles   # noqa: E402

NAMES = ["control", "units", "tolerance", "compact", "stranded", "free", "margins", "spread", "reach", "territory",
         "lock", "gateway", "neighbours", "off"]


def game_of(d):
    mapline = ""
    if "agents" in d:
        me = next((a["index"] for a in d["agents"] if a.get("me") or a.get("agent_id") == -1), None)
        mapline = next((l for f in d.get("frames", []) if str(f.get("agent")) == str(me)
                        for l in f.get("stderr", "").splitlines() if l.startswith("MAP ")), "")
        try:
            d = battles.normalize(d)
        except StopIteration:
            return None
    fr = d.get("frames", [])
    if not mapline:   # normalized logs keep the MAP line in our first stderr
        mapline = next((l for f in fr if f.get("agent") == 0 for l in f.get("stderr", "").splitlines()
                        if l.startswith("MAP ")), "")
    if not d.get("scores"):
        return None
    if mapline:   # alioukun / simply_ablaye bots: "MAP n e a b a b ... sa sb"
        t = list(map(int, mapline.split()[1:]))
        n, e = t[0], t[1]
        edges = [(t[2 + 2 * k], t[3 + 2 * k]) for k in range(e)]
        s0, s1 = t[2 + 2 * e], t[3 + 2 * e]
    else:
        err = next((f.get("stderr", "") for f in fr if f.get("agent") == 0 and "G " in f.get("stderr", "")), "")
        g = [l for l in err.splitlines() if l.startswith("G ")]
        p = [l for l in err.splitlines() if l.startswith("P ")]
        if not g or not p:
            return None
        parts = g[0].split()
        n = int(parts[1])
        edges = [tuple(map(int, e.split("-"))) for e in parts[2:]]
        s0, s1 = map(int, p[0].split()[1:3])
    outs = [f["stdout"] for f in fr if "stdout" in f]
    sc = d["scores"]
    return n, edges, s0, s1, outs, sc[0] - sc[1]


def positions(n, edges, s0, s1, outs):
    adj = [[] for _ in range(n)]
    for a, b in edges:
        adj[a].append(b)
        adj[b].append(a)
    my, ot, mt, tt = [0] * n, [0] * n, [5] * n, [5] * n
    my[s0], mt[s0], ot[s1], tt[s1] = 5, 4, 5, 4
    res = []
    for t in range(0, len(outs) - 1, 2):
        a0, a1 = parse_act(outs[t]), parse_act(outs[t + 1])
        own = [owner(my[i], ot[i]) for i in range(n)]
        st = [[my[i], mt[i], ot[i], tt[i], 1 if mt[i] > 0 and (my[i] > 0 or any(own[j] == 1 for j in adj[i])) else 0]
              for i in range(n)]
        new, _ = step(n, adj, st, a0, a1, own, False, None)
        my, mt, ot, tt = ([x[k] for x in new] for k in range(4))
        turns_left = n - (t // 2 + 2)
        if turns_left >= 2:
            res.append((turns_left, list(my), list(mt), list(ot), list(tt)))
    return adj, res


def feats(exe, n, edges, s0, s1, pos, swap):
    lines = [f"{n} {len(edges)}"] + [f"{a} {b}" for a, b in edges]
    lines.append(f"{s1} {s0}" if swap else f"{s0} {s1}")
    for tl, my, mt, ot, tt in pos:
        a, at, b, bt = (ot, tt, my, mt) if swap else (my, mt, ot, tt)
        lines.append(f"{tl} " + " ".join(f"{a[i]} {at[i]} {b[i]} {bt[i]}" for i in range(n)))
    out = subprocess.run([exe], input="\n".join(lines) + "\n", capture_output=True, text=True,
                         env={**os.environ, "FEAT": "1"}, timeout=120).stdout
    return [list(map(float, l.split())) for l in out.splitlines() if l.strip()]


def main():
    exe = sys.argv[1]
    folder = sys.argv[2] if len(sys.argv) > 2 else os.path.join(HERE, "..", "logs")
    X, y, gid = [], [], []
    seen = set()
    ng = 0
    for f in sorted(glob.glob(os.path.join(folder, "**", "*.json"), recursive=True)):
        try:
            d = json.load(open(f, encoding="utf-8"))
        except Exception:
            continue
        if not isinstance(d, dict) or "frames" not in d:
            continue
        g = game_of(d)
        if not g:
            continue
        n, edges, s0, s1, outs, diff = g
        key = (d.get("game_id"), n, diff, len(outs))
        if diff == 0 or key in seen:
            continue
        seen.add(key)
        _, pos = positions(n, edges, s0, s1, outs)
        if not pos:
            continue
        for swap in (False, True):
            for r in feats(exe, n, edges, s0, s1, pos, swap):
                if len(r) == 14 and any(r):
                    X.append(r)
                    y.append(1.0 if (diff > 0) != swap else 0.0)
                    gid.append(ng)
        ng += 1
    print(f"{ng} games, {len(y)} positions")
    used = [g for g in range(14) if any(r[g] for r in X)]
    m = len(y)
    mu = [sum(r[g] for r in X) / m for g in used]
    sd = [max(1e-9, (sum((r[g] - mu[k]) ** 2 for r in X) / m) ** 0.5) for k, g in enumerate(used)]
    Z = [[r[g] / sd[k] for k, g in enumerate(used)] for r in X]
    test_g = set(random.Random(1).sample(range(ng), ng // 5))
    te = [g in test_g for g in gid]

    def fit(rows, ys, l2=1e-2, iters=12):
        d = len(rows[0])
        w = [0.0] * d
        for _ in range(iters):   # Newton / IRLS
            gr = [l2 * wi for wi in w]
            H = [[(l2 if i == j else 0.0) for j in range(d)] for i in range(d)]
            for z, yv in zip(rows, ys):
                t = sum(a * b for a, b in zip(z, w))
                pv = 1 / (1 + math.exp(-max(-30, min(30, t))))
                e, q = pv - yv, pv * (1 - pv)
                for i in range(d):
                    gr[i] += e * z[i]
                    qi = q * z[i]
                    Hi = H[i]
                    for j in range(i + 1):
                        Hi[j] += qi * z[j]
            for i in range(d):
                for j in range(i):
                    H[j][i] = H[i][j]
            w = [a - b for a, b in zip(w, solve(H, gr))]
        return w

    def loss(rows, ys, w):
        ll = acc = 0.0
        for z, yv in zip(rows, ys):
            pv = 1 / (1 + math.exp(-max(-30, min(30, sum(a * b for a, b in zip(z, w))))))
            pv = min(1 - 1e-6, max(1e-6, pv))
            ll -= yv * math.log(pv) + (1 - yv) * math.log(1 - pv)
            acc += (pv > 0.5) == (yv > 0.5)
        return ll / len(ys), acc / len(ys)

    tr = [i for i in range(m) if not te[i]]
    ts = [i for i in range(m) if te[i]]
    base = [[sum(r[g] for g in used) / 100.0] for r in X]
    for name, rows in (("all multipliers at 1", base), ("fitted multipliers", Z)):
        w = fit([rows[i] for i in tr], [y[i] for i in tr])
        ll, acc = loss([rows[i] for i in ts], [y[i] for i in ts], w)
        print(f"held-out games, {name}: log-loss {ll:.4f}, winner right {acc:.1%}")
    w = fit(Z, y)
    k = [w[i] / sd[i] for i in range(len(used))]
    k0 = k[used.index(0)]
    out = [1.0] * 14
    print("multipliers relative to planet control:")
    for i, g in enumerate(used):
        out[g] = round(k[i] / k0, 2)
        print(f"  {g:2d} {NAMES[g]:11s} {k[i] / k0:+.2f}")
    print("KT=" + ",".join(str(max(0.0, v)) for v in out))


def solve(A, b):
    n = len(b)
    M = [row[:] + [b[i]] for i, row in enumerate(A)]
    for c in range(n):
        piv = max(range(c, n), key=lambda r: abs(M[r][c]))
        M[c], M[piv] = M[piv], M[c]
        for r in range(n):
            if r != c and M[c][c]:
                f = M[r][c] / M[c][c]
                for j in range(c, n + 1):
                    M[r][j] -= f * M[c][j]
    return [M[i][n] / M[i][i] if M[i][i] else 0.0 for i in range(n)]

if __name__ == "__main__":
    main()
