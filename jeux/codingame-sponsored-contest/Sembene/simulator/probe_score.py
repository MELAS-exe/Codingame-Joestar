"""Score at chosen turns of a recorded real game: replays its moves on CodinGame and stands still from
turn K until the ghosts catch it (CodinGame is deterministic, so it is the same game up to K).

usage: python probe_score.py ../learning/logs-full/v22-test7.json 640 643 644 650
"""
import json, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cg_tests

d = json.load(open(sys.argv[1]))
moves = "".join((f.get("stdout") or "").strip()[:1] for f in d["frames"] if (f.get("stdout") or "").strip())
for k in map(int, sys.argv[2:]):
    code = """import java.util.*;
class Player {
    public static void main(String[] a) {
        Scanner in = new Scanner(System.in);
        int h = in.nextInt(), w = in.nextInt(), n = in.nextInt();
        String moves = "%s";
        for (int turn = 1; ; turn++) {
            for (int i = 0; i < 4; i++) in.next();
            for (int i = 0; i < n; i++) { in.nextInt(); in.nextInt(); }
            System.out.println(turn >= %d ? "B" : String.valueOf(moves.charAt(turn - 1)));
        }
    }
}""" % (moves, k)
    r = cg_tests.play(code, d["test"])
    print(f"stop at turn {k}: score {r['score']}, {r['turns']} turns", flush=True)
