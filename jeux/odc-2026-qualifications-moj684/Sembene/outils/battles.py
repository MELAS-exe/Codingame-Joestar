"""Récupère les parties de classement d'une soumission et les range au format des logs de test (nous = joueur 0).

  python battles.py fetch <submission_id>      parties + classement actuel -> ../logs/battles_<id>/
  python battles.py report <submission_id>     victoires / défaites par rang adverse, type de carte, place, taille

Le jeton se lit dans ~/.config/codingame/token (jamais affiché). Environ une requête par seconde, pour rester loin
de la limite (120 par minute).
Chaque partie devient ../logs/battles_<id>/<game_id>.json avec : frames (nous = agent 0, la ligne G de la carte et
la ligne P des départs dans notre premier stderr), scores [nous, eux], opponent, opp_agent, seat (notre place).
Ces fichiers se lisent avec study.py et local_ref.py comme les logs de test.
"""
import json
import os
import sys
import time
import urllib.request

API = "https://www.codingame.com/api/v1"
CH = "odc-2026-qualifications-moj684"
HERE = os.path.dirname(os.path.abspath(__file__))


def get(path):
    tok = open(os.path.expanduser("~/.config/codingame/token")).read().strip()
    req = urllib.request.Request(API + path, headers={"Authorization": "Bearer " + tok})
    for attempt in range(5):
        try:
            with urllib.request.urlopen(req, timeout=60) as r:
                d = json.load(r)
            rem = d.get("limits", {}).get("requests", {}).get("remaining", 100)
            time.sleep(1.0 if rem > 30 else 5.0)
            return d
        except urllib.error.HTTPError as e:
            if e.code == 429:
                time.sleep(int(e.headers.get("Retry-After", "30")) + 1)
                continue
            raise
        except OSError:
            time.sleep(5)
    raise RuntimeError("échec " + path)


def normalize(d, me=None):
    agents = d["agents"]
    if me is None:
        me = next(a["index"] for a in agents if a.get("me"))
    opp = next(a for a in agents if a["index"] != me)
    per = {0: [], 1: []}
    err = ""
    for fr in d["frames"]:
        if "agent" not in fr:
            continue
        a = int(fr["agent"])
        if a == me and not err and ("G " in fr.get("stderr", "") or "MAP " in fr.get("stderr", "")):
            err = fr["stderr"]
        if "stdout" in fr:
            per[a].append(fr["stdout"])
    frames = []
    for k in range(min(len(per[me]), len(per[1 - me]))):
        f0 = {"agent": 0, "stdout": per[me][k]}
        if k == 0:
            f0["stderr"] = "\n".join(l for l in err.splitlines() if l.startswith(("G ", "P ", "POCKETS", "MAP ")))
        frames.append(f0)
        frames.append({"agent": 1, "stdout": per[1 - me][k]})
    sc = d.get("scores") or [0, 0]
    return {"game_id": d["game_id"], "seat": me, "opponent": opp["name"], "opp_agent": opp.get("agent_id"),
            "scores": [sc[me], sc[1 - me]], "turns_us": len(per[me]), "turns_them": len(per[1 - me]),
            "frames": frames}


def fetch(sub):
    out = os.path.join(HERE, "..", "logs", f"battles_{sub}")
    os.makedirs(out, exist_ok=True)
    games, before = [], None
    while True:
        d = get(f"/challenges/{CH}/battles?submission={sub}&limit=100" + (f"&before={before}" if before else ""))
        games += d["battles"]
        before = d.get("next_before")
        if not before:
            break
    print(len(games), "parties de classement")
    board = []
    for off in range(0, 600, 100):
        d = get(f"/challenges/{CH}/leaderboard?offset={off}&limit=100")
        rows = d.get("leaderboard") or d.get("rows") or d.get("players") or []
        board += rows
        if len(rows) < 100:
            break
    json.dump(board, open(os.path.join(out, "_leaderboard.json"), "w", encoding="utf-8"))
    json.dump(games, open(os.path.join(out, "_battles.json"), "w", encoding="utf-8"))
    print(len(board), "lignes de classement")
    from collections import Counter
    ours = Counter(pl.get("agent_id") for g in games for pl in g["players"]).most_common(1)[0][0]
    for g in games:
        p = os.path.join(out, f"{g['game_id']}.json")
        if not g.get("done") or os.path.exists(p):
            continue
        d = get(f"/games/{g['game_id']}?format=json")
        my_agent = next((pl.get("agent_id") for pl in g["players"] if pl.get("me")), None) or ours
        me = next((a["index"] for a in d["agents"] if a.get("agent_id") == my_agent), None)
        try:
            json.dump(normalize(d, me), open(p, "w", encoding="utf-8"))
        except (StopIteration, KeyError, IndexError) as e:
            print("partie illisible", g["game_id"], e)
    print("logs dans", out)


def report(sub):
    sys.path.insert(0, HERE)
    from maps import adjacency, pockets, classify
    out = os.path.join(HERE, "..", "logs", f"battles_{sub}")
    board = json.load(open(os.path.join(out, "_leaderboard.json"), encoding="utf-8"))
    rank = {}
    for r in board:
        rank[r.get("agent_id")] = (r.get("rank"), r.get("score"))
        rank[r.get("nickname")] = (r.get("rank"), r.get("score"))
    for b in json.load(open(os.path.join(out, "_battles.json"), encoding="utf-8")):
        for pl in b["players"]:
            if not pl.get("me") and pl.get("agent_id") in rank:
                rank[pl["nickname"]] = rank[pl["agent_id"]]
    rows = []
    for f in sorted(os.listdir(out)):
        if f.startswith("_") or not f.endswith(".json"):
            continue
        g = json.load(open(os.path.join(out, f), encoding="utf-8"))
        err = g["frames"][0].get("stderr", "") if g["frames"] else ""
        gl = [l for l in err.splitlines() if l.startswith("G ")]
        pl = [l for l in err.splitlines() if l.startswith("P ")]
        kind, n = "?", 0
        if gl and pl:
            parts = gl[0].split()
            n = int(parts[1])
            edges = [tuple(map(int, e.split("-"))) for e in parts[2:]]
            st = tuple(map(int, pl[0].split()[1:3]))
            kind = classify(n, pockets(n, adjacency(n, edges), st, max_gate=1))
        a, b = g["scores"]
        res = "V" if a > b else ("N" if a == b else "D")
        r = rank.get(g.get("opp_agent"), rank.get(g["opponent"], (None, None)))[0]
        rows.append((g["game_id"], g["opponent"], r, g["seat"], n, kind, a, b, res, g["turns_us"], g["turns_them"]))
    print(f"{len(rows)} parties")

    def show(title, key):
        groups = {}
        for row in rows:
            groups.setdefault(key(row), []).append(row)
        print(f"\n{title}")
        for k in sorted(groups, key=lambda x: str(x)):
            rs = groups[k]
            v = sum(1 for x in rs if x[8] == "V")
            nn = sum(1 for x in rs if x[8] == "N")
            diff = sum(x[6] - x[7] for x in rs)
            print(f"  {str(k):34s} {len(rs):3d} parties  {v:3d} V {nn:2d} N {len(rs) - v - nn:3d} D   "
                  f"écart moyen {diff / len(rs):+6.1f}")

    def band(r):
        if r is None:
            return "inconnu"
        for lo, hi in ((1, 10), (11, 30), (31, 60), (61, 100), (101, 200)):
            if lo <= r <= hi:
                return f"rang {lo:3d}-{hi}"
        return "rang 201+"

    show("Par rang adverse (classement actuel)", lambda x: band(x[2]))
    show("Par type de carte", lambda x: x[5])
    show("Par place (0 = premier à jouer)", lambda x: x[3])
    show("Par taille de carte", lambda x: f"{(x[4] // 20) * 20:2d}-{(x[4] // 20) * 20 + 19} planètes")
    print("\nDéfaites (partie, adversaire, rang, place, planètes, carte, score)")
    for x in sorted(rows, key=lambda x: x[6] - x[7]):
        if x[8] != "V":
            short = "" if x[9] == x[10] else f"  tours {x[9]}/{x[10]}"
            print(f"  {x[0]} {x[1][:22]:22s} {str(x[2]):>4s} {x[3]} {x[4]:3d} {x[5][:26]:26s} {x[6]:4.0f}-{x[7]:<4.0f}{short}")


if __name__ == "__main__":
    {"fetch": fetch, "report": report}[sys.argv[1]](sys.argv[2])
