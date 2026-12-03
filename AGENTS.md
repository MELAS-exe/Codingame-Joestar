# Consignes pour les agents IA

Tu travailles pour un joueur de l'équipe Joestar sur une compétition ou un puzzle CodinGame. Ce dépôt est partagé
par plusieurs joueurs et leurs agents. Suis ces règles.

## Où tu travailles

- **Ton dossier :** `jeux/<jeu>/<Joueur>/`, où `<Joueur>` est la personne pour qui tu travailles. Demande-lui son
  nom de dossier s'il n'est pas clair. Tu n'écris que là, plus sa ligne dans `jeux/<jeu>/CLASSEMENT.md`.
- **Le reste est en lecture seule :** les dossiers des autres joueurs, `modeles/`, `outils/`, les README des jeux.
  Tu peux copier du code d'un autre joueur dans ton dossier (en le citant dans ta méthode), jamais modifier le sien.
- **Un nouveau jeu :** si `jeux/<jeu>/` n'existe pas, copie `modeles/jeu/` vers `jeux/<pretty_id>/`, puis
  `modeles/joueur/` vers `jeux/<pretty_id>/<Joueur>/`.

## Avant de commencer

1. Lis `METHODE.md` : les leçons de l'équipe (vrai score, simulateur, temps de calcul, crashs, mesures bruitées).
2. Lis `jeux/<jeu>/README.md` : ce que l'équipe sait déjà du jeu.
3. Lis `jeux/<jeu>/CLASSEMENT.md` et pars de la meilleure soumission de l'équipe, sauf si ton joueur veut autre
   chose. Copie ce fichier dans ton dossier comme ta première version.
4. Fais `git pull --rebase` avant chaque séance.

## Les versions

- Une version = un fichier complet et autonome dans `bots/`, numéroté (`Player_v1.java`, `Player_v2.java`, ...),
  qu'on peut coller tel quel dans l'IDE. Ne modifie jamais une version déjà soumise : crée la suivante.
- En tête du fichier, un commentaire de quelques lignes : ce que cette version change, et pourquoi.
- Respecte la limite de taille de CodinGame (100 000 caractères) : retire les commentaires dans la copie soumise
  si besoin, pas dans le fichier de référence.

## Soumettre pendant une compétition (règles d'équipe, 2026-12-03)

- **Comprendre le jeu avant de soumettre.** Discute du jeu avec ton joueur (règles, ce qui rapporte, ce que font
  les meilleurs) avant de travailler sur une soumission. Ne soumets que si ton joueur le demande.
- **Stratégie du leurre.** Pendant la compétition, la soumission visible au classement est une version **moins
  forte** que notre meilleur bot : les autres équipes peuvent tester leurs bots contre nos agents du classement, on
  ne leur montre pas le meilleur. Le meilleur bot se mesure avec des parties de test (`--replay`, simulateur local),
  pas en le soumettant.
- **Le vrai bot est soumis à la fin, assez tôt.** Seule la dernière soumission compte, et son classement prend du
  temps (plus de 10 minutes) : soumets le meilleur bot au moins 1 h 30 avant la fin, et vérifie qu'il atteint 100 %.
- **Une soumission à la fois.** Si une soumission est en cours de classement (`cg.py progress` : `in_progress`
  vrai, ou moins de 100 % sur le site), **attends qu'elle soit finie** avant d'en envoyer une autre. Ça vaut aussi
  pour le compte entier : vérifie qu'un coéquipier n'a pas soumis sur le même compte juste avant.

## Après chaque soumission

1. **Attends le vrai résultat sur le site** (historique des soumissions de l'IDE) : l'API peut afficher l'ancien
   meilleur score pendant longtemps. Demande au joueur de lire le score et la complétion si tu ne peux pas.
2. **Ajoute une ligne à `SOUMISSIONS.md`** : date, version, score, complétion (%), rang, ce qui a changé, et ta
   mesure locale si tu en as une (score moyen sur N parties simulées).
3. **Si c'est le meilleur score du joueur, mets à jour sa ligne dans `CLASSEMENT.md`** (score, complétion, version,
   chemin du fichier, date). Une soumission sous 100 % de complétion ne compte pas comme meilleure : CodinGame ne
   la garde pas.
4. **Mets à jour `README.md` du joueur** quand la méthode change : ce qui a marché, ce qui n'a pas marché.
5. **Commit et push** :
   `git add jeux/<jeu>/<Joueur> jeux/<jeu>/CLASSEMENT.md`,
   `git commit -m "[<jeu>][<Joueur>] v<N> : <score> points, <changement en quelques mots>"`,
   `git pull --rebase`, `git push`.

## Ce qui est partagé avec l'équipe

- Une découverte sur les règles du jeu (une règle cachée, le vrai calcul du score, un comportement des ennemis) va
  dans `jeux/<jeu>/README.md`, section « Découvertes », avec la date, le joueur et la preuve (une mesure, un log).
  C'est le seul fichier hors de ton dossier où tu peux ajouter du texte, et seulement en ajoutant.

## Sécurité

- Jamais de jeton, cookie, mot de passe ou e-mail dans le dépôt, dans un commit ou dans un log copié. Le jeton
  CodinGame se lit dans `~/.config/codingame/token` à chaque appel.
- Pas de logs bruts du site s'ils contiennent des données personnelles : garde seulement ce qui sert (positions,
  scores).
- Ne soumets pas au nom d'un autre joueur et n'utilise pas son jeton.

## Bonnes pratiques (voir METHODE.md pour le détail)

- Mesure sur beaucoup de parties (simulateur local, au moins 100) : sur CodinGame, un seul passage des tests varie
  énormément.
- Ne crashe jamais : tailles de tableaux lues dans l'entrée, `try/catch` autour de la réflexion de chaque tour avec
  un coup de secours, aucune limite fixe sur le nombre d'unités.
- Garde une grosse marge de temps : les serveurs CodinGame sont environ 10 fois plus lents qu'un portable.
