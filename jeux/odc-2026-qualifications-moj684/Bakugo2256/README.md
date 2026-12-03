# Bakugo2256 : méthode

## En bref

- **Meilleure soumission :** v1, 29,72 points, 100 %, le 2026-12-03 : [bots/bot_v1.cpp](bots/bot_v1.cpp)
- **Langage :** C++
- **Idée principale :** simuler exactement un tour et chercher les 5 placements + la propagation qui maximisent
  une évaluation (contrôle, marges, portée, unités, territoire BFS), contre un coup adverse prédit.

## Comment le bot joue

1. Lecture de l'entrée ; l'horloge du tour démarre **après** la lecture de la première ligne du tour (sinon on
   compte le temps de réflexion de l'adversaire et la recherche est coupée trop tôt).
2. Prédiction adverse : la même recherche vue de son côté (sans raffinement), 30 % du temps.
3. Notre coup : remplissage glouton des 5 unités, puis pour chaque planète source possible, une propagation
   (unités manquantes posées dessus d'abord), raffinement des 3 meilleures, puis hill climbing (changer un
   placement ou la propagation) jusqu'à 30 ms.
4. Un coup est noté 0,6 × éval(contre le coup prédit) + 0,4 × éval(contre le coup nul).
5. Évaluation : +1 / -1 par planète contrôlée, +0,15 par unité de marge (plafond 4), portée (planètes où on peut
   poser) × 0,08, différence d'unités × 0,04, **territoire** : +0,5 par planète neutre plus proche de nous que de
   l'adversaire (BFS depuis les planètes contrôlées). Au dernier tour : seulement le nombre de planètes.

## Ce qui a marché

| Version | Changement | Effet mesuré |
|---|---|---|
| v1 (dev) | terme territoire BFS (0,5) | sans lui : enfermé derrière le pont, 7-19 et 4-18 contre les 2 premiers |
| v1 (dev) | horloge démarrée après la lecture de l'entrée | 0 victoire sur 8 → 5 sur 6 contre le top 4 (mêmes graines) |

## Ce qui n'a pas marché

| Version | Essai | Pourquoi ça n'a pas marché |
|---|---|---|
| v1 (dev) | évaluation sans territoire | glouton à 1 tour, ne voit pas la grande zone vide derrière le pont |

## Outils

- `outils/cg.sh test <fichier> C++ [agent_id|default] [seed=N]` : une partie de test, log texte ;
  `outils/cg.sh submit <fichier> C++` : soumission. Le jeton est lu dans `~/.config/codingame/token`.
- `outils/bench.sh <fichier> <tag> [nTop] [graines...]` : parties contre les N premiers du classement, graines fixes.
- Arène locale : `g++ -O2 -std=c++14 -DARENA -o arena.exe bots/bot_vN.cpp` puis
  `./arena.exe outils/maps.txt <varianteA> <varianteB> [budget]` (variantes de paramètres dans `variant()`,
  cartes réelles dans `outils/maps.txt` : `N E a b ... depart0 depart1` par ligne).
