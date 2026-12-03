# pour chaque partie : planètes, unités totales, propagations par tour ; tour où l'écart de planètes se crée
import json, sys
for fn in sys.argv[1:]:
    fr = json.load(open(fn))['frames']
    S = []; mv = []; cur = None
    for x in fr[1:]:
        if x.get('agent') == 0:
            S += [list(map(int, l[2:].split())) for l in x.get('stderr', '').split('\n') if l.startswith('S ')]
            cur = [x['stdout'].split()]
        elif x.get('agent') == 1 and cur: cur.append(x['stdout'].split()); mv.append(cur)
    P = len(S[0]) // 5
    rows = []
    for t, s in enumerate(S):
        a = sum(s[5*i] > s[5*i+2] for i in range(P)); b = sum(s[5*i+2] > s[5*i] for i in range(P))
        ua = sum(s[5*i] for i in range(P)); ub = sum(s[5*i+2] for i in range(P))
        ta = sum(s[5*i+1] for i in range(P)); tb = sum(s[5*i+3] for i in range(P))
        rows.append((t+1, a, b, ua, ub, ta, tb))
    spr = [[1 if len(m[pl]) > 5 and m[pl][5] != 'NONE' else 0 for m in mv] for pl in (0, 1)]
    one = [[1 if len(set(m[pl][:5])) == 1 else 0 for m in mv] for pl in (0, 1)]
    # premier tour à partir duquel lui > nous en planètes pour de bon
    first = next((r[0] for i, r in enumerate(rows) if all(rr[2] > rr[1] for rr in rows[i:])), None)
    print(f"\n{fn} P={P} fin nous {rows[-1][1]} lui {rows[-1][2]} ; il passe devant pour de bon au tour {first}")
    print(f"  propagations nous/lui : {sum(spr[0])}/{sum(spr[1])} ; tours 5-sur-1 : {sum(one[0])}/{sum(one[1])} sur {len(mv)}")
    for r in rows:
        if r[0] in (1, 3, 5, 8, 10, 12, 15, 20, 25, 30, 40, 50, 60, 80) or r[0] == first:
            print(f"  t{r[0]:2d} planètes {r[1]:2d}-{r[2]:2d} unités {r[3]:3d}-{r[4]:3d} tolérance restante {r[5]}-{r[6]}")
