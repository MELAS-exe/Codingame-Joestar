"""Vérifie nos règles du jeu contre un vrai log (un bot qui écrit l'état dans stderr : outils/Player_v1_log.java).

  python rules_check.py log.json [--sticky]

Pour chaque tour : état lu (nous) + nos 6 lignes + les 6 lignes de l'adversaire -> état prédit, comparé à l'état lu
au tour suivant. Affiche les différences.
"""
import json
import sys


def parse_state(line):
    return [list(map(int, c.split(","))) for c in line.split()[1:]]   # my, myTol, ot, otTol, can


def owner(m, o, prev=0, sticky=False):
    if m > o:
        return 1
    if o > m:
        return -1
    return prev if sticky else 0


def step(n, adj, st, act_me, act_ot, own_prev, sticky, attr_mode):
    my = [s[0] for s in st]
    ot = [s[2] for s in st]
    mt = [s[1] for s in st]
    tt = [s[3] for s in st]
    can_me = [s[4] == 1 for s in st]
    # opponent's canAssign: computed with the same rule from its side
    own = own_prev
    can_ot = [tt[i] > 0 and (ot[i] > 0 or any(own[j] == -1 for j in adj[i])) for i in range(n)]
    for acts, units, tol, can in ((act_me, my, mt, can_me), (act_ot, ot, tt, can_ot)):
        done = set()
        for p in acts[:5]:
            if 0 <= p < n and can[p]:
                units[p] += 1
                done.add(p)
        for p in done:
            tol[p] -= 1
    own = [owner(my[i], ot[i], own[i], sticky) for i in range(n)]
    for acts, units in ((act_me, my), (act_ot, ot)):
        s = acts[5] if len(acts) > 5 else None
        if s is not None and 0 <= s < n and units[s] >= 5:
            units[s] -= 5
            for j in adj[s]:
                units[j] += 1
    own = [owner(my[i], ot[i], own[i], sticky) for i in range(n)]
    loss_me, loss_ot = [], []
    for i in range(n):
        mine = sum(1 for j in adj[i] if own[j] == 1)
        theirs = sum(1 for j in adj[i] if own[j] == -1)
        if theirs > mine and my[i] > 0:
            loss_me.append(i)
        if mine > theirs and ot[i] > 0:
            loss_ot.append(i)
    for i in loss_me:
        my[i] -= 1
    for i in loss_ot:
        ot[i] -= 1
    own = [owner(my[i], ot[i], own[i], sticky) for i in range(n)]
    return [[my[i], mt[i], ot[i], tt[i]] for i in range(n)], own


def parse_act(s):
    parts = s.strip().split("\n")
    out = []
    for p in parts[:6]:
        p = p.split()[0] if p.split() else "NONE"
        out.append(int(p) if p.lstrip("-").isdigit() else None)
    return out


def main():
    d = json.load(open(sys.argv[1], encoding="utf-8"))
    sticky = "--sticky" in sys.argv
    frames = d["frames"]
    g = frames[1]["stderr"].splitlines()[0].split()
    n = int(g[1])
    adj = [[] for _ in range(n)]
    for e in g[2:]:
        a, b = map(int, e.split("-"))
        adj[a].append(b)
        adj[b].append(a)
    states, acts_me, acts_ot = [], [], []
    for f in frames:
        if f.get("agent") == 0 and "stderr" in f:
            states.append(parse_state([l for l in f["stderr"].splitlines() if l.startswith("S")][0]))
            acts_me.append(parse_act(f.get("stdout", "")))
        elif f.get("agent") == 1:
            acts_ot.append(parse_act(f.get("stdout", "")))
    own = [owner(s[0], s[2]) for s in states[0]]
    errors = 0
    for t in range(len(states) - 1):
        pred, own = step(n, adj, states[t], acts_me[t], acts_ot[t], own, sticky, None)
        real = [s[:4] for s in states[t + 1]]
        diff = [(i, pred[i], real[i]) for i in range(n) if pred[i] != real[i]]
        if diff:
            errors += 1
            print(f"tour {t + 1}: nous {acts_me[t]} eux {acts_ot[t]}")
            for i, p, r in diff[:6]:
                print(f"   planète {i}: prédit {p} réel {r}  voisins {adj[i]}")
        own = [owner(r[0], r[2], own[i], sticky) for i, r in enumerate(real)]   # repart du vrai état
    print(f"{errors} tours faux sur {len(states) - 1}")


if __name__ == "__main__":
    main()
