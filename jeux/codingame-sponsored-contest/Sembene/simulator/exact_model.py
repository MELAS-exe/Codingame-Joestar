"""The real ghosts, exactly (ghost_exact.py, 99% of real junction choices), for analysis tools.

A timer switches every ghost between SCATTER (its corner's target: 1 cell in horizontally, 2 vertically) and
CHASE (its own rule: me, k cells ahead of me along my last step, or Clyde: me while farther than 4 in a straight
line, else its corner). At a junction a ghost takes the move closest in a straight line (no wrapping) to its target,
ties up, left, down, right; it never turns back except in a dead end, and never stops once it has left. Waiting
ghosts leave once I have eaten the maze's release_cells."""
import simulate

D = [(0, -1), (1, 0), (0, 1), (-1, 0)]   # up, right, down, left
TIE = [0, 3, 2, 1]


class Exact:
    def __init__(self, test):
        self.test = str(test)
        m = simulate.load_mazes()[self.test]
        self.m = m
        self.W, self.H = m["width"], m["height"]
        self.walls = {(x, y) for y, row in enumerate(m["rows"]) for x, c in enumerate(row) if c == "#"}
        self.switch = m["exact"]["switch"]
        self.ghosts = m["exact"]["ghosts"]          # str(g) -> {corner, rule}
        self.release = {int(k): v for k, v in m.get("release_cells", {}).items()}
        self.start = tuple(m["me"])

    def nb(self, c, d):
        return ((c[0] + D[d][0]) % self.W, (c[1] + D[d][1]) % self.H)

    def free(self, c):
        return c not in self.walls

    def scatter(self, turn):
        return sum(turn >= s for s in self.switch) % 2 == 0

    def corner(self, g):
        name = self.ghosts.get(str(g), {}).get("corner", "TL")
        return {"TL": (1, 2), "TR": (self.W - 2, 2), "BL": (1, self.H - 3), "BR": (self.W - 2, self.H - 3)}[name]

    def kind(self, g, turn):
        """What ghost g does on that turn: 'scatter' or its chase rule."""
        if self.scatter(turn):
            return "scatter"
        return self.ghosts.get(str(g), {}).get("rule", "me")

    def target(self, g, turn, pos, me, step, ghosts):
        k = self.kind(g, turn)
        if k == "scatter":
            return self.corner(g)
        if k == "me":
            return me
        if k.startswith("ahead"):
            n = int(k[5:])
            return (me[0] + n * step[0], me[1] + n * step[1])
        if k == "clyde":
            return me if (pos[0] - me[0]) ** 2 + (pos[1] - me[1]) ** 2 > 16 else self.corner(g)
        j = int(k[4:])   # inkyJ
        a = (me[0] + 2 * step[0], me[1] + 2 * step[1])
        return (2 * a[0] - ghosts[j][0], 2 * a[1] - ghosts[j][1])

    def step_ghosts(self, turn, ghosts, prev, me, step, eaten):
        """Every ghost's next cell (they aim at where I am now, before my move)."""
        out = []
        for g, pos in enumerate(ghosts):
            if g in self.release and eaten < self.release[g]:
                out.append(pos)
                continue
            opts = [self.nb(pos, d) for d in range(4) if self.free(self.nb(pos, d))]
            fwd = [o for o in opts if o != prev[g]] or opts
            if not fwd:
                out.append(pos)
                continue
            t = self.target(g, turn, pos, me, step, ghosts)
            def key(o):
                d = next(d for d in range(4) if self.nb(pos, d) == o)
                return ((o[0] - t[0]) ** 2 + (o[1] - t[1]) ** 2, TIE.index(d))
            out.append(min(fwd, key=key))
        return out
