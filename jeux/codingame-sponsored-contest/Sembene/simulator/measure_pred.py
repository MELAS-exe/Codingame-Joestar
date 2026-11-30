"""How good a bot's ghost predictions are (bots that print 'PRED cells-of-ghost-0 cells-of-ghost-1 ...' each turn):
is each ghost's real next cell in its predicted set, and how big is the set. Moving ghosts at junctions only, by
phase and by distance to me. usage: python measure_pred.py bot.java [--variants] [--games 3]"""
import argparse, collections, concurrent.futures, os, tempfile
import simulate

ap = argparse.ArgumentParser()
ap.add_argument("bot")
ap.add_argument("--variants", action="store_true")
ap.add_argument("--games", type=int, default=3)
args = ap.parse_args()
tmp = tempfile.mkdtemp()
simulate.compile_bot(args.bot, [], tmp)
mazes = simulate.load_mazes()


def one(test, seed):
    m = mazes[str(test)]
    if args.variants:
        m = simulate.make_variant(m, seed)
    W, H = m["width"], m["height"]
    walls = {(x, y) for y, row in enumerate(m["rows"]) for x, c in enumerate(row) if c == "#"}
    log = os.path.join(tmp, f"e{test}-{seed}.txt")
    f = open(log, "w+", encoding="utf-8")
    r = simulate.play(tmp, m, seed, None, 999, record=True, err_file=f)
    preds = [l.split()[1:] for l in open(log, encoding="utf-8") if l.startswith("PRED")]
    fr = r["frames"]
    acc = collections.Counter()
    for i in range(1, min(len(preds), len(fr) - 1)):
        me = fr[i]["me"]
        for g, tok in enumerate(preds[i]):
            cells = [int(c) for c in tok.split(",") if c]
            a, b, c = tuple(fr[i - 1]["ghosts"][g]), tuple(fr[i]["ghosts"][g]), tuple(fr[i + 1]["ghosts"][g])
            if a == b or b == c:
                continue   # not moving
            ways = sum(((b[0] + dx) % W, (b[1] + dy) % H) not in walls for dx, dy in simulate.D)
            if ways < 3:
                continue   # no choice
            dx = min(abs(b[0] - me[0]), W - abs(b[0] - me[0])); dy = min(abs(b[1] - me[1]), H - abs(b[1] - me[1]))
            key = ("near" if dx + dy <= 10 else "far", "early" if i < 50 else "mid" if i < 152 else "late")
            acc[key + ("n",)] += 1
            acc[key + ("in",)] += (c[1] * W + c[0]) in cells
            acc[key + ("size",)] += len(cells)
    return acc


work = [(t, 500 + t * 10 + k) for t in range(1, 11) for k in range(args.games)]
total = collections.Counter()
with concurrent.futures.ThreadPoolExecutor(6) as pool:
    for a in pool.map(lambda w: one(*w), work):
        total.update(a)
print("variants" if args.variants else "normal", f"({len(work)} games): junction moves of moving ghosts")
for near in ("near", "far"):
    for ph in ("early", "mid", "late"):
        n = total[(near, ph, "n")]
        if n:
            print(f"  {near} {ph:5}: real move in the set {100 * total[(near, ph, 'in')] / n:5.1f}%, set size {total[(near, ph, 'size')] / n:.2f}  ({n})")
