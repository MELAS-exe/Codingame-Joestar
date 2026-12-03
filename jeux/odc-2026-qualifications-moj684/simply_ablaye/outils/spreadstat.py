# quand les meilleurs propagent-ils ? gain de la propagation (voisines prises), degré, unités à la source, phase
import json, glob, subprocess, sys, os, collections
sys.path.insert(0, os.path.dirname(__file__))
from imit import load
def sgain(P, adj, st, mv):
    pl = [int(v) for v in mv[:5] if v.lstrip('-').isdigit() and 0 <= int(v) < P]
    sp = mv[5] if len(mv) > 5 else 'NONE'
    if sp in ('NONE', '-1'): return None
    p = int(sp); u = [x[0] for x in st]; o = [x[2] for x in st]
    add = collections.Counter(pl)
    g = 0
    for q in adj[p]:
        b = u[q] + add[q]; before = (b > o[q]) - (o[q] > b); after = (b + 1 > o[q]) - (o[q] > b + 1); g += after - before
    src = u[p] + add[p]
    return len(adj[p]), g, src
stat = {'lui': collections.Counter(), 'nous': collections.Counter()}
gains = {'lui': [], 'nous': []}; tot = collections.Counter()
for fn in sorted(glob.glob('imit/g_*.json')):
    try: G, S, mv = load(fn)
    except Exception: continue
    if not G or len(S) < len(mv) or not mv: continue
    P, E = G[0], G[1]; adj = [[] for _ in range(P)]
    for i in range(E): a, b = G[2+2*i], G[3+2*i]; adj[a].append(b); adj[b].append(a)
    sa = next(i for i in range(P) if S[0][5*i] > 0); sb = next(i for i in range(P) if S[0][5*i+2] > 0)
    inp = [f"{P} {E}", ' '.join(map(str, G[2:2+2*E])), f"{sb} {sa}"] + [f"{t+1} " + ' '.join(f"{s[5*i+2]} {s[5*i+3]} {s[5*i]} {s[5*i+1]}" for i in range(P)) for t, s in enumerate(S[:len(mv)])]
    r = subprocess.run(['./probe2', '5'], input='\n'.join(inp) + '\n', capture_output=True, text=True).stdout.split('\n')
    for t, s in enumerate(S[:len(mv)]):
        st = [(s[5*i+2], s[5*i+3], s[5*i], s[5*i+1]) for i in range(P)]
        o = r[t].split() if t < len(r) else []
        if len(o) < 6: continue
        for who, m in (('lui', mv[t][1]), ('nous', o)):
            tot[who] += 1
            x = sgain(P, adj, st, m)
            if x: gains[who].append(x[1]); stat[who]['n'] += 1; stat[who]['deg'] += x[0]; stat[who]['src'] += x[2]
for who in ('lui', 'nous'):
    g = gains[who]; n = len(g)
    h = collections.Counter(min(x, 4) if x >= 0 else -1 for x in g)
    print(who, f"propagations {n}/{tot[who]} ({100*n/tot[who]:.0f} %)", f"degré moyen source {stat[who]['deg']/n:.1f}", f"unités à la source {stat[who]['src']/n:.1f}",
          'gain immédiat (voisines retournées) :', {k: f"{100*v/n:.0f} %" for k, v in sorted(h.items())})
