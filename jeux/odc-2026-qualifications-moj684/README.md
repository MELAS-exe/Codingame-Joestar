# ODC Champions 2026 : qualifications (planètes)

- **Page :** https://www.codingame.com/hackathon/odc-2026-qualifications-moj684
- **Identifiant API :** `odc-2026-qualifications-moj684` (`cg.py ... challenge odc-2026-qualifications-moj684`)
- **Type :** bot programming, 2 joueurs, coups simultanés
- **Dates :** 2026-12-03, 9h-15h

## Règles (énoncé)

- Graphe de 16 à 90 planètes. On contrôle une planète si on y a **plus d'unités** que l'adversaire.
- Chaque tour : 5 lignes = 5 planètes où poser 1 unité (on peut répéter la même planète), puis une 6e ligne :
  une planète d'où **propager** (on retire 5 unités, chaque voisine reçoit +1) ou `NONE`.
- On peut poser sur une planète où on a déjà des unités, ou voisine d'une planète qu'on contrôle (`canAssign`).
- **Tolérance** : 5 par planète et par joueur, -1 à chaque tour où on y pose (peu importe combien d'unités).
- Fin du tour : une planète avec plus de voisines adverses que de voisines à nous nous fait perdre 1 unité.
- Fin après N tours (N = nombre de planètes). Gagne celui qui contrôle le plus de planètes.
- 50 ms par tour, 1 s au premier.

## Ce qu'on a découvert

| Date | Joueur | Découverte | Preuve |
|---|---|---|---|
| 2026-12-03 | simply_ablaye | En cas d'égalité d'unités sur une planète, **personne** ne la contrôle (elle ne reste pas à l'ancien propriétaire). | `simply_ablaye/outils/check.py` rejoue 50 tours de 2 vraies parties : 0 écart avec cette règle, 3 écarts sinon. |
| 2026-12-03 | simply_ablaye | Ordre exact : placements des deux joueurs, contrôle, propagations, contrôle, attrition (calculée sur le contrôle après propagation, appliquée en même temps partout). | même script, 0 écart. |
| 2026-12-03 | simply_ablaye | Les cartes ont des **ponts** : planètes qui ouvrent une grande zone vide. Les meilleurs (Apollo, CHEM) prennent le pont d'abord ; un glouton qui ne regarde que les captures immédiates reste enfermé (5 planètes contre 21). | parties 933958111, 933959185 |
| 2026-12-03 | Sembene | Bonne ouverture : les 5 unités sur la planète de départ puis propagation depuis elle : on prend toutes ses voisines, on garde 5 unités sur la base, un seul point de tolérance utilisé. | Joué au tour 1 par les meilleurs ; v2-v3 de Sembene le font aussi |
| 2026-12-03 | Sembene | Mettre tout sur une planète disputée où l'adversaire peut encore poser = course aux armements : les deux brûlent leur tolérance pendant que l'autre prend les planètes libres. | Partie reconstruite (`Sembene/outils/replay_log.py`) : 9 planètes contre 16 au tour 5 |
| 2026-12-03 | Sembene | Prédire le coup adverse avec notre propre recherche vue de son côté (état miroir) et l'ajouter aux hypothèses rapporte beaucoup. Juger un coup sur son pire cas plutôt que la moyenne rapporte moins. | Sembene v3 contre v2 sur 14 mêmes parties en ligne (`--replay`) : +113 contre -4 (9 victoires contre 6) ; variante « pire cas » : +58 |
| 2026-12-03 | Sembene | Les planètes de départ ne sont pas toujours 0 et 1. | logs des parties de test |
| 2026-12-03 | Bakugo2256 | Stratégie du 1er (Pikathu, 39,5 pts) : sur une planète disputée il met **3 à 5 unités d'un coup** (jamais 1-2 éparpillées) et gagne le pont ; puis saut de 2 cases (5 unités sur une planète neuve + propagation depuis elle), puis 1 unité sur 5 planètes neuves par tour. Nos unités chutent par attrition (43 contre 54 au tour 12) quand il nous encercle. | 4 parties contre Pikathu rejouées avec `Bakugo2256/outils/replay.py` (0 écart avec le score final) : 6-23, 12-30, 22-62, 23-61 |
| 2026-12-03 | Sembene | Les unités ne disparaissent que par l'**érosion** (et la propagation). Le n° 1 en perd 1,2 par tour, Sembene v5-v7 3,3 : au tour 30, 90 unités contre 44, et il gagne chaque planète disputée. Il concentre (38 % des tours ses 5 unités sur une seule planète, souvent une attaque à fond) et garde un territoire compact ; on pose la moitié de nos unités sur des planètes érodées le même tour. | `Sembene/outils/study.py` sur 16 parties contre « We are soo back » ; détail dans `Sembene/README.md` |
| 2026-12-03 13:10 | Bakugo2256 | **Attention règle des nourrisseurs** : ma version sur v19 (tir si le nourrisseur reste à nous, remplissage sous menace, pas de propagation depuis une porte perdue ; `Bakugo2256/bots/bot_v6.cpp`) gagne +512 (98-71) contre v19 en arène locale mais fait **-108 contre -10 pour v19** face à yenesaay (6e) sur les mêmes 10 graines (11..111). L'arène contre soi-même ne suffit pas : vérifier contre les vrais adversaires avant de soumettre. | `Bakugo2256/outils/bench2.sh` (10 graines contre Insomniacc + 10 contre yenesaay, id relus à chaque lancement) |
| 2026-12-03 13:45 | Bakugo2256 | **Banc v21 contre v19** (mêmes 10 graines 11..111, `Bakugo2256/outils/bench2.sh`) : contre yenesaay (7e, agent 6960891) **v19 -10, v21 -23** ; contre Insomniacc (n° 1) **v19 -17, v21 -81** (attention : il a resoumis entre les deux, agents 6961255 / 6960989). v19 reste le meilleur bot mesuré ; si v21 finit sous v19 au classement, la resoumettre avant 15:00. | logs `bench2_v21.txt`, `bench2_v19i.txt`, `bench2_v19x.txt` |
| 2026-12-03 13:16 | Bakugo2256 | **Ce qui aide contre le n° 1 coûte contre yenesaay** (mêmes 10 graines 11..111, agents Insomniacc 6961255 / yenesaay 6960891) : v19 -106 / **-10** (total -116) ; Sembene v22 (v19 + territoire) -47 / -142 (-189) ; Bakugo v7 clair (minimax) -49 / -176 (-225) ; v7 robuste -- / -110. **v19 reste le plus équilibré** : à remettre pour la fin si rien ne fait mieux sur les deux. NB : une soumission 41899585 a coupé le classement de v22 sans annonce dans le dépôt. | `Bakugo2256/outils/bench2.sh`, fichiers `bench2_*.txt` |
| 2026-12-03 13:45 | Bakugo2256 | **simply_ablaye v20 seul bot positif contre yenesaay** (mêmes 10 graines) : v20 +32 / Insomniacc (6962415) -132 ; v19 -10 / -63 ; compromis v22 VW 0,8 -23 / -95. Avec le +53 de Sembene contre le top 3, **v20 (36,65, 17e, déjà classée) est à garder jusqu'à 15:00** ; une resoumission repartirait de zéro. Réglages locaux autour de v20 (W_SPR 1,3/1,6 : -318/-270 ; W_ROB 0,35/0,75 : +9/+99) sans gain net. | `bench2_v20*.txt`, `bench2_v19k.txt` |

## Outils (Sembene)

- `Sembene/outils/local_ref.py A.java B.java` : arbitre local (règles vérifiées) qui fait jouer deux bots Java sur
  les cartes des logs, aux deux places, en parallèle : 28 parties en ~10 s.
- `Sembene/outils/replay_log.py log.json` : reconstruit une vraie partie tour par tour (planètes, unités, tolérance).
- `Sembene/bench.py` : rejoue 14 parties fixes contre le haut du classement (`--replay`) ; à refaire quand les
  adversaires resoumettent (leurs anciens agents ne sont plus jouables).
- `Sembene/outils/study.py logs...` : statistiques par joueur sur de vraies parties (érosion, placements,
  attaques, concentration, propagations).
- `Sembene/outils/maps.py` : catalogue des cartes (poches derrière une porte, partie miroir, proportions).
- **Soumissions (règles d'équipe, voir AGENTS.md) :** on comprend le jeu avant de soumettre ; **une soumission à
  la fois** : si une soumission est en cours de classement, on attend qu'elle soit finie avant d'en envoyer une
  autre.

## Idées à essayer

- Évaluation « territoire » (planètes plus proches de nous que de l'adversaire, par BFS) : voir simply_ablaye v2.
