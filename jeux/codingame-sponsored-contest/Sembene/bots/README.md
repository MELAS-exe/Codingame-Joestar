# Versions du bot

Chaque fichier est un bot complet, à coller tel quel dans l'IDE CodinGame (Java, classe `Player`). Ce sont les
étapes clés ; l'historique complet (54 versions) est chez Sembene. Le commentaire en tête de chaque fichier dit ce
que la version change.

| Fichier | Points en ligne | Ce qu'elle apporte |
|---|---|---|
| [Player_v4.java](Player_v4.java) | 3 356 aux tests | Zones et fantômes prédits : la meilleure des premières versions |
| [Player_v22.java](Player_v22.java) | 3 807 | Règle réelle des fantômes ; dernière version de l'ancienne architecture |
| [Player_v42.java](Player_v42.java) | 3 997 | Nouvelle architecture : hypothèses par fantôme, évasion sur 15 tours, ne plante jamais |
| [Player_v47.java](Player_v47.java) | 5 112 | Ne reste plus sur place |
| [Player_v52.java](Player_v52.java) | **8 385** | Apprend la carte (symétrie à 35, murs déduits, exploration) : **meilleure soumission** |
| [Player_v53.java](Player_v53.java) | pas soumise | V52 + bords de la carte = murs ; meilleure en local |

Pour soumettre : `python ../../../../outils/cg.py submit puzzle codingame-sponsored-contest Player_v53.java --strip-comments`
(la limite est de 100 000 caractères).
