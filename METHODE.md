# Méthode : ce qu'on a appris

Tiré de notre travail sur le Sponsored Contest (de 3 500 à 8 385 points), avec ses
détails dans [jeux/codingame-sponsored-contest](jeux/codingame-sponsored-contest). Lis-le avant de commencer un
jeu : chaque point nous a coûté des heures.

## 0. La première heure d'une compétition

1. **Lis l'énoncé en entier**, note les limites (temps par tour, premier tour, taille du code) dans
   `jeux/<jeu>/README.md`.
2. **Un bot simple qui ne plante jamais**, soumis tout de suite : il te place dans une ligue et te donne une base.
3. **Logue l'état dans stderr à chaque tour** dès la première version : c'est ce qui permettra de comprendre le jeu.
4. **Cherche le code de l'arbitre (referee)** : pour les jeux multijoueurs, CodinGame publie souvent le moteur du
   jeu sur GitHub (dépôts `CodinGame/...` ou liens en bas de l'énoncé). Avec lui, tu fais tourner de vrais matchs
   en local au lieu d'écrire un simulateur.
5. **Partage tout de suite ce que tu découvres** dans `jeux/<jeu>/README.md` : les autres partent de là.
6. **Récupère le meilleur bot de l'équipe** dans `CLASSEMENT.md` avant d'écrire le tien.

## 1. Trouver le vrai objectif avant d'optimiser

- **Mesure le score réel, ne le devine pas.** On a passé des jours à optimiser la survie avant de découvrir que
  vider le labyrinthe rapportait un bonus énorme (152 points + 1 par tour restant). Les meilleurs étaient à 14 890
  quand on plafonnait à 3 800 : cet écart disait que nos règles étaient fausses.
- **Compare ton score au haut du classement.** Si les meilleurs ont 3 fois ton score maximum théorique, il manque
  une règle.
- **Sonde le jeu avec des parties de test.** Le jeu est souvent déterministe : rejoue les mêmes coups et change
  une seule chose (arrêter au tour K, passer par une case) pour voir ce qui rapporte.
- **Logue tout dans stderr** (positions, état, décisions) : les logs des parties de test le contiennent, et c'est
  avec eux qu'on reconstruit les règles cachées.

## 2. Comprendre les adversaires ou l'environnement

- **Ajuste un modèle sur les logs réels.** Nos fantômes semblaient aléatoires (« suivent leur cible 78 à 93 % du
  temps »). En réalité : une minuterie fixe (dispersion / poursuite) et une règle par fantôme, 99 % des choix
  expliqués. Ce qui ressemble à du hasard est souvent une règle qu'on n'a pas encore trouvée.
- **Teste les règles une par une** sur des milliers de décisions réelles, et regarde les ratés : ils montrent la
  règle manquante (une minuterie par tour, une cible décalée, un seuil de distance...).

## 3. Un simulateur local, calibré

- **Reproduis le jeu en local** (règles, score, adversaires) pour tester sur des centaines de parties en quelques
  minutes au lieu de 10 tests en ligne.
- **Vérifie le simulateur contre le réel** : rejoue des parties réelles coup par coup et compare. Un simulateur
  faux te fait optimiser la mauvaise chose (on a classé V4 dernier alors qu'il était le meilleur en ligne).
- **Ajoute un peu de bruit** (2 % de choix au hasard chez les adversaires) pour que chaque graine donne une partie
  différente, et un jeu de variantes qui ressemble aux validateurs cachés (plus d'adversaires, autre minuterie).

## 4. Mesurer correctement

- **Une seule passe des tests CodinGame ne prouve rien** : le jeu est chaotique (un coup différent change toute la
  partie), un test peut varier de plus de 1 000 points. Le score des validateurs varie aussi d'environ ±1 000 entre
  deux versions presque identiques.
- **Compare sur au moins 100 parties simulées**, toujours les mêmes graines, avec l'intervalle de confiance. En
  dessous d'environ ±700 sur 100 parties, c'est du bruit : ne garde un changement que s'il dépasse ça.
- **Des runs propres :** pas deux simulations en même temps si le bot s'arrête à l'horloge (la charge change son
  jeu). Mieux : un budget de travail fixe plutôt qu'une horloge, le bot devient déterministe.

## 5. Le temps et les crashs

- **Les serveurs CodinGame sont environ 10 fois plus lents qu'un portable.** Mesure le temps de chaque tour en
  ligne (une copie du bot qui écrit ses temps dans stderr) et garde une marge : notre limite interne est à 35 ms
  pour 100 ms autorisées.
- **Une soumission sous 100 % de complétion ne compte pas**, quel que soit son score. Un seul validateur qui crashe
  (par exemple 5 adversaires au lieu de 4 dans les tests) et tout est perdu.
- **Ne crashe jamais :** tailles lues dans l'entrée, aucune limite fixe, `try/catch` autour de chaque tour avec un
  coup de secours, et un test avec plus d'adversaires que les tests publics.
- **Limite de taille : 100 000 caractères.** Retire les commentaires dans la copie soumise.

## 6. Trouver où partent les points

- **Le joueur parfait (solveur) :** un programme hors ligne qui connaît tout (carte complète, règles exactes) et
  cherche la meilleure partie. Ça dit ce qui est possible, et ses parties montrent comment jouer.
- **Les expériences « oracle » :** donne au bot une seule information parfaite (la carte, puis les règles des
  adversaires) et mesure le gain. Ça découpe l'écart : chez nous, la carte valait +1 700 points, les règles +360,
  la prise de décision +3 300.
- **Étudie les défaites une par une** (rejouer, trouver le « point de non-retour », classer les causes) : un seul
  motif expliquait 83 % de nos captures.

## 7. Travailler avec un agent IA

- **Donne-lui des objectifs mesurables** (« fais monter le score sur 100 parties simulées ») et demande-lui de
  mesurer avant de conclure.
- **Une idée à la fois**, un réglage qu'on peut activer ou désactiver, et une mesure avec et sans.
- **Regarde les parties toi-même** : nos meilleures idées sont venues en regardant des replays (suivre les
  fantômes, les bords de la carte sont des murs, le bot hésite trop).
- **Note tout** dans le README de ton dossier : ce qui a marché et surtout ce qui n'a pas marché, pour que
  l'équipe ne le refasse pas.
