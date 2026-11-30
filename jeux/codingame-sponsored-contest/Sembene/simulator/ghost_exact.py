"""Fit and score an exact model of the real ghosts on every logged CodinGame game.

Model: a timer switches all ghosts between SCATTER (head for its own corner) and CHASE (its own chase rule).
At each junction a ghost takes the move closest in a straight line (no wrapping) to its target, ties up, left,
down, right, and never turns back (except in a dead end). Chase rules tried per ghost: me, k cells ahead of me
(along my last step), Clyde (me while farther than 4, else its corner), Inky-like vectors.

usage: python ghost_exact.py"""
import collections, json, os
import ghost_study as G
from ghost_schedule import corners, scatter_corners

# first turn of each phase, starting with scatter at turn 1 (the timeline read from ghost_schedule.py)
SWITCH = [21, 31, 51, 72, 82, 102, 107, 147, 152]


def mode(turn, switch=SWITCH):
    k = sum(turn >= s for s in switch)
    return "scatter" if k % 2 == 0 else "chase"


def chase_targets(x, corner):
    m, me, s, p = x["maze"], x["me"], x["step"], x["pos"]
    d2 = (p[0] - me[0]) ** 2 + (p[1] - me[1]) ** 2
    out = {"me": me}
    for k in (1, 2, 3, 4):
        out[f"ahead{k}"] = (me[0] + k * s[0], me[1] + k * s[1])
    out["clyde"] = me if d2 > 16 else corner
    for j, gp in enumerate(x["ghosts"]):
        a = (me[0] + 2 * s[0], me[1] + 2 * s[1])
        out[f"inky{j}"] = (2 * a[0] - gp[0], 2 * a[1] - gp[1])
    return out


def main():
    dec = G.decisions(G.load())
    bc = scatter_corners(dec)
    # 1) each ghost's chase rule, on its chase-phase choices
    rule = {}
    for key in sorted(bc):
        xs = [x for x in dec if (x["test"], x["ghost"]) == key and mode(x["turn"]) == "chase"]
        sc = collections.Counter()
        for x in xs:
            c = corners(x["maze"])[bc[key]]
            for n, t in chase_targets(x, c).items():
                sc[n] += G.pick(x["maze"], x["pos"], x["options"], t) == x["went"]
        best, v = sc.most_common(1)[0]
        rule[key] = best
        print(f"test {key[0]:2} ghost {key[1]}: corner {bc[key]}, chase rule {best:7s} {100 * v / len(xs):5.1f}%"
              f"  (me {100 * sc['me'] / len(xs):5.1f}%)")

    def score(switch):
        ok = n = 0
        for x in dec:
            key = (x["test"], x["ghost"])
            if key not in bc:
                continue
            c = corners(x["maze"])[bc[key]]
            t = c if mode(x["turn"], switch) == "scatter" else chase_targets(x, c)[rule[key]]
            ok += G.pick(x["maze"], x["pos"], x["options"], t) == x["went"]
            n += 1
        return ok, n

    # 2) fit each switch turn, one at a time, a few passes
    switch = list(SWITCH)
    for _ in range(2):
        for i in range(len(switch)):
            best = max(range(switch[i] - 3, switch[i] + 4),
                       key=lambda v: score(switch[:i] + [v] + switch[i + 1:])[0])
            switch[i] = best
    ok, n = score(switch)
    print("switch turns:", switch)
    print(f"the whole model explains {100 * ok / n:.2f}% of {n} junction choices")
    by = collections.defaultdict(lambda: [0, 0])
    for x in dec:
        key = (x["test"], x["ghost"])
        if key not in bc:
            continue
        c = corners(x["maze"])[bc[key]]
        t = c if mode(x["turn"], switch) == "scatter" else chase_targets(x, c)[rule[key]]
        by[key][0] += G.pick(x["maze"], x["pos"], x["options"], t) == x["went"]
        by[key][1] += 1
    worst = sorted(by.items(), key=lambda kv: kv[1][0] / kv[1][1])[:6]
    print("least explained ghosts:", ", ".join(f"t{k[0]}g{k[1]} {100 * a / b:.1f}%" for k, (a, b) in worst))
    json.dump({"switch": switch, "corner": {f"{k[0]},{k[1]}": v for k, v in bc.items()},
               "rule": {f"{k[0]},{k[1]}": v for k, v in rule.items()}},
              open(os.path.join(G.HERE, "ghost_exact.json"), "w"), indent=1)


if __name__ == "__main__":
    main()
