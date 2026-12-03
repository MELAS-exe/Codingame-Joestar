"""Local referee: run two bot executables against each other on the real maps, both seats.
usage: python ref.py botA.exe botB.exe maps.txt [workers]"""
import subprocess, sys
from concurrent.futures import ThreadPoolExecutor


def play(exes, mp):
    n, e = mp[0], mp[1]
    edges = [(mp[2 + 2 * i], mp[3 + 2 * i]) for i in range(e)]
    adj = [[] for _ in range(n)]
    for a, b in edges: adj[a].append(b); adj[b].append(a)
    st = [mp[2 + 2 * e], mp[3 + 2 * e]]
    u = [[0] * n, [0] * n]; tol = [[5] * n, [5] * n]
    for q in range(2): u[q][st[q]] = 5; tol[q][st[q]] = 4
    procs = [subprocess.Popen([x], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                              text=True, bufsize=1) for x in exes]
    init = f"{n} {e}\n" + "".join(f"{a} {b}\n" for a, b in edges)
    for p in procs: p.stdin.write(init)
    ctrl = lambda p: 0 if u[0][p] > u[1][p] else (1 if u[1][p] > u[0][p] else -1)
    res = None
    try:
        for t in range(n):
            c = [ctrl(p) for p in range(n)]
            can = [[tol[q][p] > 0 and (u[q][p] > 0 or any(c[w] == q for w in adj[p])) for p in range(n)] for q in range(2)]
            mv = []
            for q in range(2):
                o = 1 - q
                procs[q].stdin.write("".join(f"{u[q][p]} {tol[q][p]} {u[o][p]} {tol[o][p]} {1 if can[q][p] else 0}\n" for p in range(n)))
                procs[q].stdin.flush()
            for q in range(2):
                lines = [procs[q].stdout.readline().strip() for _ in range(6)]
                mv.append(lines)
            for q in range(2):
                cnt = {}
                for x in mv[q][:5]:
                    x = int(x)
                    if 0 <= x < n and can[q][x]: cnt[x] = cnt.get(x, 0) + 1
                for x, k in cnt.items(): u[q][x] += k; tol[q][x] -= 1
            for q in range(2):
                if mv[q][5] != 'NONE':
                    s = int(mv[q][5])
                    if u[q][s] >= 5:
                        u[q][s] -= 5
                        for w in adj[s]: u[q][w] += 1
            c = [ctrl(p) for p in range(n)]
            dec = [[0] * n, [0] * n]
            for p in range(n):
                c0 = sum(1 for w in adj[p] if c[w] == 0); c1 = sum(1 for w in adj[p] if c[w] == 1)
                if u[0][p] > 0 and c1 > c0: dec[0][p] = 1
                if u[1][p] > 0 and c0 > c1: dec[1][p] = 1
            for p in range(n): u[0][p] -= dec[0][p]; u[1][p] -= dec[1][p]
            tot = [sum(u[0]), sum(u[1])]
            cc = [sum(1 for p in range(n) if ctrl(p) == q) for q in range(2)]
            if tot[0] == 0 or tot[1] == 0 or cc[0] == n or cc[1] == n: break
        cc = [sum(1 for p in range(n) if ctrl(p) == q) for q in range(2)]
        if sum(u[0]) == 0 and sum(u[1]) > 0: cc = [0, max(cc[1], 1)]
        if sum(u[1]) == 0 and sum(u[0]) > 0: cc = [max(cc[0], 1), 0]
        res = cc
    finally:
        for p in procs: p.kill()
    return res


def main():
    a, b, mf = sys.argv[1], sys.argv[2], sys.argv[3]
    workers = int(sys.argv[4]) if len(sys.argv) > 4 else 3
    maps = [list(map(int, l.split())) for l in open(mf) if l.strip()]
    jobs = [(mp, sw) for mp in maps for sw in (0, 1)]

    def run(j):
        mp, sw = j
        r = play([b, a] if sw else [a, b], mp)
        return (r[1], r[0]) if sw else (r[0], r[1])

    with ThreadPoolExecutor(workers) as ex:
        out = list(ex.map(run, jobs))
    w = sum(1 for x, y in out if x > y); l = sum(1 for x, y in out if x < y); d = len(out) - w - l
    diff = sum(x - y for x, y in out)
    print(f"A={a} vs B={b}: A wins {w}, B wins {l}, draws {d}, diff {diff:+d} over {len(out)} games")


main()
