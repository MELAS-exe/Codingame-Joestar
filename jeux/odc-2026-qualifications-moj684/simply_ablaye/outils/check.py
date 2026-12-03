# vérifie notre compréhension des règles : simule chaque tour depuis l'état lu et compare au tour suivant
import json, sys
def load(fn):
    fr = json.load(open(fn))['frames']
    G = None; states = []; moves = []
    cur = {}
    for x in fr[1:]:
        if x.get('agent') == 0:
            for l in x.get('stderr', '').split('\n'):
                if l.startswith('G '): G = list(map(int, l[2:].split()))
                if l.startswith('S '): states.append(list(map(int, l[2:].split())))
            cur = {0: x['stdout'].split()}
        elif x.get('agent') == 1:
            cur[1] = x['stdout'].split(); moves.append(cur)
    return G, states, moves
def run(fn, tie_keep=False, spread_min=5, attr_owner='after'):
    G, S, M = load(fn); P, E = G[0], G[1]
    adj = [[] for _ in range(P)]
    for i in range(E): a, b = G[2+2*i], G[3+2*i]; adj[a].append(b); adj[b].append(a)
    owner = [0]*P; bad = 0
    for t in range(len(S)-1):
        s = S[t]; u = [[s[5*i], s[5*i+2]] for i in range(P)]; tol = [[s[5*i+1], s[5*i+3]] for i in range(P)]
        for i in range(P):
            if u[i][0] > u[i][1]: owner[i] = 1
            elif u[i][1] > u[i][0]: owner[i] = 2
            elif not tie_keep: owner[i] = 0
        # portée de chaque joueur
        def reach(pl):
            r = set()
            for i in range(P):
                if tol[i][pl] > 0 and (u[i][pl] > 0 or any(owner[q] == pl+1 for q in adj[i])): r.add(i)
            return r
        R = [reach(0), reach(1)]
        mv = M[t]
        for pl in (0, 1):
            ps = [int(v) for v in mv[pl][:5]]
            for p in set(ps):
                if p in R[pl]: u[p][pl] += ps.count(p); tol[p][pl] -= 1
        def upd():
            for i in range(P):
                if u[i][0] > u[i][1]: owner[i] = 1
                elif u[i][1] > u[i][0]: owner[i] = 2
                elif not tie_keep: owner[i] = 0
        upd()
        for pl in (0, 1):
            sp = mv[pl][5] if len(mv[pl]) > 5 else 'NONE'
            if sp != 'NONE':
                p = int(sp)
                if u[p][pl] >= spread_min:
                    u[p][pl] -= 5
                    for q in adj[p]: u[q][pl] += 1
        upd()
        loss = []
        for i in range(P):
            for pl in (0, 1):
                me = sum(owner[q] == pl+1 for q in adj[i]); op = sum(owner[q] == 2-pl for q in adj[i])
                if op > me and u[i][pl] > 0: loss.append((i, pl))
        for i, pl in loss: u[i][pl] -= 1
        n = S[t+1]
        exp = [[n[5*i], n[5*i+2]] for i in range(P)]; et = [[n[5*i+1], n[5*i+3]] for i in range(P)]
        diff = [(i, u[i], exp[i], tol[i], et[i]) for i in range(P) if u[i] != exp[i] or tol[i] != et[i]]
        if diff:
            bad += 1
            if bad <= 4: print('tour', t+1, 'coups', mv, 'diff (planète, prédit, réel, tol prédite, tol réelle):', diff[:6])
    print(fn, 'tours faux', bad, '/', len(S)-1)
for fn in sys.argv[1:]: run(fn)
