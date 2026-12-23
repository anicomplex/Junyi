# 被剔除句对里的单语句子，仍是真实论文句子，用来做合成语料的“正确答案”一侧
import sys,re,random; sys.path.insert(0,'.'); keep=set()
for l in open('all.c',encoding='utf8'): p=l.split('\t'); keep.add((p[2],p[3],p[0][:12])); keep.add((p[2],p[3],p[1][:24]))
Z=[];E=[]
for l in open('all.p',encoding='utf8'):
    z,e,d,k=l.rstrip('\n').split('\t')
    if (d,k,z[:12]) in keep or (d,k,e[:24]) in keep: continue
    for s in re.split('(?<=[。；？])',z):
        s=s.strip().rstrip('；;')
        if 14<=len(s)<=180 and s.count('(')+s.count('（')==s.count(')')+s.count('）') and len(re.findall('[\u4e00-\u9fff]',s))>.45*len(s): Z.append(s if s[-1] in '。？' or k=='title' else s+'。')
    for s in re.split(r'(?<=[a-z\)%])\. ?(?=[A-Z][a-z])',e):
        s=s.strip(' .')+'.'; w=s.split()
        if 7<=len(w)<=60 and re.match('[A-Z0-9]',s) and s.count('(')==s.count(')') and not re.search('[\u4e00-\u9fff]',s): E.append(s)
random.seed(5); Z=list(dict.fromkeys(Z)); E=list(dict.fromkeys(E)); random.shuffle(Z); random.shuffle(E); print('中',len(Z),'英',len(E))
open('rest.zh','w').write('\n'.join(Z)+'\n'); open('rest.en','w').write('\n'.join(E)+'\n')
