"""Compare des versions sur les mêmes parties.

  python bench.py new <bot> <agent_id> [<agent_id> ...] --games 2   joue contre ces adversaires et garde les parties
  python bench.py run <bot>                                         rejoue les parties gardées avec ce bot
  --file f.json : autre fichier de parties (ex. des parties de classement perdues)

Les parties gardées sont dans bench_games.json. Le score d'une partie = nos planètes - celles de l'adversaire.
"""
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
CG = os.path.join(HERE, "..", "..", "..", "outils", "cg.py")
GAMES = sys.argv[sys.argv.index("--file") + 1] if "--file" in sys.argv else os.path.join(HERE, "bench_games.json")
CHALLENGE = "odc-2026-qualifications-moj684"


def play(bot, extra, save=None):
    extra = extra + (["--save-log", save] if save else [])
    out = subprocess.run([sys.executable, CG, "test", "challenge", CHALLENGE, bot] + extra,
                         capture_output=True, text=True, encoding="utf-8").stdout.strip().splitlines()
    line = out[-1] if out else ""
    m = re.search(r"partie (\d+), ranks scores (.*?) ; place (\d)", line)
    if not m:
        return None, line
    scores = [float(x) for x in re.findall(r" (-?[\d.]+)(?:,|$)", m.group(2))]
    place = int(m.group(3))
    # scores are in seat order: in a replay from the second seat ours is not first, so orient them by our place
    if scores[0] != scores[1] and (place == 1) != (scores[0] > scores[1]):
        scores = scores[::-1]
    return {"game": int(m.group(1)), "me": scores[0], "them": scores[1], "place": place}, line


def main():
    cmd, bot = sys.argv[1], sys.argv[2]
    if cmd == "new":
        n = int(sys.argv[sys.argv.index("--games") + 1]) if "--games" in sys.argv else 2
        agents = [a for a in sys.argv[3:] if a.isdigit() and a != str(n)]
        games = []
        for a in agents:
            for _ in range(n):
                os.makedirs(os.path.join(HERE, "logs"), exist_ok=True)
                r, line = play(bot, ["--opponents", a], os.path.join(HERE, "logs", f"{a}_{len(games)}.json"))
                print(a, line, flush=True)
                if r:
                    games.append({"agent": a, "game": r["game"], "diff": r["me"] - r["them"]})
        json.dump(games, open(GAMES, "w"), indent=1)
        return
    games = json.load(open(GAMES))
    total = base = wins = 0
    for g in games:
        r, line = play(bot, ["--replay", str(g["game"])])
        if not r:
            print(g["game"], "PROBLÈME", line, flush=True)
            continue
        d = r["me"] - r["them"]
        total += d
        base += g["diff"]
        wins += r["place"] == 1
        print(f"{g['agent']} partie {g['game']}: {r['me']:g}-{r['them']:g} (écart {d:+g}, référence {g['diff']:+g})", flush=True)
    print(f"TOTAL écart {total:+g} (référence {base:+g}), {wins}/{len(games)} gagnées  [{os.path.basename(bot)}]")


if __name__ == "__main__":
    main()
