# SPSA : règle les 17 poids de l'évaluation pour que notre bot joue le plus souvent les coups des meilleurs
import json, glob, subprocess, random, math, sys, os, collections
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(__file__))
from imit import load
W0 = [3.5, 6.5, 0.35, 2.30, 0.25, 0.55, 0.45, 0.60, 2.6, 1.05, 0.90, 0.75, 0.50, 0.20, 0.70, 0.65, 1.45]
BUD = sys.argv[2] if len(sys.argv) > 2 else '5'
games = []
for fn in sorted(glob.glob(sys.argv[1])):
    try: G, S, mv = load(fn)
    except Exception: continue
    if not G or len(S) < len(mv) or not mv: continue
    P, E = G[0], G[1]
    sa = next(i for i in range(P) if S[0][5*i] > 0); sb = next(i for i in range(P) if S[0][5*i+2] > 0)
    inp = [f"{P} {E}", ' '.join(map(str, G[2:2+2*E])), f"{sb} {sa}"]
    for t, s in enumerate(S[:len(mv)]):
        inp.append(f"{t+1} " + ' '.join(f"{s[5*i+2]} {s[5*i+3]} {s[5*i]} {s[5*i+1]}" for i in range(P)))
    games.append(('\n'.join(inp) + '\n', [m[1] for m in mv]))
print('parties', len(games), 'tours', sum(len(g[1]) for g in games), flush=True)
def score_game(g, w):
    env = dict(os.environ, W=','.join(f"{x:.4f}" for x in w))
    r = subprocess.run(['./probe2', BUD], input=g[0], capture_output=True, text=True, env=env).stdout.split('\n')
    sc = 0; n = 0
    for t, theirs in enumerate(g[1]):
        if t >= len(r) or len(r[t].split()) < 6: continue
        o = r[t].split(); ours = collections.Counter(o[:5]); th = collections.Counter(theirs[:5])
        ov = sum((ours & th).values()) / 5
        spo = 'NONE' if o[5] == '-1' else o[5]
        sc += 0.7 * ov + 0.3 * (spo == (theirs[5] if len(theirs) > 5 else 'NONE')); n += 1
    return sc, n
def obj(w):
    with ThreadPoolExecutor(9) as ex: res = list(ex.map(lambda g: score_game(g, w), games))
    return sum(a for a, b in res) / max(1, sum(b for a, b in res))
th = [math.log(x) for x in W0]
base = obj(W0); print('accord de départ', round(base, 4), flush=True)
best = (base, W0[:])
it = int(sys.argv[3]) if len(sys.argv) > 3 else 40
for k in range(1, it + 1):
    a = 0.25 / (k ** 0.602) * 3; c = 0.15 / (k ** 0.101)
    d = [random.choice((-1, 1)) for _ in th]
    wp = [math.exp(t + c * di) for t, di in zip(th, d)]; wm = [math.exp(t - c * di) for t, di in zip(th, d)]
    fp, fm = obj(wp), obj(wm)
    g = [(fp - fm) / (2 * c * di) for di in d]
    th = [t + a * gi for t, gi in zip(th, g)]
    th = [max(math.log(0.02), min(math.log(30), t)) for t in th]
    cur = [math.exp(t) for t in th]
    if k % 5 == 0:
        f = obj(cur)
        if f > best[0]: best = (f, cur[:])
        print(k, 'accord', round(f, 4), 'meilleur', round(best[0], 4), 'W=' + ','.join(f"{x:.3f}" for x in cur), flush=True)
print('MEILLEUR', round(best[0], 4), 'W=' + ','.join(f"{x:.3f}" for x in best[1]), flush=True)
