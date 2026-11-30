"""How long each bot version takes per turn. CodinGame allows 100 ms per turn on servers slower than ours, so a
version is only safe to submit if its worst turn here stays well under that: under 50 ms (turn 1 aside: Java
warms up then, and CodinGame gives the first turn more time).

Games are played one at a time, so the bots don't compete for the processor. Don't run it during another run.

usage: python timing.py                     (every version in ../bots/)
       python timing.py --bots 8,9,10 --games 2
"""
import argparse, glob, os, re, statistics, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.stdout.reconfigure(encoding="utf-8")
import simulate  # noqa: E402

LIMIT_MS = 50


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bots", help="version numbers, e.g. 6,8,10 (default: all)")
    ap.add_argument("--tests", default="1,6,10", help="the long-corridor, small and big mazes")
    ap.add_argument("--games", type=int, default=1)
    ap.add_argument("--turns", type=int, default=400)
    args = ap.parse_args()
    files = sorted(glob.glob(os.path.join(HERE, "..", "bots", "Player_v*.java")),
                   key=lambda f: int(re.search(r"v(\d+)", f).group(1)))
    if args.bots:
        wanted = {int(v) for v in args.bots.split(",")}
        files = [f for f in files if int(re.search(r"v(\d+)", f).group(1)) in wanted]
    mazes = simulate.load_mazes()
    print(f"{'version':<8}{'turn 1':>8}{'median':>8}{'99%':>7}{'worst':>7}  over {LIMIT_MS} ms")
    for path in files:
        tmp = tempfile.mkdtemp()
        simulate.compile_bot(path, [], tmp)
        first, rest = [], []
        for t in args.tests.split(","):
            for k in range(args.games):
                r = simulate.play(tmp, mazes[t], 700 + k, None, args.turns, record=True)
                ms = [f["ms"] for f in r["frames"][:-1]]
                first.append(ms[0])
                rest += ms[1:]
        rest.sort()
        over = sum(m > LIMIT_MS for m in rest)
        name = "V" + re.search(r"v(\d+)", path).group(1)
        verdict = "ok" if not over else f"{over} of {len(rest)} turns  <- too slow for CodinGame"
        print(f"{name:<8}{max(first):>6} ms{statistics.median(rest):>6} ms{rest[int(.99 * len(rest))]:>4} ms"
              f"{rest[-1]:>4} ms  {verdict}", flush=True)


if __name__ == "__main__":
    main()
