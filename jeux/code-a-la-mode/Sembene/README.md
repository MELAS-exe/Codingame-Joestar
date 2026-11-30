# Sembene : méthode

## En bref

- **Meilleure soumission :** v4, Bronze, 165e / 870 (15,82 points à 32 % du classement ; boss 22,81), le 2026-11-30 : [bots/Player_v4.java](bots/Player_v4.java). Wood 3, 2 et 1 passés avec v1, v2 et v3.
- **Langage :** Java
- **Idée principale :** une commande à la fois : assiette au lave-vaisselle, desserts aux caisses, livraison à la
  fenêtre. Aucun déplacement à calculer : `USE x y` sur une case éloignée fait marcher le chef vers elle.

## Comment le bot joue

1. Premier tour : lire la cuisine et noter la position de chaque équipement (`D`, `W`, `B`, `I`, ...).
2. Chaque tour : lire toute l'entrée (même ce qui ne sert pas encore, comme le four), puis choisir le client qui
   paie le plus.
3. Les mains vides : prendre une assiette (`USE` le lave-vaisselle). Une assiette avec un aliment que la commande
   ne veut pas : la vider au lave-vaisselle. Sinon, aller chercher le premier dessert qui manque, puis livrer.
4. Toute erreur devient `WAIT` (le bot ne plante jamais).

## Ce qui a marché

| Version | Changement | Effet mesuré |
|---|---|---|
| v1 | Bot simple ci-dessus | 1er sur 3 parties de test contre 2 boss (13 947 / 12 631 / 13 926 contre ~13 283 / ~11 337 / ~12 623) ; 1er / 458 en Wood 3 |
| v2 | Fraises : couper d'abord, puis `USE` le lave-vaisselle avec les fraises coupées en main donne l'assiette avec | 1er / 362 en Wood 2 (30,98 contre 22,05 pour le boss) |
| v3 | Croissants : la pâte au four en premier, le reste de l'assiette pendant la cuisson, puis `USE` le four avec l'assiette | 1re sur 3 parties de test en Wood 1, 1 600 à 5 700 points devant les boss ; promu en Bronze |
| v4 | Tartes : pâte, planche, caisse de myrtilles, four | En Bronze, sur les mêmes parties : 10 078 / 12 615 / 9 517 contre 0 / 6 010 / 7 646 pour v3 |

## Ce qui n'a pas marché

| Version | Essai | Pourquoi ça n'a pas marché |
|---|---|---|
| v4 (brouillon) | Poser la pâte sur une table quand le four est occupé, au lieu d'attendre devant | Sur 9 parties identiques (`--replay`) en Wood 1 : environ 490 points de moins par partie que d'attendre (V3). Abandonné. |

## La suite (Bronze)

Le boss de Bronze est à égalité ou devant v4. Ce qui coûte des points, vu dans les logs :
- **Le four est partagé.** Notre chef et le partenaire lancent chacun leur croissant ou leur tarte et s'attendent
  devant le four (47 tours « wait for the oven » dans une partie). Regarder ce que tient le partenaire et ce qui
  cuit avant de choisir.
- **Une commande à la fois.** Pendant la cuisson, préparer une autre assiette au lieu d'attendre.
- **Le client qui paie le plus** n'est pas forcément le plus rapide à servir : choisir selon le temps de préparation.

## Outils

- `python outils/cg.py test puzzle code-a-la-mode jeux/code-a-la-mode/Sembene/bots/Player_v1.java --opponents default,default`
  joue une partie contre deux boss (le jeu se joue à 3) et affiche les scores et notre place.
- `--save-log fichier.json` garde le log complet (le stdout de chaque chef à chaque tour).
- `--replay <game_id>` rejoue exactement la même partie (cuisine, clients, adversaires) avec un autre code : c'est
  la bonne façon de comparer deux versions. Le numéro de la partie s'affiche après chaque test. Sur des parties
  différentes, l'écart entre deux parties (± 2 000 points) cache tout.
