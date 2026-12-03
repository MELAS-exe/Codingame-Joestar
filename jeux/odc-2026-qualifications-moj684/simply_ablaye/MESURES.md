# Mesures (parties de test, avant soumission)

Toutes les parties de test lancées avec `outils/cg.py test ... --replay <partie>` : même carte, même adversaire
que la partie d'origine, seul notre code change. Score = planètes contrôlées à la fin (nous - adversaire).

## Bilan par version

| Version | Contre quoi | Victoires | Défaites | Remarque |
|---|---|---|---|---|
| v1 | boss par défaut | 4 | 0 | 38-0, 30-1, 36-0, 35-12 |
| v1 | classement (soumission 41886887) | 49 | 34 | 22,43 points, 20e / 41 |
| v2 | 16 défaites de v1 rejouées | 10 | 6 | dont 1 dépassement de temps (corrigé en v3) |
| v3 | 6 parties difficiles pour v2 | 5 | 1 | perdu 15-16 contre FLB |

## Détail

| Partie d'origine | Adversaire | v1 | v2 | v3 |
|---|---|---|---|---|
| 933958111 | Apollo | perdu 5-21 | **gagné 21-5** | |
| 933959185 | CHEM | perdu 6-19 | **gagné 26-0** | |
| 933959410 | Antsika | perdu | **gagné 35-1** | |
| 933959325 | FLB | perdu | **gagné 18-14** | perdu 15-16 |
| 933959183 | Spades | perdu | **gagné 28-8** | |
| 933959052 | artemis-team | perdu | **gagné 21-13** | **gagné 26-8** |
| 933959045 | Antsika | perdu | **gagné 20-7** | |
| 933958950 | BlockBuster | perdu | perdu 16-18 | **gagné 19-15** |
| 933958894 | IADAIG | perdu | perdu (dépassement de temps) | **gagné 25-1** |
| 933958856 | paradox | perdu | **gagné 67-16** | |
| 933958698 | Opus | perdu | perdu 22-30 | **gagné 37-15** |
| 933958677 | Survivors | perdu | perdu 16-22 | **gagné 24-14** |
| 933958408 | NIFLHEIM | perdu | **gagné 34-2** | |
| 933958295 | Survivors | perdu | perdu 10-39 | |

## Arène locale (`outils/arena.py`, 23 vraies cartes, chaque carte jouée aux deux places = 46 parties)

| Match | V | D | N | Écart moyen |
|---|---|---|---|---|
| v3 contre v1 | 42 | 3 | 1 | +13,8 |
| v3 contre Sembene v4 (Java) | 18 | 26 | 2 | -5,5 |
| v4 (fusion v3 + Sembene v4) contre Sembene v4 | 28 | 9 | 9 | +7,4 |
| v4 contre v3 | 21 | 23 | 2 | +1,3 |

## Contre le top 10 réel (parties de test sur CodinGame, 09:00-09:20)

| Bot | Parties | V | D | Écart moyen |
|---|---|---|---|---|
| v3 | 17 | 2 | 15 | très négatif |
| v5 | 12 | 0 | 12 | -14 |
| v6 | 18 | 6 | 12 | -8,6 |
| v8 (unités totales, UNITW=3) | 20 | 3 | 13 | -6,7 |

Analyse (partie contre Pikathu reconstruite planète par planète, `outils/recon.py`) : au tour 14, ~65 unités pour lui
contre ~15 pour nous alors qu'on en pose autant. Nos unités meurent par **usure** (planètes à 1 unité entourées de
voisines adverses). Les meilleurs gardent des planètes à 4 unités, en bloc compact, et prennent nos planètes fragiles.

## Arène locale (46 parties)

| Match | V | D | N | Écart |
|---|---|---|---|---|
| v6 (v5 + 3 tours d'usure simulés dans l'évaluation) contre v5 | 28 | 8 | 10 | +7,9 |
| v6 contre Sembene v5 (Java) | 34 | 4 | 8 | +16,1 |
| v6 contre Bakugo v2 | 28 | 15 | 3 | +4,1 |
| v8 UNITW=3 contre v6 | 28 | 11 | 7 | +6,4 |
| v9 (rollouts gloutons sur 8 tours) contre v6 | 14 | 28 | 4 | -4,8 (abandonné) |

## Alioukun v10 contre le haut du classement (16 parties de test, 09:45)

| Adversaire | Rang | Résultats de v10 |
|---|---|---|
| Zigfreak2022 (SN) | 2e | 24-10 V, 6-6, 6-6, 18-18 (égalités classées pour nous) |
| Mouhasup (SN) | 6e | 38-2, 21-14, 20-18, 36-0 : 4 V |
| Pikathu (SN) | 11e | 22-9 V, 18-18, 14-16 D, 32-52 D |
| Insomniacc (n° 1) | 1er | 4-17, 7-21, 5-21, 12-24 : 4 D |

Où l'écart se crée (`outils/gap.py`, unités et planètes lues dans l'entrée de chaque tour) :

| Partie | Écart créé au tour | Planètes à ce moment | Unités | Propagations nous/lui | Tours « 5 sur 1 » nous/lui |
|---|---|---|---|---|---|
| n° 1, P=22 | 8 | 5-6 → 5-16 au tour 12 | 39-35 → 55-53 (égales) | 3/7 | 18/16 |
| n° 1, P=26 | 3 | 4-6 → 5-21 au tour 10 | 14-12 → 40-47 | 4/4 | 26/20 |
| n° 1, P=29 | 25 | 7-7 jusqu'au tour 20 | 87-85 → 96-109 | 17/19 | 29/24 |
| n° 1, P=36 | 14 | 17-18 | 47-60 → 70-113 au tour 30 | 23/23 | 16/20 |
| Pikathu, P=84 | 22 | on menait 23-13 au tour 10 | 74-61 au tour 20 → 73-98 au tour 30 | 40/40 | 71/52 |

Constats :
- **Ouverture sur le pont** (P=22, P=26) : les deux joueurs mettent 5 unités sur la même planète-pont pendant les tours
  2 à 6 (tolérance épuisée des deux côtés). Ensuite le n° 1 gagne le pont avec une **propagation depuis une voisine**
  (elle ne coûte pas de tolérance) et prend toute la zone : 5-16, 5-21. Les unités restent égales : on perd la carte,
  pas l'économie.
- **Grandes cartes** (P=36, P=84) : à égalité ou devant au tour 10-20, puis on perd ~1 unité par tour de plus que lui
  (usure) : 74 → 70 unités entre les tours 20 et 25 en en posant 25.
- On joue « 5 sur 1 » plus souvent que lui (71 contre 52 tours sur P=84) : empiler davantage n'est pas la solution.

## Essais sur v10 (copie `bots/bot_v11_essai.cpp`, arène 46 parties contre v10)

| Essai | V | D | N | Écart | Décision |
|---|---|---|---|---|---|
| « 5 sur une planète à 5+ voisines + propagation depuis elle » | déjà dans v10 (`searchMove` et le réservoir de `decide`, pour 3+ voisines) | | | | rien à ajouter |
| fin de partie : planètes seulement dans les 2 derniers tours (ENDT=2) | 12 | 15 | 19 | -0,1 | rejeté |
| idem dans les 3 derniers tours (ENDT=3) | 11 | 16 | 19 | -1,8 | rejeté |

## Essais sur la copie de v10, série 2 (09:55-10:10)

**1. Part des combinaisons parcourues par `searchMove` avant le chrono** (sur CodinGame, 10 parties, 228 tours) :

| Cartes | Tours mesurés | % parcouru (moyenne) | Tours 2-4 | Tours 5-14 | Tours 15+ | Bases à 5+ unités (moy.) |
|---|---|---|---|---|---|---|
| moins de 40 planètes | 145 | 20 % | 31 % | 19 % | 17 % | 5,3 |
| 40 à 70 | 47 | 22 % | 55 % | 27 % | 7 % | 5,2 |
| plus de 70 | 8 | 7 % | 10 % | 5 % | | 1,0 |

Pic à 39 ms mesuré une fois (budget 28 ms). Arène avec budget 10 ms pour imiter la couverture CodinGame, 26 cartes
dont 3 de plus de 70 planètes (seulement 3 grandes cartes trouvées en 24 parties de test : elles sont rares).

| Essai (contre v10, même budget) | Toutes | Cartes ≤ 70 | Cartes > 70 | Contre le top (18 mêmes parties) | Décision |
|---|---|---|---|---|---|
| 3 meilleures bases seulement (NBASE=3) | 11 V / 21 D, -2,4 | -0,8 | 1 V / 5 D, -14,7 | | rejeté |
| meilleure base dans decide (BESTBASE) | **22 V / 11 D, +2,2** | +1,7 | 4 V / 2 D, +5,8 | **7 V / 9 D, -34** (v10 : 10 V / 7 D, +55) | rejeté (pire contre le top) |
| BESTBASE + NBASE=3 | 20 V / 12 D, +2,0 | +0,7 | +11,5 | | non testé contre le top |
| BESTBASE + bonus pont 1 | 20 V / 16 D, -0,6 | +0,6 | -9,7 | 2 défaites contre le n° 1 identiques à v10 (4-17, 5-21) | rejeté |
| BESTBASE + bonus pont 3 | 14 V / 22 D, -0,3 | | | | rejeté |

**4. Égalité de planètes :** l'énoncé n'en parle pas (seulement « contrôler plus de planètes »). Dans 4 parties de test
à égalité (6-6, 6-6, 18-18, 18-18), CodinGame nous classe 1er à chaque fois, même avec moins d'unités (102 contre
103) : ce n'est pas les unités qui départagent, c'est sans doute l'ordre des joueurs. À compter comme un nul.

## Essai v12 : recherche en 2 étapes (copie de v10, 10:15-10:50)

Part des combinaisons parcourues sur CodinGame : petites cartes 20 % → 85 %, 40-70 planètes 22 % → 99 %, plus de 70
planètes 7 % → 29 % ; pic à 43 ms. Arène à 10 ms contre v10 (46 parties ≤ 70 planètes + 6 parties > 70) :

| Variante | V-D (N) | % des parties décidées |
|---|---|---|
| 2 étapes, note rapide simple, 30 meilleures | 12-28 (12) | 30 % |
| 2 étapes, note complète sans usure (FASTMODE) | 15-25 (12) | 38 % |
| 2 étapes, 60 meilleures | 21-17 (14) | 55 % |
| 2 étapes + meilleure base | 21-18 (13) | 54 % |
| 2 étapes + FASTMODE + meilleure base | 18-22 (12) | 45 % |
| 2 étapes, 60 meilleures + meilleure base | 18-19 (15) | 49 % |
| 2 étapes, 100 meilleures + meilleure base | 16-17 (19) | 48 % |

## Bot de réserve sur la nouvelle référence Bakugo v4.1 (`bots/bot_r41_reserve.cpp`, 11:00-11:15)

Arène à 10 ms contre v4.1 (même code sans les options) :

| Variante | V-D (N) | % décidées | ≤ 70 planètes | > 70 planètes |
|---|---|---|---|---|
| meilleure base | 16-19 (17) | 46 % | 13-16, +0,3 | 3-3, 0 |
| 2 étapes, 60 meilleures | 20-19 (13) | 51 % | 16-17, -0,5 | 4-2, +1,3 |
| 2 étapes + meilleure base | 18-23 (11) | 44 % | 15-21, -2,4 | 3-2, +6,3 |

Aucune ne bat v4.1 : **le bot de réserve est v4.1 lui-même** (Bakugo2256/bots/bot_v4_1.cpp, 38,6 points, 10e, classement
terminé). Pas de test contre le top : inutile sans gain dans l'arène.

## Apprendre des meilleurs (replays, 11:00-11:35)

53 parties de v4.1 contre le top 6 (Insomniacc, Ronhy, greedy_kakarot, dembouz11, ABM-IX, GAMINGZIYAD), 1 922 décisions.
`outils/imit.py` fait jouer notre bot à leur place dans le même état : même coup 9 à 24 % du temps.

| Phase | Ils propagent | Notre bot à leur place |
|---|---|---|
| milieu | 37-61 % | 63-80 % |
| fin | 40-53 % | 92-100 % |

`outils/spreadstat.py` : eux 50 % des tours, source à 8,8 unités et 4,4 voisines ; nous 64 %, 7,4 unités, 5,0 voisines.

| Essai sur v4.1 (`bots/bot_r41_reserve.cpp`) | Arène contre v4.1 | Contre le top | Décision |
|---|---|---|---|
| coût de propagation 2 | 21-21 | 4 V / 7 D, -57 (v4.1 : 3 / 9, -42) | rejeté |
| coût 5 | 19-28 | | rejeté |
| bonus de propagation / 2 | 20-19 | | rejeté |
| source à 8+ unités pour propager | 13-35 | | rejeté |
| source à 10+ unités | 6-41 | | rejeté |
| 17 poids réglés par SPSA pour imiter le top (`outils/spsa_imit.py`) | accord 40,5 % → 42 % (bruit) | | rejeté |

Conclusion : le n° 1 ne joue pas la même évaluation mieux réglée ; il faudrait une autre approche.
v4.1 resoumise à 11:35 (soumission 41895682) après la soumission 41895260 finie à 34,78 (39e).

## v13 = v4.1 + équilibre de Nash (SM-MCTS sur 1 tour, regret matching), 11:20-11:40

À la fin de `decide` : matrice de nos ≤ 16 meilleurs coups x ses ≤ 12 coups (ses 2 recherches, glouton, empiler+propager,
attaques de planètes disputées), chaque case simulée et notée ; équilibre par regret matching (3 000 itérations) ;
on joue la meilleure réponse à sa stratégie d'équilibre. Fichier `bots/bot_v13_nash.cpp` (NASH=1).

| Test | Résultat |
|---|---|
| arène contre v4.1, 10 ms | 25 V / 21 D / 6 N, +3,35 (grandes cartes 5-1) |
| arène contre v4.1, 28 ms (temps réel) | **28 V / 16 D / 8 N = 64 % des parties décidées, +2,79** (grandes cartes 5-1, +6,7) |
| variante 50 % Nash / 50 % note de recherche, 10 ms | 26 V / 17 D / 9 N, +1,42 |
| contre le top 10, 12 mêmes parties rejouées | **4 V / 5 D, +5** (v4.1 sur les mêmes : 2 V / 7 D, -83) |
| temps sur CodinGame (4 parties contre le n° 1, 134 tours) | 34 ms au maximum |

## v14 = v13 + accélération de Bakugo (fastpatch) + Nash dans la recherche + tableau 20 x 16 (12:00-12:10)

Nash dans la recherche : on calcule l'équilibre sur (coups de la 1re recherche) x (ses coups), et la 2e recherche note
nos coups contre ses 6 coups les plus joués à l'équilibre, pondérés par leur probabilité (au lieu de 0,38 / 0,24 /
0,10 ...). Ces deux ajouts seulement sur les cartes de 70 planètes au plus (v13 au-delà).

| Arène contre v13 (temps réel) | V-D (N) | % décidées | ≤ 70 | > 70 |
|---|---|---|---|---|
| v13 + accélération seule | 15-16 (21) | 48 % | | |
| Nash sur 2 tours | 18-23 (11) | 44 % | | 1-5 |
| Nash dans la recherche (toutes cartes) | 16-13 (23) | 55 % | 15-8 | 1-5 |
| tableau 20 x 16 (toutes cartes) | 18-12 (22) | 60 % | 16-8 | 2-4 |
| **v14 : les deux, cartes ≤ 70** | **24-12 (16)** | **67 %** | 22-8 | 2-4 |

Contre le top 10 : 20 parties de v13 (2 V / 14 D, -5,0 par partie), rejouées avec v14 (18 rejouables) :
**6 V / 8 D, -11 au total (-0,6 par partie)**. Temps sur CodinGame : 24 ms au maximum.

## Arbitrage des candidats de l'équipe, arène simply_ablaye (26 cartes dont 3 > 70, 2 places, temps réel), 12:35-12:50

| Match | V-D (N) | % décidées | ≤ 70 | > 70 | Écart moyen |
|---|---|---|---|---|---|
| **alioukun v17** contre Sembene v19 | **30-11 (11)** | **73 %** | 27-9 | 3-2 | **+6,65** |
| Sembene v21 contre v19 | 29-16 (7) | 64 % | 28-11 | **1-5** | +4,52 |
| Bakugo v6 contre v19 | 16-21 (15) | 43 % | 13-18 | 3-3 | -0,48 |
| **alioukun v17** contre Sembene v21 | **26-20 (6)** | 57 % | 23-17 | 3-3 | +2,94 |
| alioukun v17 contre Bakugo v6 | 24-21 (7) | 53 % | 21-18 | 3-3 | +4,52 |
| Sembene v21 contre Bakugo v6 | 24-14 (14) | 63 % | 18-14 | 6-0 | +5,04 |

Classement : alioukun v17 > Sembene v21 > Bakugo v6 ≈ v19. alioukun v17 est la soumission active (41897793, 12:25).
Rejetés sur v19 (simply_ablaye) : fin de partie « planètes seulement » sur les 8 / 12 derniers tours (16-27, 20-27).

## v20 = alioukun v17 + propagation valorisée (W_SPR 1,0), 12:55-13:15

Style de yenesaay (3e mondial, 1er Sénégalais) contre v17, 11 parties (`outils/style.py`) : il propage 71 % des tours
en milieu de partie (v17 : 50 %) et 92 % en fin (v17 : 72 %). v17 contre lui : 3 V / 2 N / 6 D.

| Version | 11 parties contre yenesaay (rejouées) | 10 parties contre le top 10 (rejouées) | Arène contre v17 |
|---|---|---|---|
| v17 | 1 V / 5 D, -63 | 1 V / 8 D, -103 | — |
| **v20 : W_SPR 1,0** | **5 V / 3 D, +8** | **1 V / 7 D, -85** | 20 V / 25 D (grandes cartes 4-2) |
| W_SPR 1,4 | 3 V / 6 D, -21 | | |
| v18 = v17 + Nash | | 1 V / 6 D (8 parties) | 21 V / 21 D |

## v22 = v20 + plafond de la valeur des unités en fin de partie (13:35-13:58)

Idée commune de 5 IA consultées : au-delà de min(tours restants + 1, 5) unités d'avance, une unité ne vaut presque
plus rien (0,05) dans les SATT derniers tours, pour arrêter d'empiler en fin de partie.

| Variante (arène contre v20, 52 parties) | V-D (N) | Écart |
|---|---|---|
| SATT 10 | 25-21 (6) | +2,85 |
| SATT 15 | 24-18 (10) | +3,77 |
| SATT 20 | 19-24 (9) | -2,38 |
| SATT 15, excès 0,2 | 23-21 (8) | -1,08 |
| SATT 15, W_SPR 0,85 | 29-15 (8) | +5,02 |
| **SATT 15, poids 1,5 (v22)** | **32-14 (6)** | **+5,17** |

| Contre de vrais adversaires (mêmes parties) | v20 | v21 (SATT 15) | **v22** |
|---|---|---|---|
| top 10 (20 parties) | ~-8 / partie (autre lot) | 7 V / 10 D, -2,0 / partie | **7 V / 12 D, -1,25 / partie** |
| KerberoX = yenesaay, 2e (13 parties) | 2 V / 9 D, -144 | | **4 V / 6 D, -84** |

v22 soumise à 13:58 (41901172).
