import glob,re,random,json
kw=re.compile('真菌|病原菌|镰刀菌|木霉|根际|白粉|锈病|锈菌|枯萎|霉菌|菌株|菌丝|孢子|植物病|抗病|内生菌|拮抗|根腐|炭疽|疫霉|菌根|食用菌|酵母|芽孢杆菌|假单胞|黄单胞|稻瘟|微生物|土壤|病害|虫害|害虫|昆虫|幼虫|水稻|小麦|玉米|大豆|番茄|黄瓜|叶片|种子|林木|森林|发酵|基因|群落|杀菌剂|农药|幼苗|植株|花粉|果实|细菌|病毒')
bad=re.compile('患者|临床|小鼠|大鼠|患儿|手术|烧伤|肿瘤|护理|医院|财政|经济体|法律|教育|政策|市场|哲学|文学|诗|教学')
seal={x[:40] for x in json.load(open('../csl/sealed.json'))}|{x[:40] for x in json.load(open('../csl/dev.json'))}
D={}
for f in glob.glob('../csl/repo/benchmark/*/*.tsv'):
    for l in open(f,encoding='utf8'):
        agr=bool(re.search('农学|作物|植物保护|园艺|林学|生物学|农业资源|草学|畜牧|水产|食品|环境科学',l.rstrip().split('\t')[-1]))
        for c in l.rstrip('\n').split('\t'):
            c=re.sub(r'\s+',' ',c).strip()
            if len(c)>60 and len(set(kw.findall(c)))>=(1 if agr else 2) and not bad.search(c) and c[:40] not in seal: D[c[:40]]=c
S=[];seen=set()
for c in D.values():
    for s in re.split(r'(?<=[。；！？])|(?<=[\u4e00-\u9fff%)])\.(?=[\u4e00-\u9fff])|(?<=[\u4e00-\u9fff%)]);(?=[\u4e00-\u9fff])',c):
        s=s.strip(' ;；'); 
        if s and s[-1] not in '。！？': s+='。'
        if 12<=len(s)<=160 and s not in seen and len(re.findall('[\u4e00-\u9fff]',s))>len(s)*.5 and not re.search(r'\$|\\|本文|国家自然',s): '_' in s or (seen.add(s), S.append(s))
random.seed(4); random.shuffle(S); print(len(D),'篇',len(S),'句'); open('mono.zh','w').write('\n'.join(S)+'\n')
