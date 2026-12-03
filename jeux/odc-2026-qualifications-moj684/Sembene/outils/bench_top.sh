#!/bin/bash
# usage (from Sembene/): bash outils/bench_top.sh <bot.cpp> <tag> [seeds...]
# The reference since 13:25: the current top 3 of the leaderboard (agents read at each run), same seeds for every bot.
# Saves each game as JSON in logs/top3/<tag>_<nick>_<seed>.json (for outils/top_study.py) and prints
# our planets minus theirs, per game, per opponent and in total.
f=$1; tag=$2; shift 2
SEEDS=${*:-"11 22 33 44 55"}
ROOT=../../..
mkdir -p logs/top3
TOP=$(curl -s -H "Authorization: Bearer $(cat ~/.config/codingame/token)" https://www.codingame.com/api/v1/challenges/odc-2026-qualifications-moj684/opponents | python -c "
import json,sys
o=sorted((x for x in json.load(sys.stdin)['opponents'] if x.get('rank') and not x.get('me')),key=lambda x:x['rank'])[:3]
print(' '.join(f\"{x['nickname']}:{x['agent_id']}\" for x in o))")
echo "$tag vs top 3: $TOP"
grand=0
for na in $TOP; do
  nick=${na%%:*}; ag=${na##*:}; tot=0
  for sd in $SEEDS; do
    lg=logs/top3/${tag}_${nick}_$sd.json
    for i in $(seq 1 40); do
      rm -f "$lg"
      python $ROOT/outils/cg.py test challenge odc-2026-qualifications-moj684 "$f" --opponents $ag --options seed=$sd --save-log "$lg" > /dev/null 2>&1
      [ -s "$lg" ] && break
      sleep 15
    done
    d=$(python -c "
import json,sys
try:
  g=json.load(open(sys.argv[1])); me=[a['index'] for a in g['agents'] if a.get('agent_id')==-1 or a.get('me')][0]; s=g['scores']; print(int(s[me]-s[1-me]))
except Exception: print('FAIL')" "$lg")
    echo "$nick seed=$sd $d"
    [ "$d" != FAIL ] && tot=$((tot+d))
  done
  echo "$tag vs $nick ($ag): $tot"
  grand=$((grand+tot))
done
echo "$tag vs top 3: total $grand"
