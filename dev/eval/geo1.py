import json,sys,collections
D=sys.argv[1]
A=json.load(open(D+'/areas.json',encoding='utf8')); C=json.load(open(D+'/cities.json',encoding='utf8'))
print(len(A),len(C)); c=collections.Counter()
for a in A: c[a['name'][-1]]+=1
print(c.most_common(12)); print([a['name'] for a in A if len(a['name'])==2][:80]); print([a['name'] for a in A if len(a['name'])>5][:30])
