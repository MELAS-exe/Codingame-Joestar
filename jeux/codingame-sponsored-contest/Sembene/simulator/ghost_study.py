"""Study of the real ghosts on every logged CodinGame game (../learning/logs*, 'LOG turn walls myX myY gX gY ...').

load() gives, per game: the test, and per turn my cell and each ghost's cell. Helpers for the maze and for the
ghosts' choices at junctions."""
import collections, glob, json, os, re
HERE = os.path.dirname(os.path.abspath(__file__))
MAZES = json.load(open(os.path.join(HERE, "mazes.json")))
D = [(0, -1), (1, 0), (0, 1), (-1, 0)]   # up, right, down, left
TIE = [0, 3, 2, 1]                        # tie order up, left, down, right: rank of up, right, down, left


def load():
    games = []
    for p in glob.glob(os.path.join(HERE, "..", "learning", "logs*", "*")):
        test = re.search(r"test(\d+)", p)
        if not test:
            continue
        test = int(test.group(1))
        turns = []
        if p.endswith(".json"):
            lines = [l for f in json.load(open(p))["frames"] for l in (f.get("stderr") or "").splitlines()]
        else:
            lines = open(p).read().splitlines()
        for l in lines:
            if not l.startswith("LOG "):
                continue
            parts = l.split()
            nums = []
            for v in parts[3:]:
                if not v.lstrip("-").isdigit():
                    break
                nums.append(int(v))
            turns.append({"turn": int(parts[1]), "me": tuple(nums[:2]),
                          "ghosts": [tuple(nums[i:i + 2]) for i in range(2, len(nums) - 1, 2)]})
        if turns:
            games.append({"file": os.path.basename(p), "test": test, "turns": turns})
    return games


class Maze:
    def __init__(self, test):
        m = MAZES[str(test)]
        self.W, self.H = m["width"], m["height"]
        self.rows = m["rows"]

    def free(self, c):
        return self.rows[c[1] % self.H][c[0] % self.W] != "#"

    def nb(self, c, d):
        return ((c[0] + D[d][0]) % self.W, (c[1] + D[d][1]) % self.H)

    def dir(self, a, b):
        return next((d for d in range(4) if self.nb(a, d) == b), None)

    def options(self, c):
        return [d for d in range(4) if self.free(self.nb(c, d))]


def decisions(games):
    """Every real choice of a ghost: at a cell with 2+ ways on (not back), and it moved. Fields: test, game, ghost,
    turn, pos, came (direction it came in by), went, options (directions), me (my cell this turn), me_next (my cell
    next turn), step (my last step), ghosts (all ghosts this turn)."""
    out = []
    for gi, g in enumerate(games):
        m = Maze(g["test"])
        T = g["turns"]
        for i in range(1, len(T) - 1):
            prev_me = T[i - 1]["me"]
            step = m.dir(prev_me, T[i]["me"])
            for k in range(len(T[i]["ghosts"])):
                a, b, c = T[i - 1]["ghosts"][k], T[i]["ghosts"][k], T[i + 1]["ghosts"][k]
                if a == b or b == c:
                    continue
                came = m.dir(a, b)
                went = m.dir(b, c)
                if came is None or went is None:
                    continue
                opts = [d for d in m.options(b) if d != (came + 2) % 4]
                if len(opts) < 2:
                    continue
                out.append({"test": g["test"], "game": gi, "ghost": k, "turn": T[i]["turn"], "pos": b, "came": came,
                            "went": went, "options": opts, "me": T[i]["me"], "me_next": T[i + 1]["me"],
                            "step": D[step] if step is not None else (0, 0), "ghosts": T[i]["ghosts"], "maze": m})
    return out


def pick(m, pos, opts, target, wrap=False, metric="euclid"):
    """The option closest to target (straight line, no wrapping unless wrap), ties up, left, down, right."""
    def dist(o):
        n = m.nb(pos, o)
        dx, dy = n[0] - target[0], n[1] - target[1]
        if wrap:
            dx = min(abs(dx), m.W - abs(dx))
            dy = min(abs(dy), m.H - abs(dy))
        return (dx * dx + dy * dy) if metric == "euclid" else abs(dx) + abs(dy)
    return min(opts, key=lambda o: (dist(o), TIE[o]))
