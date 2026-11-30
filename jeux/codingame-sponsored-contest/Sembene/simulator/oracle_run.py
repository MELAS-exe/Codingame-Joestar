"""V51 with the true maze from turn 1 (simulator experiment): what knowing the map is worth."""
import os, subprocess, sys
import simulate
M = simulate.load_mazes()
os.makedirs("runs/oracle-mazes", exist_ok=True)
total = []
for t in range(1, 11):
    path = os.path.abspath(f"runs/oracle-mazes/{t}.txt")
    open(path, "w").write("\n".join(M[str(t)]["rows"]) + "\n")
    env = dict(os.environ, ORACLE_MAZE=path)
    out = subprocess.run([sys.executable, "losses.py", "--bot", "runs/oracle-v53.java", "--tests", str(t), "--label", "v53 oracle map",
                          "--jobs", "6"], capture_output=True, text=True, env=env).stdout
    line = next(l for l in out.splitlines() if l.strip().startswith(str(t) + " ") or l.startswith(f"{t:>4}"))
    print(line, flush=True)
