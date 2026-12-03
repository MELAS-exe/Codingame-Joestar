# Sembene : méthode

## En bref

- **Meilleure soumission :** v1 (glouton) au début de la compétition ; le meilleur bot, **v5**, n'est pas soumis
  (règle d'équipe : comprendre le jeu d'abord, une soumission à la fois) : [bots/Player_v5.java](bots/Player_v5.java)
- **Langage :** Java
- **Idée principale :** simuler exactement un tour (règles vérifiées sur de vraies parties) et chercher le meilleur
  coup (5 placements + propagation) contre le coup adverse prédit par la même recherche vue de son côté.

## Comment le bot joue (v5)

1. Lecture de l'entrée ; l'horloge démarre après la lecture (le temps de l'adversaire ne compte pas).
2. Prédiction adverse : notre recherche sur l'état miroir (14 ms), plus deux coups simples (glouton, et « tout sur
   un hub + propagation »).
3. Notre coup : toutes les répartitions des 5 unités sur les 7 planètes les plus intéressantes (dont les 2 meilleurs
   hubs de propagation), × toutes les propagations possibles, simulées contre les 3 coups adverses (moyenne) ; puis
   raffinement aléatoire du meilleur coup (déplacer une unité ou la propagation) jusqu'à 38 ms.
4. Évaluation : 10 par planète contrôlée, marges d'unités (plafonnées), planètes libres atteignables, territoire BFS
   (0,2 planète par planète libre plus proche de nous), qui s'efface sur les 10 derniers tours. Dernier tour : le
   nombre de planètes seulement.

## Ce qui a marché

| Version | Changement | Effet mesuré |
|---|---|---|
| v2 | Recherche avec simulation exacte d'un tour | 14 parties en ligne contre le top 7 (`--replay`) : écart total +140 contre -71 pour v1 |
| v3 | + la recherche adverse (état miroir) dans les hypothèses | mêmes 14 parties : +113 contre -4 pour v2 ; 18 parties contre le top 9 ensuite : 11 gagnées, 2 nulles, +170 |
| v5 | + hubs de propagation toujours essayés, raffinement, territoire 0,2 | arbitre local, 64 parties sur 32 vraies cartes : +8,3 planètes / partie contre v3 ; raffinement seul +5,2, hubs +2,8, territoire +1,7 |
| v5 | contre le n° 1 (« We are soo back », agent 6951910) | 8 parties : **0 victoire** ; écart total -139 contre -161 pour v3 sur les mêmes parties |

## Ce qui n'a pas marché

| Version | Essai | Pourquoi ça n'a pas marché |
|---|---|---|
| v3 | juger un coup sur son pire cas (plutôt que la moyenne) | en ligne : +58 contre +113 |
| v4 | territoire seul (poids 2) sur v3 | en ligne, 8 mêmes parties : +54 contre +76 pour v3 |
| v5 | territoire à 0,5 planète (comme Bakugo2256) | perd de 5,6 planètes / partie contre le poids 0,2 en local |

## Ce qu'on a appris du n° 1 (partie reconstruite, 1 contre 37)

- Les planètes restent à égalité jusqu'au tour 10 (14 contre 16). La différence, ce sont les **unités** : les nôtres
  plafonnent vers 26 dès le tour 7 puis baissent (21 au tour 21) alors qu'on en ajoute 5 par tour ; les siennes
  montent de 3 à 4 par tour (70 au tour 21). On perd environ 5 unités par tour par la règle « planète entourée ».
- Il garde aussi plus de tolérance (137 contre 123 au tour 21) : souvent ses 5 unités sur une seule planète.
- **Piste suivante :** l'économie d'unités dans l'évaluation (différence d'unités, unités menacées d'érosion), ne
  pas poser là où on sera érodé, entourer ses planètes pour l'éroder.

## Outils

- `outils/rules_check.py`, `outils/replay_log.py`, `outils/local_ref.py` : voir le README du jeu.
- `bench.py` : parties fixes contre le haut du classement, rejouées avec chaque version (`--replay`).
- `outils/v5_*.java` : v5 avec une partie coupée, pour mesurer chaque partie.
