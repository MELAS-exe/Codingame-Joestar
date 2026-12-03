"""Outil commun pour l'API CodinGame : infos, parties de test, soumissions, progression.

Le jeton se lit dans ~/.config/codingame/token (jamais dans le dépôt). Pour l'obtenir, voir outils/README.md.

Exemples :
  python outils/cg.py info puzzle codingame-sponsored-contest
  python outils/cg.py test puzzle codingame-sponsored-contest bots/Player_v3.java --testcase 1
  python outils/cg.py tests puzzle codingame-sponsored-contest bots/Player_v3.java          (tous les cas de test)
  python outils/cg.py test challenge <public_id> bots/bot.py --opponents default
  python outils/cg.py test puzzle code-a-la-mode bots/Player_v1.java --opponents default,default   (jeu à 3)
  python outils/cg.py submit puzzle codingame-sponsored-contest bots/Player_v3.java --strip-comments
  python outils/cg.py progress puzzle codingame-sponsored-contest
"""
import argparse, json, os, re, sys, time, urllib.error, urllib.request

API = "https://www.codingame.com/api/v1"
try:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
except AttributeError:
    pass
MAX_CHARS = 100_000
LANGUAGES = {".java": "Java", ".py": "Python3", ".cpp": "C++", ".cc": "C++", ".c": "C", ".cs": "C#",
             ".js": "Javascript", ".ts": "TypeScript", ".go": "Go", ".rs": "Rust", ".kt": "Kotlin", ".php": "PHP",
             ".rb": "Ruby", ".scala": "Scala", ".swift": "Swift", ".lua": "Lua", ".hs": "Haskell", ".dart": "Dart",
             ".pl": "Perl", ".ml": "OCaml", ".fs": "F#", ".clj": "Clojure", ".groovy": "Groovy", ".sh": "Bash"}


def token():
    path = os.path.expanduser("~/.config/codingame/token")
    if not os.path.exists(path):
        sys.exit("Pas de jeton : voir outils/README.md pour en obtenir un (il va dans ~/.config/codingame/token).")
    return open(path).read().strip()


def call(method, path, body=None):
    """One API call; waits as asked on 429 (limits) and 409 (a test game already running)."""
    data = json.dumps(body).encode() if body is not None else None
    for attempt in range(8):
        req = urllib.request.Request(API + path, data=data, method=method,
                                     headers={"Authorization": f"Bearer {token()}", "Content-Type": "application/json"})
        try:
            with urllib.request.urlopen(req, timeout=90) as r:
                return json.loads(r.read().decode() or "{}")
        except urllib.error.HTTPError as e:
            problem = json.loads(e.read().decode() or "{}")
            if e.code == 429:
                wait = float(problem.get("retry_after_seconds", 30)) + 1
                print(f"(limite atteinte, attente {wait:.0f} s)", file=sys.stderr)
                time.sleep(wait)
                continue
            if e.code == 409 and problem.get("test_game_id"):
                wait_done(problem["test_game_id"])
                continue
            sys.exit(f"Erreur {e.code} : {problem.get('detail') or problem.get('title')} -- {problem.get('hint', '')}")
        except urllib.error.URLError as e:
            time.sleep(5)
    sys.exit("L'API ne répond pas.")


def wait_done(game_id):
    while True:
        d = call("GET", f"/test-games/{game_id}?wait=30&format=json")
        if d.get("status") in ("done", "failed"):
            return d


def base(kind, ident):
    return f"/{'puzzles' if kind == 'puzzle' else 'challenges'}/{ident}"


def load_code(path, strip):
    code = open(path, encoding="utf-8").read()
    if strip:   # whole-line // comments only: safe for Java, C, C++, C#, JS, Kotlin, Go, Rust
        code = "\n".join(l for l in code.split("\n") if not l.strip().startswith("//"))
    if len(code) > MAX_CHARS:
        sys.exit(f"Le code fait {len(code)} caractères : la limite est {MAX_CHARS}. Essaie --strip-comments.")
    return code


def language(path, given):
    if given:
        return given
    ext = os.path.splitext(path)[1].lower()
    if ext not in LANGUAGES:
        sys.exit(f"Langage inconnu pour {ext} : précise --language (ex. Java, Python3, C++).")
    return LANGUAGES[ext]


def play(args, testcase=None):
    body = {"language": language(args.file, args.language), "code": load_code(args.file, args.strip_comments)}
    testcase = testcase if testcase is not None else args.testcase
    if args.kind == "puzzle" and testcase is not None:   # optimization / code golf puzzle
        body["testcase"] = testcase
    else:   # multiplayer game: as many opponents as the game needs, e.g. default,default
        if args.replay:   # the same game (map, customers, opponents, seats) with this code
            body["replay_game_id"] = args.replay
        else:
            body["opponents"] = args.opponents.split(",")
            if args.options:   # e.g. "seed=941895870": the map of a game we can't replay
                body["game_options"] = args.options
    d = call("POST", base(args.kind, args.id) + "/test-games?wait=30&format=json", body)
    if d.get("status") not in ("done", "failed") or isinstance(d.get("log"), str):
        if d.get("test_game_id"):
            d = wait_done(d["test_game_id"])
    if d.get("status") == "failed":
        return {"score": None, "problem": d.get("hint"), "log": None}
    log = d.get("log") if isinstance(d.get("log"), dict) else {}
    frames = log.get("frames", [])
    problems = [f.get("referee", "") or f.get("summary", "") for f in frames
                if any(w in (str(f.get("referee", "")) + str(f.get("summary", ""))).lower()
                       for w in ("timeout", "timed out", "in time", "invalid", "error"))]
    score = log.get("metadata", {}).get("score")
    ranks = log.get("ranks")
    if score is None and log.get("scores"):   # multiplayer game: every agent's score, and our place
        me = next((a["index"] for a in log.get("agents", []) if a.get("me")), 0)
        score = log["scores"][me]
        names = {a["index"]: a.get("name") for a in log.get("agents", [])}
        ranks = "scores " + ", ".join(f"{names.get(i, i)} {s:g}" for i, s in enumerate(log["scores"]))
        if log.get("ranking"):
            ranks += f" ; place {log['ranking'][me] + 1}/{len(log['scores'])}"
    return {"score": score, "turns": max(0, len(frames) - 1),
            "problem": problems[0][:150] if problems else None, "log": log, "ranks": ranks}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("command", choices=["info", "test", "tests", "submit", "progress"])
    ap.add_argument("kind", choices=["puzzle", "challenge"])
    ap.add_argument("id", help="le pretty_id du puzzle ou le public_id de la compétition")
    ap.add_argument("file", nargs="?", help="le fichier du bot")
    ap.add_argument("--language", help="Java, Python3, C++... (sinon d'après l'extension)")
    ap.add_argument("--testcase", type=int, help="puzzles d'optimisation : le numéro du cas de test")
    ap.add_argument("--opponents", default="default", help="jeux multijoueurs : default, boss, me ou des agent_id, séparés par des virgules (un par adversaire, ex. default,default)")
    ap.add_argument("--replay", type=int, help="jeux multijoueurs : rejoue la partie de ce numéro (game_id) avec ce code, pour comparer deux versions sur la même partie")
    ap.add_argument("--options", help="jeux multijoueurs : options de la partie, ex. seed=941895870 (la carte d'une partie qu'on ne peut pas rejouer)")
    ap.add_argument("--strip-comments", action="store_true", help="retire les lignes de commentaire // du code envoyé")
    ap.add_argument("--save-log", help="enregistre le log JSON de la partie dans ce fichier (test seulement)")
    args = ap.parse_args()

    if args.command == "info":
        d = call("GET", base(args.kind, args.id))
        print(d.get("title"), "|", d.get("category", ""), "|", d.get("url", ""))
        for t in d.get("testcases", []):
            print(f"  test {t['index']}: {t['title']}")
        print("langages :", ", ".join(l["id"] for l in d.get("languages", [])))
        if d.get("statement"):
            print("\n" + d["statement"])
        return
    if args.command == "progress":
        d = call("GET", base(args.kind, args.id) + "/progress")
        d.pop("limits", None)
        print(json.dumps(d, ensure_ascii=False, indent=1))
        print("(l'API peut afficher l'ancien meilleur score longtemps : vérifie sur le site)")
        return
    if not args.file:
        sys.exit("Donne le fichier du bot.")
    if args.command == "submit":
        body = {"language": language(args.file, args.language), "code": load_code(args.file, args.strip_comments)}
        d = call("POST", base(args.kind, args.id) + "/submissions", body)
        print("soumis :", d.get("submission_id"), "| soumissions restantes :", d.get("limits", {}).get("submits"))
        print("Le score et la complétion se lisent sur le site (historique des soumissions de l'IDE).")
        return
    if args.command == "test":
        r = play(args)
        print(f"score {r['score']}, {r.get('turns')} tours" + (f", partie {r['log']['game_id']}" if (r.get("log") or {}).get("game_id") else "") + (f", ranks {r['ranks']}" if r.get("ranks") else "")
              + (f"  PROBLÈME : {r['problem']}" if r.get("problem") else ""))
        if args.save_log and r.get("log"):
            json.dump(r["log"], open(args.save_log, "w", encoding="utf-8"))
        return
    # tests: every test case of a puzzle
    if args.kind != "puzzle":
        sys.exit("« tests » est pour les puzzles (une partie par cas de test).")
    cases = [t["index"] for t in call("GET", base(args.kind, args.id)).get("testcases", [])]
    total = 0
    for t in cases:
        r = play(args, t)
        total += r["score"] or 0
        print(f"test {t:>2} : score {r['score']}, {r.get('turns')} tours" + (f"  PROBLÈME : {r['problem']}" if r.get("problem") else ""),
              flush=True)
    print(f"total {total}  ({os.path.basename(args.file)})")


if __name__ == "__main__":
    main()
