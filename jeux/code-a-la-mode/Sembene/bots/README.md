# Versions du bot

Chaque fichier est un bot complet, à coller tel quel dans l'IDE CodinGame (Java, classe `Player`). Le commentaire
en tête de chaque fichier dit ce que la version change.

| Fichier | Ligue | Résultat | Ce qu'elle apporte |
|---|---|---|---|
| [Player_v1.java](Player_v1.java) | Wood 3 | 1er / 458, promu | Une commande à la fois : assiette, desserts aux caisses, fenêtre |
| [Player_v2.java](Player_v2.java) | Wood 2 | 1er / 362, promu | Fraises coupées |
| [Player_v3.java](Player_v3.java) | Wood 1 | 3e / 262 à 22 %, promu | Croissants au four |
| [Player_v4.java](Player_v4.java) | Bronze | 165e / 870 à 32 % | Tartes ; joue comme V3 sans tarte |

Pour tester : `python outils/cg.py test puzzle code-a-la-mode jeux/code-a-la-mode/Sembene/bots/Player_v3.java --opponents default,default`
(depuis la racine du dépôt ; le jeu se joue à 3, donc deux adversaires).
