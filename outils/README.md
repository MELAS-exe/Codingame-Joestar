# Outils communs

## cg.py : l'API CodinGame en ligne de commande

Python 3, sans dépendance. Il lit ton jeton dans `~/.config/codingame/token`.

| Commande | Ce qu'elle fait |
|---|---|
| `python outils/cg.py info puzzle <pretty_id>` | Titre, cas de test, langages et énoncé |
| `python outils/cg.py test puzzle <pretty_id> <fichier> --testcase 3` | Une partie de test sur un cas, avec son score |
| `python outils/cg.py tests puzzle <pretty_id> <fichier>` | Tous les cas de test d'un puzzle, et le total |
| `python outils/cg.py test challenge <public_id> <fichier> --opponents default` | Une partie de test en compétition |
| `python outils/cg.py test puzzle code-a-la-mode <fichier> --opponents default,default` | Une partie d'un jeu multijoueur : un adversaire par joueur en plus de toi (ici 2) ; affiche les scores et ta place |
| `python outils/cg.py test puzzle <pretty_id> <fichier> --replay <game_id>` | Rejoue la même partie (carte, clients, adversaires) avec ce code : pour comparer deux versions sans le bruit d'une partie à l'autre |
| `python outils/cg.py submit puzzle <pretty_id> <fichier> --strip-comments` | Soumet le fichier (commentaires `//` retirés) |
| `python outils/cg.py progress puzzle <pretty_id>` | Meilleur score et rang (peut être en retard sur le site) |

- Le langage vient de l'extension du fichier (`.java`, `.py`, `.cpp`...) ou de `--language`.
- Le code est refusé au-delà de 100 000 caractères (la limite de CodinGame).
- `--save-log fichier.json` garde le log complet d'une partie de test, avec ton stderr à chaque tour : c'est la
  matière pour comprendre les règles cachées.
- Les limites de l'API (parties de test et soumissions par heure) sont respectées : l'outil attend quand il le faut.

## Obtenir son jeton (une fois)

Chaque joueur utilise son propre jeton : il agit en son nom. Dans Git Bash :

```sh
mkdir -p ~/.config/codingame && chmod 700 ~/.config/codingame
curl -s -X POST https://www.codingame.com/api/v1/auth/device -d client_name="Agent Joestar" > ~/.config/codingame/device.json
cat ~/.config/codingame/device.json
```

Ouvre l'adresse `verification_uri_complete`, connecte-toi, vérifie le code `user_code` et accepte. Puis :

```sh
DEVICE_CODE=$(sed -E 's/.*"device_code":"([^"]+)".*/\1/' ~/.config/codingame/device.json)
while true; do
  sleep 5
  RESP=$(curl -s -X POST https://www.codingame.com/api/v1/auth/token \
    -d grant_type=urn:ietf:params:oauth:grant-type:device_code -d device_code="$DEVICE_CODE")
  case "$RESP" in
    *'"access_token"'*) (umask 077; printf '%s' "$RESP" | sed -E 's/.*"access_token":"([^"]+)".*/\1/' > ~/.config/codingame/token)
      rm -f ~/.config/codingame/device.json; echo "Jeton enregistré."; break ;;
    *authorization_pending*) ;;
    *) echo "$RESP"; break ;;
  esac
done
```

Ne colle jamais le jeton dans une discussion, un fichier du dépôt ou un commit. On peut le révoquer sur
https://www.codingame.com/settings/tokens.

## Pour les agents IA

- La documentation complète de l'API : https://www.codingame.com/api/v1/docs/api
- CodinGame publie une compétence (skill) pour les agents, qui sait obtenir le jeton, jouer des parties de test,
  soumettre et lire le classement : https://www.codingame.com/api/v1/docs/skills/codingame/SKILL.md. Pour Claude
  Code, enregistre-la dans `~/.claude/skills/codingame/SKILL.md`.
- Si tu as accès au serveur MCP de CodinGame, ton agent peut s'en servir directement ; `cg.py` reste utile pour
  les scripts (jouer les 10 tests d'un coup, enregistrer les logs).
