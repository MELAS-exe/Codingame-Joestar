# Sembene : méthode

## En bref

- **Soumission en cours :** **v7** (soumission 41889202, 2026-12-03 9h14 UTC) :
  [bots/Player_v7.java](bots/Player_v7.java). À 94 % du classement : 30,68 points, rang 72 / 378.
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

## Pourquoi le n° 1 nous bat (16 parties reconstruites, v5 et v7 contre « We are soo back »)

Mesuré avec `outils/study.py` (règles exactes) sur les 16 parties du banc contre le n° 1 : 0 victoire, v7 perd
de 154 planètes au total. Par tour, nous / lui :

| Mesure | Nous | N° 1 |
|---|---|---|
| Unités perdues par érosion (règle « planète entourée ») | **3,34** | **1,16** |
| ... sur une planète qu'il contrôle (nos restes d'attaques) | 1,27 | 0,23 |
| ... sur nos propres planètes (planètes en pointe, entourées) | 1,62 | 0,77 |
| Unités posées sur une planète érodée le même tour | 2,45 sur 5 | 1,49 sur 5 |
| Planètes touchées par tour | 2,51 | 1,86 |
| Tours avec les 5 unités sur une seule planète | 18 % | 38 % (14 % sur une de ses planètes, 14 % sur une des nôtres : attaque à fond, 9 % sur une libre) |
| Propagations par tour (voisines par propagation) | 0,38 (4,3) | 0,47 (4,5) |
| Planètes prises / perdues par tour | 1,09 / 0,90 | 1,44 / 0,71 |

1. **Les unités ne disparaissent que par l'érosion** (et un peu par la propagation : -5 sur la source, +1 par
   voisine). Les deux posent 5 unités par tour ; on en garde 1,4, lui 3,6. Au tour 30 d'une partie typique :
   44 unités contre 90, 15 planètes contre 24. Les planètes sont à égalité jusqu'au tour 10 environ, puis son
   avance en unités lui fait gagner chaque planète disputée.
2. **On se bat dans ses quartiers.** La moitié de nos unités (2,45 sur 5) vont sur des planètes qui sont érodées
   le même tour : planètes à lui ou en pointe dans son territoire. Une pile là-bas perd 1 unité à chaque tour
   jusqu'à disparaître. Notre recherche ne regarde qu'un tour : elle voit +10 pour une planète prise et seulement
   -1 (ERODE) pour l'érosion, pas les unités perdues les tours suivants.
3. **Il concentre.** Quand il attaque, il met souvent les 5 unités sur la même planète (elle tombe, moins
   d'attaques ratées : 0,28 contre 0,35 par tour). On éparpille sur 2,5 planètes par tour : plus de tolérance
   brûlée et plus de petites piles érodables.
4. **Son territoire est compact.** L'érosion sur ses propres planètes est deux fois plus faible : ses planètes ont
   plus de voisines à lui. En fin de partie il ne perd presque plus rien (0,12 par tour sur les 5 derniers tours,
   nous 3,05).

**Ce qu'il faudrait changer (v8) :**

- Compter l'érosion sur plusieurs tours : une pile de u unités sur une planète entourée coûte min(u, tours
  restants, ~5) unités, pas 1 ; et donner aux unités leur vraie valeur (le n° 1 prend une planète pour environ
  3,5 unités posées).
- Préférer une attaque à fond sur une seule planète plutôt que plusieurs attaques partielles (bonus quand
  l'attaque prend la planète, pénalité pour les unités laissées sur une planète qu'on ne prend pas).
- Bonus de compacité : planètes à nous dont la majorité des voisines est à nous (elles ne s'érodent pas).
- Mesures d'ablation locales (v6 contre variantes, 80-89 cartes) : sans le terme UNITS -0,51 planète / partie,
  sans BLOCK -0,47, sans poches -0,29 : le terme d'unités aide déjà un peu, il est trop faible.

## Outils

- `outils/rules_check.py`, `outils/replay_log.py`, `outils/local_ref.py` : voir le README du jeu.
- `bench.py` : parties fixes contre le haut du classement, rejouées avec chaque version (`--replay`).
- `outils/v5_*.java`, `outils/v6_*.java` : versions avec une partie coupée, pour mesurer chaque partie.
- `outils/study.py logs... [--turns]` : statistiques par joueur sur de vraies parties (érosion, placements,
  propagations, attaques, concentration).
- `outils/maps.py [--save cartes.txt]` : catalogue des cartes (poches à 1 ou 2 portes, partie miroir).
