"""Second clear of test 7 at another turn: replay V22's moves to turn K, then walk the shortest path to the last
uneaten cell (25, 10). Prints the final score and turn, to fit the clearing bonus."""
import json, sys, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cg_tests, simulate, re
d = json.load(open("../learning/logs-full/v22-test7.json"))
frames = [f for f in d["frames"] if (f.get("stdout") or "").strip()]
moves = "".join(f["stdout"].strip()[0] for f in frames)
pos = {}
for f in d["frames"]:
    m = re.search(r"^LOG (\d+) \S{4} (\d+) (\d+)", f.get("stderr") or "", re.M)
    if m: pos[int(m.group(1))] = (int(m.group(2)), int(m.group(3)))
m = simulate.load_mazes()["7"]
W, H = m["width"], m["height"]
free = lambda x, y: m["rows"][y % H][x % W] != "#"
D = {"C": (0, -1), "A": (1, 0), "D": (0, 1), "E": (-1, 0)}
def path(a, b):
    prev = {a: None}; q = collections.deque([a])
    while q:
        c = q.popleft()
        if c == b: break
        for k, (dx, dy) in D.items():
            n = ((c[0] + dx) % W, (c[1] + dy) % H)
            if free(*n) and n not in prev: prev[n] = (c, k); q.append(n)
    out = []; c = b
    while prev[c]: c, k = prev[c]; out.append(k)
    return "".join(reversed(out))
for k in map(int, sys.argv[1:]):
    p = path(pos[k], (25, 10))
    seq = moves[:k - 1] + p
    code = """import java.util.*;
class Player { public static void main(String[] a) { Scanner in = new Scanner(System.in);
  int h = in.nextInt(), w = in.nextInt(), n = in.nextInt(); String moves = "%s";
  for (int turn = 1; ; turn++) { for (int i = 0; i < 4; i++) in.next(); for (int i = 0; i < n; i++) { in.nextInt(); in.nextInt(); }
    System.out.println(turn <= moves.length() ? String.valueOf(moves.charAt(turn - 1)) : "B"); } } }""" % seq
    r = cg_tests.play(code, 7)
    print(f"leave V22's route at turn {k} (at {pos[k]}), {len(p)} steps to the last cell: score {r['score']}, game over at turn {r['turns']}", flush=True)
