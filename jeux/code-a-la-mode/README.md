# Code à la Mode

- **Page :** https://www.codingame.com/multiplayer/bot-programming/code-a-la-mode
- **Identifiant API :** `code-a-la-mode` (puzzle multijoueur, bot programming)
- **Type :** bot programming, 3 joueurs par match, ligues de Wood 3 à Legend
- **Code source du jeu (arbitre) :** https://github.com/csj/code-a-la-mode ; tous les cas du `USE` :
  https://github.com/csj/code-a-la-mode/blob/master/USE.md ; kits de départ :
  https://github.com/csj/code-a-la-mode/tree/master/src/test/starterkit

## Règles (énoncé, Wood 3)

- **Une cuisine de 11 × 7 cases.** Un match = 3 manches de 200 tours, chacune avec 2 des 3 joueurs (A+B, C+A,
  B+C) qui **coopèrent** : les deux chefs gagnent les mêmes points. Chaque joueur joue 2 manches, 100 tours
  chacune (on joue à tour de rôle). Le score d'un joueur est la somme de ses 2 manches.
- **Commandes :** au plus 3 clients à la fois ; une commande livrée rapporte sa récompense aux deux chefs, moins
  1 point par tour d'attente. En Wood 3, toutes les commandes sont `DISH-BLUEBERRIES-ICE_CREAM`.
- **Cuisine :** sol (`.`, `0`, `1`), tables vides (`#`), lave-vaisselle `D` (donne une assiette, vide une
  assiette), fenêtre `W` (livrer), caisses `B` (myrtilles) et `I` (glace). Au plus 3 assiettes en jeu.
- **Actions :** `MOVE x y` (jusqu'à 4 cases), `USE x y` (agit sur une case voisine, diagonales comprises ; sinon
  s'en approche), `WAIT`. `; message` à la fin pour afficher un message.
- **Pièges :** on ne pose rien par terre ; pas d'échange direct entre chefs (passer par une table) ; un aliment posé
  sur une assiette n'en ressort plus (vider au lave-vaisselle) ; 4 desserts au plus par assiette.
- **Temps :** 1 s au premier tour, 50 ms ensuite.

## Les ligues suivantes

- **Wood 2 :** caisse de fraises (`S`) et planche à découper (`C`) ; `STRAWBERRIES` → `CHOPPED_STRAWBERRIES`. Les commandes ont 2 ou 3 desserts parmi myrtilles, glace et fraises coupées.
- **Wood 1 :** caisse de pâte (`H`) et four (`O`) ; `DOUGH` → `CROISSANT` en 10 tours, brûlé 10 tours après s'il reste dans le four. Les commandes ont 2 à 4 desserts. `USE` le four en tenant une assiette y met le croissant.
- **Bronze :** tartes aux myrtilles : pâte coupée à la planche (`CHOPPED_DOUGH`) + caisse de myrtilles = `RAW_TART`, cuite au four = `TART` ; toutes les règles.

## Ce qu'on a découvert

| Date | Joueur | Découverte | Preuve |
|---|---|---|---|
| 2026-11-30 | Sembene | `USE` le lave-vaisselle en tenant un dessert fini donne une assiette avec ce dessert dessus : pour les fraises, couper d'abord, prendre l'assiette ensuite | USE.md de l'arbitre ; v2 1re sur 3 parties de test en Wood 2 |
| 2026-11-30 | Sembene | `USE x y` vers une case lointaine fait marcher le chef vers elle : pas besoin de calculer de chemin au début | v1 1re / 458 en Wood 3 |
| 2026-11-30 | Sembene | Comparer deux versions sur les mêmes parties : `cg.py test ... --replay <game_id>`. Sur des parties différentes, le score varie de ± 2 000 points | V4 brouillon : -490 / partie sur 9 parties identiques, invisible sur des parties différentes |
| 2026-11-30 | Sembene | Un bot simple « une commande à la fois » suffit pour passer Wood 3 et battre le boss de Wood 2 | v1 : 26,41 contre 19,61 pour le boss |

## Idées à essayer

- Le code de l'arbitre est public : en faire un simulateur local pour tester sur des centaines de matchs.
- Coopérer avec le partenaire : il joue le même jeu que nous, poser sur une table ce dont il a besoin.
