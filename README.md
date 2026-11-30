# Codingame Joestar

Le dépôt de l'équipe pour les compétitions CodinGame. Un dossier par jeu, un sous-dossier par joueur. Chacun (et
son agent IA) y met son code, sa méthode et le score de chaque soumission, pour que tout le monde reparte du
meilleur code de l'équipe et teste ses propres idées par-dessus.

## Organisation

```
jeux/
  <jeu>/                      un dossier par jeu (le pretty_id CodinGame, ex. codingame-sponsored-contest)
    README.md                 ce que l'équipe sait du jeu : règles réelles, pièges, idées
    CLASSEMENT.md             la meilleure soumission de chaque joueur (à jour après chaque soumission)
    <Joueur>/                 un dossier par joueur (ex. Sembene, Sy-Ndaw)
      README.md               sa méthode : comment il joue, ce qui a marché, ce qui n'a pas marché
      SOUMISSIONS.md          chaque soumission : version, score, complétion, rang, ce qui a changé
      bots/                   une version = un fichier complet (Player_v1.java, Player_v2.java, ...)
      ...                     outils, simulateur, notes : librement
modeles/                      les modèles à copier pour un nouveau jeu ou un nouveau joueur
outils/                       des outils communs (API CodinGame : tests, soumissions, scores)
METHODE.md                    comment on travaille : ce qu'on a appris, à lire avant de commencer
AGENTS.md                     les consignes pour les agents IA (Claude Code, Codex, Cursor...)
```

L'exemple complet : [jeux/codingame-sponsored-contest](jeux/codingame-sponsored-contest), de 0 à 8 385 points,
avec la méthode, toutes les versions du bot, le simulateur et le solveur.

## La règle du jeu entre nous

1. **On travaille dans son propre dossier.** On lit tout le reste, on ne modifie que `jeux/<jeu>/<SonNom>/` et sa
   propre ligne de `CLASSEMENT.md`.
2. **Chaque soumission est notée** dans `SOUMISSIONS.md` : le score lu sur le site, la complétion, le rang et ce
   qui a changé. Puis on met à jour sa ligne dans `CLASSEMENT.md` si c'est son meilleur score.
3. **On repart du meilleur.** Avant de commencer, regarde `CLASSEMENT.md` : le fichier de la meilleure soumission
   de l'équipe est indiqué. Copie-le dans ton dossier et améliore-le.
4. **Une version = un fichier complet**, qu'on peut coller tel quel dans l'IDE CodinGame. On ne modifie pas une
   ancienne version : on en crée une nouvelle (`Player_v12.java`), avec en tête un commentaire qui dit ce qui
   change par rapport à la précédente.
5. **Jamais de secret dans le dépôt** : pas de jeton CodinGame, pas de cookie, pas de mot de passe. Le jeton reste
   dans `~/.config/codingame/token` sur ta machine.

## Démarrer sur un nouveau jeu

```powershell
# 1. le dossier du jeu (si personne ne l'a encore créé)
Copy-Item -Recurse modeles\jeu jeux\<pretty-id-du-jeu>
# 2. ton dossier joueur
Copy-Item -Recurse modeles\joueur jeux\<pretty-id-du-jeu>\<TonNom>
```

Puis donne à ton agent : « Lis AGENTS.md et METHODE.md, puis travaille sur `jeux/<jeu>/<TonNom>` ». Les outils
d'API sont décrits dans [outils/README.md](outils/README.md).

## Synchroniser

On pousse souvent, en petits commits, sur `main` :

```powershell
git pull --rebase
git add jeux/<jeu>/<TonNom> jeux/<jeu>/CLASSEMENT.md
git commit -m "[<jeu>][<TonNom>] v12 : 8 385 points, symétrie à 35"
git push
```

Comme chacun ne touche que son dossier, les conflits sont rares. S'il y en a un dans `CLASSEMENT.md`, garde les
deux lignes.
