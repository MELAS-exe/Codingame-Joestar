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
