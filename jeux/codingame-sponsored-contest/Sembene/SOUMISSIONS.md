# Soumissions : Sembene

Score et complétion lus sur le site. La mesure locale est le total moyen sur 100 parties simulées (10 par test),
« normal » = les 10 tests, « variantes » = le jeu de parties qui ressemble aux validateurs (`losses.py --variants`).

| Date | Version | Points | Complétion | Rang | Ce qui a changé | Mesure locale (normal / variantes) |
|---|---|---|---|---|---|---|
| 2026-11-26 | V8 | 3 500 | 100 % | 226 | Plans de carrefour en carrefour, carte du danger | |
| 2026-11-27 | V6, V10, V15, V21 | < 3 500 | | | Modèles des fantômes successifs (aucune ne bat V8) | |
| 2026-11-27 | V22 | 3 807 | 100 % | 174 | Règle réelle des fantômes, sécurité au tour suivant | 3 020 |
| 2026-11-27 | V34 | 4 088 | 89 % | | Recherche d'évasion sur tous les modèles possibles d'un fantôme ; plante avec 5 fantômes | 6 143 |
| 2026-11-27 | V35 | 4 022 | 89 % | | V34 avec une horloge plus courte (45 ms) ; plante toujours avec 5 fantômes | 6 143 |
| 2026-11-27 | V36 | 3 666 | 89 % | | Détection de la minuterie des fantômes | 5 987 / 5 668 (minuterie décalée) |
| 2026-11-27 | V37 | 3 696 | 100 % | | Ne plante plus (tableaux dimensionnés sur l'entrée, `try/catch` à chaque tour) | / 4 116 |
| 2026-11-28 | V42 | 3 997 | 100 % | | Nouveau bot écrit de zéro : hypothèses par fantôme, évasion sur 15 tours | 4 670 / 4 098 |
| 2026-11-28 | V47 | 5 112 | 100 % | | Ne reste plus sur place (les fantômes qui attendent restent chez eux) | 5 927 / 5 272 |
| 2026-11-29 | V52 (SYM_MIN 40) | 7 251 | 100 % | | Apprend la carte : symétrie, murs révélés par les fantômes, exploration en dispersion | 6 064 / 6 125 |
| 2026-11-29 | V52, SYM_MIN 20 | 7 521 | | | Seuil de symétrie | |
| 2026-11-29 | V52, SYM_MIN 10 / 15 / 18 | 6 072 / 5 888 / 6 043 | | | Seuil trop bas : symétrie crue trop tôt | |
| 2026-11-29 | V52, SYM_MIN 19 / 21 / 25 | 7 521 / 7 521 / 7 294 | | | | |
| 2026-11-30 | V52, SYM_MIN 30 / 45 | 6 827 / 6 691 | | | | |
| 2026-11-30 | V52, SYM_MIN 33 / 34 / 37 | 7 849 | | | | |
| 2026-11-30 | **V52, SYM_MIN 35 / 36** | **8 385** | 100 % | **34 / 21 193** | Meilleure soumission | 6 362 / 5 878 |

Les écarts entre seuils voisins (7 849 contre 8 385) sont surtout du hasard : le jeu est chaotique, un coup
différent change toute la partie. Seule la chute sous ~18 est un vrai effet.
