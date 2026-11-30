"""Rebuild each test's maze from every log in the current folder, and measure when each ghost starts moving.
Writes mazes.json next to this script: {test: {width, height, rows, me, ghosts, release}}.
Run it in the folder that holds the logs (files ending in <test number>.log)."""
import json, os, re, sys, glob, collections
sys.stdout.reconfigure(encoding="utf-8")
D = [(0, -1), (1, 0), (0, 1), (-1, 0)]
ANSI = re.compile(r"(\x1b|�)\[[0-9;]*m")


def parse_log_lines(text):
    rows, W, H = [], None, None
    for m in re.finditer(r"LOG (\d+) ([#_]{4}) ((?:-?\d+ ?)+?)(?: SIZE (\d+) (\d+))?\s*$", text, re.M):
        n = list(map(int, m.group(3).split()))
        if m.group(4):
            W, H = int(m.group(4)), int(m.group(5))
        rows.append((m.group(2), (n[0], n[1]), [(n[i], n[i + 1]) for i in range(2, len(n), 2)]))
    return rows, W, H


def last_printed_map(text):
    """The last map block printed after 'turn N, me: x y' (stderr lines), or None."""
    blocks = re.split(r"stderr: turn \d+, me: -?\d+ -?\d+", text)
    for block in reversed(blocks[1:]):
        lines = []
        for line in block.splitlines()[1:]:
            line = ANSI.sub("", line).strip()
            if not line or not re.fullmatch(r"[#_·*G0-9+]+", line):
                if lines:
                    break
                continue
            lines.append(line)
        if len(lines) > 3:
            return lines
    return None


wall = collections.defaultdict(set)
free = collections.defaultdict(set)
size, starts, release = {}, {}, collections.defaultdict(list)
conflicts = collections.Counter()

for t in range(1, 11):
    for path in glob.glob(f"*{t}.log"):
        if not re.search(rf"(^|[^0-9]){t}\.log$", path):
            continue
        text = open(path, encoding="utf-8").read()
        rows, W, H = parse_log_lines(text)
        if rows:
            size[t] = (W, H)
            starts[t] = (rows[0][1], rows[0][2])
            for walls, me, ghosts in rows:
                free[t].add(me)
                free[t].update(ghosts)
                for (dx, dy), c in zip(D, walls):
                    (wall if c == "#" else free)[t].add(((me[0] + dx) % W, (me[1] + dy) % H))
            for g in range(len(rows[0][2])):
                moved = next((k + 1 for k in range(1, len(rows)) if rows[k][2][g] != rows[k - 1][2][g]), None)
                release[t].append((path, g, moved))
        lines = last_printed_map(text)
        if lines:
            for y, line in enumerate(lines):
                for x, c in enumerate(line):
                    if c == "#":
                        wall[t].add((x, y))
                    elif c != "·":
                        free[t].add((x, y))
        for m in re.finditer(r"turn \d+, me: (-?\d+) (-?\d+)", text):
            free[t].add((int(m.group(1)), int(m.group(2))))

out = {}
for t in range(1, 11):
    W, H = size[t]
    both = wall[t] & free[t]
    conflicts[t] = len(both)
    grid = [["#"] * W for _ in range(H)]   # never seen: treated as a wall
    for (x, y) in free[t] - both:
        if 0 <= x < W and 0 <= y < H:
            grid[y][x] = "_"
    me, ghosts = starts[t]
    rel = collections.defaultdict(list)
    for path, g, moved in release[t]:
        rel[g].append(moved)
    out[t] = {"width": W, "height": H, "rows": ["".join(r) for r in grid], "me": me, "ghosts": ghosts,
              "release": {g: v for g, v in rel.items()}}
    known = len(free[t]) + len(wall[t])
    print(f"test {t}: {W}x{H}, free {len(free[t])}, walls seen {len(wall[t])}, unseen {W*H-known}, "
          f"conflicts {len(both)}, ghost start turns {dict(rel)}")
json.dump(out, open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "mazes.json"), "w"), indent=1)
print("Now run fit_ghosts.py on the logs to add each ghost's behaviour.")
