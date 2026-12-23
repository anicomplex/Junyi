import json,sys
key,pa,pb,ea,eb,both=sys.argv[1:7]; K=json.load(open(key)); f=lambda s:set(int(x) for x in s.split(',') if x)
pa,pb,ea,eb,both=map(f,(pa,pb,ea,eb,both)); ea|=both; eb|=both; o=n=eo=en=fix=new=same=0
for i,(d,k,w,s) in enumerate(K,1):       # w=True 甲=旧
    same+=s; a,b=(i in pa),(i in pb); o+=(a if w else b); n+=(b if w else a); x,y=((i in ea),(i in eb)) if w else ((i in eb),(i in ea)); eo+=x; en+=y; fix+=x and not y; new+=y and not x
N=len(K); print(f'{N} 句（完全相同 {same}）：4.3 更好 {n}，4.2 更好 {o}，平 {N-n-o}；有错 4.2 {eo}（{100*eo/N:.0f}%） 4.3 {en}（{100*en/N:.0f}%）；改对 {fix}，新错 {new}')
