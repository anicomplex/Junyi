import sys,re
d,src,a,b=sys.argv[1:5]; S=re.split(r'^== \d+\n',open(src,encoding='utf8').read(),flags=re.M)[1:]
T=re.split(r'^== \d+\n',open(d,encoding='utf8').read(),flags=re.M)[1:] if __import__('os').path.isfile(d) else None
for i in range(int(a),int(b)):
    n=(T[i] if T else open(f'{d}/o{i+1}',encoding='utf8').read()).strip('\n').split('\n'); s=S[i].strip('\n').split('\n'); print('##',i,len(s),len(n))
    for k in range(min(len(n),len(s))): print('-',s[k]); print('  ',n[k])
