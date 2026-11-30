"""For each caught real game of a logging bot (cg_full.py): the last turns before the catch, what the bot believed
about each ghost (corner/rule, confirmed or not) against the fitted truth, its predictions against the real moves,
and the escape route it trusted (with the cells that are really walls).

usage: python catch_report.py ../learning/logs-full/v30-test*.json"""
import json, re, sys
import simulate
M = simulate.load_mazes()
EX = json.load(open("ghost_exact.json"))
CORNERS = ["TL", "TR", "BL", "BR"]
RULES = ["me", "ahead1", "ahead2", "ahead3", "clyde"]

for path in sorted(sys.argv[1:], key=lambda p: int(re.search(r"test(\d+)", p).group(1))):
    d = json.load(open(path))
    t = d["test"]; m = M[str(t)]; W = m["width"]
    walls = {(x, y) for y, row in enumerate(m["rows"]) for x, c in enumerate(row) if c == "#"}
    rows = []
    for f in d["frames"]:
        e = f.get("stderr") or ""
        lg = re.search(r"^LOG (\d+) \S{4} (.*?) TARGETS", e, re.M)
        if not lg:
            continue
        nums = list(map(int, lg.group(2).split()))
        rows.append({"turn": int(lg.group(1)), "me": tuple(nums[:2]),
                     "ghosts": [tuple(nums[i:i + 2]) for i in range(2, len(nums), 2)],
                     "rules": (re.search(r"^RULES (.*)$", e, re.M) or [None, ""])[1].split(),
                     "pred": [int(v) for v in (re.search(r"^PRED (.*)$", e, re.M) or [None, ""])[1].split()],
                     "safety": (re.search(r"^PATH (\S+)", e, re.M) or [None, "?"])[1],
                     "escape": (re.search(r"^ESCAPE ?(.*)$", e, re.M) or [None, ""])[1].split(),
                     "move": (f.get("stdout") or "").strip()})
    if not rows or rows[-1]["turn"] >= 999 or d["score"] > 600:
        continue
    truth = [f"{EX['corner'].get(f'{t},{g}', '?')}/{EX['rule'].get(f'{t},{g}', '?')}" for g in range(len(rows[0]["ghosts"]))]
    print(f"\n=== test {t}: caught at turn {rows[-1]['turn']} (score {d['score']}); truth per ghost: {truth}")
    for i in range(max(0, len(rows) - 8), len(rows)):
        r = rows[i]
        bel = []
        for g, tok in enumerate(r["rules"]):
            c, rest = tok.split("/")
            bel.append(f"{CORNERS[int(c)]}/{RULES[int(rest[:-1])]}{'' if rest[-1] == 'c' else '?'}")
        wrong = []
        if i + 1 < len(rows):
            for g, p in enumerate(r["pred"]):
                real = rows[i + 1]["ghosts"][g]
                if p != real[1] * W + real[0] and r["ghosts"][g] != real:
                    wrong.append(f"g{g} predicted {(p % W, p // W)} went {real}")
        esc = [(int(c) % W, int(c) // W) for c in r["escape"][0].split(",")] if r["escape"] else []
        esc_walls = [c for c in esc if c in walls]
        print(f"  {r['turn']:4} me {r['me']} ghosts {r['ghosts']} move {r['move']} {r['safety']:12s} beliefs {bel}")
        if wrong:
            print("        WRONG: " + "; ".join(wrong))
        if esc_walls:
            print(f"        escape route through walls: {esc_walls[:4]}")
