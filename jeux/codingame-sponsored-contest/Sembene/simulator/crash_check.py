"""Feed a bot a game with N ghosts (on test 10's maze, ghosts walking at random) and report any exception.
usage: python crash_check.py classdir"""
import subprocess, random, sys, simulate
m = simulate.load_mazes()["10"]; W, H = m["width"], m["height"]
rows = m["rows"]; free = [(x, y) for y in range(H) for x in range(W) if rows[y][x] != "#"]
D = ((0, -1), (1, 0), (0, 1), (-1, 0))
for ghosts in (3, 4, 5, 6, 8):
    rng = random.Random(ghosts)
    me = tuple(m["me"]); gs = [free[rng.randrange(len(free))] for _ in range(ghosts)]
    lines = [str(H), str(W), str(ghosts + 1)]
    for turn in range(80):
        around = ["#" if rows[(me[1] + dy) % H][(me[0] + dx) % W] == "#" else "_" for dx, dy in D]
        lines += around + [f"{x} {y}" for x, y in gs] + [f"{me[0]} {me[1]}"]
        nxt = []
        for x, y in gs:
            opts = [((x + dx) % W, (y + dy) % H) for dx, dy in D if rows[(y + dy) % H][(x + dx) % W] != "#"]
            nxt.append(rng.choice(opts))
        gs = nxt
    p = subprocess.run(["java", "-cp", sys.argv[1], "Player"], input="\n".join(lines) + "\n",
                       capture_output=True, text=True, timeout=300)
    err = [l.strip() for l in p.stderr.splitlines() if "Exception" in l or "at Player." in l][:3]
    print(f"{ghosts} ghosts: {len(p.stdout.split())} answers;", err or "no exception")
