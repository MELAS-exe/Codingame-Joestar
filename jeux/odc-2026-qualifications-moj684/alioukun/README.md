# alioukun : méthode

## En bref

- **Meilleure soumission :** **v10**, **37,38 points** (100 %, **13e / 439**), le 2026-12-03 : [bots/bot_v10.cpp](bots/bot_v10.cpp)
- **Langage :** C++ (`-O3 -std=c++17`)
- **Compte partagé :** `Alioukun221` (vérifier `in_progress == false` avant toute soumission).
- **Idée principale :** pipeline complet inspiré de la physique et du méta Bot Programming :
  1. **Perception spatiale sur graphe** : centralité des plus courts chemins de **Brandes** (détection automatique des ponts / portes de poches) + **Champ de Potentiel Gravitationnel** $F(c) = \sum M(q) / (1 + d(c,q))^2$ + **Partitions de Voronoï** (BFS multi-sources).
  2. **Évaluation physique durable (LFA + Cascade d'Érosion)** : simulation de $\min(3, \text{tours restants})$ tours supplémentaires d'érosion pure dans l'évaluation (détecte les pointes qui s'effondrent en chaîne et les restes d'attaques ratées qui fondent à zéro), vraie valeur marginale des unités survivantes ($\approx 2,65$ pts/u quand 1 planète $= 10$ pts), conservation globale de la tolérance et portée à 2 sauts.
  3. **Recherche hybride temps réel (28 ms/tour, horloge lancée après lecture)** :
     - 4 passes de réponse mutuelle moi $\leftrightarrow$ adversaire (équilibre empirique) avec hypothèses explicites « Rush 5 unités sur pont / frontière disputée (+ spread arrière) » et score robuste ($0,66 \times \text{moyenne} + 0,34 \times \text{pire cas}$).
     - Énumération combinatoire exhaustive des multi-ensembles de 5 unités sur les $K$ meilleures planètes $\times$ propagations + coups « Tremplin » (`5 sur pont/hub + spread base`), suivie d'un Hill Climbing déterministe puis stochastique sur **toutes** les planètes atteignables.
     - **Beam Search à 2 tours d'horizon (2-ply)** sur le faisceau `TopKeep` des 14 à 20 meilleurs coups distincts.

## Progression mesurée des versions C++ (arbitre local, 26 vraies cartes × 2 places = 52 parties)

| Duel | Victoires | Défaites | Nuls | Écart moyen (planètes) |
|---|---|---|---|---|
| **v10** contre **Bakugo2256 v3** (33,21 pts) | **39** | 11 | 2 | **+9,67** |
| **v10** contre **simply_ablaye v6** | **50** | 1 | 1 | **+21,37** |
| **v10** contre **simply_ablaye v8** (`UNITW=3`) | **46** | 2 | 4 | **+18,35** |
| **v10** contre **Sembene v7** (Java) | **51** | 0 | 1 | **+26,65** |
| **v10** contre **v9** | **33** | 14 | 5 | **+9,58** |
| **v8** contre **Bakugo2256 v2** | **45** | 4 | 3 | **+21,35** |
| **v6** contre **simply_ablaye v5** | **51** | 1 | 0 | **+26,58** |

## Tests en ligne contre le Top 5 mondial (avant soumission de v10)

| Adversaire (rang au moment du test) | Résultat v10 | Score (planètes) |
|---|---|---|
| `N/A` (**1er mondial**, `6952792`) | **Victoire** | **18 - 16** |
| `We are soo back` (**co-1er mondial**, `6951910`) | Défaite d'1 planète (et 18-18 gagné en v8) | 17 - 18 |
| `Outliers` (**3e mondial**, `6953155`) | **Victoire** | **17 - 6** |
| `DevFuture` (**2e/3e mondial**, `6952519`) | Défaite (et 23-5 gagné en v8) | 16 - 22 |
| `thing` (**5e/6e mondial**, `6953275`) | **Victoire (1er au tie-break)** | **19 - 19** |

## Ce qui a marché (et pourquoi)

| Version | Changement clé | Effet mesuré |
|---|---|---|
| v4 (C++) | Centralité de Brandes (ponts) + Gravitation $M/(1+d)^2$ + combinatoire $K=9$ + hill climbing | +16,25 contre Sembene v4, +20,00 contre Bakugo2256 v1 |
| v5 | Double raffinement mutuel 4-passes (adversaire $\leftrightarrow$ nous) + pénalité fragilité d'érosion | +21,65 contre v4, 49/52 contre Sembene v4 et Bakugo2256 v1 |
| v6 | **Beam 2-ply (`score2Ply`)** + coups « Tremplin » (`5 sur pont + spread base`) | 51/52 (+26,58) contre simply_ablaye v5, 52/52 contre Sembene v5 |
| v8 | Économie d'unités + hypothèses adverses « 5 sur pont » + robustesse moyenne/pire cas | +5,44 contre v6, +21,35 contre Bakugo2256 v2, 18-18 (gagné) contre `We are soo back` |
| v9 | Conservation globale de la tolérance + bonus de portée à 2 sauts | +0,38 contre v8, 46/52 contre Bakugo2256 v2 |
| **v10** | **Cascade d'érosion sur 3 tours dans l'éval + vraie valeur des unités survivantes (2,65 pts/u)** | **+9,58 contre v9, 39/52 (+9,67) contre Bakugo2256 v3, bat le #1 mondial `N/A` 18-16** |

## v12-v17 (2026-12-03 10h15-12h00) : verrou de Bakugo, temps, type de carte, bandit, évaluation rapide

Mesures dans l'arène locale (`outils/ref.py`, 90 vraies cartes × 2 places = 180 parties, sauf indication).
Une mesure à 180 parties a une incertitude d'environ ±1 planète par partie : un écart sous 1,5 est du bruit.

**Constats**

- **3 des 26 défaites de v10 au classement sont des timeouts** (tours 14-25). Sur CodinGame, un tour à 55 ms a été
  vu avec l'horloge vérifiée toutes les 16 itérations. v12 : horloge vérifiée à chaque itération, budget 18 ms,
  arrêt d'urgence à 23 ms.
- **Plus de calcul n'aide pas** : v12 à 48 ms contre v12 à 24 ms = +0,07 (57 V / 63 D). La recherche est saturée ;
  les gains viennent de l'évaluation.
- **Le terme « planète verrouillée » de Bakugo2256 est le meilleur levier** : poids 6 au lieu de 3 : +2,33 ; 1,5 :
  -2,80 ; 10 : +1,14 ; 12 contre 6 : +0,41. Il se confirme au classement (Bakugo v4.1 : 38,50 contre 37,38).
- **Type de carte** (`classifyMap`, au tour 1) : « poche » = une zone sans départ fermée par 1 ou 2 planètes fait
  au moins 20 % de la carte (49 cartes sur 90, souvent le milieu de la carte avec une porte de chaque côté) ;
  « ouverte » = le reste (41 cartes, 32 à 44 planètes).
- **v12 contre Bakugo v4.1** : 108 V / 58 D / 14 N (+3,87) ; **poches 69 V / 21 D (+6,57), ouvertes 38 V / 36 D
  (+0,46)**. D'où v13 : un jeu de paramètres par type.

**Réglages retenus**

| Paramètre | v10 | Poches (v12/v13) | Ouvertes (v13) | Mesure |
|---|---|---|---|---|
| verrou `LOCKW` | 3 (Bakugo) | 6 | 6 | +2,33 contre 3 |
| portes du verrou `GATEW` | 0,6 | 1,5 | 0,6 | poches : +1,23 ; ouvertes : 0,6 meilleur (+1,21 contre -0,49) |
| unités `W_UNIT1` | 2,30 | 1,6 | 2,3 | +1,28 (toutes cartes) |
| prudence `W_ROB` | 0,34 | 0,55 | 0,34 | +1,22 (toutes cartes) ; ouvertes : 0,34 meilleur (+1,30) |
| mur `WT` (Sembene) | | 3 | 5 | ouvertes : sans mur -3,04, 5 : +1,02, 8 : -1,20 |

Combinaison ouverte (portes 0,6, mur 5, unités 2,3, prudence 0,34) contre v4.1 sur les 41 cartes ouvertes × 2 :
+1,76 (82 V / 64 D) contre -0,49 avec les réglages des poches.

**Essais rejetés** : simulation sur 3 tours avec les politiques rapides (-3,17), poids du 2e tour 0,25 (-3,10),
terme « porte de poche » (0,3 : -1,17 ; 0,8 : +0,79 ; 1,5 : -0,56 = bruit), verrou élargi à ±2 (-0,42) ou à
tolérance ≤ 1 (+0,33), anneau 2 du verrou 0,15 (-3,36), érosion sur 5 tours (-0,32), gravitation 4 (-1,73 sur les
ouvertes), contrôle immédiat 5/5 (-1,06), brouillon v11 d'Antigravity (CFR+, poches : 74 V / 77 D contre v10).
v14 (départage des neutres à égale distance par « 9 × tolérance + 2 × unités », idée de Saelyos au Amadeus
Challenge) : ouvertes -1,15 (poids 1,05) et -1,65 (2,5) contre +0,28 sans ; poches +5,90 contre +8 à +9 sans : rejeté.

**Temps de calcul (corrigé, 11h30)** : CodinGame est ~1,8 × plus lent que le Mac (pragma O3 compris). En local,
9 ms contre 14 ms (≈ 18 contre 28 ms sur CodinGame) : -2,12 planètes / partie (85 V / 124 D / 151 N). Mon premier
test (48 contre 24 ms) ne voyait rien car 24 ms locaux suffisent. v13 : budget 25 ms, arrêt d'urgence à 28 ms ;
en ligne : 30 ms au plus, aucun timeout.

**Tolérance gardée sur une égalité** (`W_TIE` 2,0 au lieu de 0,75 ; le n° 1 tient les égalités par propagation au
lieu de brûler sa tolérance, cf. Sembene) : contre v4.1, 225 V / 96 D (+5,08) au lieu de 207 V / 116 D (+3,70) ;
ouvertes 76 V / 65 D au lieu de 63 V / 77 D. 4,0 : ouvertes -2,17.

**Contre TEKK FA DIEHAL** (dembouz11, 39,45 points, 1er au Sénégal à 11h20), parties de test : v4.1 3 V / 5 D (-32) ;
v13 à 18 ms 4 V / 4 D (+10 : poches 3-1, ouvertes 1-3) ; **v13 à 25 ms 9 V / 4 D**. Sur les ouvertes, il propage
depuis ses carrefours à 6-7 voisines (+6 unités nettes) pendant qu'on fait la course aux armements (7 tours de suite
« 5 sur une planète disputée », érosion 124 contre 89).

**Amadeus Challenge (2018, même jeu)** : vainqueur Daporan (pas de post-mortem) ; fil du forum lu
(https://forum.codingame.com/t/amadeus-challenge-feedback-strategies/45439). Repris ou testé : front = unités +
5-9 × tolérance (reCurse, Neumann, Saelyos), départage des neutres (Saelyos, rejeté), goulot (Neumann = Bakugo v4.2),
concentration -60 par planète visée (eulerscheZahl, v15 : +0,17 contre +1,00 sans, rejeté).

**v16 = v13 + bandit sur le modèle adverse** (guide, section 5) : la tolérance adverse dit exactement où il a posé au
tour précédent ; chaque hypothèse adverse (recherche miroir, glouton, empile + propage, piles disputées) est notée par
Jaccard (moyenne glissante 0,3) et son poids multiplié par ((0,25 + précision) / (0,25 + moyenne)). Contre v4.1,
360 parties : 231 V / 93 D (+4,89) avec, 217 V / 98 D (+5,04) sans ; **ouvertes 80 V / 61 D avec, 65 V / 71 D sans**.

**v16 contre les candidats de l'équipe** (180 parties) : simply_ablaye v13 (Nash) 121 V / 39 D (+7,20) ; Bakugo
v4.4 (évaluation rapide) 99 V / 57 D (+4,57 ; ouvertes 28-38, poches 69-19). **v17 = v16 + l'évaluation rapide de
Bakugo v4.4** (même résultat, vérifié par `-DEVALCHECK` : 0 écart sur 611 tours). Vitesse : 20 ms contre 14 ms en
local (≈ 36 contre 25 ms sur CodinGame) : +0,55 seulement, on est proche de la saturation à 25 ms.

**Bancs en ligne** (`outils/online_bench.py`, top 10 du moment, graines fixes) : trop bruités pour trancher entre
deux versions proches (même duel, même graine : 26-12 puis 8-30). Référence v4.1, graines 11, 22, 33, 44 :
23 V / 14 D, +179 sur 37 parties.

## Prochaines pistes (issues de `guide_algos_bot_programming.md`)

1. **SM-MCTS / DUCB & CFR+ (Regret Matching)** sur la matrice de gains $K \times M$ à profondeur 2-3 entre nos meilleurs candidats et les meilleurs candidats adverses : remplace les poids fixes d'hypothèses par un vrai **équilibre de Nash** en coups simultanés sur les batailles de ponts.
2. **Recuit Simulé (Simulated Annealing) + Table Tabou** dans la phase de mutation + calibrage à budget fixe de simulations (`SIMCAP` réaliste serveur CodinGame).
3. **SPSA / Self-Play Offline** sur les 75+ cartes réelles pour calibrer finement les poids de la LFA (`unitW`, `gravW`, `tolW`, `reachW`, ratio pré-érosion / post-érosion).

## Outils

- `outils/ref.py "cmdA" "cmdB" --maps maps.json [--jobs 6]` : arbitre local générique (accepte C++, Java, Python).
- `outils/extract_maps.py raw_*.log > maps.json` : extrait et dédoublonne les graphes réels depuis les logs.
- `outils/online_bench.py bot.cpp --top 10 --seeds 11,22 [--logdir d]` : parties de test contre les N premiers
  du classement, graines fixes ; `--logdir` garde les logs (avec notre stderr : carte, temps par tour).
- `outils/json2txt.py log.json` : log JSON vers le format texte de `Bakugo2256/outils/replay.py`.
- `outils/gen.py <graine>` : générateur de graphe maximal (90 planètes, 200 arêtes) pour benchmark de vitesse.
