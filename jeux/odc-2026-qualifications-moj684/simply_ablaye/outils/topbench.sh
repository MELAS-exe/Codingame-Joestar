#!/bin/bash
# usage : topbench.sh bot.cpp tag  -> 2 parties contre chacun des 10 premiers agents, logs dans top/
BOT=$1; TAG=$2; cd ~/codingame/odc-2026/contest
python3 -I -c "
import json;r=json.load(open('lb.json'))['rows'][:10]
for x in r:
  for k in (1,2): print(x['agent_id'],x['nickname'],k)" | xargs -P 3 -L 1 sh -c 'python3 -I ~/codingame/joestar-repo/src/outils/cg.py test challenge odc-2026-qualifications-moj684 '$BOT' --opponents $0 --save-log top/'$TAG'_$0_$2.json 2>&1 | tail -1 | sed "s/^/$1 /"'
