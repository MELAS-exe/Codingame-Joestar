#!/bin/bash
# usage: tools/suite.sh <file> <tag> <gameids file> : replay battles with our code, seat-aware win count
f=$1; tag=$2; W=0; L=0; D=0; F=0; DIFF=0
for g in $(cat $3); do
  bash tools/replaygame.sh $f $g > logs/${tag}_$g.log
  seat=$(grep -E '^  [01] .*\(me' logs/${tag}_$g.log | head -1 | awk '{print $1}')
  s=$(grep -oE 'scores: 0=[0-9-]+ 1=[0-9-]+' logs/${tag}_$g.log | sed -E 's/scores: 0=([0-9-]+) 1=([0-9-]+)/\1 \2/')
  if [ -z "$s" ] || [ -z "$seat" ]; then F=$((F+1)); echo "$g FAIL"; continue; fi
  set -- $s; if [ "$seat" = 0 ]; then me=$1; op=$2; else me=$2; op=$1; fi
  DIFF=$((DIFF+me-op)); if [ $me -gt $op ]; then W=$((W+1)); elif [ $me -lt $op ]; then L=$((L+1)); else D=$((D+1)); fi
  echo "$g me=$me opp=$op"
  sleep 2
done
echo "$tag: W=$W L=$L D=$D fail=$F diff=$DIFF"
