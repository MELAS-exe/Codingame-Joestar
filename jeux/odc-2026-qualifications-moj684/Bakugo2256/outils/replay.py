"""Replay a CodinGame test-game log (bot prints 'MAP ...' on stderr) and print per-turn stats.
usage: python replay.py <log> [--board]"""
import re, sys

def parse(path):
    L = open(path, encoding='utf-8').read().split('\n')
    mp = None; moves = {0: [], 1: []}; cur = None; buf = []
    for l in L:
        m = re.match(r'frame (\d+) agent (\d)', l)
        if m:
            if cur is not None and buf: moves[cur].append(buf)
            cur = int(m.group(2)); buf = []; continue
        if l.startswith('result'):
            if cur is not None and buf: moves[cur].append(buf)
            cur = None; continue
        s = l.strip()
        if 'MAP ' in s:
            mp = list(map(int, s.split('MAP ')[1].split()))
            continue
        if cur is None: continue
        if s.startswith('stdout:'): s = s[7:].strip()
        elif l.startswith('      ') and re.match(r'^(\d+|NONE)$', s): pass
        else: continue
        if re.match(r'^(\d+|NONE)$', s): buf.append(s)
    return mp, moves

def main():
    mp, moves = parse(sys.argv[1])
    n, e = mp[0], mp[1]
    adj = [[] for _ in range(n)]
    for i in range(e):
        a, b = mp[2 + 2 * i], mp[3 + 2 * i]; adj[a].append(b); adj[b].append(a)
    s0, s1 = mp[2 + 2 * e], mp[3 + 2 * e]
    u = [[0] * n, [0] * n]; tol = [[5] * n, [5] * n]
    u[0][s0] = 5; u[1][s1] = 5; tol[0][s0] = 4; tol[1][s1] = 4
    ctrl = lambda p: 0 if u[0][p] > u[1][p] else (1 if u[1][p] > u[0][p] else -1)
    deg = [len(a) for a in adj]
    print(f"N={n} E={e} start me={s0}(deg{deg[s0]}) opp={s1}(deg{deg[s1]})  maxdeg={max(deg)} avgdeg={2*e/n:.1f}")
    T = min(len(moves[0]), len(moves[1]))
    dump = int(sys.argv[2]) if len(sys.argv) > 2 else -1
    for t in range(T):
        if t == dump:
            with open('state.txt', 'w') as f:
                f.write(f"{n} {e}\n" + " ".join(map(str, mp[2:2 + 2 * e])) + f"\n{t}\n")
                for p in range(n): f.write(f"{u[0][p]} {tol[0][p]} {u[1][p]} {tol[1][p]}\n")
            print("dumped state before turn", t)
        c = [ctrl(p) for p in range(n)]
        can = [[tol[q][p] > 0 and (u[q][p] > 0 or any(c[w] == q for w in adj[p])) for p in range(n)] for q in range(2)]
        desc = []
        for q in range(2):
            mv = moves[q][t]
            tg = [int(x) for x in mv[:5]]
            sp = None if mv[5] == 'NONE' else int(mv[5])
            cnt = {}
            for x in tg:
                if 0 <= x < n and can[q][x]: cnt[x] = cnt.get(x, 0) + 1
            for x, k in cnt.items(): u[q][x] += k; tol[q][x] -= 1
            parts = []
            for x, k in sorted(cnt.items(), key=lambda z: -z[1]):
                tag = 'E' if u[1 - q][x] > 0 else ('N' if u[q][x] == k else 'S')  # E=contested N=new S=stack
                parts.append(f"{x}x{k}{tag}")
            desc.append((q, parts, sp))
        for q in range(2):
            sp = desc[q][2]
            if sp is not None and u[q][sp] >= 5:
                u[q][sp] -= 5
                for w in adj[sp]: u[q][w] += 1
        c = [ctrl(p) for p in range(n)]
        dec = [[0] * n, [0] * n]
        for p in range(n):
            c0 = sum(1 for w in adj[p] if c[w] == 0); c1 = sum(1 for w in adj[p] if c[w] == 1)
            if u[0][p] > 0 and c1 > c0: dec[0][p] = 1
            if u[1][p] > 0 and c0 > c1: dec[1][p] = 1
        for p in range(n):
            u[0][p] -= dec[0][p]; u[1][p] -= dec[1][p]
        c = [ctrl(p) for p in range(n)]
        cc = [c.count(0), c.count(1)]
        line = f"t{t:2d} ctrl {cc[0]:2d}-{cc[1]:2d} units {sum(u[0]):3d}-{sum(u[1]):3d} |"
        for q, parts, sp in desc:
            line += f" {'ME ' if q == 0 else 'OPP'} {' '.join(parts):22s} sp={sp if sp is None else f'{sp}(d{deg[sp]})'} |"
        print(line)

main()
