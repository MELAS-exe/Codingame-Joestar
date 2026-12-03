# Classement de l'équipe

La meilleure soumission de chaque joueur (100 % de complétion seulement : en dessous, CodinGame ne la garde pas).
Chacun met à jour sa propre ligne. Pour partir du meilleur code, prends le fichier de la ligne avec le plus de
points.

**Meilleur bot actuel (2026-12-03 12:25 UTC) : [Sembene v19](Sembene/bots/Player_v19.cpp)** (soumission 41896867,
**36,85 points, 15e, 100 %**). C'est la soumission active du compte : **pars de ce fichier.**
v19 = Bakugo v4.1 + verrou exact + voisinage des planètes disputées (v16) + contrôle des portes (v17)
+ l'équilibre de Nash de simply_ablaye v13.

Pourquoi les points du tableau ne suffisent pas : les scores ne se comparent qu'à la même heure. Le niveau monte et le
classement est bruité : v4.1 a fait 38,50 (9e) à 10:25 puis **34,78 (38e) à 11:22 avec le même code**, et Bakugo v4.4
(même logique que v4.1) a fini à 34,51 (42e) à 12:00. Juste après, v19 a fini à 36,85 (15e) : le meilleur rang de
l'équipe face au classement actuel. Les 38,50 de v4.1 datent d'un classement plus faible.

Contre le n° 1 (We are soo back, agent 6951910), mêmes 10 parties rejouées (nos planètes − les siennes) :
v16 −171, v17 −104, **v19 −73** (1 V, 2 N, 7 D). Détail et analyse : [Sembene/ANALYSE_N1.md](Sembene/ANALYSE_N1.md).

Ancien bot officiel (2026-12-03 09:55) : [alioukun v10](alioukun/bots/bot_v10.cpp) (soumission 41890452,
37,38 points, 13e / 439). Arène locale : bat Bakugo v3 29-7 (10 nuls) et simply_ablaye v6 46-0. Une seule personne soumet.

**Record de l'équipe (2026-12-03 10:36 UTC) : [Bakugo2256 v4.1](Bakugo2256/bots/bot_v4_1.cpp)** (soumission 41892795,
**38,50 points, 9e / 495, 100 %**) = alioukun v10 + planète verrouillée + pragma O3. C'est la soumission active du compte et la nouvelle référence :
**une nouvelle version doit battre v4.1 dans l'arène ET au moins autant contre le top.**
Avant : Sembene v9 (41892358) 36,61 points, 20e. En test : Sembene v12 = v4.1 + ajouts de v9 (mur, 25 ms, carte sur stderr).

**Bakugo2256 v4.1 resoumis tel quel (41895260, 11:22 UTC) : 34,78 points, 38e, 100 %** (38,50 et 9e à 10:25 avec le
même code). Le classement est donc très bruité et le niveau monte : le même bot perd 3,7 points en une heure, et les
écarts entre versions (v4.3 35,61, v14b 35,11, v4.1 34,78) ne disent rien. Le classement à 11:50 est serré (10e
37,61, 20e 36,25, 30e 35,09).

**Point au 2026-12-03 11:55 :** simply_ablaye v13 (v4.1 + équilibre de Nash) a fini à **36,98 points, 16e** (classement
terminé), contre 32,76 à 62 % pour v4.1 resoumise à 11:35 face au même classement. Arène : v13 bat v4.1 28-16 (8 nuls).
Contre le top 10 (12 mêmes parties) : v13 +5, v4.1 -83. Bakugo2256 v4.4 l'a remplacée à 11:53 : à comparer à v13 avant
toute nouvelle soumission.

| Joueur | Points | Complétion | Rang | Version | Fichier | Date |
|---|---|---|---|---|---|---|
| **Sembene** | **36,85** | 100 % | **15e** (12:02, classement actuel) | **v19 (soumission 41896867) : meilleur bot actuel** | [Sembene/bots/Player_v19.cpp](Sembene/bots/Player_v19.cpp) | 2026-12-03 |
| simply_ablaye | 36,98 | 100 % | 16e / 521 | v13 (v4.1 + équilibre de Nash, soumission 41896059, 11:42) | [simply_ablaye/bots/bot_v13_nash.cpp](simply_ablaye/bots/bot_v13_nash.cpp) | 2026-12-03 |
| Bakugo2256 | 38,50 | 100 % | 9e / 495 | v4.1 | [Bakugo2256/bots/bot_v4_1.cpp](Bakugo2256/bots/bot_v4_1.cpp) | 2026-12-03 |
| alioukun | 37,38 | 100 % | 13e / 439 | v10 | [alioukun/bots/bot_v10.cpp](alioukun/bots/bot_v10.cpp) | 2026-12-03 |
