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

## Prochaines pistes (issues de `guide_algos_bot_programming.md`)

1. **SM-MCTS / DUCB & CFR+ (Regret Matching)** sur la matrice de gains $K \times M$ à profondeur 2-3 entre nos meilleurs candidats et les meilleurs candidats adverses : remplace les poids fixes d'hypothèses par un vrai **équilibre de Nash** en coups simultanés sur les batailles de ponts.
2. **Recuit Simulé (Simulated Annealing) + Table Tabou** dans la phase de mutation + calibrage à budget fixe de simulations (`SIMCAP` réaliste serveur CodinGame).
3. **SPSA / Self-Play Offline** sur les 75+ cartes réelles pour calibrer finement les poids de la LFA (`unitW`, `gravW`, `tolW`, `reachW`, ratio pré-érosion / post-érosion).

## Outils

- `outils/ref.py "cmdA" "cmdB" --maps maps.json [--jobs 6]` : arbitre local générique (accepte C++, Java, Python).
- `outils/extract_maps.py raw_*.log > maps.json` : extrait et dédoublonne les graphes réels depuis les logs.
- `outils/gen.py <graine>` : générateur de graphe maximal (90 planètes, 200 arêtes) pour benchmark de vitesse.
