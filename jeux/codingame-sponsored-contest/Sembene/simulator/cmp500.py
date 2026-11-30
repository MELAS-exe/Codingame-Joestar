"""Totals with 95% ranges for runs saved in runs/games-compare.jsonl (score + 100 per game alive at turn 999).
usage: python cmp500.py <label prefix>"""
import json, collections, statistics as st, math, sys
by = collections.defaultdict(lambda: collections.defaultdict(list))
for l in open("runs/games-compare.jsonl"):
    try:
        g = json.loads(l)
    except ValueError:
        continue
    if g["worker"].startswith(sys.argv[1]):
        by[g["worker"]][g["test"]].append(g["score"] + (100 if g["turns"] >= 999 and not g["caught"] else 0))
for w, tests in by.items():
    tot = sum(st.mean(v) for v in tests.values())
    se = math.sqrt(sum(st.variance(v) / len(v) for v in tests.values()))
    print(f"{w:30s} games {sum(len(v) for v in tests.values())}  total {tot:.0f} +- {1.96 * se:.0f}")
