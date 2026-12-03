#!/bin/bash
# usage: tools/bench2.sh <file.cpp> <tag>  -> 10 replays vs We are soo back (Sembene wasb16) + 10 seeds vs yenesaay
f=$1; tag=$2; mkdir -p logs/b2
W1="934441945 934442086 934442446 934442732 934442904 934443126 934443506 934443556 934443701 934443838"
SEEDS="11 22 33 44 55 66 77 88 99 111"
YEN=$(curl -s -H "Authorization: Bearer $(cat ~/.config/codingame/token)" https://www.codingame.com/api/v1/challenges/odc-2026-qualifications-moj684/opponents | python -c "import json,sys;print([o['agent_id'] for o in json.load(sys.stdin)['opponents'] if o['nickname']=='yenesaay'][0])")
echo "yenesaay agent $YEN"
run() { # $1 = out file, rest = command; retries while a test game is running on the account
  local out=$1; shift
  for i in $(seq 1 40); do "$@" > "$out" 2>/dev/null; grep -q "test-game-running\|No code machine\|rate-limited\|Too Many\|429" "$out" || return; sleep 30; done; }
score() { # seat-aware diff for our agent
  local lg=$1; seat=$(grep -E '^  [01] .*\(me' $lg | head -1 | awk '{print $1}')
  s=$(grep -oE 'scores: 0=[0-9-]+ 1=[0-9-]+' $lg | sed -E 's/scores: 0=([0-9-]+) 1=([0-9-]+)/\1 \2/')
  [ -z "$s" ] && { echo "FAIL"; return; }; set -- $s; if [ "$seat" = 1 ]; then echo $(($2-$1)); else echo $(($1-$2)); fi; }
tot1=0; for sd in $SEEDS; do run logs/b2/${tag}_w_$sd.log bash tools/cg.sh test $f C++ 6951910 seed=$sd; d=$(score logs/b2/${tag}_w_$sd.log); echo "WASB seed=$sd $d"; [ "$d" != FAIL ] && tot1=$((tot1+d)); done
tot2=0; for sd in $SEEDS; do run logs/b2/${tag}_y_$sd.log bash tools/cg.sh test $f C++ $YEN seed=$sd; d=$(score logs/b2/${tag}_y_$sd.log); echo "YEN seed=$sd $d"; [ "$d" != FAIL ] && tot2=$((tot2+d)); done
echo "$tag: WASB total $tot1 | yenesaay total $tot2"
