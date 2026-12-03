# ODC Champions 2026 Qualifications

- **Page :** https://www.codingame.com/contests/odc-2026-qualifications-moj684 (IDE :
  https://www.codingame.com/ide/challenge/odc-2026-qualifications-moj684)
- **Identifiant API :** `odc-2026-qualifications-moj684` (compétition, bot programming, 2 joueurs)
- **Dates :** 2026-12-03, de 08:00 à 15:00 UTC. Pas de ligue ni de boss : classement direct entre joueurs.
- **Code de l'arbitre :** pas trouvé sur GitHub. On a reconstruit les règles exactes (voir plus bas).

## Règles (énoncé)

- Un graphe de 16 à 90 planètes, 10 à 200 liens. La partie dure **N tours, N = nombre de planètes**.
- Tu **contrôles** une planète si tu y as **strictement plus** d'unités que l'adversaire. Gagne celui qui contrôle le
  plus de planètes à la fin (ou toutes).
- Chaque tour : **5 unités** à placer (5 lignes, une planète par ligne, on peut répéter la même), puis une 6e ligne :
  la planète d'où faire un **spread** (sacrifier 5 unités = +1 unité sur chaque voisin) ou `NONE`.
- On peut placer sur une planète où on a déjà une unité, ou voisine d'une planète qu'on contrôle (`canAssign`).
- **Tolérance :** 5 par planète et par joueur ; elle baisse de 1 à chaque tour où on place sur cette planète (pas par
  unité : 5 unités sur la même planète coûtent 1). À 0, on ne peut plus y placer. Le spread ne la change pas.
- Après les placements et les spreads : une planète qui a **plus de voisins contrôlés par l'adversaire que par toi**
  te fait perdre 1 unité.
- 1 s au premier tour, 50 ms ensuite.

## Ce qu'on a découvert

| Date | Joueur | Découverte | Preuve |
|---|---|---|---|
| 2026-12-03 | Sembene | Règles exactes, dans l'ordre : placements des deux joueurs (tolérance -1 par planète touchée ce tour), spreads (si 5 unités ou plus), puis la perte de 1 unité calculée avec les contrôles **après** les spreads. Égalité = personne ne contrôle | `Sembene/outils/rules_check.py` prédit 28 tours sur 28 d'une vraie partie ; `canAssign` recalculé juste dans 841 cas sur 841 |
| 2026-12-03 | Sembene | Bonne ouverture : les 5 unités sur la planète de départ puis spread depuis elle. On prend tous ses voisins, on garde 5 unités sur la base et on n'use qu'un point de tolérance | Joué par le 2e du classement au tour 1 |
| 2026-12-03 | Sembene | Mettre tout sur une planète disputée où l'adversaire peut encore placer donne une course aux armements : les deux brûlent leur tolérance pour rien | v1 contre le 2e : 5 tours de suite à 5 unités sur la planète 10 |

## Outils

- `Sembene/outils/Player_v1_log.java` : v1 qui écrit le graphe (`G`) et l'état (`S`) dans stderr à chaque tour.
- `Sembene/outils/rules_check.py log.json` : rejoue un log de ce bot avec nos règles et montre les différences.
- `Sembene/bench.py` : rejoue un jeu fixe de parties contre les meilleurs (`--replay`) pour comparer deux versions.

## Idées à essayer

- Simulation : avec les règles exactes, essayer beaucoup de coups et garder le meilleur (v2 de Sembene).
- Garder la tolérance des planètes clés pour la fin : seul compte le contrôle au dernier tour.
