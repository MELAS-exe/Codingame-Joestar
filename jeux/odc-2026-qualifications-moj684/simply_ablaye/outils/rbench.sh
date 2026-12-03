#!/bin/bash
# usage : rbench.sh bot.cpp  -> rejoue les parties de benchids.txt (mêmes cartes, mêmes adversaires du top), somme des écarts
cd ~/codingame/odc-2026/contest
for g in $(cat benchids.txt); do echo $g; done | xargs -P 3 -I{} sh -c 'python3 -I ~/codingame/joestar-repo/src/outils/cg.py test challenge odc-2026-qualifications-moj684 '$1' --replay {} 2>&1 | tail -1' > rb_$(basename $1).txt
python3 -I -c "
import re,sys
w=l=0;tot=0;n=0
for line in open('rb_$(basename $1).txt'):
  m=re.search(r'ranks scores (.*?) (-?[\d.]+), (.*?) (-?[\d.]+) ; place (\d)',line)
  if not m: print('??',line[:100]);continue
  a,sa,b,sb=m.group(1),float(m.group(2)),m.group(3),float(m.group(4))
  me,op=(sa,sb) if a=='simply_ablaye' else (sb,sa)
  n+=1;tot+=me-op;w+=me>op;l+=me<op
print('$1', 'parties',n,'V',w,'D',l,'écart total',tot)
"
