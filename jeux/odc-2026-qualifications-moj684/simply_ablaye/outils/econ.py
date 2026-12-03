import sys, json
sys.path.insert(0, __import__('os').path.dirname(__file__))
import recon as R
for fn in sys.argv[1:]:
    fr = json.load(open(fn))['frames']
    # rejoue en gardant les totaux
    P, adj, hist, mv = R.recon(fn, verbose=False)
    sp = [sum(1 for m in mv if len(m[pl]) > 5 and m[pl][5] != 'NONE') for pl in (0, 1)]
    dist = [sum(len(set(m[pl][:5])) for m in mv) / len(mv) for pl in (0, 1)]
    print(fn, 'P', P, 'final', hist[-1], 'propagations nous/lui', sp, 'planètes distinctes/tour', [round(d, 2) for d in dist], 'à mi-partie', hist[len(hist)//2])
