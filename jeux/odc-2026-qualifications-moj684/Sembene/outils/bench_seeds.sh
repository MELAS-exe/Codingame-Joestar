#!/bin/bash
# usage (from Sembene/): bash outils/bench_seeds.sh <bot.cpp> <tag> <opponent nickname> [seeds...]
# Plays the bot against the opponent's current agent on fixed seeds (default 11..111, as Bakugo2256/outils/bench2.sh),
# with Bakugo2256's test-game script. Prints our planets minus theirs per game and the total.
f=$1; tag=$2; nick=$3; shift 3
SEEDS=${*:-"11 22 33 44 55 66 77 88 99 111"}
CG=../Bakugo2256/outils/cg.sh
mkdir -p logs/seeds
AG=$(curl -s -H "Authorization: Bearer $(cat ~/.config/codingame/token)" https://www.codingame.com/api/v1/challenges/odc-2026-qualifications-moj684/opponents | python -c "import json,sys;print([o['agent_id'] for o in json.load(sys.stdin)['opponents'] if o['nickname']==sys.argv[1]][0])" "$nick")
echo "$tag vs $nick (agent $AG)"
run() { local out=$1; shift
  for i in $(seq 1 40); do "$@" > "$out" 2>/dev/null; grep -q "test-game-running\|No code machine\|rate-limited\|Too Many\|429" "$out" || return; sleep 20; done; }
score() { local lg=$1; seat=$(grep -E '^  [01] .*\(me' $lg | head -1 | awk '{print $1}')
  s=$(grep -oE 'scores: 0=[0-9-]+ 1=[0-9-]+' $lg | sed -E 's/scores: 0=([0-9-]+) 1=([0-9-]+)/\1 \2/')
  [ -z "$s" ] && { echo FAIL; return; }; set -- $s; if [ "$seat" = 1 ]; then echo $(($2-$1)); else echo $(($1-$2)); fi; }
tot=0; n=0
for sd in $SEEDS; do
  lg=logs/seeds/${tag}_${nick}_$sd.log
  run $lg bash $CG test $f C++ $AG seed=$sd
  d=$(score $lg); echo "seed=$sd $d"
  [ "$d" != FAIL ] && { tot=$((tot+d)); n=$((n+1)); }
done
echo "$tag vs $nick ($AG): total $tot over $n games"
