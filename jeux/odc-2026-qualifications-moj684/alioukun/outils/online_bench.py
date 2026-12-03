"""Banc en ligne : joue un bot contre les N premiers du classement, graines fixes, et résume l'écart de planètes.

  python3 online_bench.py bot.cpp --top 12 --seeds 101,202 [--out res.jsonl] [--skip-me]

Les adversaires sont relus sur le classement à chaque lancement (agents actifs). Une partie à la fois (règle API).
Chaque ligne de --out : {"opp", "rank", "seed", "me", "them", "game_id"}. Le jeton est lu dans
~/.config/codingame/token et n'est jamais affiché.
"""
import argparse
import json
import os
import sys
import time
import urllib.error
import urllib.request

API = "https://www.codingame.com/api/v1"
CH = "odc-2026-qualifications-moj684"


def call(method, path, body=None):
    tok = open(os.path.expanduser("~/.config/codingame/token")).read().strip()
    data = json.dumps(body).encode() if body is not None else None
    for _ in range(20):
        req = urllib.request.Request(API + path, data=data, method=method,
                                     headers={"Authorization": "Bearer " + tok, "Content-Type": "application/json"})
        try:
            with urllib.request.urlopen(req, timeout=60) as r:
                return r.status, json.loads(r.read().decode() or "{}")
        except urllib.error.HTTPError as e:
            txt = e.read().decode()
            try:
                j = json.loads(txt)
            except Exception:
                j = {"raw": txt}
            if e.code == 429:
                time.sleep(int(j.get("retry_after_seconds", 20)) + 1)
                continue
            if e.code == 409 and "poll_url" in txt:
                time.sleep(5)
                continue
            return e.code, j
    return 0, {}


def play(code, opp, seed):
    body = {"language": "C++", "code": code, "opponents": [str(opp)], "game_options": f"seed={seed}"}
    st, d = call("POST", f"/challenges/{CH}/test-games?wait=30&format=json", body)
    for _ in range(40):
        if d.get("status") in ("done", "failed"):
            break
        tid = d.get("test_game_id")
        if not tid:
            break
        st, d = call("GET", f"/test-games/{tid}?wait=30&format=json")
    log = d.get("log") if isinstance(d.get("log"), dict) else {}
    return log


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("bot")
    ap.add_argument("--top", type=int, default=12)
    ap.add_argument("--opps", help="agent_id séparés par des virgules (au lieu du top N)")
    ap.add_argument("--seeds", default="101,202")
    ap.add_argument("--out")
    ap.add_argument("--logdir", help="garde le log JSON de chaque partie (avec notre stderr) dans ce dossier")
    a = ap.parse_args()
    code = open(a.bot).read()
    st, lb = call("GET", f"/challenges/{CH}/leaderboard?limit={a.top + 2}")
    opps = [(r["agent_id"], r["rank"], r["nickname"]) for r in lb["rows"] if not r.get("me")][:a.top]
    if a.opps:
        opps = [(int(x), 0, x) for x in a.opps.split(",")]
    seeds = [int(x) for x in a.seeds.split(",")]
    tot, w, l, d = 0, 0, 0, 0
    out = open(a.out, "a") if a.out else None
    for seed in seeds:
        for agent, rank, nick in opps:
            j = play(code, agent, seed)
            sc = j.get("scores")
            me = them = None
            if isinstance(sc, list) and len(sc) == 2:
                mi = next((x["index"] for x in j.get("agents", []) if x.get("me")), 0)
                me, them = sc[mi], sc[1 - mi]
            if me is None:
                print("??", rank, nick, seed, str(j)[:300], flush=True)
                continue
            diff = me - them
            tot += diff
            w += diff > 0
            l += diff < 0
            d += diff == 0
            if a.logdir:
                os.makedirs(a.logdir, exist_ok=True)
                json.dump(j, open(os.path.join(a.logdir, f"{agent}_{seed}.json"), "w"))
            rec = {"opp": agent, "rank": rank, "seed": seed, "me": me, "them": them, "game_id": j.get("game_id")}
            if out:
                out.write(json.dumps(rec) + "\n")
                out.flush()
            print(f"{rank:3d} {nick[:18]:18s} seed {seed}: {me}-{them}", flush=True)
    print(f"TOTAL {a.bot}: {w} V / {l} D / {d} N, écart {tot:+}")


if __name__ == "__main__":
    main()
