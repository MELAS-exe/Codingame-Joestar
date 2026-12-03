# Prompt pour l'équipe : battre le n° 1 à partir de Sembene v19

Copie le bloc ci-dessous dans ton assistant (Claude Code ou autre), lancé à la racine du dépôt Codingame-Joestar.

---

Tu travailles avec l'équipe Joestar sur le concours CodinGame « ODC Champions 2026 Qualifications »
(`odc-2026-qualifications-moj684`, fin le 2026-12-03 à 15:00 UTC). Le compte CodinGame est partagé par l'équipe.

**Point de départ : notre meilleur bot est Sembene v19**, `jeux/odc-2026-qualifications-moj684/Sembene/bots/Player_v19.cpp`
(soumission 41896867 : 36,85 points, 15e, 100 %, la soumission active du compte). Ne repars pas de v4.1 : les 38,50
points de v4.1 datent d'un classement plus faible (le même code refait 34,78 une heure après). v19 =
Bakugo v4.1 + verrou exact + voisinage des planètes disputées (v16) + contrôle des portes (v17) + l'équilibre
de Nash de simply_ablaye v13. Copie-le dans ton dossier sous un nouveau nom avant de le modifier.

**Ce qu'on fait : on joue directement contre le n° 1** (« We are soo back », agent 6951910) pour comprendre où on
perd, et on corrige ces moments précis. Battre v4.1 dans l'arène locale n'est plus l'objectif : le test qui
compte, c'est le total sur les mêmes 10 parties contre le n° 1.

Lis d'abord :
1. `jeux/odc-2026-qualifications-moj684/Sembene/ANALYSE_N1.md` : où v19 perd contre le n° 1, partie par partie, et
   ce qu'on aurait dû jouer.
2. Les dernières sections de `Sembene/README.md` (v16 à v20 : ce qui a marché et ce qui a échoué, avec les chiffres).
3. `CLASSEMENT.md` et `Sembene/SOUMISSIONS.md`.

**Le test de référence** (depuis `jeux/odc-2026-qualifications-moj684/Sembene`) :
- Rejouer les 10 parties contre le n° 1 avec ton bot :
  `python bench.py run <ton_bot.cpp> --file wasb16_games.json`
  ou partie par partie avec le log :
  `python ../../../outils/cg.py test challenge odc-2026-qualifications-moj684 <bot> --replay <game_id> --save-log <f.json>`
- Référence : **v19 = −73** (1 V, 2 N, 7 D). v17 = −104, v16 = −171. Une partie isolée varie beaucoup : compare des
  totaux sur les 10 parties.
- Analyser un log : normalise-le avec `outils/battles.py` (`normalize(d, me)` où `me` est l'index de l'agent
  `agent_id == -1`), puis `outils/zones_trace.py log.json 200` et `outils/gate_watch.py log.json PLANETE t0 t1`.
- Arène locale (rapide, déterministe, pour vérifier qu'on ne casse rien) : compiler avec
  `outils/msvc/build.bat src.cpp out.exe /DSIMTIME#0.0048`, puis
  `python alioukun/outils/ref.py A.exe B.exe --maps Sembene/outils/cartes.json --jobs 12`.
- Voir une partie de classement du n° 1 contre quelqu'un d'autre : `GET /games/{id}` donne les coups mais pas la carte ;
  la graine est dans le log, et `cg.py test ... --opponents 6951910 --options seed=N` rejoue la même carte avec ton bot.

**Les pistes ouvertes, par ordre d'intérêt :**
1. **La course des nourrisseurs sur une porte bloquée** (3 des 7 défaites, jusqu'à −24). Une porte à 30-30, les deux
   tolérances à 0, chaque camp a une planète voisine (le nourrisseur) qu'on ne remplit que par propagations en
   chaîne. Le n° 1 remplit son nourrisseur dès le blocage, le garde à 5+, et propage dans la porte quand le nôtre
   est sous 5. Il faut une règle dédiée : détecter la porte bloquée et les nourrisseurs, remplir le nôtre en
   priorité, répondre à chaque tour où le sien est à 5+, tirer quand le sien est sous 5, et ne jamais propager depuis
   une porte perdue. Un simple terme d'évaluation a échoué (v20 : −182, v20b : −124).
2. **L'ouverture** (3 défaites) : on remet 5 unités sur une planète du milieu déjà à égalité ; lui part sur des
   planètes libres du milieu avec placement + propagation depuis la même planète. Il prend 2-3 planètes du milieu
   par tour.
3. **La concentration** (n° 2 bat le n° 1 ainsi) : 5 unités sur une seule planète adverse, la même jusqu'à ce
   qu'elle tombe. Forcée partout (v18), elle coûte ailleurs ; à n'appliquer que dans les bons cas.

**Règles de l'équipe (obligatoires) :**
- Le jeton CodinGame est dans `~/.config/codingame/token` : ne l'affiche jamais, ne le colle jamais, ne le commite
  jamais. Pas d'e-mail ni de secret dans le dépôt.
- **Une seule soumission à la fois** : avant de soumettre, vérifie avec
  `python outils/cg.py progress challenge odc-2026-qualifications-moj684` que `in_progress` est `false`, et lis les
  derniers commits (`git log`) pour voir si un coéquipier vient de soumettre. Une nouvelle soumission coupe le
  classement de la précédente.
- On ne soumet que si la version fait mieux que v19 sur les 10 parties contre le n° 1, et quand la personne qui
  pilote le demande. Annonce-le dans un commit (« vXX soumise ») et note le résultat dans le `SOUMISSIONS.md` de ton dossier et
  `CLASSEMENT.md` une fois à 100 %.
- Les scores ne se comparent qu'à la même heure (le niveau monte, ±3 points de bruit).
- Garde tes fichiers dans ton dossier ; note chaque essai (même raté, avec ses chiffres) dans ton README ; commite
  et pousse (`git pull --rebase` avant `git push`).
- Les tests contre le n° 1 coûtent des parties de test (limite ~10 par minute, 600 par jour) : 10 parties par essai.

---
