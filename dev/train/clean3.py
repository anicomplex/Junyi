# clean3.py TRAIN2.x al.x 输出 ：去掉缺一截/多一截的真实句对（术语对照不动）
import sys,collections
T=[l.rstrip('\n').split('\t') for l in open(sys.argv[1],encoding='utf8')]; A=[l.rstrip('\n').split('\t') for l in open(sys.argv[2],encoding='utf8')]; assert len(T)==len(A),(len(T),len(A)); c=collections.Counter(); o=[]
for t,a in zip(T,A):
    k=t[2]; miss,extra=int(a[1]),int(a[3]); rv,fw=float(a[0]),float(a[2]); c[k,'共']+=1
    if k!='term' and (miss>=6 or extra>=7 or rv<-3.6 or fw<-3.9 or (k.startswith('real') and miss+extra>=10)): c[k,'剔']+=1; continue
    o.append('\t'.join(t))
open(sys.argv[3],'w',encoding='utf8').write('\n'.join(o)+'\n'); print(len(T),'→',len(o),dict(c))
