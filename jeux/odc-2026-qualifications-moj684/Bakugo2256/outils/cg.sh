#!/bin/bash
# usage: tools/cg.sh test <file> <lang> [opponent] [seed]  |  tools/cg.sh submit <file> <lang>
T=$(cat ~/.config/codingame/token); A=https://www.codingame.com/api/v1/challenges/odc-2026-qualifications-moj684
mode=$1; f=$2; lang=$3; opp=${4:-default}; seed=$5
if [ "$mode" = test ]; then
  BF=".body_$$.json"
  python -c "import json,sys;d={'language':sys.argv[2],'code':open(sys.argv[1],encoding='utf-8').read(),'opponents':[sys.argv[3] if not sys.argv[3].isdigit() else int(sys.argv[3])]}
if sys.argv[4]: d['game_options']=sys.argv[4]
open(sys.argv[5],'w',encoding='utf-8').write(json.dumps(d))" "$f" "$lang" "$opp" "$seed" "$BF"
  r=$(curl -s -X POST "$A/test-games?wait=30" -H "Authorization: Bearer $T" -H 'Content-Type: application/json' --data-binary @"$BF"); rm -f "$BF"
  while echo "$r" | grep -q '"status":"running\|"status":"queued\|"status":"pending'; do id=$(echo "$r"|python -c "import json,sys;print(json.load(sys.stdin)['test_game_id'])"); r=$(curl -s -H "Authorization: Bearer $T" "https://www.codingame.com/api/v1/test-games/$id?wait=30&format=json"); done
  echo "$r" | python -c "import json,sys;d=json.load(sys.stdin);print(d.get('log') or json.dumps(d))"
else
  BF=".body_$$.json"
  python -c "import json,sys;open(sys.argv[3],'w',encoding='utf-8').write(json.dumps({'language':sys.argv[2],'code':open(sys.argv[1],encoding='utf-8').read()}))" "$f" "$lang" "$BF"
  curl -s -X POST "$A/submissions" -H "Authorization: Bearer $T" -H 'Content-Type: application/json' --data-binary @"$BF"; rm -f "$BF"
fi
