# simply_ablaye : méthode

## En bref

- **Meilleure soumission :** v1, 22,43 points, 100 %, le 2026-12-03 : [bots/bot_v1.cpp](bots/bot_v1.cpp)
- **Langage :** C++
- **Idée principale :** v2 simule exactement un tour et cherche les 5 placements + propagation qui maximisent
  planètes contrôlées + territoire (planètes plus proches de nous que de l'adversaire).

## Comment le bot joue

- **v1 :** liste des cibles (planète vide 1 unité, ennemie ses unités +1, défense), sac à dos sur 5 unités, reste
  sur notre planète la plus ouverte, propagation si elle prend au moins 2 voisines.
- **v2 :** simulateur exact des règles ; recherche locale (hill climbing) sur notre coup contre un coup adverse
  prédit (même recherche du point de vue adverse), en 42 ms. Évaluation : planètes contrôlées, territoire BFS
  (pèse moins en fin de partie), marge d'unités et tolérance restante sur la frontière.

## Ce qui a marché

| Version | Changement | Effet mesuré |
|---|---|---|
| v2 | simulation + territoire | rejoue 2 défaites de v1 : 21-5 contre Apollo, 26-0 contre CHEM |

## Ce qui n'a pas marché

| Version | Essai | Pourquoi ça n'a pas marché |
|---|---|---|
| v1 | glouton sans vision du territoire | reste enfermé derrière un pont pris par l'adversaire |

## Outils

- `outils/check.py log.json` : vérifie le simulateur sur un log sauvegardé par `cg.py --save-log` d'un bot qui écrit
  sur stderr `G P E a b ...` (graphe) et `S ...` (entrée de chaque tour).
