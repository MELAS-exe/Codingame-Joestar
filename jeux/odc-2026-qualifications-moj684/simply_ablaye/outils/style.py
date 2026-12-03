# style des deux joueurs dans des logs (G/S de notre bot) : planètes distinctes, propagation, cibles, par phase
import json, sys, glob, collections
sys.path.insert(0, __import__('os').path.dirname(__file__))
def load(fn):
    fr = json.load(open(fn))['frames']; S = []; mv = []; cur = None
    for x in fr[1:]:
        if x.get('agent') == 0:
            S += [list(map(int, l[2:].split())) for l in x.get('stderr', '').split('\n') if l.startswith('S ')]
            cur = [x.get('stdout', '').split()]
        elif x.get('agent') == 1 and cur and 'stdout' in x: cur.append(x['stdout'].split()); mv.append(cur)
    return S, mv
out = collections.defaultdict(collections.Counter)
for fn in sorted(glob.glob(sys.argv[1])):
    S, mv = load(fn)
    if not S: continue
    P = len(S[0]) // 5
    for t, m in enumerate(mv[:len(S)]):
        s = S[t]; ph = 'début' if t < 8 else ('fin' if t >= P - 6 else 'milieu')
        for who, k in (('nous', 0), ('lui', 1)):
            mm = m[k] if len(m) > k else []
            pl = [int(v) for v in mm[:5] if v.lstrip('-').isdigit() and 0 <= int(v) < P]
            o = out[(ph, who)]; o['tours'] += 1; o['distinctes'] += len(set(pl)); o['5 sur 1'] += len(set(pl)) == 1
            o['propage'] += len(mm) > 5 and mm[5] not in ('NONE', '-1')
            for p in pl:
                a, b = (s[5*p], s[5*p+2]) if k == 0 else (s[5*p+2], s[5*p])
                o['sur à soi' if a > b else 'sur à lui' if b > a else ('sur égalité' if a > 0 else 'sur libre')] += 1
for (ph, who), c in sorted(out.items()):
    n = c['tours']
    print(f"{ph:6s} {who:4s} tours {n:4d} | distinctes {c['distinctes']/n:.2f} | 5 sur 1 {100*c['5 sur 1']/n:3.0f} % | propage {100*c['propage']/n:3.0f} % | unités sur : à soi {c['sur à soi']/n:.2f} libre {c['sur libre']/n:.2f} égalité {c['sur égalité']/n:.2f} adverse {c['sur à lui']/n:.2f}")
