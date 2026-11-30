"""Analyse full CodinGame logs of a logging bot (cg_full.py): per test, the safety modes, the turns cut by the
clock, how well the bot's learned targets predicted the ghosts' junction choices, eating stalls, and the last
turns before a catch.

usage: python analyze_cg.py ../learning/logs-full/v22-test*.json
"""
import collections, json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
MAZES = json.load(open(os.path.join(HERE, "mazes.json")))
DX, DY = [0, 1, 0, -1], [-1, 0, 1, 0]
RANK = [0, 3, 2, 1]   # ties: up, left, down, right


def parse(frames):
    turns = []
    for f in frames:
        err = f.get("stderr") or ""
        m = re.search(r"^LOG (\d+) (\S{4}) (.*?) TARGETS (.*)$", err, re.M)
        if not m:
            continue
        nums = [int(v) for v in m.group(3).split() if v.lstrip("-").isdigit()]
        me = tuple(nums[0:2])
        ghosts = [tuple(nums[i:i + 2]) for i in range(2, len(nums) - (2 if "SIZE" in m.group(3) else 0), 2)]
        p = re.search(r"^PATH (\S+)", err, re.M)
        plan = re.search(r"alive (\d+)% points ([\d.]+)", err)
        turns.append({"turn": int(m.group(1)), "me": me, "ghosts": ghosts,
                      "targets": [int(v) for v in m.group(4).split()],
                      "safety": p.group(1) if p else "?", "alive": int(plan.group(1)) if plan else None,
                      "clock": "CLOCK:" in err, "escape": "plan: escape" in err, "move": (f.get("stdout") or "").strip()})
    return turns


def main():
    allpred = collections.Counter()
    for path in sorted(sys.argv[1:], key=lambda p: int(re.search(r"test(\d+)", p).group(1))):
        d = json.load(open(path))
        maze = MAZES[str(d["test"])]
        W, H, rows = maze["width"], maze["height"], maze["rows"]
        free = lambda x, y: rows[y % H][x % W] != "#"
        T = parse(d["frames"])
        caught = T[-1]["turn"] < 999 if T else False
        print(f"\n=== test {d['test']}: score {d['score']}, {len(T)} turns, {'CAUGHT' if caught else 'alive'}")
        print("  safety modes:", dict(collections.Counter(t["safety"] for t in T).most_common()))
        print("  clock cuts:", sum(t["clock"] for t in T), " escapes (no safe move):", sum(t["escape"] for t in T))
        # eating: the longest stretch without a new cell
        seen, last, longest, at = set(), 0, 0, 0
        for t in T:
            if t["me"] not in seen:
                seen.add(t["me"])
                if t["turn"] - last > longest:
                    longest, at = t["turn"] - last, last
                last = t["turn"]
        if T and T[-1]["turn"] - last > longest:
            longest, at = T[-1]["turn"] - last, last
        print(f"  cells eaten {len(seen)}, longest stretch without a new cell: {longest} turns (from turn {at})")
        # predictions at real junctions: did the learned target give the ghost's actual move?
        pred = collections.Counter()
        for i in range(1, len(T) - 1):
            a, b, c = T[i - 1], T[i], T[i + 1]
            step = ((b["me"][0] - a["me"][0] + 1) % W - 1, (b["me"][1] - a["me"][1] + 1) % H - 1)
            step = step if abs(step[0]) + abs(step[1]) == 1 else (0, 0)
            phase = "early" if b["turn"] < 50 else "mid" if b["turn"] < 150 else "late"
            for g in range(len(b["ghosts"])):
                (px, py), (x, y), (nx, ny) = a["ghosts"][g], b["ghosts"][g], c["ghosts"][g]
                came = next((k for k in range(4) if ((px + DX[k]) % W, (py + DY[k]) % H) == (x, y)), None)
                went = next((k for k in range(4) if ((x + DX[k]) % W, (y + DY[k]) % H) == (nx, ny)), None)
                if came is None or went is None:
                    continue
                opts = [k for k in range(4) if k != (came + 2) % 4 and free(x + DX[k], y + DY[k])]
                if len(opts) < 2:
                    continue
                typ = b["targets"][g]
                mx, my = b["me"]
                tgt = {0: (mx, my), 1: (mx + 2 * step[0], my + 2 * step[1]), 2: (0, 0), 3: (W - 1, 0),
                       4: (0, H - 1), 5: (W - 1, H - 1)}[typ]
                best = min(opts, key=lambda k: (((x + DX[k]) % W - tgt[0]) ** 2 + ((y + DY[k]) % H - tgt[1]) ** 2, RANK[k]))
                pred[(phase, best == went)] += 1
        for ph in ("early", "mid", "late"):
            n = pred[(ph, True)] + pred[(ph, False)]
            if n:
                print(f"  junctions {ph}: {n}, bot's prediction right {100 * pred[(ph, True)] / n:.0f}%")
            allpred[(ph, True)] += pred[(ph, True)]
            allpred[(ph, False)] += pred[(ph, False)]
        if caught:
            print("  last turns (turn me ghosts safety alive% move):")
            for t in T[-8:]:
                print(f"    {t['turn']:>4} {t['me']} {t['ghosts']} {t['safety']} {t['alive']} {t['move']}")
    print("\nall tests:")
    for ph in ("early", "mid", "late"):
        n = allpred[(ph, True)] + allpred[(ph, False)]
        print(f"  {ph}: {n} junctions, prediction right {100 * allpred[(ph, True)] / max(1, n):.0f}%")


if __name__ == "__main__":
    main()
