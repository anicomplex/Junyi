import re,sys,unicodedata,collections
W={'one':'1','two':'2','three':'3','four':'4','five':'5','six':'6','seven':'7','eight':'8','nine':'9','ten':'10','eleven':'11','twelve':'12','thirteen':'13','fourteen':'14','fifteen':'15','sixteen':'16','seventeen':'17','eighteen':'18','nineteen':'19','twenty':'20','thirty':'30','forty':'40','first':'1','second':'2','third':'3','single':'1','both':'2'}
C={'一':'1','二':'2','两':'2','三':'3','四':'4','五':'5','六':'6','七':'7','八':'8','九':'9','十':'10'}
def nums(t):
    t=unicodedata.normalize('NFKC',t); t=re.sub(r'(?<=\d)[,，](?=\d{3}(?!\d))','',t); return collections.Counter(str(float(x)) for x in re.findall(r'\d+(?:\.\d+)?',t))
def soft(t,en):
    t=t.lower(); s=nums(t)
    if en:
        for w in re.findall('[a-z]+',t):
            if w in W: s[str(float(W[w]))]+=1
    else:
        for c in t:
            if c in C: s[str(float(C[c]))]+=1
    return s
def run(f,zh):
    L=[l.rstrip('\n').split('\t') for l in open(f)]; miss=add=0; sh=lo=0; bad=[]; R=[]
    for a,h,r in L:
        na,nh=nums(a),nums(h); sa,sh_=soft(a,not zh),soft(h,zh)
        m=[k for k in na if na[k]>0 and sh_[k]==0]; d=[k for k in nh if nh[k]>0 and sa[k]==0]
        miss+=bool(m); add+=bool(d)
        q=(len(h.split())/max(1,len(a))) if zh else (len(h)/max(1,len(a.split()))); R.append(q)
        if m or d: bad.append((a,h,m,d))
    R.sort(); return len(L),miss,add,[round(R[int(len(R)*p)],2) for p in (.02,.1,.5,.9,.98)],bad
if __name__=='__main__':
    for f in sys.argv[2:]:
        n,m,d,R,b=run(f,sys.argv[1]=='zh'); print(f,'句',n,'漏数字',m,'多数字',d,'长度比',R)
