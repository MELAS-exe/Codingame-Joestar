# Soumissions

Une ligne par soumission, la plus récente en bas. Le score et la complétion se lisent sur le site (historique des
soumissions de l'IDE) : l'API peut afficher l'ancien meilleur score longtemps après.

| Date | Version | Points | Complétion | Rang | Ce qui a changé | Mesure locale |
|---|---|---|---|---|---|---|
| 2026-12-03 08:28 | v1 | 29,72 | 100 % | 25e / 173 | premier bot : simulation d'un tour + recherche locale, territoire BFS, prédiction adverse | 5 victoires / 6 contre le top 4 (graines fixes) |
| 2026-12-03 09:07 | v2 (soumission 41888896) | ~28,9 (58 %, interrompue) | | | v1 + hypothèses adverses robustes, graines « 5 sur une planète », propagation qui garde la source, portée 0,2, 20 ms | arbitre local (`outils/ref.py`, 56 cartes réelles x 2 places) : 57-36 (19 nuls) contre simply_ablaye v5, 66-30 contre v1 ; contre Pikathu : 6-6, 18-24, 32-52 (v1 : 6-23, 12-30, 22-62) |
| 2026-12-03 09:25 | v3 (soumission 41889805) | 33,21 | 100 % | 50e / 414 | v2 + recherche en 2 étapes (candidats notés bon marché, top 10 noté complet), 1 tour d'anticipation, unités 0,35 / marge 0,4. **Attention : a remplacé par erreur simply_ablaye v6 (soumise 42 s avant) ; ma vérification `in_progress` était fausse, corrigée.** | budget CG simulé (`-DSIMCAP=600`) : 69-6 contre v46 (v2 + poids) ; carte dense 934071859 : 2-47 → 47-2 ; top 4 : 2 V / 8 D / 2 N |

Comparaison v3 / simply_ablaye v6 (2026-12-03 09:35) : arbitre local `outils/ref.py`, 68 cartes x 2 places, temps réel : v3 78 V, v6 31 V, 27 nuls (+797). En ligne contre le même top 4, mêmes graines (380256581, 222, 444) : v3 2 V / 8 D / 2 N (écart -88), v6 0 V / 10 D / 2 N (écart -199).
| 2026-12-03 10:10 | v4 (candidate, pas soumise) | | | | copie d'alioukun v10 + terme « planète verrouillée » pondéré par la zone fermée (points d'articulation) | local (ref.py, 97 cartes x 2) : 119-51 (+1172) contre v10 ; contre We are soo back 9 graines : 1 V / 3 N / 5 D, -88 (v10 : 0/1/8, -171) ; top 4 x 6 graines (24 parties) : 9 V, -74 (v10 : 12 V, +19 sur 23) -> **ne remplit pas la règle d'équipe (au moins autant contre le top), non soumise**. Attention : parties en ligne non reproductibles (même graine, même adversaire : 0 puis -19), écarts de cette taille = bruit |
| 2026-12-03 10:25 | v4.1 (soumission 41892795) | **38,50** | 100 % | **9e / 495** | v4 (alioukun v10 + planète verrouillée) + pragma O3 de Sembene v9 | local : v4 119-51 contre v10, 110-68 contre Sembene v9 ; contre le top en ligne : à égalité avec v10 (-250 sur 46 parties contre -238 sur 44) ; si le score final est sous 37,38 (v10), remettre v10 |
| 2026-12-03 10:57 | v4.2 (41894242) | 37,42 | 100 % | 18e / 509 | v4.1 + terme goulot (Neumann, Amadeus Challenge 5e) CHOKEW=1 ; si sous 38,50, remettre v4.1 | local +106 (97-76) contre v4.1 ; essais rejetés : race potential (-1203), CHOKEW 3/10, fin de partie planètes seules, combinaison de poids |
| 2026-12-03 11:05 | v4.3 (41894602) | 35,61 | 100 % | | v4.1 + sécurité de temps de Sembene v9 (25 ms + arrêt à 1,15 x) ; remet la logique de v4.1 après v4.2 moins bonne | local 65-71 contre v4.1 (bruit, moins de temps en local) ; essais rejetés : regret matching sur matrice (-595), race potential (-1203) |

**Bruit du classement** : v4.3 a la même logique que v4.1 (seule la sécurité de temps change) : 35,61 contre 38,50. Un même bot varie d'environ ±3 points selon le moment et les adversaires ; une différence de 1-2 points entre deux soumissions ne prouve rien.

Essais 11:15-11:30 (non soumis) : minimax profondeur 1 + alpha-bêta (Neumann/Jahz, Amadeus) branché sur l'évaluation de v4.1 : pur 87-78 (-11) ; plus large (12/10 planètes) 83-83 ; mélange moyenne/pire cas -352. À égalité avec la recherche de v10, pas mieux.
| 2026-12-03 11:53 | v4.4 (41896489) | 34,51 | 100 % | 41e / 535 | v4.3 + évaluation 1,7-1,85 x plus rapide à résultat identique (cascade incrémentale, BFS arrêtés tôt) | 0 écart sur 24 parties (EVALCHECK) ; à mi-temps (vitesse CG) +477 (93-68) contre l'original ; 3 parties test en ligne sans timeout |
| 2026-12-03 12:15 | v5 (non soumise) | | | | Sembene v19 + évaluation accélérée (jeu identique) | 0 écart ; à mi-temps 58-59 (+25) contre v19 : v19 n'est pas limité par le temps comme v4.1, pas de gain |
| 2026-12-03 13:05 | v6 (non soumise) | | | | Sembene v19 + règle des nourrisseurs (tir si le nourrisseur reste à nous, remplissage sous menace, pas de propagation depuis une porte perdue) | local +512 (98-71) contre v19 ; contre yenesaay (6e, mêmes 10 graines) : **-108 contre -10 pour v19** -> rejetée ; Insomniacc a resoumis pendant le banc (parties impossibles) |
| 2026-12-03 13:50 | Sembene v19 resoumise (fichier Sembene/bots/Player_v19.cpp inchangé) | en cours | | | v21 a fini à 34,55 (37e) sous v19 (37,27) ; banc : v19 -10/-17 contre v21 -23/-81 (yenesaay / Insomniacc) | |

**v7 « méthode claire »** (`bots/bot_v7_clair.cpp`, écrit de zéro, ~280 lignes) : minimax profondeur 1 sur des coups concentrés (5 sur p, 5 + propagation, 5 + propagation depuis un stock, 4/1), évaluation courte (planètes après 2 tours d'érosion, unités, territoire, compacité, tolérance de front, portes). Réglages (macros) contre Sembene v19 en local à vitesse CG, 194 parties :
- unités 1,0 : 53-129 ; **unités 2,5 : 90-92** ; 4,0 : -326 ; territoire, portes, largeur, compacité, tolérance, érosion 3, verrou : tous pires.
- mélange pire cas / moyenne (ROB) : **0,5 : 97-91 (+70)** ; 0,7 + potentiel de propagation 1,5 : 99-83 (+49) ; 0,7 : -196.
- en ligne (mêmes graines, mêmes agents), minimax pur (unités 2,5) : **Insomniacc -49 contre -106 pour v19**, mais **yenesaay -176 contre -10**. Variantes ROB en cours de test contre yenesaay.

**Variantes de simply_ablaye v20 (13:40-14:00, non soumises)**, 6 graines (11 22 33 44 77 111) contre Insomniacc (agent 6963163) et yenesaay (6960891), mêmes agents pour toutes :
| Variante | Insomniacc | yenesaay | Total |
|---|---|---|---|
| **v20 telle quelle** | -64 | **+49** | **-15** |
| B : W_GRAV 2,6 -> 3,5 | -40 | +6 | -34 |
| B30 : W_GRAV 3,0 | -62 | -28 | -90 |
| A : W_VOR 1,05 -> 2,0 | -49 | -22 | -71 |
| D : + territoire bloqué de Sembene v22 (poids 1,0) | -57 | -24 | -81 |
| C : POCKW 0 -> 1,0 | -64 | -57 | -121 |
Tout ce qui pousse le territoire aide contre Insomniacc et coûte plus contre yenesaay. v20 reste la meilleure : la garder jusqu'à 15:00.
| Variante (suite, 14:00-14:06) | Insomniacc | yenesaay | Total |
|---|---|---|---|
| E : W_ROB 0,55 -> 0,75 | -22 | -27 | -49 |
| F : BALPHA 0,3 -> 0,5 (bandit plus rapide) | -16 | -23 puis -42 (moy. -32) | ~-48 |
| v20 rejouée contre yenesaay | | +49 puis +19 (moy. +34) | ~-30 |
Bruit mesuré : ~30 points sur 6 parties. E et F gagnent ~45 contre Insomniacc mais perdent ~60 contre yenesaay : v20 reste devant.
| 2026-12-03 14:38 | alioukun v21 (41902858, fichier fourni par le joueur) | remplacée avant la fin | | | soumise à la demande du joueur, remplace Sembene v29 (41902691) | banc 6 graines : Insomniacc -28, yenesaay -21 |
| 2026-12-03 15:00 | **fin** | 31,65 | 100 % | 74e / 569 | dernière soumission active du compte : 41903361 (soumise après v21 par un coéquipier) ; ma resoumission de v4.1 à 15:00:08 refusée (concours terminé) | |
