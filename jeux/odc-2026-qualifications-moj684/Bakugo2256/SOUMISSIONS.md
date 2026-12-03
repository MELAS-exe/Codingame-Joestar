# Soumissions

Une ligne par soumission, la plus récente en bas. Le score et la complétion se lisent sur le site (historique des
soumissions de l'IDE) : l'API peut afficher l'ancien meilleur score longtemps après.

| Date | Version | Points | Complétion | Rang | Ce qui a changé | Mesure locale |
|---|---|---|---|---|---|---|
| 2026-12-03 08:28 | v1 | 29,72 | 100 % | 25e / 173 | premier bot : simulation d'un tour + recherche locale, territoire BFS, prédiction adverse | 5 victoires / 6 contre le top 4 (graines fixes) |
| 2026-12-03 09:15 | v2 (soumission 41888896) | en cours | | | v1 + hypothèses adverses robustes, graines « 5 sur une planète », propagation qui garde la source, portée 0,2, 20 ms | arbitre local (`outils/ref.py`, 56 cartes réelles x 2 places) : 57-36 (19 nuls) contre simply_ablaye v5, 66-30 contre v1 ; contre Pikathu : 6-6, 18-24, 32-52 (v1 : 6-23, 12-30, 22-62) |
