import json,sys
K=json.load(open(sys.argv[1])); L=[l.split() for l in open(sys.argv[2],encoding='utf8') if l.strip()]
e41=e42=w41=w42=eq=0
for (n,a,b,p),(i,k,w) in zip(L,K):
    a,b=int(a),int(b); x41,x42=(a,b) if w else (b,a); e41+=x41; e42+=x42
    if p=='=': eq+=1
    else:
        s='41' if (p=='甲')==bool(w) else '42'
        if s=='41': w41+=1; print('4.1 较好',n,(i,k))
        else: w42+=1; print('4.2 较好',n,(i,k))
print(len(L),'句 错误：4.1',e41,'4.2',e42,'| 较好：4.1',w41,'4.2',w42,'相当',eq)
