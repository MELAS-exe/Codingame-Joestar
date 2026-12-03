"""Arène locale pour les bots C++ compilés avec -DARENA (format Bakugo2256 : arena.exe cartes A B budget).

  python arena.py arena.exe A B [--budget 600] [--maps cartes.txt] [--jobs 12]

Chaque carte est jouée aux deux places, en parallèle (une carte par processus). Le budget est un nombre de
simulations par tour : 600 reproduit la vitesse de CodinGame (mesure de Bakugo2256), le local en fait ~20 000.
Affiche : victoires de A, de B, nuls, écart total de planètes (A - B), et l'écart moyen par partie.
"""
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))


def arg(name, default):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def run_one(exe, line, a, b, budget):
    with tempfile.NamedTemporaryFile("w", suffix=".txt", delete=False) as f:
        f.write(line)
        path = f.name
    try:
        out = subprocess.run([exe, path, str(a), str(b), str(budget)], capture_output=True, text=True,
                             timeout=900).stdout
    finally:
        os.unlink(path)
    m = re.search(r"wins (\d+)\s+B\(v-?\d+\) wins (\d+)\s+draws (\d+)\s+diff (-?\d+)", out)
    return tuple(map(int, m.groups())) if m else (0, 0, 0, 0)


def main():
    exe, a, b = sys.argv[1], sys.argv[2], sys.argv[3]
    budget = arg("--budget", "600")
    maps = arg("--maps", os.path.join(HERE, "cartes.txt"))
    jobs = int(arg("--jobs", "12"))
    lines = [l for l in open(maps, encoding="utf-8") if l.strip()]
    with ThreadPoolExecutor(jobs) as ex:
        res = list(ex.map(lambda l: run_one(exe, l, a, b, budget), lines))
    wa, wb, dr, diff = (sum(r[i] for r in res) for i in range(4))
    games = wa + wb + dr
    print(f"A={a} contre B={b}, budget {budget}, {len(lines)} cartes : A {wa} V, B {wb} V, {dr} nuls, "
          f"écart {diff:+d} ({diff / max(1, games):+.2f} / partie)")


if __name__ == "__main__":
    main()
