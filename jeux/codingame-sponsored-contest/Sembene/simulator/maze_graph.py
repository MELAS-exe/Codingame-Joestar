"""A maze as a graph of junctions and corridors.

Nodes: junctions (3 or 4 ways) and dead ends (1 way). Edges: the corridors between them (their cells, in order,
ends excluded). A corridor is on a loop when removing it keeps its two ends connected (it is not a bridge): on a
loop a single ghost cannot shut me in. A maze region with no junction at all (a ring) is one looped corridor."""
import collections

D = [(0, -1), (1, 0), (0, 1), (-1, 0)]


class Graph:
    def __init__(self, rows):
        self.H, self.W = len(rows), len(rows[0])
        self.free = {(x, y) for y, r in enumerate(rows) for x, c in enumerate(r) if c != "#"}
        self.nbrs = {c: [n for n in (self.nb(c, d) for d in range(4)) if n in self.free] for c in self.free}
        self.nodes = {c for c in self.free if len(self.nbrs[c]) != 2}
        self.edges = []            # {"a", "b", "cells", "length", "loop"}
        self.where = {}            # cell -> ("node", c) or ("edge", edge index, position in cells)
        seen = set()
        for a in self.nodes:
            self.where[a] = ("node", a)
            for n in self.nbrs[a]:
                if (a, n) in seen:
                    continue
                cells, prev, cur = [], a, n
                while cur not in self.nodes:
                    cells.append(cur)
                    nxt = [x for x in self.nbrs[cur] if x != prev]
                    if not nxt:
                        break
                    prev, cur = cur, nxt[0]
                    if cur == n:   # a ring without nodes
                        break
                seen.add((a, n))
                seen.add((cur, cells[-1] if cells else a))
                i = len(self.edges)
                self.edges.append({"a": a, "b": cur, "cells": cells, "length": len(cells) + 1, "loop": None})
                for k, c in enumerate(cells):
                    self.where[c] = ("edge", i, k)
        for c in self.free - set(self.where):   # rings without any junction
            self.where[c] = ("ring", None, None)
        for i, e in enumerate(self.edges):
            e["loop"] = e["a"] == e["b"] or self.connected_without(i)

    def nb(self, c, d):
        return ((c[0] + D[d][0]) % self.W, (c[1] + D[d][1]) % self.H)

    def connected_without(self, skip):
        e = self.edges[skip]
        adj = collections.defaultdict(list)
        for i, f in enumerate(self.edges):
            if i != skip:
                adj[f["a"]].append(f["b"])
                adj[f["b"]].append(f["a"])
        seen, todo = {e["a"]}, [e["a"]]
        while todo:
            c = todo.pop()
            for n in adj[c]:
                if n not in seen:
                    seen.add(n)
                    todo.append(n)
        return e["b"] in seen

    def bfs(self, start, blocked=()):
        dist = {start: 0}
        q = collections.deque([start])
        while q:
            c = q.popleft()
            for n in self.nbrs[c]:
                if n not in dist and n not in blocked:
                    dist[n] = dist[c] + 1
                    q.append(n)
        return dist
