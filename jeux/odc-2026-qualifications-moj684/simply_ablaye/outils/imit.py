# compare les coups des meilleurs (vus de leur côté) avec ce que notre bot jouerait dans le même état
import json, sys, glob, subprocess, collections
def load(fn):
    fr = json.load(open(fn))['frames']; G = None; S = []; mv = []; cur = None
    for x in fr[1:]:
        if x.get('agent') == 0:
            for l in x.get('stderr', '').split('\n'):
                if l.startswith('G ') and G is None: G = list(map(int, l[2:].split()))
                if l.startswith('S '): S.append(list(map(int, l[2:].split())))
            cur = [x['stdout'].split()]
        elif x.get('agent') == 1 and cur and 'stdout' in x: cur.append(x['stdout'].split()); mv.append(cur)
    return G, S, mv
def feats(P, adj, s, m):
    # s vu du joueur qui joue : s[i] = (u_moi, tol_moi, u_lui, tol_lui)
    pl = [int(v) for v in m[:5] if v.lstrip('-').isdigit()]
    sp = m[5] if len(m) > 5 else 'NONE'
    d = len(set(pl))
    kinds = collections.Counter()
    for p in pl:
        if not (0 <= p < P): kinds['hors'] += 1; continue
        a, b = s[p][0], s[p][2]
        kinds['à moi' if a > b else 'à lui' if b > a else ('égalité' if a > 0 else 'libre')] += 1
    return d, sp != 'NONE' and sp != '-1', kinds
out = collections.defaultdict(lambda: collections.Counter())
agree = collections.Counter(); tot = collections.Counter()
for fn in sorted(glob.glob(sys.argv[1])):
    G, S, mv = load(fn)
    if not G or len(S) < len(mv): continue
    P, E = G[0], G[1]; adj = [[] for _ in range(P)]
    for i in range(E): a, b = G[2+2*i], G[3+2*i]; adj[a].append(b); adj[b].append(a)
    sa = next(i for i in range(P) if S[0][5*i] > 0); sb = next(i for i in range(P) if S[0][5*i+2] > 0)
    inp = [f"{P} {E}", ' '.join(map(str, G[2:2+2*E])), f"{sb} {sa}"]
    for t, s in enumerate(S[:len(mv)]):
        inp.append(f"{t+1} " + ' '.join(f"{s[5*i+2]} {s[5*i+3]} {s[5*i]} {s[5*i+1]}" for i in range(P)))
    r = subprocess.run(['./probe', sys.argv[2] if len(sys.argv) > 2 else '10'], input='\n'.join(inp) + '\n', capture_output=True, text=True).stdout.split('\n')
    opp = fn.split('_')[1]
    for t, s in enumerate(S[:len(mv)]):
        st = [(s[5*i+2], s[5*i+3], s[5*i], s[5*i+1]) for i in range(P)]
        theirs = mv[t][1]; ours = r[t].split()
        if len(ours) < 6: continue
        ours = ours[:5] + ['NONE' if ours[5] == '-1' else ours[5]]
        same = sorted(theirs[:5]) == sorted(ours[:5]) and theirs[5] == ours[5]
        same_pl = collections.Counter(theirs[:5]) == collections.Counter(ours[:5])
        tot[opp] += 1; agree[opp] += same
        ph = 'début' if t < 8 else 'milieu' if t < P - 5 else 'fin'
        for who, m in (('lui', theirs), ('nous', ours)):
            d, spr, k = feats(P, adj, st, m)
            o = out[(opp, ph, who)]; o['tours'] += 1; o['planètes distinctes'] += d; o['propagation'] += spr
            for kk, vv in k.items(): o[kk] += vv
        out[(opp, ph, 'accord')]['mêmes placements'] += same_pl; out[(opp, ph, 'accord')]['coup identique'] += same
for o in sorted(tot): print(f"adversaire {o}: {tot[o]} tours, coup identique {100*agree[o]/tot[o]:.0f} %")
print()
for (opp, ph, who), c in sorted(out.items()):
    if who == 'accord': continue
    n = c['tours']
    print(f"{opp:8s} {ph:6s} {who:4s} tours {n:3d} | distinctes {c['planètes distinctes']/n:.2f} | propag {100*c['propagation']/n:3.0f} % | unités sur: à moi {c['à moi']/n:.2f} libre {c['libre']/n:.2f} égalité {c['égalité']/n:.2f} à lui {c['à lui']/n:.2f}")
