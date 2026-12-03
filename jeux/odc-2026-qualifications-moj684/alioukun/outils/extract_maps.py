"""Extrait les cartes des logs de parties de test d'un bot qui écrit sur stderr
`G <n> a-b a-b ...` puis `P <notre départ> <départ adverse>` (ex. le dumper).

  python extract_maps.py raw_1.log raw_2.log ... > maps.json
"""
import json
import re
import sys

maps = []
for f in sys.argv[1:]:
    txt = open(f, encoding="utf-8").read()
    g = re.search(r"\bG (\d+) ((?:\d+-\d+ ?)+)", txt)
    p = re.search(r"\bP (\d+) (\d+)", txt)
    if not g or not p:
        continue
    n = int(g.group(1))
    edges = [list(map(int, e.split("-"))) for e in g.group(2).split()]
    maps.append({"name": f.split("/")[-1].split(".")[0], "n": n, "edges": edges,
                 "s0": int(p.group(1)), "s1": int(p.group(2))})
# dédoublonnage (même carte vue deux fois)
seen, out = set(), []
for m in maps:
    k = (m["n"], tuple(map(tuple, m["edges"])))
    if k not in seen:
        seen.add(k)
        out.append(m)
json.dump(out, sys.stdout)
print(f"{len(out)} cartes", file=sys.stderr)
