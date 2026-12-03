"""Convertit un log JSON de partie de test (online_bench.py --logdir, cg.py --save-log) au format texte lu par
Bakugo2256/outils/replay.py (notre bot doit écrire « MAP n e a b ... s0 s1 » sur stderr au tour 1).

  python3 json2txt.py log.json > log.txt && python3 ../../Bakugo2256/outils/replay.py log.txt
"""
import json
import sys

d = json.load(open(sys.argv[1]))
me = next((a["index"] for a in d.get("agents", []) if a.get("me")), 0)
for f in d["frames"]:
    if "agent" not in f:
        print(f"frame {f['frame']}")
        continue
    ag = int(f["agent"])
    # replay.py attend le joueur 0 = nous (celui qui écrit MAP) : on renumérote
    print(f"frame {f['frame']} agent {0 if ag == me else 1}")
    for line in (f.get("stderr") or "").splitlines():
        print("  stderr: " + line)
    out = (f.get("stdout") or "").splitlines()
    if out:
        print("  stdout: " + out[0])
        for line in out[1:]:
            print("      " + line)
print("result")
