# CodinGame Sponsored Contest

- **Page :** https://www.codingame.com/multiplayer/optimization/codingame-sponsored-contest
- **Identifiant API :** `codingame-sponsored-contest` (puzzle d'optimisation)
- **Le haut du classement :** ~14 890 points (novembre 2026)

## L'énoncé

Volontairement vide : « à vous de comprendre ». Entrée au départ : 3 entiers (hauteur, largeur, nombre de
personnages). À chaque tour : 4 caractères (les cases en haut, à droite, en bas, à gauche : `#` mur, `_` libre),
puis une position `x y` par personnage, fantômes d'abord, moi en dernier. Sortie : `A` droite, `B` rester,
`C` haut, `D` bas, `E` gauche. 100 ms par tour.

## Ce qu'on a découvert

C'est un Pac-Man caché. Toutes les découvertes de Sembene (novembre 2026), mesurées sur ~200 parties réelles :

| Découverte | Preuve |
|---|---|
| **Le labyrinthe est un tore** : sortir d'un côté fait revenir de l'autre | Positions dans les logs |
| **Score :** 2 points par case nouvelle ; attrapé : +2 et fin ; vivant au tour 999 : +102 | Scores des parties réelles |
| **Vider le labyrinthe** termine la partie avec **152 points + 1 par tour restant** : c'est l'objectif réel | Même partie rejouée, vidée au tour 706 (835 points) puis au tour 676 (865 points) |
| **Les fantômes sont déterministes** : à un carrefour, le coup le plus proche en ligne droite (sans passer par les bords) de leur cible ; égalités dans l'ordre haut, gauche, bas, droite ; jamais de demi-tour sauf en cul-de-sac | 99 % de 69 000 choix réels expliqués |
| **Minuterie commune :** dispersion (vers leur coin) jusqu'au tour 20, puis alternance aux tours 21, 32, 52, 72, 82, 102, 107, 147, 152, puis poursuite pour toujours | Mêmes changements dans toutes les parties |
| **Cible de dispersion :** 1 case à l'intérieur de leur coin horizontalement, 2 verticalement | 99 % des choix en dispersion |
| **Poursuite, une règle par fantôme :** viser moi, ou 1, 2 ou 3 cases devant moi, ou « Clyde » (moi tant qu'il est à plus de 4 cases, sinon son coin) | 97 à 100 % par fantôme |
| **Sortie de la maison :** certains fantômes attendent que j'aie mangé ~30 ou ~90 cases (~50 sur un test) | Logs |
| **Les validateurs cachés diffèrent des tests** : certains ont 5 fantômes ou plus (un bot limité à 4 plante, 89 % de complétion) | Soumissions V34 à V36 |
| **Les serveurs sont ~10 fois plus lents qu'un portable** | Temps mesurés en ligne |
| **Le jeu est déterministe mais chaotique** : mêmes coups, même partie ; un seul coup différent change tout | Parties rejouées |
| **Les bords de la carte sont presque toujours des murs** (8 cases ouvertes sur 556 dans nos 7 labyrinthes : les tunnels d'un seul) | Cartes reconstituées |
| **Les labyrinthes 5 et 8 sont exactement symétriques**, le 1 presque (99,6 %), le 6 un peu (93-98 %), les autres non | Cartes reconstituées |
| **Un joueur parfait vide tous les tests** (~1 275 points par labyrinthe) : le jeu est faisable | Solveur hors ligne |

Les 10 tests portent les noms M1L1 à M7L2 : 7 labyrinthes (M) à des niveaux (L) différents. Les cartes
reconstituées sont dans [Sembene/simulator/mazes.json](Sembene/simulator/mazes.json), les règles des fantômes par
test dans [Sembene/simulator/ghost_exact.json](Sembene/simulator/ghost_exact.json).

## Idées à essayer

- Une meilleure prise de décision : c'est là que restent les plus gros points (~3 300 en local).
- Apprendre la carte plus vite sur les labyrinthes non symétriques (~1 700 en local).
- Suivre un fantôme qui s'éloigne : sa trace est sûre (il ne fait jamais demi-tour) et déjà révélée.
