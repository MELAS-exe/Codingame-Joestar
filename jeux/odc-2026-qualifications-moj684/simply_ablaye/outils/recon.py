# reconstruit une partie depuis un log (ligne G + S du tour 1 + coups des deux joueurs) ; affiche tour par tour
import json, sys
def recon(fn, verbose=True):
    fr = json.load(open(fn))['frames']
    G = S = None; mv = []; cur = None
    for x in fr[1:]:
        if x.get('agent') == 0:
            for l in x.get('stderr', '').split('\n'):
                if l.startswith('G ') and G is None: G = list(map(int, l[2:].split()))
                if l.startswith('S ') and S is None: S = list(map(int, l[2:].split()))
            cur = [x['stdout'].split()]
        elif x.get('agent') == 1 and cur is not None:
            cur.append(x['stdout'].split()); mv.append(cur)
    P = G[0]; adj = [[] for _ in range(P)]
    for i in range(G[1]): a, b = G[2+2*i], G[3+2*i]; adj[a].append(b); adj[b].append(a)
    u = [[S[5*i], S[5*i+2]] for i in range(P)]; tol = [[S[5*i+1], S[5*i+3]] for i in range(P)]
    own = lambda i: 1 if u[i][0] > u[i][1] else 2 if u[i][1] > u[i][0] else 0
    hist = []
    for t, m in enumerate(mv):
        O = [own(i) for i in range(P)]
        R = [[tol[i][pl] > 0 and (u[i][pl] > 0 or any(O[q] == pl+1 for q in adj[i])) for i in range(P)] for pl in (0, 1)]
        for pl in (0, 1):
            ps = [int(v) for v in m[pl][:5] if v.lstrip('-').isdigit()]
            for p in set(ps):
                if 0 <= p < P and R[pl][p]: u[p][pl] += ps.count(p); tol[p][pl] -= 1
        for pl in (0, 1):
            sp = m[pl][5] if len(m[pl]) > 5 else 'NONE'
            if sp.isdigit() and u[int(sp)][pl] >= 5:
                p = int(sp); u[p][pl] -= 5
                for q in adj[p]: u[q][pl] += 1
        O = [own(i) for i in range(P)]; loss = []
        for i in range(P):
            c1 = sum(O[q] == 1 for q in adj[i]); c2 = sum(O[q] == 2 for q in adj[i])
            if c2 > c1 and u[i][0] > 0: loss.append((i, 0))
            if c1 > c2 and u[i][1] > 0: loss.append((i, 1))
        for i, pl in loss: u[i][pl] -= 1
        O = [own(i) for i in range(P)]
        hist.append((O.count(1), O.count(2)))
        if verbose:
            print(f"t{t+1:2d} nous {O.count(1):2d} lui {O.count(2):2d} | nous: {' '.join(m[0])} | lui: {' '.join(m[1])}")
    return P, adj, hist, mv
if __name__ == '__main__':
    P, adj, h, mv = recon(sys.argv[1])
    print('P', P, 'deg', [len(a) for a in adj])
