#!/bin/bash
# usage: tools/bench.sh <file> <tag> [nTop] [seeds...]
f=$1; tag=$2; ntop=${3:-4}; shift 3; seeds=${@:-"380256581 19417347"}
T=$(cat ~/.config/codingame/token)
agents=$(curl -s -H "Authorization: Bearer $T" https://www.codingame.com/api/v1/challenges/odc-2026-qualifications-moj684/opponents | python -c "
import json,sys;d=json.load(sys.stdin)['opponents'];print(' '.join(str(o['agent_id']) for o in d if not o.get('me'))[:]) " | cut -d' ' -f1-$ntop)
W=0;L=0;D=0
for sd in $seeds; do for a in $agents; do
  bash tools/cg.sh test $f C++ $a "seed=$sd" > logs/${tag}_${a}_$sd.log
  r=$(grep -oE "scores: 0=[0-9-]+ 1=[0-9-]+" logs/${tag}_${a}_$sd.log)
  m=$(echo $r | sed -E 's/scores: 0=([0-9-]+) 1=([0-9-]+)/\1 \2/'); set -- $m
  if [ -z "$1" ]; then echo "$a $sd FAIL $(head -c 200 logs/${tag}_${a}_$sd.log)"; continue; fi
  if [ $1 -gt $2 ]; then W=$((W+1)); elif [ $1 -lt $2 ]; then L=$((L+1)); else D=$((D+1)); fi
  echo "$a seed=$sd  $1-$2  maxms=$(grep -oE 't[0-9]+ [0-9.]+ms' logs/${tag}_${a}_$sd.log | awk '{print $2}' | sort -n | tail -1)"
  grep -oh "MAP .*" logs/${tag}_${a}_$sd.log | sed 's/^MAP //' >> maps.txt
done; done
echo "$tag: W=$W L=$L D=$D"
