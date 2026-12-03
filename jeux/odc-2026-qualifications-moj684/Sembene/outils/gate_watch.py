"""Turn by turn around one planet: units and tolerance on it and on its neighbours, both sides.
Usage: python outils/gate_watch.py log.json PLANET [FIRST_TURN LAST_TURN]
Columns per planet: owner (+ us, - him, . none), our units/tolerance, his units/tolerance."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
W = int(sys.argv[2]); T0 = int(sys.argv[3]) if len(sys.argv) > 3 else 1; T1 = int(sys.argv[4]) if len(sys.argv) > 4 else 999
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "zones_trace.py"), encoding="utf-8").read()
hook = """    if T0 <= t//2+1 <= T1:
        cells = " | ".join(f"{q}{'+' if own[q]==1 else '-' if own[q]==-1 else '.'} {my[q]}/{mt[q]} {ot[q]}/{tt[q]}" for q in [W] + adj[W])
        print(f"t{t//2+1:2d} us {desc(0):22s} him {desc(1):22s} || {cells}")
"""
i = src.index("    mm = sum(")
src = src[:i] + hook + src[i:].replace("    print(f\"t{t//2+1:2d} us:", "    if False: print(f\"t{t//2+1:2d} us:", 1)
sys.argv = [sys.argv[0], sys.argv[1], "999"]
exec(compile(src, "zones_trace.py", "exec"))
