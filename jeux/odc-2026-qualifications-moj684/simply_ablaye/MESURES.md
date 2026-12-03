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
