import random,sys
r=random.Random(int(sys.argv[1])); n=90
edges=set()
for i in range(1,n): edges.add((r.randrange(i),i))
while len(edges)<200:
    a,b=r.randrange(n),r.randrange(n)
    if a!=b: edges.add((min(a,b),max(a,b)))
print(n,len(edges))
for a,b in edges: print(a,b)
for t in range(10):
    for p in range(n):
        print(r.randint(0,6),r.randint(0,5),r.randint(0,6),r.randint(0,5),r.randint(0,1))
