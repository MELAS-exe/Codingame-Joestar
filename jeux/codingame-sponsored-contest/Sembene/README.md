# Sembene : méthode

## En bref

- **Meilleure soumission :** V52 avec `SYM_MIN = 35`, 8 385 points, 100 %, rang 34 sur 21 193 :
  [bots/Player_v52.java](bots/Player_v52.java)
- **Version la plus récente :** [bots/Player_v53.java](bots/Player_v53.java), V52 + les bords de la carte sont des
  murs jusqu'à preuve du contraire (6 530 / 6 127 en local contre 6 362 / 5 878 pour V52 à 35 ; pas encore soumise).
- **Langage :** Java.
- **Idée principale :** vider le labyrinthe vite (le bonus de fin est énorme), en ne jouant que des coups qui
  gardent une évasion de 15 tours contre tous les comportements encore possibles de chaque fantôme.

## Comment le bot joue (V52 / V53)

À chaque tour :

1. **La carte.** Les 4 cases autour de moi, les cases où passent les fantômes (forcément libres), les bords
   (murs, V53), la symétrie du labyrinthe une fois vérifiée (35 paires vues sans aucun désaccord ; retirée au
   premier désaccord), et les murs déduits d'un fantôme qui ne tourne pas là où sa règle le voudrait.
2. **Les fantômes.** Pour chacun, toutes les hypothèses encore compatibles avec ses choix aux carrefours : un coin
   de dispersion, une règle de poursuite (moi, 1 à 4 cases devant moi, « Clyde »), et toutes les minuteries
   possibles (celle des tests, décalée de -12 à +12 tours, étirée). Un fantôme qu'aucune hypothèse n'explique est
   traité au pire (il peut aller partout).
3. **La sécurité.** Un coup n'est permis que s'il existe une suite de coups qui survit 15 tours contre chaque
   hypothèse de chaque fantôme. Sans coup sûr : celui dont l'évasion dure le plus.
4. **Le coup.** Parmi les coups sûrs : vers la nourriture la plus proche (en dispersion, les cases inconnues
   comptent comme plus proches : on explore quand c'est sans danger), tout droit si possible, sans faire demi-tour,
   sans rester sur place.
5. **Les gardes-fous.** Budget de travail fixe (déterministe), horloge de secours à 35 ms, `try/catch` avec un coup
   de secours, aucune taille fixe.

## Ce qu'on sait du jeu

Voir [../README.md](../README.md) : le vrai score, les règles exactes des fantômes, la minuterie, les validateurs.

## Ce qui a marché (gains au-delà du bruit, 100 parties)

| Version | Changement | Effet |
|---|---|---|
| V28 | Viser le vidage du labyrinthe, pas la survie | +500 |
| V30 → V34 | Modèle exact des fantômes, suivi de chaque hypothèse possible | 4 709 → 6 143 |
| V37 | Ne plus jamais planter (5 fantômes dans les validateurs) | complétion 89 % → 100 % |
| V42 | Tout réécrire proprement à partir de ce qu'on savait | même niveau, deux fois moins de code |
| V47 | Ne plus rester sur place (17 % des tours → 1 %) | +1 200 |
| V52 | Apprendre la carte (symétrie, exploration) | +850 en variantes, 7 251 puis 8 385 en ligne |

## Ce qui n'a pas marché

| Essai | Pourquoi |
|---|---|
| Régler des poids (des dizaines de versions) | Dans le bruit (±700 sur 100 parties) |
| Simulations aléatoires (V24), plans glissants (V49, V50) | Plans trop confiants sur un modèle incertain |
| Garder une marge d'une case avec les fantômes (V48) | Plus lent, pas plus sûr |
| Contrôle de « place » autour de moi (V44, V45) | Rend le bot passif : il survit mais ne vide plus |
| Mode prudent quand les prédictions ratent (V36) | Coûte plus qu'il ne rapporte |

## Où sont les points perdus (mesuré)

Avec la carte vraie dès le tour 1, V53 passe de 6 074 à 7 776 (sur 9 tests) ; avec en plus les vraies règles des
fantômes, 8 133 ; le solveur (connaissance parfaite et recherche) fait 11 477. Il reste donc surtout la **prise de
décision** (~3 300) puis la **carte** (~1 700).

## Outils

Python 3 et un JDK (`javac`, `java`). Tout se lance depuis `simulator/` :

| Commande | Ce qu'elle fait |
|---|---|
| `python losses.py --bot ../bots/Player_v53.java` | 100 parties simulées, score, vidages, captures |
| `python losses.py --bot ... --variants` | Les mêmes sur des parties « façon validateurs » (5-6 fantômes, minuterie décalée) |
| `python gui.py` | Interface web locale : rejouer les parties, analyse, motifs de capture |
| `python solve.py` | Le solveur : la partie parfaite de chaque test (carte et fantômes connus) |
| `python patterns.py play` puis `analyse` | Pourquoi le bot se fait attraper, classé par motif |
| `python cg_tests.py <fichier>` | Les 10 tests CodinGame en ligne (jeton requis) |

Les notes détaillées (en anglais) : [notes/](notes/) : le journal de la nuit de recherche, le plan de la nouvelle
architecture, les stratégies des premières versions.
