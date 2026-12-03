# Sembene : méthode

## En bref

- **Dernière soumission :** **v7** (soumission 41889202, 2026-12-03 9h14 UTC) :
  [bots/Player_v7.java](bots/Player_v7.java). 30,68 points, rang 72 / 378 à 94 % du classement, puis remplacée
  par une soumission C++ d'un coéquipier à 9h25 (même compte).
- **Candidat (non soumis) :** **v9** = alioukun v10 + `#pragma GCC optimize("O3,unroll-loops")` + 25 ms par tour +
  tolérance sur le mur : [bots/Player_v9.cpp](bots/Player_v9.cpp). Mesures dans « v8-v9 » plus bas.
- **Langage :** Java (v1-v7), C++ (v8-v9)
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
- Mesures d'ablation locales (v6 contre variantes, 80-89 cartes) : **sans le terme ERODE -2,81 planètes / partie**
  (la partie de v6 qui rapporte le plus), sans UNITS -0,51, sans BLOCK -0,47, sans poches -0,29, poches à 8
  -1,61. Même compté sur un seul tour, l'érosion est ce qui rapporte le plus : la compter sur plusieurs tours est
  la piste n° 1. UNITS à 1,0 au lieu de 0,4 : +0,83 planète / partie.

## Pourquoi v7 est faible (77 parties de classement, soumission 41889202)

v7 a joué 77 parties avant d'être remplacée (à 94 %, 30,68 points, rang 72 / 378) : 51 victoires, 2 nulles,
24 défaites. Parties récupérées avec `outils/battles.py` (nos logs de classement contiennent notre stderr, donc la
carte), étudiées avec `outils/study.py`. Zones : « chez nous » = planètes plus proches de notre départ, « milieu »
= même distance des deux départs (les poches en font partie), « chez eux ».

1. **2 parties perdues par timeout (2,6 %)**, tours 17 et 22, les deux à la 2e place : « did not provide 6 input
   lines in due time ». La recherche s'arrête à 38 ms après la lecture : 12 ms de marge seulement pour Java (GC)
   et les serveurs lents. À corriger : environ 30 ms au total.
2. **Cartes à poche : 20 victoires, 15 défaites** (écart moyen +3,5) ; cartes ouvertes : 31 victoires, 9 défaites
   (+16,8).
3. **On ne défend pas chez nous.** Dans les défaites, à la fin, l'adversaire tient 151 planètes de notre zone et
   nous 148 ; nous tenons 21 planètes de la sienne. Sur les cartes à poche perdues : notre zone 52 à nous, 98 à
   lui. Exemple 934101571 (28 planètes, poche de 13 derrière la porte 14) : on prend 13 des 14 planètes du milieu
   au tour 9, mais il prend nos 7 planètes par la planète 1 laissée seule ; poche + porte = la moitié de la carte,
   on perd 12-16. Le bonus de poche de v7 (jusqu'à 2 × 3 par planète ouverte, environ 8 planètes) nous fait
   abandonner la maison.
4. **La partie se perd entre les tours 10 et 25.** Défaites : planètes à égalité au tour 10 (360 contre 357) et
   on mène au milieu (109 contre 71) ; puis nos unités décrochent (843 contre 958 au tour 10, 1 214 contre 1 861
   au tour 30) et il prend notre zone (46 planètes chez nous au tour 10, 106 au tour 25).
5. **Il attaque à fond, on défend au compte-gouttes.** Défaites : 17 % de ses tours = 5 unités sur une de nos
   planètes (nous : 3 %). On pose 2,0 unités par tour sur nos planètes, réparties : notre marge vaut au plus 4
   dans l'évaluation (0,6 × min(marge, 4)), donc aucune planète n'est jamais protégée contre une pile de 5.
6. **Contre les meilleurs, on perd aussi l'ouverture.** Contre le n° 1 : milieu tenu au tour 5 : 20 contre 61
   sur 16 parties. Il pose 5 unités sur une planète neuve au bord de sa zone et propage depuis elle le même tour
   (saut) : 4-5 planètes neutres prises par tour.

### Le mur (idée du joueur, 2026-12-03)

Un **mur défensif** = les planètes de notre zone qui touchent le milieu ou la zone adverse. Tenu, il ferme notre
zone : l'adversaire ne peut poser que sur une planète où il a des unités ou voisine d'une planète qu'il contrôle.
Mesures (`outils/walls.py` sur 75 cartes, `study.py` sur les parties) :

- **Il est court** : 3,5 planètes en moyenne (1 à 2 sur un tiers des cartes), à 2-4 cases du départ. Le mur qui
  ferme notre zone + le milieu fait 3,7 planètes et donne 66 % de la carte.
- **Il résiste à l'érosion** : 95 % de ses planètes ont au moins autant de voisines à nous que de voisines
  adverses quand notre côté est rempli (l'érosion demande strictement plus de voisines adverses).
- **Qui casse le mur de l'autre gagne** : au tour 20, dans nos victoires on a pris 58 % du mur adverse et perdu 16 %
  du nôtre ; dans nos défaites on a perdu 38 % du nôtre et pris 22 % du sien ; contre le n° 1, 39 % perdu, 10 %
  pris.
- **On brûle notre tolérance au lieu de la sienne** : défaites, tour 20 : il nous reste 46 % de notre tolérance
  sur notre mur, à l'attaquant 58 % de la sienne. Quasi aucune planète de mur n'est « définitive » (tolérance
  adverse à 0, ou marge > 5 × sa tolérance restante) : 4 sur 69 pour nous, 14 pour eux. Personne ne joue le mur.
- Règles qui rendent le mur solide : la propagation ignore la tolérance (+1 sur chaque voisine) ; une pile de 5
  coûte 1 point de tolérance comme une unité seule ; une marge de 6 ou plus résiste à une attaque de 5 en un tour ;
  les unités de l'attaquant sur une planète du mur s'érodent si nos voisines y sont plus nombreuses.

**v8 proposée :** mur défensif calculé au tour 1 ; marge de sécurité valorisée jusqu'à 6-7 sur les planètes du
mur (pas 4) ; bonus quand une planète du mur est définitive ; planètes neutres derrière un mur tenu comptées
presque comme à nous ; tolérance restante sur le mur valorisée (défendre par piles de 5) ; bonus de poche plafonné
(ne jamais vider la maison) ; érosion sur plusieurs tours, UNITS 1,0 ; budget de temps 30 ms.

## v8-v9 : partir des meilleurs bots de l'équipe (C++), 2026-12-03 10h

On abandonne Java : le bot officiel de l'équipe est **alioukun v10** (37,38 points, 13e / 439). Compilation locale
avec MSVC (`outils/msvc/build.bat`, en-tête `bits/stdc++.h` de remplacement).

**Mesures sans bruit :** les bots comptent le temps en évaluations (`-DSIMTIME#x` : temps = évaluations × x ms), donc
une partie se rejoue à l'identique. Calibrage sur CodinGame (partie test 934167674, sortie stderr) : v10 fait
**4 146 évaluations par tour** en 28 ms sans pragma, **5 883 avec `#pragma GCC optimize("O3,unroll-loops")`**
(CodinGame compile le C++ sans -O ; aucun bot de l'équipe n'avait ce pragma). Tour le plus long : 59,9 ms sans
pragma, 37,6 ms avec.

| Mesure (75 cartes × 2 places, sauf mention) | Résultat |
|---|---|
| v8 = Bakugo2256 v3 + tolérance sur le mur, arène à 600 simulations | +2,85 planètes / partie contre Bakugo v3 (53-28) ; marge du mur à 7 +0,37 ; territoire scellé -0,43 ; pénalité maison -1,94 |
| la recherche vaut cher : v10 avec la moitié / 2 × / 4 × des évaluations contre v10 (budget bas) | -3,88 / +3,44 / +7,27 |
| v10 : forfaits par timeout en classement (soumission 41890452) | **2 sur 69 parties** (tours 24 et 13) |
| v9 = v10 + pragma + 25 ms + tolérance sur le mur (WT=3), contre v10, budget réel | **+2,81** (69 V, 41 D, 40 N) ; sans le terme du mur -0,81 |
| contre Bakugo2256 v3 (600 simulations) | v10 +8,96, v9 +8,15 : pas de différence mesurable |
| **en ligne contre le top 10** (2 parties chacun, v9 joue, v10 rejoue les mêmes parties, mêmes places : `bench_v9_top10.txt`, `bench_v10_top10.txt`) | **v9 +33 (13 V / 20), v10 -86 (10 V / 20)** : +5,95 par partie pour v9 (écart type 15, t ≈ 1,8) ; v9 meilleur contre 7 adversaires sur 10, pire contre AgentZ (-6) et NIFLHEIM (-25), égal contre Xaragne |

v9 remplit donc la règle de CLASSEMENT.md (bat v10 dans l'arène et au moins autant contre le top). Elle écrit aussi la
carte au tour 1 sur stderr (`G n a-b ...`, `P nous eux`), comme nos bots Java, pour que `outils/battles.py` et
`outils/study.py` puissent relire ses parties de classement (celles de v10 sont illisibles : pas de carte).

## v9 en classement : 36,61 points, 20e (v10 : 37,38), 2026-12-03 10h25

- **Même taux de victoire que v10** : v9 41 V 3 N 12 D (aucun forfait), v10 49 V 6 N 14 D (2 forfaits). L'écart de
  points vient de qui on bat ou perd, pas d'un jeu plus faible. v9 est très fort en place 0 (25 V 1 N 2 D) et plus
  faible en place 1 (16 V 2 N 10 D ; v10 : 26 V 5 N 7 D).
- **Les défaites rejouées** (`v9_losses.json`, `replay_losses_v10.txt`, `replay_losses_v9.txt`, 9 parties rejouables) :
  v9 en classement -75, **v10 sur les mêmes parties -44, v9 rejouée -30**. Les trois plus grosses défaites (4-20, 4-18,
  4-17, place 1, petites cartes à poche) sont perdues **à l'identique par v10** : ce n'est pas le terme du mur. Le
  reste varie beaucoup d'une partie à l'autre pour le même bot (ex. -6 en classement, +27 rejouée) : du bruit.
- **Faiblesse commune à v9 et v10 : petites cartes à poche (21-27 planètes).** Dans les défaites, égalité au tour 10
  (169 contre 172 planètes), puis l'adversaire prend le milieu entre les tours 10 et 20 (milieu tenu 54 contre 92 au
  tour 20) ; on pose plus sur nos propres planètes (2,18 par tour contre 1,88). Exemple 934238102 : personne ne touche
  les 14 planètes du milieu pendant 13 tours, on a plus d'unités (72 contre 60), puis l'adversaire prend 13 planètes
  du milieu en 4 tours (tours 14-17) par propagations, et on ne réagit pas.
- `bench.py` : les rejeux en place 1 lisaient les scores à l'envers (ordre des places) ; corrigé avec la place.

## v11-v12 : la course à la porte, 2026-12-03 11h

- **Ce qui perd nos petites poches** (parties 934238102 et 934236075, perdues à l'identique par v9 et v10) : les deux
  bots vident leur tolérance sur la porte commune (25 contre 25, tolérance 0 des deux côtés). Ensuite la porte ne
  bouge plus que par propagation (+1 par tour au plus) : l'adversaire recharge sa voisine de la porte en propageant
  depuis la planète d'avant (2 et 8 vers 4), propage dans la porte (25 contre 24), puis inonde le milieu.
- **v11** = v9 + terme « course à la porte » (tolérance et unités des voisines, un cinquième de l'anneau suivant) :
  arène contre v10 +1,59 (poids 8), +2,79 (3), -0,27 (20), donc pas mieux que v9 (+2,81) ; en ligne, sauve 1 des 3
  défaites identiques. Abandonnée.
- **Bakugo2256 a trouvé la même chose** (« planète verrouillée », pondérée par la zone que la porte ferme) : v4.1 =
  v10 + verrou + pragma O3 de v9 = **38,32 points, 9e**, record de l'équipe.
- **v12** = v4.1 + les ajouts de v9 (tolérance sur le mur, 25 ms, sécurité de temps, carte sur stderr), fichier
  assemblé par Bakugo2256 (`Bakugo2256/outils/v5_essai_sembene_v9_plus_verrou.cpp`). Arène contre v4.1 (même code, mur
  coupé, 28 ms) : **+2,51 / partie, 80 V sur 150, 28 nuls**. Top 10 en ligne (mêmes 20 parties, `bench_v12_top10.txt` / `bench_v41_top10.txt`) :
  **v12 +40, v4.1 +98 (14 V / 20)**. v12 ne remplit pas la règle (au moins autant contre le top) : **non soumise**.
  Comme pour v4 et v9, l'arène locale et le top en ligne ne vont pas dans le même sens ; 20 parties restent bruitées.

## v13 : compte exact de la course à la porte sur v4.1, 2026-12-03

- **v13** = Bakugo2256 v4.1 + course à la porte comptée dès avant le verrou (tolérance sur la porte x 5, puis
  tolérance et unités des voisines, un cinquième de l'anneau suivant), sur toutes les portes (gateSz > 0).
  Arène contre v4.1 (même code sans le terme) : **-0,36 (poids 1), -0,39 (0,5), -3,43 (2)**. Pas mieux : abandonnée.
- **Les petites poches ne sont plus le point faible avec v4.1** (83 parties de classement de la soumission 41892795,
  taille de carte = nombre de tours) : cartes de 27 planètes ou moins 14 V / 4 D ; 28-45 planètes 33 V / 16 D ;
  46 et plus 9 V / 1 D. Place 0 : 27 V / 6 D ; **place 1 : 29 V / 15 D**. Le terme « planète verrouillée » de
  Bakugo2256 règle déjà la course à la porte.
- **Un forfait par timeout** (934253366, tour 14, contre ZeroLatency) : v4.1 garde le budget de 28 ms de v10 sans la
  sécurité de temps de v9.
- Les parties de classement d'une ancienne soumission ne se rejouent plus (404) : seules celles de la soumission
  active et nos parties test le peuvent. `v41_losses.json` : les 27 non-victoires de v4.1, rejouables.

## Les défaites en place 1 : un biais de numérotation, 2026-12-03

- **Auto-arène v4.1 contre v4.1** (même bot, temps compté en évaluations) : place 0 26 V / 18 D (+0,96 par partie).
  En inversant les numéros des planètes (i -> n-1-i), l'avantage s'inverse : 18 V / 27 D (-2,00). Ce n'est donc pas la
  place mais la numérotation : le bot départage les égalités par numéro de planète (boucles i = 0..N, premier gardé).
- **En classement** (v7 et v9, qui écrivent la carte) : nos pires parties sont en place 1 avec le plus petit numéro de
  départ (v9 5 V / 7 D, +3,1 ; v7 9 V / 9 D), contre 70-90 % de victoires dans les trois autres cas.
- **v14** = v4.1 qui renumérote en interne pour que notre départ ait le plus grand numéro (`bots/Player_v14.cpp`,
  FLIP=0 : identique à v4.1, vérifié à +0,00). Arène contre v4.1 : **+0,93** (cartes d'origine), **-0,39** (numéros
  inversés), soit +0,27 en moyenne ; l'inverse (FLIP=2) -1,93 / +1,39, soit -0,27. Le sens est constant mais petit :
  changer la numérotation change surtout le résultat de chaque carte (±1-2 planètes), dans un sens ou l'autre.
  Gain trop faible pour la règle de l'équipe : non soumise.

## Temps par tour sur CodinGame (v14b, limite 50 ms), 2026-12-03

3 parties test par budget contre « We are soo back », temps mesuré dans le bot (de la lecture au coup écrit) :
budget 25 ms : max 25,7 / 25,6 / 30,3 ms ; 32 ms : max 34,2 / 30,1 / 31,7 ; **36 ms : 33,9 / 35,3 / 56,5** (un tour
à +20 ms, aléa de la machine : au-dessus de 50, c'est un forfait). Des pics d'environ +20 ms arrivent donc environ une
fois sur 350 tours : à 25 ms on reste sous 46 ms, à 32 ms un pic dépasse 50. On garde **25 ms** ; 28-30 ms donnerait
~20 % de recherche en plus (environ +0,7 planète / partie) contre un risque de forfait.

## Comment joue « We are soo back » (n° 1), 6 parties test contre v4.1, 2026-12-03 11h30

v4.1 perd 5 parties sur 6, 1 nulle (logs : `logs/wasb/`). Chacun garde sa maison (53 contre 54 planètes au tour 10, sur
les 6 parties), mais **il prend le milieu dans l'ouverture** : milieu tenu au tour 3 : 10 contre 1 ; tour 5 : 25 contre
7 ; tour 10 : 49 contre 13 ; en fin de partie 81 contre 8. Après le tour 10, les deux ne gagnent presque plus rien.

| Tours 1 à 10, par tour | v4.1 | n° 1 |
|---|---|---|
| Planètes gagnées | 1,30 | **2,00** |
| Propagations | 0,35 | **0,47** |
| Planètes prises par propagation | 1,76 | **2,50** |
| Planètes où il pose (tolérance dépensée) | 1,80 | **1,57** |
| Les 5 unités sur une seule planète | 48 % | **63 %** |

**Le geste clé** (partie test 934393920, 27 planètes) : la planète 14 du milieu touche nos deux zones. Nous y posons nos
5 unités à chaque tour (tours 2 à 6), sa tolérance tombe de 4 à 0 et elle reste à égalité (19-19). Lui tient l'égalité
surtout avec des **propagations** : au tour 4, il pose 5 sur le carrefour 15 et propage : +1 sur 14 (égalité gardée
gratuitement) et 4 planètes du milieu prises d'un coup (20, 21, 22, 26). Il garde 1 de tolérance sur 14 (nous 0),
casse l'égalité au tour 7, puis prend le reste du milieu.

**À copier** : dans l'ouverture, empiler 5 sur un carrefour à soi et propager (beaucoup de planètes libres prises, +1
sur les planètes disputées voisines) plutôt que poser à répétition sur une planète disputée ; ne jamais brûler sa
tolérance sur une égalité qu'une propagation peut tenir.

## v15 : guerre de tolérance (copie du n° 1), et le bruit du classement, 2026-12-03 11h50

- **v15** = v4.1 + TW x (notre tolérance - la sienne) sur les planètes disputées (écart de 5 ou moins). Arène contre
  v4.1 : TW 1 +0,27, 3 +0,41, 6 +0,93, **10 +1,08** (70 V / 150), 20 -6,33, 40 -18,25. Contre le n° 1, mêmes 6
  parties test rejouées (`replay_wasb_v15.txt`) : **-89 contre -75 pour v4.1**, 3 parties identiques. Ne copie pas son
  jeu : non soumise.
- **Le même code ne fait pas le même score** : Bakugo2256 v4.1 a fait 38,50 (9e) à 10:25 et 34,78 (38e) resoumis tel
  quel à 11:22. Les écarts de 1 à 3 points entre nos versions en classement sont du bruit plus la montée du niveau ;
  la remarque « les versions à 25 ms finissent plus bas » était fausse.

## Les standoffs contre le n° 1 et v16, 2026-12-03 12h

`outils/standoff.py` et `outils/standoff_prep.py` : une planète disputée dont la tolérance est à 0 des deux côtés (écart
de 2 ou moins) ; comment chacun la ravitaille, et ce qu'il avait préparé avant le blocage. 26 parties contre lui
(`logs/wasb/`, v5, v7 et v4.1) :

- **20 standoffs : il en gagne 15, nous 0** (5 encore bloqués à la fin). Pendant le blocage, les deux propagent dedans
  au même rythme (0,29 et 0,27 par tour) ; la différence est à côté : 12,4 unités sur ses voisines tenues contre 3,3,
  4,0 de tolérance contre 1,4.
- **Il gagne avant le blocage** : au moment où la planète se bloque, il tient **2,6 voisines** (nous 0,75), avec 14,1
  unités (4,9) et 6,7 de tolérance (1,7). Nous posons plus à côté de la planète (26,9 contre 22,3) mais sur des voisines
  qu'on ne tient pas : elles s'érodent ou sont reprises. La planète est plus près de son départ (2,5 contre 3,75) :
  les standoffs sont chez lui. Rejoint l'observation du joueur : il va à fond sur les planètes autour du goulot.
- **v16** = v4.1 + voisinage des planètes disputées (voisines tenues, + 0,2 x leurs unités, + 0,5 x leur tolérance,
  nous moins lui, pondéré comme le verrou de v4.1). Arène contre v4.1 : NW 0,5 +0,75, 1 -0,07, **2 +1,03**, 4 -2,88.
  Contre le n° 1, mêmes 6 parties test rejouées : **-61 contre -75**, 1 victoire (24-14) contre 0, **standoffs 4 gagnés
  / 6 perdus contre 0 / 5**. Top 10 en ligne en cours.

## Outils

- `outils/rules_check.py`, `outils/replay_log.py`, `outils/local_ref.py` : voir le README du jeu.
- `bench.py` : parties fixes contre le haut du classement, rejouées avec chaque version (`--replay`).
- `outils/v5_*.java`, `outils/v6_*.java` : versions avec une partie coupée, pour mesurer chaque partie.
- `outils/study.py logs... [--turns]` : statistiques par joueur sur de vraies parties (érosion, placements,
  propagations, attaques, concentration).
- `outils/maps.py [--save cartes.txt]` : catalogue des cartes (poches à 1 ou 2 portes, partie miroir).
- `outils/battles.py fetch|report <submission_id>` : récupère les parties de classement d'une soumission (format
  des logs de test, nous = joueur 0) et les classe par type de carte, place, taille.
- `outils/walls.py` : le mur défensif et offensif sur chaque carte (taille, résistance à l'érosion, coupe minimale).

## v17: gateway control, and how #2 beat #1

**v17** = v16 + a gateway term (GW = 3): holding a gateway planet counts for the size of the region behind it.
- Local arena against v16: +4.18 (GW 1), +3.04 (GW 3), +3.84 (GW 6).
- The same 10 games against #1 (agent 6951910), replayed: total −104 (v16: −171), 3 wins or draws (v16: 1 draw).
  Middle planets held at turn 10, summed over the games: 18 vs 51 (v16: 9 vs 63); at turn 20: 32 vs 104 (v16: 8 vs 121).
  Standoffs: 17 (v16: 38). Logs in logs/wasb17/.
- One replay hit a timeout at turn 50 of an 84-planet map (not reproduced: a server spike).

**Ranking game 934428978: Antsika (#2) beat #1 21–17** (logs/others/antsika_vs_1.json).
Other players' ranking games can be read with GET /games/{id}, but without stderr, so the map is missing.
The seed is in the log: `cg.py test ... --options seed=941895870` replays the same map with our bot, which prints it
(logs/others/v17_seed941895870.json: v17 against #1 from #1's seat, lost 16–22).

What Antsika did:
- Took the two middle hubs (4 and 5, degree 7) by turn 4 and never lost them (middle 3–1 from turn 4 to the end).
- Concentrated: almost every turn is 5x or 4x+1 on one planet, and it kept hitting the same target
  (5x11, 5x11, 4x11, 4x11 on #1's planet 11; 5x35 several turns) until it fell. #1 burned its turns defending 11.
- Went from 15–15 at turn 11 to 21–17 at turn 19 that way, then just held.

What v17 did on the same map: spread its placements over 4–5 of #1's planets (2x22 3x2, 1x22 4x1, ...),
took none of them, and lost the middle 1–2 by turn 10.

Next: concentrate attacks (one target per turn, the same until it falls) and keep the middle hubs before attacking.

## v18 (focus) and v19 (+ Sy Ndaw's Nash step), against #1

Same 10 games against #1 (agent 6951910), replayed; total of (our planets − his):

| Version | Total | Local arena |
|---|---|---|
| v16 | −171 | |
| v17 = v16 + gateway control | −104 | +3.04 vs v16 |
| v18 = v17 + focus penalty (FW 3, one enemy target per turn) | −150 | +0.25 vs v17 |
| **v19 = v17 + Nash step of simply_ablaye v13 (FW 0)** | **−73** | −0.25 vs v18 (with FW 3) |

- v18 won the Antsika map (seed 941895870) 20–17 where v17 lost 16–22, but lost more elsewhere: the focus penalty is off in v19.
- v19's Nash step (from `simply_ablaye/bots/bot_v13_nash.cpp`): a matrix of our ≤ 16 best moves × his ≤ 12 likely moves,
  each simulated, the equilibrium by regret matching, then our best answer to his equilibrium mix.
  The biggest gain against #1 is on the 84-planet game: −13 (v17: −50).

## v20: gateway spread race (rejected)

v19's worst game against #1 (934441945, −24): the 24-planet middle has one entrance, planet 16, next to our 10 and his 11.
Both stacked 16 on turns 2–6 and then fed it by spreads from 10 and 11 (+1 each) on turns 7–11, so it stayed tied.
On turns 23–25 we stacked at home instead; #1 spread from 11 once more on turn 25 and took the middle (0–10 by turn 28).

| Version | Against #1, same 10 games | Local arena vs v19 |
|---|---|---|
| v19 | −73 (1 W, 2 D, 7 L) | |
| v20: score the margin after next turn's spreads, ours and his (SW 3) | −182 over 9 games | +2.80 |
| v20b: only his next spread counts (ours can't answer his on the same turn) | −124 (1 W, 2 D, 7 L) | −0.67 |

Neither saved gateway 16 in game 934441945 (still −24 / −26), and both lost much more on the 84-planet game (−50).
Kept: v19. Player_v20.cpp is the v20b version.

## v21: feeder rule on locked gateways

v21 = v19 + `feederRule` (applied after the search, changes only the spread): for the biggest gateway locked at a tie
(nobody can place on it any more), bring our feeder (the neighbour we own) to 5 by a spread from the planet behind it,
and never spread out of a gateway we have lost. Switches: FEED (bits: 1 fire, 2 feed by placements, 4 feed by spread,
8 no spread out of a lost gateway; default 12), GMIN (smallest gateway, default 3).

Local arena against v19 (75 maps x 2 seats):

| FEED | Result |
|---|---|
| 15 (all) | −6.18 |
| 1 (fire into the gateway when level or behind with a ready feeder) | −6.47 |
| 2 (feed by placements) | +0.19 |
| 4 (feed by spread) | +4.02 |
| 8 (no spread out of a lost gateway) | +0.04 |
| **12 (4 + 8, kept)** | **+4.05** |

Firing spends the feeder the turn after each tie and leaves it below 5, which is what #1 waits for.

#1 (Insomniacc) resubmitted around 12:30: their new agent is 6960989 and the old games can no longer be replayed.
The 10 reference maps are replayed by seed (`seeds.txt`, `cg.py --options seed=N`) against the new agent.

## v22 : territoire (Voronoi), 2026-12-03 13h

v22 = v19 + un terme de territoire, comme les bots de Tron : chaque planète libre compte pour le camp qui l'atteint
en moins de sauts **sans traverser une planète adverse**, VW par planète (x massP x timeScale). v19 avait déjà un terme
de distance, mais à travers le territoire adverse et pesant ~0,1 planète.

Arène locale contre v19 (150 parties, `alioukun/outils/ref.py`, SIMTIME) : VW 0 : +0,00 (contrôle) ; 1 : +0,12 ;
2 : +0,23 ; 3 : +0,09 ; 4 : +1,06 ; 5 : -0,15 ; 6 : -0,03 ; 8 : -1,15. Bruit d'environ ±1 : l'arène ne départage pas.

Contre les vrais adversaires, mêmes 10 graines 11..111 (`outils/bench_seeds.sh`) :

| | Insomniacc (n° 1, agent 6961255) | yenesaay (agent 6960891) | Total |
|---|---|---|---|
| v19 | -103 (2 V / 1 N / 7 D) | -10 (mesure Bakugo2256) | -113 |
| **v22, VW 2** | **-47** (3 V / 1 N / 6 D) | -27 | **-74** |
| v22, VW 4 | -64 (1 V / 4 N / 5 D) | -19 | -83 |

v22 (VW 2) soumise à 13:03 (41899225).

## v23-v25 et la nouvelle référence : le top 3, 2026-12-03 13h05-13h35

- **v23** = v22 + un tour d'avance dans la matrice de Nash. Avec NASH = 1, v19-v22 rendaient l'équilibre calculé sur
  l'évaluation à 1 tour (score2Ply ne tournait jamais). Chaque case (notre coup, son coup) est complétée par LAD tours
  où chacun joue « empiler 5 et propager », érosion comprise. Arène contre v22 : LAD 1 **+1,64**, 2 -0,02, 3 -1,70 ;
  plan glouton -4,03. Le score est aussi découpé en 14 parties avec des multiplicateurs KT (1 = v22) et un mode FEAT.
- **Ajustement des poids** (`outils/fit_weights.py`) : 304 vraies parties, 19 712 positions, régression logistique
  sur le vainqueur. Sur des parties tenues à part : 84,8 % de vainqueurs prédits (81,7 % avec les poids de v22).
- **v24** = v23 (LAD 1) + multiplicateurs à mi-chemin entre 1 et l'ajustement. Arène contre v22 : **+4,05** / partie
  (81 V / 150) ; poids ajustés complets +1,99, sans avance +0,91 (complets) et +2,41 (mi-chemin).
- **v25** = v24 + résolution exacte de la porte bloquée (jeu simultané réduit, induction arrière, < 0,2 ms). Ne s'est
  **jamais déclenchée** en arène (porte + nourrisseurs sans tolérance : n'arrive pas sur nos 75 cartes) : joue comme v24.

**Référence depuis 13h25 : le top 3** (nb777, kukuna, yenesaay), 5 graines 11..55, `outils/bench_top.sh`, logs JSON
dans `logs/top3/`, analyse `outils/top_study.py` :

| | nb777 | kukuna | yenesaay | Total (V/N/D) |
|---|---|---|---|---|
| v19 | +12 | -17 | -19 | -24 (5/2/8) |
| v22 | -40 | +11 | -35 | -64 (5/1/9) |
| **v24** | -6 | +3 | +36 | **+33 (10/2/3)** |
| v25 (= v24 en jeu) | -7 | -5 | +22 | +10 (7/3/5) |

v24 et v25 jouent pareil : 23 points d'écart = le bruit d'une série de 15 parties. Autres mesures réelles : contre
yenesaay graines 11..111, v19 -10, v22 -27, v23 -11, v24 -51 ; contre Insomniacc v19 -103, v22 -47, v23 -83, v24 -42
(bot différent pour v24). Sur les 35 parties qu'ont jouées v19, v22 et v24 : v24 -60, v22 -138, v19 -137.

Où le top 3 nous bat (60 parties par adversaire, toutes versions) : à égalité avec kukuna et yenesaay. **nb777** est
le seul qui gagne nettement (-41) : il tient plus le milieu au tour 10 (5,45 planètes contre 4,25) et creuse l'écart
entre les tours 10 et 20 (15,7 contre 12,9), malgré plus d'érosion que nous. La graine 55 coûtait -15 à v19 et v22
contre les trois ; v24 et v25 la jouent à 0 / +5.

## Nouvelle base : simply_ablaye v20 (36,55 points, 16e), 2026-12-03 13h30-13h40

v26 = simply_ablaye v20 (= alioukun v17 + W_SPR 1,0), copiée depuis la soumission 41899585. Contre le top 3 (5 graines) :
nb777 +49, kukuna -10, yenesaay +14 = **+53**. Profil (`outils/top_study.py v26`) : fort contre nb777 (milieu au tour 10
6,6 contre 4,4 ; érosion 1,7 contre 2,5 ; 21 planètes contre 11 à la fin) ; perd le milieu contre kukuna (4,4 contre 7,2)
et yenesaay (3,4 contre 4,8) ; la graine 55 coûte -15 / -15 / -10 contre les trois.

- **v27** = v26 + territoire (W_TERR 2) : arène +0,5 à +1,1 contre v26, mais top 3 **-81** (nb777 -60). Abandonné.
- **v28** = v26 + propagation obligatoire au tour 1 : top 3 **-31**. Ne règle pas la graine 55.

**Le bruit domine** : dans les 12 parties où v26 propageait déjà au tour 1, v28 joue le même code, et pourtant nb777
graine 11 passe de +40 à -7, graine 33 de +32 à 0. Une partie varie d'environ ±45 d'un passage à l'autre : une série de
15 parties a un bruit de l'ordre de ±80. Aucun des écarts du jour contre le top 3 (v24 +33, v26 +53, v27 -81, v28 -31)
n'est sûr. Le classement de CodinGame (des centaines de parties) reste la seule mesure fiable : v20 36,55 (16e).

**Graine 55 (23 planètes, pont 8 entre notre 5 et son 4)** : l'adversaire met 5 sur 4 au tour 1, puis au tour 2 pose 5
sur le pont et propage depuis 4 : 6 contre 5, il prend le pont puis la carte (4-19). v20 met 3 sur 5 au tour 1 : 4
unités au tour 2, pas de propagation possible. v24 met 5 sur 5 et propage au tour 2 : 6-6, 0 à la fin. Règle à tester :
au tour 1, empiler 5 sur notre planète voisine du pont disputé pour pouvoir propager dedans au tour 2.

## v29 : ouverture du pont, 2026-12-03 13h45-14h10

v29 = v20 (v26) + `bridgeRule` : au tour 1, s'il existe une planète à 2 sauts des deux départs (un pont) et qu'aucune de nos
planètes voisines ne tiendra 5 unités après notre coup, on empile 5 sur notre voisine du pont le plus central et on
propage depuis le départ ; au tour 2, si le pont n'est pas à nous, 5 sur le pont + propagation depuis cette pile.
29 cartes sur 75 ont un tel pont.

- Graine 55 contre nb777 : **0** (v20 : -15), même ouverture que le top 3.
- Arène contre v20 (150 parties) : **+2,78** / partie (62 V / 36 D / 52 N) ; v20 contre lui-même : +0,59 ; v24 contre v20 : +0,01.
- Les 68 parties de classement de v20 (42 V / 9 N / 17 D, +525) : sans propagation au tour 1, -0,67 / partie (6 parties) ;
  avec, +8,53. Petites cartes (25 planètes ou moins) les plus faibles : +3,36 / partie, 4 D sur 11.
  Les adversaires qui nous battent propagent plus (0,55 par tour en milieu de partie contre 0,46) et concentrent plus.

v29 sera soumise dès que le classement de v19 (41901560, resoumise par simply_ablaye à 14:07) atteint 100 %.

## Bilan, 14h30 : v29, les portes et le milieu

- v29 (41901839) coupée à 66 parties de classement par la resoumission finale de v20 (simply_ablaye, 14:27) :
  42 V / 5 N / 19 D, **+4,92 / partie**, contre v20 42 V / 9 N / 17 D, **+7,72** (68 parties). Pas de gain visible.
- Sur les 30 parties de v20 contre le top 3 avec carte (v26 + v28) :
  - **le milieu au tour 10 décide** : en retard 12 fois -> 1 V / 10 D (-10,4 / partie) ; en avance 13 fois -> 8 V / 4 D
    (+9,4) ; à égalité 5 fois -> 3 V / 0 D.
  - **les portes** (une planète qui ferme 3 planètes ou plus) : 12 parties sur 30 en ont. Ils en tiennent 17 à la fin,
    nous 12 ; derrière leurs portes 158 planètes à eux contre 16 à nous ; derrière les nôtres 86 contre 26. Une porte
    perdue = -12,2 / partie en moyenne.
