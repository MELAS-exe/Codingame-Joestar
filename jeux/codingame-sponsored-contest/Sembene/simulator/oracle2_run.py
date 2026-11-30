"""V53 with the true maze and the true ghost models from turn 1 (simulator experiment, tests without odd ghosts)."""
import os, subprocess, sys, json, statistics as st
import simulate
M = simulate.load_mazes()
CORNER = {"TL": 0, "TR": 1, "BL": 2, "BR": 3}
for t in [1, 2, 3, 5, 6, 7, 8, 9, 10]:
    m = M[str(t)]
    maze = os.path.abspath(f"runs/oracle-mazes/{t}.txt")
    gh = os.path.abspath(f"runs/oracle-mazes/{t}-ghosts.txt")
    lines = []
    for g in range(len(m["ghosts"])):
        e = m["exact"]["ghosts"][str(g)]
        c = CORNER[e["corner"]]
        r = e["rule"]
        model = 0 if r == "me" else int(r[5:]) if r.startswith("ahead") else 5 + c
        lines.append(f"{c} {model}")
    open(gh, "w").write("\n".join(lines) + "\n")
    env = dict(os.environ, ORACLE_MAZE=maze, ORACLE_GHOSTS=gh)
    subprocess.run([sys.executable, "losses.py", "--bot", "runs/oracle2-v53.java", "--tests", str(t), "--label", "v53 oracle map+ghosts",
                    "--jobs", "6"], capture_output=True, text=True, env=env)
by = {}
for l in open("runs/games-compare.jsonl"):
    try: g = json.loads(l)
    except ValueError: continue
    if g["worker"] in ("v53 oracle map+ghosts", "v53 oracle map", "n-v53 "):
        by.setdefault(g["worker"], {}).setdefault(g["test"], []).append(g)
for w in ("n-v53 ", "v53 oracle map", "v53 oracle map+ghosts"):
    tests = [1, 2, 3, 5, 6, 7, 8, 9, 10]
    tot = sum(st.mean(x["score"] for x in by[w][t]) for t in tests)
    cl = sum(sum(x.get("cleared", False) for x in by[w][t]) for t in tests)
    print(f"{w:24} tests without test 4: {tot:.0f} ({cl} clears of 90)")
