# Bakugo2256 : méthode

## En bref

- **Meilleure soumission :** v4.1, 38,50 points, 100 %, 9e / 495, le 2026-12-03 : [bots/bot_v4_1.cpp](bots/bot_v4_1.cpp) (alioukun v10 + planète verrouillée + pragma O3 de Sembene)
- **Leçon clé :** sur CodinGame on ne fait que ~600 simulations par tour (20 000 en local) : mesurer `sims=` dans stderr et tester en local avec `-DSIMCAP=600`, sinon l'arène locale ment.
- **Langage :** C++
- **Compte CodinGame partagé avec simply_ablaye** : chaque soumission remplace celle de l'autre, prévenir avant.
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

- **v3.1** : correctif de temps de v3 (contrôle du temps parfois jamais fait -> 2 timeouts sur 6 contre We are soo back).

| Version | Changement | Effet mesuré |
|---|---|---|
| v1 (dev) | terme territoire BFS (0,5) | sans lui : enfermé derrière le pont, 7-19 et 4-18 contre les 2 premiers |
| v1 (dev) | horloge démarrée après la lecture de l'entrée | 0 victoire sur 8 → 5 sur 6 contre le top 4 (mêmes graines) |
| v2 | graines « 5 unités sur une planète » dans la recherche | carte 222 (pont) : on met enfin 5 sur le pont au tour 1 (le hill climbing une unité à la fois n'y arrivait jamais) |
| v2 | hypothèses adverses = ses coups simples les plus forts (dont propager vers le pont) + 0,5 × pire cas | arène : 61-41 contre la version sans |
| v2 | propagation avec besoin+1 / 5 unités sur la source | carte 222 contre Pikathu : 6-23 → 6-6 ; arène 65-35 (en vidant la source, l'attrition reprenait l'unité gagnée) |
| v2 | portée 0,2, unités 0,08 | arène (auto-jeu) : 47-34 puis 43-35 |

## Ce qui n'a pas marché

| Version | Essai | Pourquoi ça n'a pas marché |
|---|---|---|
| v1 (dev) | évaluation sans territoire | glouton à 1 tour, ne voit pas la grande zone vide derrière le pont |
| v2 (dev) | territoire 0,8 ou 1,2 | arène : perd contre 0,5 |
| v2 (dev) | moins de confiance dans la prédiction (hedge 0,3-0,4) | arène : perd 31-50 |
| v2 (dev) | hill climbing de la prédiction adverse seul | arène : perd 26-38 |
| v4 (dev) | recuit simulé dans la phase stochastique de v10 (T0 = 1 et 3, guide §2) | local : 72-82 et 72-86 contre v4 sans recuit |
| v4 (dev) | calibrage en grille des poids pont/verrou (guide §6) | 0,6/3,0 reste le meilleur (+1172) ; 0,3 : +441 ; 1,2 : +810 ; verrou 1,5 : +643 |
| v4 | planète verrouillée (pont) sur alioukun v10 | local 119-51 mais contre le top 4 pas mieux que v10 (24 parties, bruit) |
| v2 (dev) | opposant `me` en partie de test | c'est le code envoyé contre lui-même (miroir), pas la soumission : inutile pour comparer |

## Outils

- `outils/ref.py A.exe B.exe outils/maps.txt [workers]` : arbitre local (mêmes règles, vérifiées) entre deux bots
  compilés, toutes les cartes aux deux places. Permet de comparer avec les bots des coéquipiers.
- `outils/replay.py log [tour]` : rejoue un log de test (coups des deux joueurs par tour, contrôle, unités) ; avec
  un tour, écrit `state.txt` que le bot compilé avec `-DDEBUGPOS -DVAR=N` relit pour expliquer sa décision.

- `outils/cg.sh test <fichier> C++ [agent_id|default] [seed=N]` : une partie de test, log texte ;
  `outils/cg.sh submit <fichier> C++` : soumission. Le jeton est lu dans `~/.config/codingame/token`.
- `outils/bench.sh <fichier> <tag> [nTop] [graines...]` : parties contre les N premiers du classement, graines fixes.
- Arène locale : `g++ -O2 -std=c++14 -DARENA -o arena.exe bots/bot_vN.cpp` puis
  `./arena.exe outils/maps.txt <varianteA> <varianteB> [budget]` (variantes de paramètres dans `variant()`,
  cartes réelles dans `outils/maps.txt` : `N E a b ... depart0 depart1` par ligne).
