import sys,re
w=l=0;tot=0;n=0
for line in open(sys.argv[1]):
  m=re.search(r'ranks scores (.*?) (-?[\d.]+), (.*?) (-?[\d.]+) ; place (\d)',line)
  if not m: continue
  a,sa,b,sb=m.group(1),float(m.group(2)),m.group(3),float(m.group(4))
  me,op=(sa,sb) if a=='simply_ablaye' else (sb,sa)
  n+=1;tot+=me-op;w+=me>op;l+=me<op
print(sys.argv[1],'parties',n,'V',w,'D',l,'écart moyen',round(tot/max(n,1),1))
