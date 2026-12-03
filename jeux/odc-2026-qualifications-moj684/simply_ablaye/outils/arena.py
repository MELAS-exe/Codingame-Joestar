# arène locale : python3 arena.py ./botA ./botB [--jobs 8] ; cartes = maps/*.json (lignes G et S de v3d), deux places
import glob, json, subprocess, sys, os
from concurrent.futures import ThreadPoolExecutor
def load_maps():
    out = []
    for f in sorted(glob.glob(os.path.join(os.path.dirname(__file__), '..', 'maps', '*.json'))):
        for x in json.load(open(f))['frames']:
            e = x.get('stderr', '')
            g = [l for l in e.split('\n') if l.startswith('G ')]; s = [l for l in e.split('\n') if l.startswith('S ')]
            if g and s:
                G = list(map(int, g[0][2:].split())); S = list(map(int, s[0][2:].split())); P = G[0]
                edges = [(G[2+2*i], G[3+2*i]) for i in range(G[1])]
                a = next(i for i in range(P) if S[5*i] > 0); b = next(i for i in range(P) if S[5*i+2] > 0)
                out.append((os.path.basename(f), P, edges, a, b)); break
    return out
def own(u, i):
    return 1 if u[i][0] > u[i][1] else 2 if u[i][1] > u[i][0] else 0
def play(cmds, P, edges, starts):
    adj = [[] for _ in range(P)]
    for a, b in edges: adj[a].append(b); adj[b].append(a)
    u = [[0, 0] for _ in range(P)]; tol = [[5, 5] for _ in range(P)]
    u[starts[0]][0] = 5; tol[starts[0]][0] = 4; u[starts[1]][1] = 5; tol[starts[1]][1] = 4
    bots = [subprocess.Popen(c, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, bufsize=1) for c in cmds]
    try:
        for b in bots: b.stdin.write(f"{P} {len(edges)}\n" + ''.join(f"{a} {c}\n" for a, c in edges))
        for t in range(P):
            O = [own(u, i) for i in range(P)]
            R = [[tol[i][pl] > 0 and (u[i][pl] > 0 or any(O[q] == pl+1 for q in adj[i])) for i in range(P)] for pl in (0, 1)]
            acts = []
            for pl, b in enumerate(bots):
                b.stdin.write(''.join(f"{u[i][pl]} {tol[i][pl]} {u[i][1-pl]} {tol[i][1-pl]} {1 if R[pl][i] else 0}\n" for i in range(P))); b.stdin.flush()
            for pl, b in enumerate(bots):
                acts.append([b.stdout.readline().strip() for _ in range(6)])
            for pl in (0, 1):
                ps = [int(v) for v in acts[pl][:5] if v.lstrip('-').isdigit()]
                for p in set(ps):
                    if 0 <= p < P and R[pl][p]: u[p][pl] += ps.count(p); tol[p][pl] -= 1
            for pl in (0, 1):
                sp = acts[pl][5]
                if sp.isdigit() and int(sp) < P and u[int(sp)][pl] >= 5:
                    p = int(sp); u[p][pl] -= 5
                    for q in adj[p]: u[q][pl] += 1
            O = [own(u, i) for i in range(P)]
            loss = []
            for i in range(P):
                c1 = sum(O[q] == 1 for q in adj[i]); c2 = sum(O[q] == 2 for q in adj[i])
                if c2 > c1 and u[i][0] > 0: loss.append((i, 0))
                if c1 > c2 and u[i][1] > 0: loss.append((i, 1))
            for i, pl in loss: u[i][pl] -= 1
            s0 = sum(x[0] for x in u); s1 = sum(x[1] for x in u)
            if s0 == 0 or s1 == 0: break
            O = [own(u, i) for i in range(P)]
            if all(o == 1 for o in O) or all(o == 2 for o in O): break
        if sum(x[0] for x in u) == 0: return -P
        if sum(x[1] for x in u) == 0: return P
        O = [own(u, i) for i in range(P)]
        return O.count(1) - O.count(2)
    finally:
        for b in bots: b.kill()
if __name__ == '__main__':
    A, B = sys.argv[1], sys.argv[2]; jobs = int(sys.argv[sys.argv.index('--jobs')+1]) if '--jobs' in sys.argv else 4
    cA = A.split(); cB = B.split()
    maps = load_maps(); tasks = []
    for name, P, e, a, b in maps:
        tasks.append((P, lambda P=P, e=e, a=a, b=b: play([cA, cB], P, e, (a, b))))
        tasks.append((P, lambda P=P, e=e, a=a, b=b: -play([cB, cA], P, e, (a, b))))
    with ThreadPoolExecutor(jobs) as ex: resP = list(ex.map(lambda t: (t[0], t[1]()), tasks))
    res = [r for _, r in resP]
    for lab, f in (('P<=70', lambda p: p <= 70), ('P>70', lambda p: p > 70)):
        rr = [r for p, r in resP if f(p)]
        if rr: print(f"  {lab}: {sum(r>0 for r in rr)} V / {sum(r<0 for r in rr)} D / {sum(r==0 for r in rr)} N, écart {sum(rr)/len(rr):+.2f} ({len(rr)} parties)")
    w = sum(r > 0 for r in res); l = sum(r < 0 for r in res)
    print(f"{A} contre {B} : {w} V / {l} D / {len(res)-w-l} N, écart moyen {sum(res)/len(res):+.2f} sur {len(maps)} cartes")
