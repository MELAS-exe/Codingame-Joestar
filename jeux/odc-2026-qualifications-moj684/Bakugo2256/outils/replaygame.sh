#!/bin/bash
# usage: tools/replaygame.sh <file> <game_id>  -> test game replaying that battle with our code in our seat
T=$(cat ~/.config/codingame/token); A=https://www.codingame.com/api/v1/challenges/odc-2026-qualifications-moj684
body=$(python -c "import json,sys;print(json.dumps({'language':'C++','code':open(sys.argv[1],encoding='utf-8').read(),'replay_game_id':int(sys.argv[2])}))" "$1" "$2")
r=$(curl -s -X POST "$A/test-games?wait=30" -H "Authorization: Bearer $T" -H 'Content-Type: application/json' --data-binary "$body")
while echo "$r" | grep -q '"status":"running\|"status":"queued\|"status":"pending'; do id=$(echo "$r"|python -c "import json,sys;print(json.load(sys.stdin)['test_game_id'])"); r=$(curl -s -H "Authorization: Bearer $T" "https://www.codingame.com/api/v1/test-games/$id?wait=30&format=json"); done
echo "$r" | python -c "import json,sys;d=json.load(sys.stdin);print(d.get('log') or json.dumps(d))"
