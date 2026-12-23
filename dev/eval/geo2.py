import json,sys,re
sys.path.insert(0,'/tmp/claude-0/s/338965445000/scratchpad/ft/v/lib/'+__import__('os').listdir('/tmp/claude-0/s/338965445000/scratchpad/ft/v/lib')[0]+'/site-packages')
from pypinyin import lazy_pinyin
D=sys.argv[1]; S='/tmp/claude-0/s/338965445000/scratchpad/'
A=json.load(open(D+'/areas.json',encoding='utf8')); C=json.load(open(D+'/cities.json',encoding='utf8'))
# 单字拼音表（和程序里用的同一份）
t=open(S+'pinyin.txt',encoding='utf8').read(); T={}; cur=''; han=False
for ch in t:
    if ch.isascii():
        if han: cur=''; han=False
        cur+=ch
    else: han=True; T[ch]=cur
eth='满|回|蒙古|土家|苗|侗|瑶|壮|彝|白|傣|佤|拉祜|哈尼|布依|仡佬|水|畲|黎|羌|土|藏|裕固|哈萨克|保安|东乡|撒拉|朝鲜|达斡尔|鄂温克|仫佬|毛南|各|傈僳|纳西|景颇|布朗|怒|独龙|普米|锡伯'
B=[]; PV={}
for a in A+C:
    p=a['provinceCode']; c=a.get('cityCode','')
    if p in('65','54','15','63','71','81','82') or c in('5132','5133','5134','6230'): continue
    n=a['name']
    if re.search('开发|园区|管理|新区|示范|新城|地区|直辖',n): continue
    n=re.sub(r'(?:(?:'+eth+')族)+(?=自治|$)','',n)
    n=re.sub(r'(自治县|自治州|林区|县|市|区|州(?=$)(?!.))$',lambda m:'' if m[1]!='州' else '州',n)
    if a['name'].endswith('县') and len(n)==1: n=a['name']
    if len(n)<2 or len(n)>4 or n in('市辖','城区','郊区','矿区','市中','中心','和平','解放','团结','新华','胜利','建设','工业','开发','文化','红旗','东风','振兴','向阳','先锋','前进','友好','幸福','光明','桥东','桥西','路北','路南','铁东','铁西','城东','城西','城南','城北','城中','城关','城厢','城口' if 0 else '城中','海港','港口','港南','港北','江东','江北','江南','江西','江城','河东','河西','河北','河南','海南','西南','长安','东城','西城','南山','金山','新城','老城','中原','二七','中山','宝山','平安','安宁','安定','振安','永定','富民','开平','开阳','建平','兴安','兴隆','大同','太平','新兴','新安','新建','高新','平原','西山','南部','中部','东区','西区','集美','思明','普通','东部','上街','古城','北塔','象山','青山','西湖','东湖','南湖','东湖','双塔','中牟' if 0 else '东湖','双桥','双清','云龙','云岩','白云','花山','花溪','石林','温泉','泉山','龙门','凤凰','华容','安全','镇海' if 0 else '安全','相城','相山','通道','通州' if 0 else '通道','同心','互助','化德','安化','安图','安达','安平','永和','和顺','和谐','正定','平定','平和','平山','和静','大名','大化','文成','海阳','安康','兴国','兴业','新丰','新民','新生','大方','大关','大理' if 0 else '大方','金银','银州','会同','会理','合作','合水','合江','合山','定量','定向','定安','定结','凤山','上杭' if 0 else '凤山','望都' if 0 else '凤山','天水' if 0 else '凤山','黄石' if 0 else '凤山','成武' if 0 else '凤山','清水','清水河','温江' if 0 else '清水','温岭' if 0 else '清水','白水','白沙','白银' if 0 else '白沙','黄河','阳光','土默特左','沙土'):
        # 名字本身是常用词的：只在“……县/市”后缀时算（另列）
        PV.setdefault(n,set()).add(p)
        if len(n)>=2 and n not in('市辖','城区','郊区','矿区','市中','中心','高新','东区','西区','河北','河南','海南','江西','西南','普通','安全','定量','定向','阳光','沙土'): B.append((n,1))
        continue
    PV.setdefault(n,set()).add(p); B.append((n,0))
B+= [(x,0) for x in ('沙县','胶南','章丘','兖州','即墨','莱芜','文登','鄞县','吴江','江都','金坛','溧水','高淳','富阳','临安','萧山','余杭','上虞','绍兴县'[:2],'龙海','长乐','永安','从化','增城','高要','潮安','电白','璧山','铜梁','荣昌','潼南','綦江','双流','郫县','温江','新都','都江堰','杨凌','长安','户县','鄠邑','呈贡','晋宁','马龙','沾益','封丘','鸡公山','神农架','黄骅','辛集','藁城','鹿泉','栾城','徐水','满城','清苑','滦县','丰南','迁安','阜平','原阳','开封','祥符','陕州','许昌','鄢陵','长葛','禹州','睢县')]
seen={}
for n,w in B: seen[n]=min(seen.get(n,9),w)
over={'六安':"Lu'an",'蚌埠':'Bengbu','亳州':'Bozhou','丽水':'Lishui','台州':'Taizhou','莘县':'Shenxian','单县':'Shanxian','乐清':'Yueqing','乐亭':'Laoting','洪洞':'Hongtong','长子':'Zhangzi','东阿':"Dong'e",'尉氏':'Weishi','浚县':'Xunxian','渑池':'Mianchi','铅山':'Yanshan','番禺':'Panyu','大埔':'Dabu','东莞':'Dongguan','荥阳':'Xingyang','荥经':'Yingjing','犍为':'Qianwei','歙县':'Shexian','黟县':'Yixian','枞阳':'Zongyang','繁峙':'Fanshi','蔚县':'Yuxian','井陉':'Jingxing','藁城':'Gaocheng','涡阳':'Guoyang','临朐':'Linqu','厦门':'Xiamen','监利':'Jianli','黄陂':'Huangpi','天台':'Tiantai','嵊州':'Shengzhou','鄞州':'Yinzhou','穆棱':'Muling','都江堰':'Dujiangyan','都匀':'Duyun','重庆':'Chongqing','儋州':'Danzhou','隰县':'Xixian','盱眙':'Xuyi','睢宁':'Suining','邗江':'Hanjiang','郯城':'Tancheng','鄄城':'Juancheng','莒县':'Juxian','莒南':'Junan','费县':'Feixian','泌阳':'Biyang','郾城':'Yancheng','柘城':'Zhecheng','郏县':'Jiaxian','舞阳':'Wuyang','秭归':'Zigui','郧西':'Yunxi','郧阳':'Yunyang','沌口':'Zhuankou','耒阳':'Leiyang','汨罗':'Miluo','溆浦':'Xupu','芷江':'Zhijiang','筠连':'Junlian','珙县':'Gongxian','郫都':'Pidu','郫县':'Pixian','什邡':'Shifang','汶川':'Wenchuan','阆中':'Langzhong','峨眉山':'Emeishan','会理':'Huili','勐海':'Menghai','勐腊':'Mengla','景洪':'Jinghong','瑞丽':'Ruili','漾濞':'Yangbi','巍山':'Weishan','朝阳':'Chaoyang','长武':'Changwu','长丰':'Changfeng','长兴':'Changxing','长治':'Zhangzhi' if 0 else 'Changzhi','长葛':'Changge','长垣':'Changyuan','长岭':'Changling','长春':'Changchun','长海':'Changhai','长汀':'Changting','长泰':'Changtai','长乐':'Changle','长阳':'Changyang','长沙':'Changsha','长顺':'Changshun','长宁':'Changning','长寿':'Changshou','长清':'Changqing','长岛':'Changdao','镇原':'Zhenyuan','会宁':'Huining','会泽':'Huize','会昌':'Huichang','会东':'Huidong','会同':'Huitong','柞水':'Zhashui','柏乡':'Baixiang','桐柏':'Tongbai','曲阜':'Qufu','曲阳':'Quyang','曲靖':'Qujing','曲江':'Qujiang','阳曲':'Yangqu','河曲':'Hequ','解州':'Haizhou' if 0 else 'Xiezhou','什川':'Shichuan','行唐':'Xingtang','广饶':'Guangrao','盛泽':'Shengze','南乐':'Nanle','昌乐':'Changle','平乐':'Pingle','乐陵':'Laoling','乐昌':'Lechang','乐东':'Ledong','乐平':'Leping','乐安':"Le'an",'乐业':'Leye','乐山':'Leshan','将乐':'Jiangle','长乐':'Changle','民乐':'Minle','康乐':'Kangle','射洪':'Shehong','射阳':'Sheyang','阿城':'Acheng','东阳':'Dongyang','句容':'Jurong','高句':'Gaoju','余干':'Yugan','新干':'Xingan','余姚':'Yuyao','大厂':'Dachang','大城':'Dacheng','大丰':'Dafeng','内黄':'Neihuang','侯马':'Houma','闽侯':'Minhou','万载':'Wanzai','万荣':'Wanrong','中牟':'Zhongmu','牟平':'Muping','牟定':'Mouding','岢岚':'Kelan','忻州':'Xinzhou','晋中':'Jinzhong','璧山':'Bishan','涪陵':'Fuling','綦江':'Qijiang','合川':'Hechuan','石柱':'Shizhu','石泉':'Shiquan','十堰':'Shiyan','咸宁':'Xianning','咸阳':'Xianyang','贾汪':'Jiawang','青州':'Qingzhou','兴化':'Xinghua','兴平':'Xingping','种子':'Zhongzi','柳河':'Liuhe','柳州':'Liuzhou','华县':'Huaxian','华阴':'Huayin','华州':'Huazhou','华池':'Huachi','扶风':'Fufeng','宿州':'Suzhou','宿松':'Susong','宿迁':'Suqian','宿豫':'Suyu','台儿庄':"Tai'erzhuang",'哈尔滨':'Harbin','齐齐哈尔':'Qiqihar','佳木斯':'Jiamusi','拉萨':'Lhasa','香格里拉':'Shangri-La','双鸭山':'Shuangyashan','大兴安岭':"Da Hinggan Ling",'呼兰':'Hulan','漠河':'Mohe','呼玛':'Huma','塔河':'Tahe','讷河':'Nehe','嘉荫':'Jiayin','甘南':'Gannan','泰来':'Tailai','陕西':'Shaanxi','万源':'Wanyuan','南漳':'Nanzhang','房县':'Fangxian','柏':'Bai'}
def simple(n):
    r=''
    for i,ch in enumerate(n):
        if ch not in T: return None
        p=T[ch].replace('v','u')
        if i and p[0] in 'aeo': r+="'"
        r+=p
    return r[0].upper()+r[1:]
def full(n):
    if n in over: return over[n]
    L=[x.replace('ü','u').replace('v','u') for x in lazy_pinyin(n+('县' if len(n)==2 and n[-1]!='县' else ''))][:len(n)]
    r=L[0]+''.join(("'" if x[0] in 'aeo' else '')+x for x in L[1:]); return r[0].upper()+r[1:]
odd=[];ok=[]
for n in sorted(seen):
    a,b=simple(n),full(n)
    if a!=b: odd.append((n,b,a))
print(len(seen),len(odd)); print(' '.join(f'{n}={b}({a})' for n,b,a in odd))
old={'沙县':'35','胶南':'37','章丘':'37','兖州':'37','即墨':'37','莱芜':'37','文登':'37','鄞县':'33','吴江':'32','江都':'32','金坛':'32','溧水':'32','高淳':'32','富阳':'33','临安':'33','萧山':'33','余杭':'33','上虞':'33','绍兴':'33','龙海':'35','长乐':'35','永安':'35','从化':'44','增城':'44','高要':'44','潮安':'44','电白':'44','璧山':'50','铜梁':'50','荣昌':'50','潼南':'50','綦江':'50','双流':'51','郫县':'51','温江':'51','新都':'51','都江堰':'51','杨凌':'61','户县':'61','鄠邑':'61','呈贡':'53','晋宁':'53','马龙':'53','沾益':'53','封丘':'41','神农架':'42','黄骅':'13','辛集':'13','藁城':'13','鹿泉':'13','栾城':'13','徐水':'13','满城':'13','清苑':'13','滦县':'13','丰南':'13','迁安':'13','阜平':'13','原阳':'41','开封':'41','祥符':'41','陕州':'41','许昌':'41','鄢陵':'41','长葛':'41','禹州':'41','睢县':'41'}
for k,v in old.items(): PV.setdefault(k,set()).add(v)
json.dump({'prov':{n:sorted(v) for n,v in PV.items()},'names':[n for n in sorted(seen) if not seen[n]],'weak':[n for n in sorted(seen) if seen[n]],'odd':[(n,b) for n,b,a in odd]},open(S+'geo.json','w'),ensure_ascii=False)
print(len([n for n in seen if seen[n]]),' '.join(n for n in sorted(seen) if seen[n]))
print(' '.join(n for n in sorted(seen) if not seen[n])[:3000])
