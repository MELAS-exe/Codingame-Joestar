# alioukun : méthode

## En bref

- **Meilleure soumission :** aucune pour l'instant.
- **Langage :** Python (prototype). Le bon langage pour la version finale est le C++ (voir le comparatif plus bas).
- **Idée principale :** la « gravitation » sur le graphe. Chaque planète qu'on ne contrôle pas attire nos unités avec
  la force F(c) = Σ m(q) / (1 + d(c,q))², où d est la distance en sauts (BFS) et m la valeur de la planète
  (1 + 0,15 × degré, × 2 si elle est à l'adversaire).

## Comment le bot joue

- **v1 :** distances entre toutes les paires de planètes au tour 1, puis à chaque tour : potentiel gravitationnel, 5
  placements gloutons (capture à 1 unité près, défense des planètes menacées ou érodées, préparation des hubs, plus
  0,6 × le potentiel normalisé), et une propagation si elle prend des voisines.
- **v2 :** plans complets (5 placements + propagation, et « 5 sur un hub puis propagation depuis lui ») notés
  après simulation de l'érosion. Moins bonne que la v1.

## Ce qui a marché

| Version | Changement | Effet mesuré |
|---|---|---|
| v1 | gravitation + glouton | gagne 28-0 contre le bot par défaut ; 1 victoire sur 4 contre le top 3 (23-16 contre le 3e, 17-19 contre le 1er) |

## Ce qui n'a pas marché

| Version | Essai | Pourquoi ça n'a pas marché |
|---|---|---|
| v2 | plans complets notés après érosion | 0 victoire sur 4 contre le top 3 : pas de modèle de l'adversaire, et la note pousse à empiler |
| v1/v2 | une égalité laisse la planète à l'ancien propriétaire | faux : une égalité ne donne la planète à personne (découverte de simply_ablaye) |

## Comparatif de complexité et de vitesse (2026-12-03)

Mesuré sur la même entrée : 90 planètes, 200 arêtes (le pire cas des contraintes), 10 tours, sur un Mac. Une
« simulation » = un tour complet simulé (placements, propagations, érosion) puis noté.

| Bot | Recherche | Coût d'une simulation | Tour 1 | Tours suivants | Simulations par tour |
|---|---|---|---|---|---|
| alioukun v1 (Python) | aucune : heuristique (gravitation) + glouton | pas de simulation | 1,3 ms | 1,3 ms | 0 |
| simply_ablaye v3 (C++) | hill climbing aléatoire, 2 allers-retours moi / adversaire | O(P + E) pour le tour + 2 BFS O(P + E) pour le territoire | 300 ms (budget) | 30 ms (budget) | ~14 200 |
| Sembene v4 (Java) | toutes les répartitions des 5 unités sur les 7 meilleures planètes (C(11,5) = 462), × propagations, × 3 coups adverses prédits, + la même recherche vue de l'adversaire | O(P + E) + copie de l'état + 2 BFS | 286 ms (budget) | 38 ms (budget) | ~9 500 |

**Complexité par tour** (P planètes, E arêtes, S simulations) :

- **alioukun v1 :** O(P²) pour le potentiel (≈ 8 000 opérations), plus O(5 · P · degré) pour le glouton. Les
  distances entre toutes les paires coûtent O(P · (P + E)) une seule fois au tour 1. Horizon 0 : aucune
  anticipation et aucun modèle de l'adversaire.
- **simply_ablaye v3 :** O(S · (P + E)) avec S réglé par le temps (anytime). Il explore beaucoup de coups (≈ 2 µs
  par simulation en C++) mais au hasard. Horizon 1 tour, contre un coup adverse prédit par la même recherche.
- **Sembene v4 :** O(462 · (1 + nombre de propagations) · 3 · (P + E)). L'énumération est exhaustive mais limitée
  aux 7 planètes candidates qu'il juge les meilleures (≈ 4 µs par simulation en Java). Horizon 1 tour, moyenne sur
  3 coups adverses prédits.

**Ce qu'on en retient :**

- Les deux bots de l'équipe font une recherche d'1 tour avec simulation exacte et prédiction du coup adverse ; mon
  v1 n'en fait pas. Python est environ 50 fois plus lent que le C++ : quelques centaines de simulations par tour au
  mieux, ce qui ne suffit pas. **Il ne faut pas continuer en Python.**
- Les deux s'arrêtent sur un budget de temps (30 et 38 ms sur 50). METHODE.md dit que les serveurs sont plus lents :
  la marge de Sembene (12 ms, avec le ramasse-miettes de Java) est plus juste que celle de simply_ablaye (20 ms).
- La gravitation est un **territoire pondéré par la distance** : le territoire des deux autres compte 1 pour toute
  planète plus proche de nous, quelle que soit la distance. Prochain essai : remplacer ce +1 par une attraction
  m / (1 + d)² dans l'évaluation C++ de simply_ablaye v3, et comparer avec l'arbitre local de Sembene.

## Outils

- `outils/gen.py <graine>` : génère une entrée au hasard de 90 planètes et 200 arêtes (graphe connexe + 10 tours
  d'états au hasard) pour mesurer le temps par tour d'un bot.
