# Où on perd contre le n° 1 (We are soo back, agent 6951910)

Base : v19 (notre meilleur bot) sur les 10 parties de `wasb16_games.json`, rejouées contre le n° 1 (logs dans
`logs/wasb19/`). Bilan : 1 victoire, 2 nuls, 7 défaites, −73 au total.
Outils : `outils/zones_trace.py log.json [tours]` (coups par zone, milieu, planètes) et
`outils/gate_watch.py log.json PLANETE [t0 t1]` (unités/tolérance sur une planète et ses voisines, tour par tour).

Les 7 défaites se rangent en deux familles.

## 1. La course des nourrisseurs sur une porte bloquée (parties 1, 7, 8 : −24, −6, −15)

Le schéma est le même à chaque fois :

1. Une porte ouvre une grande région (partie 1 : planète 16, seule entrée d'un milieu de 24 planètes ;
   partie 8 : planète 12). Les deux camps y empilent jusqu'à 30-30, puis les deux tolérances tombent à 0 :
   plus personne ne peut y placer.
2. Chaque camp a **une planète voisine** de la porte (le « nourrisseur ») : partie 1, notre 10 et son 11 ; partie 8,
   notre 8 et son 9. Les nourrisseurs sont eux aussi à tolérance 0 : on ne peut les remplir que par **propagations
   en chaîne depuis la planète derrière** (+1 par tour).
3. Une propagation depuis le nourrisseur (il lui faut 5 unités) donne +1 sur la porte et casse l'égalité. Le
   gagnant prend la porte, puis inonde la région derrière par propagations.

Partie 1 (`gate_watch.py logs/wasb19/g_1.json 16 18 27`) :

| Tour | Notre 10 | Son 11 | Ce qu'on fait | Ce qu'il fait |
|---|---|---|---|---|
| 18-22 | 2 | 4 → 5 | 5x7 : attaque d'une planète à lui, sans effet | remplit 11 par propagations depuis 1 |
| 23-24 | 3 → 4 | 5 → 6 | on commence à remplir 10 (propagation depuis 0) | il attend, 11 prêt |
| 25 | 4 (< 5) | 6 → tir | on ne peut pas répondre | **il propage 11 → 16 : 31-30, porte prise** |
| 26-28 | | | on propage DEPUIS 16 (perdue) : −5 unités à chaque fois | il inonde le milieu : 0-10 au tour 28 |

Partie 8 (`gate_watch.py logs/wasb19/g_8.json 12 20 30`) : il remplit son 9 dès le tour 20 (3 → 6), nous notre 8
seulement à partir du tour 23 (1 → 6). Au tour 27 nos **deux** nourrisseurs sont prêts (notre 8 a 5-6 unités),
il tire depuis 9 et nous propageons ailleurs (6H) au lieu de répondre : porte perdue 31-30, milieu 0-12 trois tours plus tard.

**Ce qu'il fait (et nous pas) :**
- Dès que la porte est bloquée, il remplit son nourrisseur **avant** toute autre action, et le garde à 5+.
- Il **tire quand notre nourrisseur est sous 5** (on ne peut pas répondre le même tour : les propagations sont
  simultanées).
- Quand il n'est pas prêt, il attend avec une menace : un nourrisseur à 5+ nous oblige à garder le nôtre à 5+.

**Ce qu'on aurait dû faire :**
1. Remplir notre nourrisseur dès le blocage (partie 1 : tours 18-22, au lieu des 5x7 inutiles), et le garder à 5+.
2. Répondre à chaque tour où son nourrisseur est à 5+ : propager depuis le nôtre le même tour (l'égalité tient).
3. Tirer en premier quand son nourrisseur est sous 5.
4. Une fois la porte perdue, ne jamais propager depuis elle (partie 1 : 3 propagations depuis 16 = −15 unités pour rien).

**Ce qui n'a pas marché (v20, v20b, voir README) :** un terme d'évaluation qui compte « qui peut propager au tour
suivant » (−182 et −124 contre −73). La recherche à 1 coup ne voit pas une course qui se prépare 5 tours à
l'avance. Piste : une règle dédiée hors évaluation (détecter porte bloquée + nourrisseurs, et forcer les coups
1-4 ci-dessus), ou une recherche à 2 tours limitée à ces planètes.

## 2. L'ouverture : il quitte l'égalité, nous pas (parties 2, 6, 10 : −1, −13, −10)

Partie 10 (25 planètes) : tours 2-4, nous mettons 5x12 trois fois sur la même planète du milieu disputée ; lui la
met à égalité une fois, puis part sur des planètes libres du milieu en **placement + propagation depuis la même
planète** (5x20 sp 20, 5x14 sp 14) : milieu 1-8 au tour 5. Partie 2 et partie 6 (84 planètes) : même chose, il
prend 2 à 3 planètes du milieu par tour pendant qu'on dispute une planète.

**Ce qu'on aurait dû faire :** dans l'ouverture, ne pas remettre 5 sur une planète du milieu déjà à égalité ; prendre
des planètes libres du milieu avec placement + propagation (1 planète + ses voisines par tour). v17 (contrôle des
portes) et le Nash de v19 ont déjà réduit l'écart au tour 10 (milieu 9-63 en v16 → 18-51 en v17, sommé sur 10 parties),
mais pas assez.

## 3. Autres faits utiles

- Antsika (n° 2) a battu le n° 1 21-17 (partie 934428978) en prenant les deux carrefours du milieu dès le tour 4
  et en concentrant ses attaques (5 unités sur une seule planète, la même jusqu'à ce qu'elle tombe). Forcer cette
  concentration partout (v18) coûte ailleurs : −150.
- Les parties de classement des autres joueurs se lisent avec `GET /games/{id}` (sans la carte) ; la graine est
  dans le log : `cg.py test ... --opponents 6951910 --options seed=N` rejoue la même carte avec notre bot.
- Le temps : une partie sur 84 planètes a fait un dépassement isolé (pic de CodinGame) ; v19 garde 28 ms par tour.
