# surveillance : toutes les 10 min, points et % de classement de Joestar et des Sénégalais suivis ; s'arrête (ALERTE)
# si quelqu'un passe devant nous. Historique ajouté à POINTS.md.
import json, subprocess, time, datetime, os, urllib.request
API = 'https://www.codingame.com/api/v1'; CH = 'odc-2026-qualifications-moj684'
TOK = open(os.path.expanduser('~/.config/codingame/token')).read().strip()
WATCH = ['Pikathu', 'Zigfreak2022', 'Mouhasup', 'ndeyefatousow1962', 'yenesaay']
F = os.path.expanduser('~/codingame/joestar-repo/src/jeux/odc-2026-qualifications-moj684/simply_ablaye/POINTS.md')
def get(path):
    req = urllib.request.Request(API + path, headers={'Authorization': 'Bearer ' + TOK})
    return json.load(urllib.request.urlopen(req, timeout=60))
first = True
prev_ahead = None
while True:
    try:
        me = get(f'/challenges/{CH}/progress')
        rows = []
        for off in range(0, 700, 100):
            r = get(f'/challenges/{CH}/leaderboard?limit=100&offset={off}').get('rows', [])
            rows += r
            if len(r) < 100: break
        by = {r['nickname']: r for r in rows}
        t = datetime.datetime.now(datetime.timezone.utc).strftime('%H:%M')
        cells = [f"Joestar (soumission {me['submission_id']}) {me['score']} / {me['rank']}e / {me['percentage']} %"]
        ahead = []
        for n in WATCH:
            r = by.get(n)
            if r:
                cells.append(f"{n} {r['score']} / {r['rank']}e / {r.get('percentage')} %")
                if r['rank'] < me['rank']: ahead.append(f"{n} ({r['score']}, {r['rank']}e, classement {'terminé' if r.get('percentage') == 100 else 'en cours ' + str(r.get('percentage')) + ' %'})")
        if first:
            with open(F, 'a') as f: f.write('\n## Surveillance du Sénégal (points / rang / % de classement)\n\n| Heure (UTC) | Relevé |\n|---|---|\n')
            first = False
        with open(F, 'a') as f: f.write(f"| {t} | {' ; '.join(cells)} |\n")
        print(t, ' ; '.join(cells), flush=True)
        names = set(a.split(' (')[0] for a in ahead)
        if prev_ahead is not None and names - prev_ahead:
            print('ALERTE nouveau devant nous :', ' ; '.join(a for a in ahead if a.split(' (')[0] in names - prev_ahead), flush=True); break
        prev_ahead = names
    except Exception as e:
        print('erreur', e, flush=True)
    time.sleep(600)
