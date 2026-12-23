// 品种名按拼音译：济麦22 → Jimai 22、桂糖11号 → Guitang 11。常用字拼音表由 pypinyin（MIT 许可）生成，只用于品种名
#pragma once
#include <string>
#include <algorithm>
#include <vector>
#include <unordered_map>
#include <cstring>
#include <cstdint>
#include <cstdlib>
namespace pinyin {
using std::string;
inline const std::unordered_map<string, string>& table() {
    static const char data[] =
        "a啊阿ai埃挨哎唉哀皑癌蔼矮艾碍爱隘an鞍氨安俺按暗岸胺案ang肮昂盎ao凹敖熬翱袄傲奥懊澳ba芭捌扒叭吧笆八疤巴拔跋靶把耙坝霸罢爸bai白柏百摆佰败拜稗ban斑班搬扳般颁板版扮拌伴瓣半办绊bang邦帮梆榜膀绑棒磅蚌镑傍"
        "谤bao苞胞包褒雹保堡饱宝抱报暴豹鲍爆bei杯碑悲卑北辈背贝钡倍狈备惫焙被ben奔苯本笨beng崩绷甭泵蹦迸bi逼鼻比鄙笔彼碧蓖蔽毕毙毖币庇痹闭敝弊必壁臂避陛泌bian鞭边编贬扁便变卞辨辩辫遍汴biao标彪膘表bie鳖憋"
        "别瘪bin彬斌濒滨宾摈槟bing兵冰柄丙秉饼炳病并bo剥薄玻菠播拨钵波博勃搏铂箔伯帛舶脖膊渤驳卜亳bu捕哺补埠不布步簿部怖ca擦cai猜裁材才财睬踩采彩菜蔡can餐蚕残惭惨灿掺cang苍舱仓沧cao操糙槽曹草ce厕策侧册"
        "测ceng层蹭曾cha插叉茬茶查碴搽察岔差诧chai拆柴豺chan搀蝉馋谗缠铲产阐颤chang昌猖场尝常长偿肠厂敞畅唱倡chao超抄钞朝嘲潮巢吵炒che车扯撤掣彻澈chen郴臣辰尘晨忱沉陈趁衬cheng撑称城橙成呈乘程惩"
        "澄诚承逞骋秤晟chi吃痴持池迟弛驰耻齿侈尺赤翅斥炽chong充冲虫崇宠chou抽酬畴踌稠愁筹绸瞅丑臭chu初出橱厨躇锄雏滁除楚础储矗搐触处畜chuai揣chuan川穿椽传船喘串chuang疮窗幢床闯创chui吹炊捶锤垂椎"
        "chun春椿醇唇淳纯蠢chuo戳绰ci疵茨磁雌辞慈瓷词此刺赐次伺cong聪葱囱匆从丛cou凑cu粗醋簇促cuan蹿篡窜cui摧崔催脆瘁粹淬翠cun村存寸cuo磋撮搓措挫错da搭达答瘩打大dai呆歹傣戴带殆代贷袋待逮怠dan耽"
        "担丹单郸掸胆旦氮但惮淡诞弹蛋dang当挡党荡档dao刀捣蹈倒岛祷导到稻悼道盗de德得的deng蹬灯登等瞪凳邓di堤低滴迪敌笛狄涤嫡抵底地蒂第帝弟递缔荻dian颠掂滇碘点典靛垫电佃甸店惦奠淀殿diao碉叼雕凋刁掉吊钓调die跌"
        "爹碟蝶迭谍叠瓞ding丁盯叮钉顶鼎锭定订diu丢dong东冬董懂动栋侗恫冻洞dou兜抖斗陡豆逗痘du都督毒犊独读堵睹赌杜镀肚度渡妒duan端短锻段断缎dui堆兑队对dun墩吨蹲敦顿囤钝盾遁duo掇哆多夺垛躲朵跺舵剁惰堕e蛾"
        "峨鹅俄额讹娥恶厄扼遏鄂饿en恩er而儿耳尔饵洱二贰fa发罚筏伐乏阀法珐fan藩帆番翻樊矾钒繁凡烦反返范贩犯饭泛fang坊芳方肪房防妨仿访纺放fei菲非啡飞肥匪诽吠肺废沸费fen芬酚吩氛分纷坟焚汾粉奋份忿愤粪feng丰封枫"
        "蜂峰锋风疯烽逢冯缝讽奉凤fou否fu佛夫敷肤孵扶拂辐幅氟符伏俘服浮涪福袱弗甫抚辅俯釜斧腑府腐赴副覆赋复傅付阜父腹负富讣附妇缚咐茯ga噶嘎gai该改概钙盖溉gan干甘杆柑竿肝赶感秆敢赣gang冈刚钢缸肛纲岗港杠gao篙皋高"
        "膏羔糕搞镐稿告ge哥歌搁戈鸽胳疙割革葛格阁隔铬个各咯gei给gen根跟geng耕更庚羹埂耿梗gong工攻功恭龚供躬公宫弓巩汞拱贡共gou钩勾沟苟狗垢构购够枸gu辜菇咕箍估沽孤姑鼓古蛊骨谷股故顾固雇菰gua刮瓜剐寡挂褂guai乖"
        "拐怪guan棺关官冠观管馆罐惯灌贯guang光广逛gui瑰规圭硅归龟闺轨鬼诡癸桂柜跪贵刽傀gun辊滚棍guo锅郭国果裹过ha蛤哈hai骸孩海氦亥害骇还han酣憨邯韩含涵寒函喊罕翰撼捍旱憾悍焊汗汉hang夯杭航hao壕嚎豪"
        "毫郝好耗号浩貉蒿昊he呵喝荷菏核禾和何合盒阂河涸赫褐鹤贺hei嘿黑hen痕很狠恨heng哼亨横衡恒hong轰哄烘虹鸿洪宏弘红hou喉侯猴吼厚候后hu呼乎忽瑚壶葫胡蝴狐糊湖弧虎唬护互沪户瓠hua花哗华猾滑画划化话huai槐"
        "徊怀淮坏huan欢环桓缓换患唤痪豢焕涣宦幻huang荒慌黄磺蝗簧皇凰惶煌晃幌恍谎hui灰挥辉徽恢蛔回毁悔慧卉惠晦贿秽会烩汇讳诲绘蕙晖hun荤昏婚魂浑混huo豁活伙火获或惑霍货祸ji击圾基机畸稽积箕肌饥迹激讥鸡姬绩缉吉极棘"
        "辑籍集及急疾汲即嫉级挤几脊己蓟技冀季伎祭剂悸济寄寂计记既忌际妓继纪藉稷骥jia嘉枷夹佳家加荚颊贾甲钾假稼价架驾嫁茄jian歼监坚尖笺间煎兼肩艰奸缄茧检柬碱硷拣捡简俭剪减荐鉴践贱见键箭件健舰剑饯渐溅涧建jiang僵姜将浆江"
        "疆蒋桨奖讲匠酱降jiao蕉椒礁焦胶交郊浇骄娇搅铰矫侥脚狡角饺缴绞剿教酵轿较叫窖jie揭接皆秸街阶截劫节杰捷睫竭洁结解姐戒芥界借介疥诫届jin巾筋斤金今津襟紧锦仅谨进靳晋禁近烬浸尽劲瑾jing荆兢茎睛晶鲸京惊精粳经井警景颈"
        "静境敬镜径痉靖竟竞净泾jiong炯窘jiu揪究纠玖韭久灸九酒厩救旧臼舅咎就疚ju桔鞠拘狙疽居驹菊局咀矩举沮聚拒据巨具距踞锯俱句惧炬剧莒苣橘榉juan捐鹃娟倦眷卷绢jue嚼撅攫抉掘倔爵觉决诀绝jun均菌钧军君峻俊竣浚郡骏珺"
        "ka喀咖卡kai开揩楷凯慨kan槛刊堪勘坎砍看kang康慷糠扛抗亢炕kao考拷烤靠栲ke坷苛柯棵磕颗科壳咳可渴克刻客课珂ken肯啃垦恳keng坑吭kong空恐孔控kou抠口扣寇ku枯哭窟苦酷库裤kua夸垮挎跨胯kuai块"
        "筷侩快kuan宽款kuang匡筐狂框矿眶旷况kui亏盔岿窥葵奎魁馈愧溃kun坤昆捆困kuo括扩廓阔la垃拉喇蜡腊辣啦lai莱来赖lan蓝婪栏拦篮阑兰澜谰揽览懒缆烂滥lang琅榔狼廊郎朗浪lao捞劳牢老佬姥酪烙涝潦le乐肋"
        "lei勒雷镭蕾磊累儡垒擂类泪leng棱楞冷li厘梨犁黎篱狸离漓理李里鲤礼莉荔吏栗丽厉励砾历利傈例俐痢立粒沥隶力璃哩栎lia俩lian联莲连镰廉怜涟帘敛脸链恋炼练liang粮凉梁粱良两辆量晾亮谅liao撩聊僚疗燎寥辽了撂镣"
        "廖料lie列裂烈劣猎lin琳林磷霖临邻鳞淋凛赁吝拎ling玲菱零龄铃伶羚凌灵陵岭领另令苓liu溜琉榴硫馏留刘瘤流柳六long龙聋咙笼窿隆垄拢陇lou楼娄搂篓漏陋lu芦卢颅庐炉掳卤虏鲁麓碌露路赂鹿潞禄录陆戮璐luan峦挛孪"
        "滦卵乱lun抡轮伦仑沦纶论luo萝螺罗逻锣箩骡裸落洛骆络漯lv驴吕铝侣旅履屡缕虑氯律率滤绿lve掠略ma妈麻玛码蚂马骂嘛吗mai埋买麦卖迈脉man瞒馒蛮满蔓曼慢漫谩mang芒茫盲氓忙莽mao猫茅锚毛矛铆卯茂冒帽貌贸me么"
        "mei玫枚梅酶霉煤没眉媒镁每美昧寐妹媚men门闷们meng萌蒙檬盟锰猛梦孟mi眯醚靡糜迷谜弥米秘觅蜜密幂醾mian棉眠绵冕免勉娩缅面miao苗描瞄藐秒渺庙妙淼mie蔑灭min民抿皿敏悯闽旻ming明螟鸣铭名命miu谬mo摸"
        "摹蘑模膜磨摩魔抹末莫墨默沫漠寞陌茉mou谋牟某mu拇牡亩姆母墓暮幕募慕木目睦牧穆苜na拿哪呐钠那娜纳nai氖乃奶耐奈nan南男难楠nang囊nao挠脑恼闹淖ne呢nei馁内nen嫩neng能ni妮霓倪泥尼拟你匿腻逆溺nian蔫"
        "拈年碾撵捻念辗niang娘酿niao鸟尿nie捏聂孽啮镊镍涅nin您ning柠狞凝宁拧泞niu牛扭钮纽nong脓浓农弄nu奴努怒nuan暖nuo挪懦糯诺nv女nve虐疟o哦ou欧鸥殴藕呕偶沤瓯pa啪趴爬帕怕琶pai拍排牌"
        "徘湃派pan攀潘盘磐盼畔判叛pang乓庞旁耪胖pao抛咆刨炮袍跑泡pei呸胚培裴赔陪配佩沛pen喷盆peng砰抨烹澎彭蓬棚硼篷膨朋鹏捧碰pi辟坯砒霹批披劈琵毗啤脾疲皮匹痞僻屁譬邳pian篇偏片骗piao飘漂瓢票pie撇瞥"
        "pin拼频贫品聘ping乒坪苹萍平凭瓶评屏po泊坡泼颇婆破魄迫粕鄱pou剖pu脯扑铺仆莆葡菩蒲埔朴圃普浦谱曝瀑濮qi期欺栖戚妻七凄漆柒沏其棋奇歧畦崎脐齐旗祈祁骑起岂乞企启契砌器气迄弃汽泣讫杞桤琦琪骐祺qia掐恰洽qian牵"
        "扦钎铅千迁签仟谦乾黔钱钳前潜遣浅谴堑嵌欠歉茜芡qiang枪呛腔羌墙蔷强抢qiao橇锹敲悄桥瞧乔侨巧鞘撬翘峭俏窍荞qie切且怯窃qin钦侵亲秦琴勤芹擒禽寝沁qing青轻氢倾卿清擎晴氰情顷请庆qiong琼穷qiu仇秋丘邱球求"
        "囚酋泅qu趋区蛆曲躯屈驱渠取娶龋趣去衢quan圈颧权醛泉全痊拳犬券劝que缺炔瘸却鹊榷确雀qun裙群ran然燃冉染rang瓤壤攘嚷让rao饶扰绕re惹热ren壬仁人忍韧任认刃妊纫荏reng扔仍ri日rong戎茸蓉荣融熔溶"
        "容绒冗榕rou揉柔肉ru茹蠕儒孺如辱乳汝入褥薷ruan软阮rui蕊瑞锐芮run闰润ruo若弱sa撒洒萨sai腮鳃塞赛san三叁伞散sang桑嗓丧sao搔骚扫嫂se瑟色涩sen森seng僧sha莎砂杀刹沙纱傻啥煞shaan陕"
        "shai筛晒shan珊苫杉山删煽衫闪擅赡膳善汕扇缮shang墒伤商赏晌上尚裳shao梢捎稍烧芍勺韶少哨邵绍she奢赊蛇舌舍赦摄射慑涉社设shen参砷申呻伸身深娠绅神沈审婶甚肾慎渗什燊sheng声生甥牲升绳省盛剩胜圣嵊shi匙"
        "师失狮施湿诗尸虱十石拾时食蚀实识史矢使屎驶始式示士世柿事拭誓逝势是嗜噬适仕侍释饰氏市恃室视试似shou收手首守寿授售受瘦兽shu蔬枢梳殊抒输叔舒淑疏书赎孰熟薯暑曙署蜀黍鼠属术述树束戍竖墅庶数漱恕沭菽shua刷耍shuai摔"
        "衰甩帅shuan栓拴shuang霜双爽shui谁水睡税shun吮瞬顺舜shuo说硕朔烁si斯撕嘶思私司丝死肆寺嗣四饲巳泗song松耸怂颂送宋讼诵菘sou搜艘擞嗽su苏酥俗素速粟僳塑溯宿诉肃suan酸蒜算sui虽隋随绥髓碎"
        "岁穗遂隧祟濉sun孙损笋suo蓑梭唆缩琐索锁所ta塌他它她塔獭挞蹋踏tai胎苔抬台泰酞太态汰tan郯坍摊贪瘫滩坛檀痰潭谭谈坦毯袒碳探叹炭昙tang汤塘搪堂棠膛唐糖倘躺淌趟烫tao掏涛滔绦萄桃逃淘陶讨套te特teng藤腾疼誊"
        "ti梯剔踢锑提题蹄啼体替嚏惕涕剃屉tian天添填田甜恬舔腆tiao挑条迢眺跳tie贴铁帖ting厅听烃汀廷停亭庭挺艇tong通桐酮瞳同铜彤童桶捅筒统痛茼tou偷投头透tu凸秃突图徒途涂屠土吐兔酴tuan湍团tui推颓腿蜕"
        "褪退tun吞屯臀tuo拖托脱鸵陀驮驼椭妥拓唾wa挖哇蛙洼娃瓦袜wai歪外wan豌弯湾玩顽丸烷完碗挽晚皖惋宛婉万腕wang汪王亡枉网往旺望忘妄wei威巍微危韦违桅围唯惟为潍维苇萎委伟伪尾纬未蔚味畏胃喂魏位渭谓慰卫wen瘟温"
        "蚊文闻纹吻稳紊问weng嗡翁瓮蕹wo挝蜗涡窝我斡卧握沃莴wu巫呜钨乌污诬屋无芜梧吾吴毋武五捂午舞伍侮坞戊雾晤物勿务悟误xi昔熙析西硒矽晰嘻吸锡牺稀息希悉膝夕惜熄烯溪汐犀檄袭席习媳喜铣洗系隙戏细曦禧xia瞎虾匣霞辖暇峡侠狭"
        "下厦夏吓xian掀锨先仙鲜纤咸贤衔舷闲涎弦嫌显险现献县腺馅羡宪陷限线籼藓xiang相厢镶香箱襄湘乡翔祥详想响享项巷橡像向象xiao萧硝霄哮嚣销消宵淆晓小孝校肖啸笑效xie楔些歇蝎鞋协挟携邪斜胁谐写械卸蟹懈泄泻谢屑xin薪"
        "芯锌欣辛新忻心信衅鑫xing星腥猩惺兴刑型形邢行醒幸杏性姓xiong兄凶胸匈汹雄熊xiu休修羞朽嗅锈秀袖绣xu墟戌需虚嘘须徐许蓄酗叙旭序恤絮婿绪续吁蓿xuan轩喧宣悬旋玄选癣眩绚璇xue削靴薛学穴雪血xun勋熏循旬询寻驯"
        "巡殉汛训讯逊迅浔ya压押鸦鸭呀丫芽牙蚜崖衙涯雅哑亚讶轧yan焉咽阉烟淹盐严研蜒岩延言颜阎炎沿奄掩眼衍演艳堰燕厌砚雁唁彦焰宴谚验偃焱yang殃央鸯秧杨扬佯疡羊洋阳氧仰痒养样漾yao邀腰妖瑶摇尧遥窑谣姚咬舀药要耀钥垚ye椰噎"
        "耶爷野冶也页掖业叶曳腋夜液yi一壹医揖铱依伊衣颐夷遗移仪胰疑沂宜姨彝椅蚁倚已乙矣以艺抑易邑屹亿役臆逸肄疫亦裔意毅忆义益溢诣议谊译异翼翌绎苡薏翊懿yin茵荫因殷音阴姻吟银淫寅饮尹引隐印ying英樱婴鹰应缨莹萤营荧蝇迎赢盈影"
        "颖硬映瑛yo哟yong甬拥佣臃痈庸雍踊蛹咏泳涌永恿勇用you幽优悠忧尤由邮铀犹油游酉有友右佑釉诱又幼莜柚yu尉迂淤于盂榆虞愚舆余俞逾鱼愉渝渔隅予娱雨与屿禹宇语羽玉域芋郁遇喻峪御愈欲狱育誉浴寓裕预豫驭蓣昱瑜煜yuan鸳渊冤元"
        "垣袁原援辕园员圆猿源缘远苑愿怨院沅yue曰约越跃岳粤月悦阅yun耘云郧匀陨允运蕴酝晕韵孕芸za匝砸杂咋zai栽哉灾宰载再在仔zan咱攒暂赞zang藏赃脏葬zao遭糟凿藻枣早澡蚤躁噪造皂灶燥ze责择则泽zei贼zen怎zeng增"
        "憎赠zha扎喳渣札铡闸眨栅榨乍炸诈柞zhai翟摘斋宅窄债寨zhan瞻毡詹粘沾盏斩崭展蘸栈占战站湛绽zhang樟章彰漳张掌涨杖丈帐账仗胀瘴障zhao招昭找沼赵照罩兆肇召爪zhe遮折哲蛰辙者锗蔗这浙着zhen珍斟真甄砧臻贞针"
        "侦枕疹诊震振镇阵帧榛zheng蒸挣睁征狰争怔整拯正政症郑证zhi芝枝支吱蜘知肢脂汁之织职直植殖执值侄址指止趾只旨纸志挚掷至致置帜峙制智秩稚质炙痔滞治窒zhong中盅忠钟衷终种肿重仲众zhou舟周州洲诌粥轴肘帚咒皱宙昼骤zhu珠"
        "株蛛朱猪诸诛逐竹烛煮拄瞩嘱主著柱助蛀贮铸筑住注祝驻zhua抓zhuai拽zhuan专砖转撰赚篆zhuang桩庄装妆撞壮状zhui锥追赘坠缀zhun谆准zhuo捉拙卓桌茁酌啄灼浊涿zi兹咨资姿滋淄孜紫籽滓子自渍字zong鬃"
        "棕踪宗综总纵zou邹走奏揍zu租足卒族祖诅阻组zuan钻纂zui嘴醉最罪zun尊遵zuo琢昨左佐做作坐座";
    static const std::unordered_map<string, string> t = [] { std::unordered_map<string, string> m; string s; bool han = false; for (const char* p = data; *p;) { if (!(*p & 0x80)) { if (han) s.clear(), han = false; s += *p++; continue; } han = true; m[string(p, 3)] = s; p += 3; } return m; }();
    return t;
}
// 任何一个字查不到就返回空
inline string of(const string& zh) { string r; for (size_t i = 0; i + 3 <= zh.size(); i += 3) { auto it = table().find(zh.substr(i, 3)); if (it == table().end()) return ""; if (i && strchr("aoe", it->second[0])) r += '\''; r += it->second; } for (size_t k; (k = r.find('v')) != string::npos;) r[k] = 'u'; if (!r.empty()) r[0] = (char)(r[0] - 32); return r; }
struct Cultivar { size_t beg, end; string to; };
// 品种名里“中文词头”的名单：strong 只用作品种名；weak 也可能是普通词，后面跟着“号”或至少三位数才算
inline const char* cultivarNames(bool weak) {
    static const char a[] = " 沪农灵芝 新陆早 武运粳 中浙优 新两优 德美亚 湘早籼 鲁棉研 湘杂棉 张杂谷 丰两优 扬两优 隆两优 新陆中 深两优 中嘉早 湘晚籼 晶两优 华油杂 宜香优 皖垦麦 冀张薯 武育粳 中棉所 丹玉 桂单 云粳 齐黄 浚单 泗棉 周麦 苏薯 楚粳 佳粉 天优 陕单 宁粳 连粳 户单 吉粳 轮选 川农 众麦 淮稻 京研 中麦 陕麦 济薯 闽糖 铭贤 湘研 鲁单 中蔬 川油 扬麦 郑豆 绵农 泰农 登海 铁丰 远杂 烟薯 陇鉴 渝薯 掖单 云蔗 桂糖 冈优 晋薯 徐麦 青麦 晋谷 贵烟 绵麦 绥粳 良星 烟农 浙优 津优 豫农 申香 绥农 宁麦 京科 鲁花 西农 晋杂 存麦 沈单 津春 晋麦 华双 福农 矮抗 冀花 百农 东农 苏豆 华麦 辽春 衡观 龙麦 宁春 晋棉 川单 冀谷 淮麦 宁油 黔麦 辽粳 皖豆 吉育 冠玉 云烟 吉单 云薯 中椒 豫谷 扬粳 鲁原 中蔗 国稻 翠碧 盐粳 泰优 京冬 镇稻 毛粉 邯麦 花育 合丰 秦优 川麦 内麦 湘油 徐花 晋粱 济单 先玉 徐豆 商薯 新麦 郑单 豫花 济谷 桂柳 浙杂 山农 蠡玉 粤糖 鄂麦 滇粳 鲁棉 黑农 鲁白 豫麦 毕纳 苏棉 苏粉 冀豆 晋豆 济麦 克丰 烟辐 龙单 鲁麦 津研 桂夏 粤甘 两优 伟科 冀麦 洛旱 柳糖 青薯 辽杂 徐稻 松粳 中烟 豫豆 辽单 兰天 迪卡 会单 沪油 阜花 辽豆 冀棉 丽薯 洛麦 沧豆 垦稻 郑麦 临麦 南粳 扬稻 中双 龙薯 赣蔗 粤油 浙薯 武香 京欣 豫棉 中甘 菏豆 石新 浙油 陇薯 小偃 定薯 空育 石麦 秀水 盐稻 龙粳 苏粳 广薯 垦丰 苏啤 豫烟 吉农 汕油 甬优 苏椒 甘啤 云麦 雅玉 皖麦 徐薯 川蔗 赣椒 皖薯 汕优 中薯 沈椒 贵农 运旱 赣油 普薯 浙啤 沪香 镇麦 北豆 中黄 浙粉 辽棉 襄麦 金薯 苏麦 南麦 扬辐麦 扬糯麦 郯麦 德抗 明恢 珍汕 嘉禾 泛麦 开麦 濮麦 漯麦 蜀麦 西科麦 永良 陇春 陇椒 豫玉 苏玉 成单 合农 桂春 华春 中植棉 中植麦 川棉 国欣棉 农大棉 金棚 浙双 闽花 湛油 泉花 鄂薯 渝麦 桂蕉 中蕉 川糖 德蔗 野酿 浙麦 苏科麦 秦薯 福薯 湘麦 滇麦 冀糯 烟糯 郑糯 沪粳 沈粳 沈稻 南糯 川谷 豫粳 皖稻 粤香占 齐粒丝苗 ";
    static const char b[] = " 石家庄 中单 五优 长武 早佳 军棉 北京 特优 金刚 新科 中杂 徐州 新海 太空 南农 沈农 海蔗 川金 华杂 农大 新冬 川香 京丰 内香 丰抗 中农 中科 青优 釜山 甬甜 庆元 宁薯 粤椒 中早 南江 安农 科农 嘉花 宜香 盐丰 开育 谷梅 湘花 华夏 秋绿 豫白 中花 五岳 克新 油研 合作 铁单 裕丰 白沙 苏金 荷豆 隆平 天选 中元 东单 浙香 龙杂 绵阳 华香 中油 原丰 吉杂 岱字 桂花 滇优 泰山 农香 津绿 九农 天山 黑河 正大 南薯 国抗 丰优 天府 博耐 春江 洛椒 新春 龙江 柳城 生选 辛香 联创 ";
    return weak ? b : a;
}
inline std::vector<Cultivar> cultivars(const string& s) {
    const char *strong = cultivarNames(false), *weak = cultivarNames(true);
    auto dg = [&](size_t i) { return i < s.size() && s[i] >= '0' && s[i] <= '9'; }; auto han = [&](size_t i) { return i + 3 <= s.size() && (unsigned char)s[i] >= 0xE4 && (unsigned char)s[i] <= 0xE9; };
    std::vector<Cultivar> r;
    for (size_t i = 3; i < s.size(); ++i) {
        if (!dg(i) || dg(i - 1)) continue; size_t j = i, a = i; while (dg(j)) ++j; if (j - i > 4) continue; if (s[a - 1] == ' ') --a; if (a < 6 || !han(a - 3)) continue; if (s[j] == '.' || s[j] == '%' || (s[j] >= 'a' && s[j] <= 'z') || (s[j] == ' ' && (s[j + 1] >= 'a' && s[j + 1] <= 'z'))) continue;
        bool hao = !s.compare(j, 3, "号"), no = false; for (const char* w : {"个", "种", "株", "年", "月", "日", "份", "条", "次", "倍", "天", "周", "家", "组", "℃", "～"}) no |= !s.compare(j, strlen(w), w); if (no) continue; string num = s.substr(i, j - i); if (s[j] == '-' && dg(j + 1)) { size_t k = j + 1; while (dg(k)) ++k; num += s.substr(j, k - j), j = k; } size_t end = hao ? j + 3 : j, b = 0;
        if (a >= 6 && !s.compare(a - 6, 6, "条中")) { r.push_back({a - 6, end, "CYR" + num}); continue; } if (a >= 9 && !s.compare(a - 9, 9, "新台糖")) { r.push_back({a - 9, end, "ROC" + num}); continue; }
        for (size_t n : {12, 9, 6}) if (!b && a >= n) { string w = " " + s.substr(a - n, n) + " "; if (strstr(strong, w.c_str()) || (strstr(weak, w.c_str()) && (hao || num.size() > 2))) b = a - n + 1; }
        if (!b) for (const char* m : {"品种", "品系", "母本", "父本", "杂交种"}) for (size_t n : {6, 9}) if (size_t q = strlen(m); !b && a >= n + q && !s.compare(a - n - q, q, m)) { string w = s.substr(a - n, n); bool bad = false; for (const char* x : {"为", "有", "共", "的", "数", "和", "与", "及", "达", "超", "约", "仅", "至", "在", "中", "间", "对", "等", "均", "或", "经", "其", "各", "后", "第", "从", "以", "是", "占", "比", "选", "试", "用", "采", "量", "表", "进", "行", "包", "分", "别", "了", "出", "到", "于", "由", "尼", "斯", "尔", "拉", "克", "德", "特", "巴", "罗", "亚", "维", "伦", "顿", "蒂"}) bad |= w.find(x) != string::npos; if (!bad) b = a - n + 1; }
        if (!b) continue; string w = s.substr(b - 1, a - b + 1), p; if (w.size() > 6 && !w.compare(w.size() - 6, 6, "灵芝")) p = of(w.substr(0, w.size() - 6)) + " Lingzhi"; else p = of(w); if (!p.empty()) r.push_back({b - 1, end, p + " " + num});
    }
    return r;
}
// 地名：县、市、区按拼音译（封丘县 → Fengqiu County），名单取自 Administrative-divisions-of-China（WTFPL）；带 * 的也是普通词，后面有“县/市”才算
struct Place { size_t beg, end; string to; std::vector<string> ok; };
// 英文论文里的拼音品种名 → 中文：Jimai 22 → 济麦22。名单里没有的保留拼音，不让模型猜字
inline std::vector<Place> cultivarsEn(const string& s) {
    struct K { std::unordered_map<string, std::vector<string>> m; std::unordered_map<string, bool> syl; };
    static const K R = [] { K k; auto low = [](string t) { string l; for (char c : t) if (c != '\'') l += (char)(c | 32); return l; };
        for (int w = 0; w < 2; ++w) for (const char* p = cultivarNames(w); *p;) { while (*p == ' ') ++p; const char* q = p; while (*q && *q != ' ') ++q; if (q == p) break; string z(p, q), t = low(of(z)); if (t.size() > 3) { auto& v = k.m[t]; if (std::find(v.begin(), v.end(), (w ? "*" : "") + z) == v.end()) v.push_back((w ? "*" : "") + z); if (!z.compare(0, 3, "陕")) k.m["sha" + t.substr(2)].push_back(z); } p = q; }
        for (uint32_t c = 0x4E00; c < 0x9FA6; ++c) { string z{(char)(0xE0 | c >> 12), (char)(0x80 | (c >> 6 & 63)), (char)(0x80 | (c & 63))}, t = low(of(z)); if (!t.empty()) k.syl[t] = true; } return k; }();
    static const char* first[] = {"济麦", "豫麦", "中麦", "新麦", "晋麦", "中蔬", "鲁原", "龙粳", "云烟", "豫花", "豫豆", "冀豆", "中单", "陇薯", "晋薯", "洛麦", "汕优", "中椒"};
    static const char* crop[][2] = {{"wheat", "麦"}, {"rice", "粳稻籼优占"}, {"cotton", "棉早中"}, {"potato", "薯"}, {"tomato", "蔬杂粉"}, {"soybean", "豆农黄"}, {"tobacco", "烟"}, {"peanut", "花油"}, {"banana", "蕉"}, {"pepper", "椒"}, {"rapeseed", "油双"}, {"maize", "单玉"}, {"corn", "单玉"}, {"tea", "井"}};
    auto al = [&](size_t i) { return i < s.size() && ((s[i] | 32) >= 'a' && (s[i] | 32) <= 'z'); }; auto dg = [&](size_t i) { return i < s.size() && s[i] >= '0' && s[i] <= '9'; };
    string l; for (char c : s) l += c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; auto has = [&](const char* w) { return l.find(w) != string::npos; }; const bool cv = has("cultivar") || has("variet") || has("cv.") || has("hybrid") || has("genotype") || has("seedling") || has("wheat") || has("rice ") || has("susceptible");
    std::vector<Place> r;
    for (size_t i = 0; i < s.size();) {
        if (!(s[i] >= 'A' && s[i] <= 'Z') || (i && (al(i - 1) || dg(i - 1) || s[i - 1] == '-'))) { ++i; continue; } size_t j = i + 1; while (j < s.size() && s[j] >= 'a' && s[j] <= 'z') ++j; size_t b = i; i = j; if (j - b < 4 || (j < s.size() && (al(j) || s[j] == '\''))) continue;
        size_t k = j; bool no = false; if (k < s.size() && (s[k] == ' ' || s[k] == '-')) ++k; if (!s.compare(k, 3, "No.")) { k += 3; if (k < s.size() && s[k] == ' ') ++k; no = true; } size_t d = k; while (dg(d)) ++d; if (d == k || d - k > 4 || al(d) || (s[d] == '.' && dg(d + 1)) || s[d] == '%' || (s[d] == ' ' && al(d + 1) && (!s.compare(d + 1, 2, "mg") || !s.compare(d + 1, 2, "mL") || !s.compare(d + 1, 2, "cm") || !s.compare(d + 1, 3, "day") || !s.compare(d + 1, 3, "str") || !s.compare(d + 1, 3, "iso")))) continue;
        if (d + 1 < s.size() && s[d] == '-' && dg(d + 1) && d - k > 1) { size_t q = d + 1; while (dg(q)) ++q; if (!al(q)) d = q; } string w, num = s.substr(k, d - k); for (size_t q = b; q < j; ++q) w += (char)(s[q] | 32); int v = std::atoi(num.c_str()); if (!no && num.size() == 4 && v >= 1900 && v < 2100) continue; auto it = R.m.find(w); string zh;
        if (it != R.m.end()) { std::vector<string> c; for (auto& x : it->second) if (x[0] != '*') c.push_back(x); else if (no || cv) c.push_back(x.substr(1));
            c.erase(std::remove_if(c.begin(), c.end(), [&](const string& y) { return y == "釜山" || y == "原丰" || (y == "冀麦" && num.size() < 3 && c.size() > 1); }), c.end());      // 冀麦325、济麦22
            if (c.size() > 1) for (auto& x : crop) if (has(x[0])) { std::vector<string> k; for (auto& y : c) for (const char* t = x[1]; *t; t += 3) if (!y.compare(y.size() - 3, 3, t, 3)) { k.push_back(y); break; } if (!k.empty()) { c = k; break; } }
            if (w == "longshu" || w == "jinshu") {      // 甘薯还是马铃薯：看离得最近的作物名，看不出来就保留拼音
                size_t q = l.rfind("potato", b); if (q == string::npos) q = l.find("potato", b); int sw = q == string::npos ? has("ipomoea") ? 1 : has("solanum tuberosum") ? 0 : -1 : (q >= 6 && !l.compare(q - 6, 6, "sweet ")) || (q >= 5 && !l.compare(q - 5, 5, "sweet")); c.clear(); if (sw >= 0) c.push_back(w == "longshu" ? (sw ? "龙薯" : "陇薯") : sw ? "金薯" : "晋薯"); }
            for (const char* t : first) for (auto& y : c) if (zh.empty() && y == t) zh = y; if (zh.empty() && !c.empty()) zh = c[0];
            if (w == "longjing" && has("tea")) zh = "龙井"; }
        const string raw = s.substr(b, d - b); if (!zh.empty()) { string t = zh + num; if (no) t += "号"; r.push_back({b, d, t, {zh + num, zh + " " + num, zh + "-" + num, raw}}); continue; }
        if (!cv || !(has("cultivar") || has("variet") || has("cv.") || has("hybrid"))) continue; size_t n = 0, a = 0; for (; a < w.size(); ++n) { size_t t = std::min<size_t>(6, w.size() - a); while (t && !R.syl.count(w.substr(a, t))) --t; if (!t) break; a += t; } if (a < w.size() || n < 2 || n > 4) continue; bool place = false; for (const char* x : {"shandong", "henan", "hebei", "beijing", "shanghai", "jiangsu", "yunnan", "sichuan", "guangdong", "hainan"}) place |= w == x; if (!place) r.push_back({b, d, raw, {raw}});
    }
    return r;
}
inline const char* placeList() {
    static const char list[] =
        "#北京 丰台 大兴 密云 平谷 延庆 怀柔 房山 昌平 朝阳 海淀 石景山 通州 门头沟 顺义 *东城 *西城 #天津 东丽 北辰 南开 宁河 宝坻 武清 津南 红桥 蓟州 西青 静海 *和平 *河东 *河西 #河北 万全 三河 "
        "丛台 东光 丰南 丰宁 丰润 临城 临漳 临西 乐亭 井陉 任丘 任泽 保定 信都 元氏 冀州 内丘 北戴河 南和 南宫 南皮 博野 卢龙 双滦 古冶 吴桥 唐县 唐山 围场 固安 大厂 大城 威县 孟村 宁晋 安国 安新 安次 "
        "定兴 定州 宣化 容城 宽城 尚义 山海关 崇礼 巨鹿 平乡 平泉 广宗 广平 广阳 康保 廊坊 张北 张家口 徐水 怀安 怀来 成安 承德 抚宁 故城 文安 新乐 新河 无极 昌黎 易县 晋州 景县 曲周 曲阳 曹妃甸 望都 "
        "枣强 柏乡 栾城 桃城 武安 武强 武邑 永年 永清 沙河 沧县 沧州 河间 沽源 泊头 海兴 涉县 涞水 涞源 涿州 涿鹿 深州 深泽 清河 清苑 满城 滦南 滦县 滦州 滦平 灵寿 献县 玉田 盐山 石家庄 磁县 秦皇岛 竞秀 "
        "肃宁 肥乡 莲池 蔚县 藁城 蠡县 行唐 衡水 裕华 襄都 赞皇 赤城 赵县 辛集 迁安 迁西 运河 遵化 邢台 邯山 邯郸 邱县 长安 阜城 阜平 阳原 隆化 隆尧 雄县 霸州 青县 青龙 顺平 饶阳 馆陶 香河 高碑店 高邑 "
        "高阳 魏县 鸡泽 鹿泉 黄骅 *兴隆 *双桥 *大名 *安平 *平山 *开平 *新华 *桥东 *桥西 *正定 *海港 *路北 *路南 #山西 万柏 万荣 上党 中阳 临县 临汾 临猗 乡宁 云冈 云州 五台 五寨 交口 交城 介休 "
        "代县 侯马 保德 偏关 兴县 原平 古交 古县 右玉 吉县 吕梁 垣曲 壶关 夏县 大宁 天镇 太原 太谷 娄烦 孝义 宁武 安泽 定襄 寿阳 小店 尖草坪 尧都 屯留 山阴 岚县 岢岚 左云 左权 平城 平遥 平陆 平顺 平鲁 "
        "广灵 应县 忻州 忻府 怀仁 文水 新绛 新荣 方山 昔阳 晋中 晋城 晋源 曲沃 朔城 朔州 杏花岭 柳林 榆次 榆社 武乡 永济 汾西 汾阳 沁县 沁水 沁源 河曲 河津 泽州 洪洞 浑源 浮山 清徐 潞城 潞州 灵丘 灵石 "
        "盂县 盐湖 石楼 祁县 神池 离石 稷山 繁峙 绛县 翼城 芮城 蒲县 襄垣 襄汾 迎泽 运城 长子 长治 闻喜 阳城 阳曲 阳泉 阳高 陵川 隰县 霍州 静乐 高平 黎城 *和顺 *大同 *平定 *永和 #辽宁 东洲 东港 丹东 "
        "义县 于洪 元宝 兴城 兴隆台 凌河 凌海 凌源 凤城 北票 北镇 千山 南票 南芬 双台子 古塔 台安 大东 大洼 大石桥 大连 太和 太子河 宽甸 岫岩 庄河 康平 建昌 开原 弓长岭 彰武 抚顺 文圣 新宾 新抚 新邱 "
        "旅顺口 昌图 明山 普兰店 望花 朝阳 本溪 桓仁 沈河 沈阳 沙河口 法库 浑南 海城 海州 清原 清河 清河门 溪湖 灯塔 瓦房店 甘井子 白塔 皇姑 盖州 盘山 盘锦 立山 站前 细河 绥中 老边 苏家屯 营口 葫芦岛 西丰 "
        "西岗 西市 调兵山 辽中 辽阳 金州 铁岭 锦州 长海 阜新 鞍山 顺城 鲅鱼圈 黑山 龙城 龙港 *中山 *双塔 *和平 *太平 *平山 *建平 *振兴 *振安 *新民 *铁东 *铁西 *银州 #吉林 东丰 东昌 东辽 丰满 "
        "临江 九台 乾安 二道江 伊通 公主岭 农安 南关 双辽 双阳 吉林 和龙 四平 图们 大安 宁江 宽城 延吉 延边 德惠 扶余 抚松 敦化 昌邑 朝阳 松原 柳河 桦甸 梅河口 梨树 榆树 永吉 江源 汪清 洮北 洮南 浑江 "
        "珲春 白城 白山 磐石 舒兰 船营 蛟河 西安 辉南 辽源 通化 通榆 镇赉 长岭 长春 长白 集安 靖宇 龙井 龙山 龙潭 *安图 *铁东 *铁西 #黑龙江 七台河 东宁 东安 东山 丰林 乌翠 五大连池 五常 伊春 伊美 "
        "佳木斯 依兰 依安 克东 克山 兰西 兴山 加格达奇 勃利 北安 南岔 南岗 双城 双鸭山 同江 呼中 呼兰 呼玛 哈尔滨 嘉荫 四方台 城子河 塔河 大庆 大箐山 嫩江 孙吴 宁安 宝清 宾县 密山 富拉尔基 富裕 富锦 尖山 "
        "尚志 岭东 巴彦 平房 庆安 延寿 建华 恒山 抚远 拜泉 方正 昂昂溪 明水 望奎 木兰 杜尔伯特 松北 松岭 林口 林甸 桃山 桦南 桦川 梨树 汤原 汤旺 泰来 海伦 海林 滴道 漠河 爱民 爱辉 牡丹江 甘南 碾子山 穆棱 "
        "红岗 绥化 绥棱 绥滨 绥芬河 肇东 肇州 肇源 茄子河 萝北 萨尔图 虎林 西安 让胡路 讷河 逊克 通河 道外 道里 铁力 铁锋 阳明 阿城 集贤 青冈 饶河 香坊 鸡东 鸡冠 鸡西 鹤岗 麻山 黑河 齐齐哈尔 龙凤 龙江 "
        "龙沙 大兴安岭 小兴安岭 *东风 *兴安 *前进 *南山 *友好 *向阳 *大同 *安达 *宝山 *新兴 #上海 嘉定 奉贤 崇明 徐汇 普陀 杨浦 松江 虹口 长宁 闵行 青浦 静安 黄浦 *宝山 *金山 #江苏 东台 东海 "
        "丰县 丹徒 丹阳 京口 亭湖 仪征 六合 兴化 南京 南通 句容 启东 吴中 吴江 响水 大丰 天宁 太仓 如东 如皋 姑苏 姜堰 宜兴 宝应 宿城 宿豫 宿迁 射阳 崇川 常州 常熟 广陵 建湖 建邺 张家港 徐州 惠山 扬中 "
        "扬州 新北 新吴 新沂 无锡 昆山 栖霞 梁溪 武进 江宁 江都 江阴 沛县 沭阳 泗洪 泗阳 泰兴 泰州 洪泽 浦口 海安 海州 海门 海陵 涟水 润州 淮安 淮阴 清江浦 溧水 溧阳 滨海 滨湖 灌云 灌南 玄武 盐城 盐都 "
        "盱眙 睢宁 秦淮 苏州 虎丘 贾汪 赣榆 连云 连云港 通州 邗江 邳州 金坛 金湖 钟楼 铜山 锡山 镇江 阜宁 雨花台 靖江 高淳 高港 高邮 鼓楼 *云龙 *泉山 *相城 #浙江 三门 上城 上虞 东阳 临安 临平 临海 "
        "丽水 义乌 乐清 云和 仙居 余姚 余杭 兰溪 北仑 南浔 台州 吴兴 嘉兴 嘉善 天台 奉化 婺城 宁波 宁海 安吉 定海 富阳 岱山 嵊州 嵊泗 常山 平湖 平阳 庆元 建德 开化 德清 慈溪 拱墅 新昌 普陀 景宁 杭州 "
        "松阳 柯城 柯桥 桐乡 桐庐 椒江 武义 永嘉 永康 江山 泰顺 洞头 浦江 海宁 海曙 海盐 淳安 温岭 温州 湖州 滨江 玉环 瑞安 瓯海 磐安 秀洲 绍兴 缙云 舟山 苍南 莲都 萧山 衢州 衢江 诸暨 越城 路桥 遂昌 "
        "鄞县 鄞州 金东 金华 钱塘 镇海 长兴 青田 鹿城 黄岩 龙泉 龙港 龙游 龙湾 *南湖 *文成 *江北 *西湖 *象山 #安徽 东至 临泉 义安 五河 亳州 休宁 全椒 八公山 六安 凤台 凤阳 利辛 包河 南谯 南陵 博望 "
        "叶集 合肥 含山 和县 固镇 埇桥 大通 天长 太和 太湖 宁国 安庆 定远 宜秀 宣城 宣州 宿州 宿松 寿县 屯溪 岳西 巢湖 广德 庐江 庐阳 弋江 当涂 徽州 怀宁 怀远 旌德 无为 明光 望江 杜集 来安 枞阳 桐城 "
        "歙县 池州 泗县 泾县 涡阳 淮上 淮北 淮南 湾沚 滁州 潘集 潜山 濉溪 灵璧 烈山 琅琊 瑶海 田家庵 界首 石台 砀山 祁门 禹会 繁昌 绩溪 肥东 肥西 舒城 芜湖 萧县 蒙城 蚌埠 蚌山 蜀山 裕安 谢家集 谯城 贵池 "
        "迎江 郎溪 金安 金寨 铜官 铜陵 镜湖 长丰 阜南 阜阳 雨山 霍山 霍邱 青阳 颍上 颍东 颍州 颍泉 马鞍山 鸠江 黄山 黟县 龙子湖 *相山 *花山 #福建 三元 三明 上杭 东山 丰泽 云霄 仓山 仙游 光泽 华安 南安 "
        "南平 南靖 厦门 古田 台江 同安 周宁 大田 宁化 宁德 安溪 寿宁 将乐 尤溪 屏南 平潭 延平 建宁 建瓯 建阳 德化 惠安 政和 新罗 明溪 晋安 晋江 松溪 柘荣 武夷山 武平 永安 永春 永泰 沙县 泉州 泉港 泰宁 "
        "洛江 浦城 海沧 涵江 清流 湖里 漳州 漳平 漳浦 石狮 福安 福州 福清 福鼎 秀屿 罗源 翔安 芗城 荔城 莆田 蕉城 诏安 连城 连江 邵武 金门 长乐 长汀 长泰 闽侯 闽清 霞浦 顺昌 马尾 鲤城 鼓楼 龙岩 龙文 "
        "龙海 梅列 *城厢 *平和 *思明 *永定 *集美 #江西 万安 万年 万载 上栗 上犹 上饶 上高 东乡 丰城 临川 乐安 乐平 九江 于都 井冈山 会昌 余干 余江 信丰 信州 修水 全南 共青城 分宜 南丰 南城 南康 南昌 "
        "吉安 吉州 吉水 大余 奉新 婺源 宁都 安义 安源 安福 安远 定南 宜丰 宜春 宜黄 寻乌 峡江 崇义 崇仁 广丰 广信 广昌 庐山 弋阳 彭泽 德兴 德安 抚州 新余 新干 昌江 景德镇 月湖 柴桑 樟树 横峰 武宁 永丰 "
        "永修 永新 泰和 浔阳 浮梁 渝水 湖口 湘东 濂溪 玉山 珠山 瑞昌 瑞金 石城 章贡 红谷滩 芦溪 莲花 萍乡 袁州 贵溪 资溪 赣县 赣州 进贤 遂川 都昌 鄱阳 金溪 铅山 铜鼓 青云谱 青原 青山湖 靖安 高安 鹰潭 "
        "黎川 龙南 *东湖 *兴国 *新建 *西湖 #山东 东平 东昌府 东明 东港 东营 东阿 临朐 临沂 临沭 临淄 临清 临邑 乐陵 乳山 五莲 任城 兖州 兰山 兰陵 冠县 利津 单县 博兴 博山 即墨 历下 历城 台儿庄 周村 "
        "商河 嘉祥 坊子 垦利 城阳 夏津 天桥 奎文 威海 宁津 宁阳 安丘 定陶 寒亭 寿光 山亭 岚山 岱岳 峄城 崂山 巨野 市北 市南 平度 平邑 平阴 广饶 庆云 张店 微山 德城 德州 惠民 成武 招远 文登 新泰 无棣 "
        "日照 昌乐 昌邑 曲阜 曹县 李沧 枣庄 栖霞 桓台 梁山 槐荫 武城 汶上 沂南 沂水 沂源 河口 沾化 泗水 泰安 泰山 济南 济宁 济阳 淄博 淄川 滕州 滨城 滨州 潍坊 潍城 烟台 牟平 牡丹 环翠 福山 禹城 章丘 "
        "罗庄 聊城 肥城 胶南 胶州 芝罘 茌平 荣成 莒南 莒县 莘县 莱山 莱州 莱芜 莱西 莱阳 菏泽 蒙阴 蓬莱 薛城 诸城 费县 邹城 邹平 郓城 郯城 鄄城 金乡 钢城 长清 阳信 阳谷 陵城 青岛 青州 高唐 高密 高青 "
        "鱼台 黄岛 齐河 龙口 *平原 *河东 *海阳 #河南 三门峡 上蔡 中牟 临颍 义马 伊川 信阳 修武 偃师 兰考 内乡 内黄 凤泉 北关 华龙 南乐 南召 南阳 博爱 卢氏 卧龙 卫东 卫滨 卫辉 原阳 召陵 台前 叶县 周口 "
        "唐河 商丘 商城 商水 固始 夏邑 太康 孟州 孟津 宁陵 安阳 宛城 宜阳 宝丰 封丘 尉氏 山城 山阳 嵩县 川汇 巩义 平桥 平舆 平顶山 延津 建安 开封 息县 惠济 扶沟 文峰 新乡 新县 新密 新蔡 新郑 新野 方城 "
        "杞县 林州 柘城 栾川 桐柏 正阳 武陟 殷都 民权 永城 汝南 汝州 汝阳 汤阴 沁阳 沈丘 泌阳 洛宁 洛阳 洛龙 浉河 济源 浚县 涧西 淅川 淇县 淇滨 淮滨 淮阳 清丰 渑池 温县 湖滨 湛河 源汇 滑县 漯河 潢川 "
        "濮阳 灵宝 焦作 牧野 登封 睢县 睢阳 石龙 确山 社旗 祥符 禹州 禹王台 管城回族 罗山 舞钢 舞阳 范县 荥阳 获嘉 虞城 襄城 西华 西峡 西工 西平 许昌 辉县 通许 遂平 邓州 郏县 郑州 郸城 郾城 鄢陵 金水 "
        "镇平 长垣 长葛 陕州 项城 顺河回族 马村 驻马店 驿城 魏都 鲁山 鸡公山 鹤壁 鹤山 鹿邑 鼓楼 龙亭 龙安 *上街 *中原 *二七 *新华 *新安 *红旗 *老城 *解放 #湖北 下陆 东宝 东西湖 丹江口 云梦 五峰 "
        "京山 仙桃 伍家岗 保康 兴山 利川 十堰 南漳 咸丰 咸宁 咸安 嘉鱼 团风 大冶 大悟 天门 夷陵 孝南 孝感 孝昌 安陆 宜城 宜昌 宜都 宣恩 崇阳 巴东 广水 应城 建始 张湾 当阳 恩施 房县 掇刀 新洲 曾都 来凤 "
        "松滋 枝江 枣阳 梁子湖 樊城 武昌 武汉 武穴 汉南 汉川 汉阳 江夏 江岸 江汉 江陵 沙市 沙洋 洪山 洪湖 浠水 潜江 点军 猇亭 监利 石首 硚口 神农架 秭归 竹山 竹溪 红安 罗田 老河口 英山 茅箭 荆州 荆门 "
        "蔡甸 蕲春 襄城 襄州 襄阳 西塞山 西陵 谷城 赤壁 远安 通城 通山 郧西 郧阳 鄂城 鄂州 钟祥 铁山 长阳 阳新 随县 随州 鹤峰 麻城 黄冈 黄州 黄梅 黄石 黄石港 黄陂 *华容 *青山 #湖南 东安 中方 临武 临湘 "
        "临澧 云溪 保靖 冷水江 冷水滩 北湖 南县 南岳 双峰 双牌 古丈 吉首 君山 嘉禾 城步 大祥 天元 天心 娄底 娄星 宁乡 宁远 安乡 安仁 宜章 岳塘 岳阳 岳阳楼 岳麓 常宁 常德 平江 开福 张家界 怀化 慈利 攸县 "
        "新化 新宁 新晃 新田 新邵 望城 株洲 桂东 桂阳 桃江 桃源 桑植 武冈 武陵 武陵源 永兴 永州 永顺 汉寿 汝城 江华 江永 汨罗 沅江 沅陵 泸溪 洞口 津市 洪江 浏阳 涟源 渌口 湘乡 湘潭 湘西 湘阴 溆浦 澧县 "
        "炎陵 珠晖 益阳 石峰 石门 石鼓 祁东 祁阳 绥宁 耒阳 芙蓉 芦淞 花垣 芷江 苏仙 茶陵 荷塘 蒸湘 蓝山 衡东 衡南 衡山 衡阳 资兴 资阳 赫山 辰溪 道县 邵东 邵阳 郴州 醴陵 长沙 隆回 雁峰 雨湖 雨花 零陵 "
        "靖州 韶山 鹤城 麻阳 鼎城 龙山 *会同 *凤凰 *北塔 *华容 *双清 *安化 *永定 *通道 #广东 三水 东源 东莞 丰顺 乐昌 乳源 云城 云安 云浮 五华 仁化 从化 佛冈 佛山 信宜 兴宁 化州 南沙 南海 南澳 "
        "南雄 博罗 台山 吴川 四会 坡头 坪山 增城 大埔 天河 始兴 宝安 封开 平远 广宁 广州 廉江 徐闻 德庆 怀集 恩平 惠东 惠城 惠州 惠来 惠阳 揭东 揭西 揭阳 斗门 新会 普宁 曲江 梅县 梅州 梅江 榕城 武江 "
        "汕头 汕尾 江海 江门 河源 浈江 海丰 海珠 深圳 清城 清远 湘桥 湛江 源城 潮南 潮安 潮州 潮阳 澄海 濠江 珠海 电白 番禺 盐田 禅城 福田 端州 紫金 罗定 罗湖 翁源 肇庆 花都 英德 茂南 茂名 荔湾 蓬江 "
        "蕉岭 赤坎 越秀 连南 连州 连平 遂溪 郁南 金平 金湾 阳东 阳山 阳春 阳江 阳西 陆丰 陆河 雷州 霞山 韶关 顺德 饶平 香洲 高州 高明 高要 鹤山 麻章 黄埔 鼎湖 龙华 龙岗 龙川 龙湖 *中山 *光明 *南山 "
        "*和平 *开平 *新丰 *新兴 *江城 *白云 *龙门 #广西 七星 万秀 三江 上思 上林 东兰 东兴 临桂 乐业 全州 八步 兴宁 兴宾 凌云 凭祥 北流 北海 南丹 南宁 博白 叠彩 右江 合浦 大新 天峨 天等 宁明 宜州 "
        "容县 宾阳 富川 岑溪 崇左 巴马 平乐 平南 平果 平桂 德保 忻城 恭城 扶绥 昭平 来宾 柳北 柳南 柳城 柳州 柳江 桂平 桂林 梧州 横州 武宣 武鸣 永福 江州 河池 浦北 海城 灌阳 灵山 灵川 玉州 玉林 环江 "
        "田东 田林 田阳 百色 福绵 秀峰 罗城 良庆 苍梧 荔浦 蒙山 藤县 融安 融水 西乡塘 西林 覃塘 象州 贵港 贺州 资源 邕宁 那坡 都安 金城江 金秀 钟山 钦北 钦南 钦州 铁山港 银海 长洲 防城 防城港 阳朔 陆川 "
        "隆安 隆林 雁山 青秀 靖西 马山 鱼峰 鹿寨 龙圩 龙州 龙胜 *兴业 *兴安 *凤山 *合山 *城中 *大化 *江南 *港北 *港南 *港口 *象山 #海南 万宁 三亚 三沙 临高 乐东 五指山 保亭 儋州 吉阳 天涯 屯昌 "
        "崖州 文昌 昌江 海口 海棠 澄迈 琼中 琼山 琼海 秀英 美兰 西沙群岛 陵水 龙华 *定安 *白沙 #重庆 万州 丰都 九龙坡 云阳 北碚 南岸 南川 合川 垫江 城口 大渡口 大足 奉节 巫山 巫溪 巴南 开州 彭水 忠县 "
        "梁平 武隆 永川 江津 沙坪坝 涪陵 渝中 渝北 潼南 璧山 石柱 秀山 綦江 荣昌 酉阳 铜梁 长寿 黔江 巴县 *江北 #四川 万源 三台 东兴 东坡 中江 丹棱 乐山 乐至 五通桥 井研 什邡 仁和 仁寿 仪陇 兴文 内江 "
        "凉山 利州 剑阁 北川 华蓥 南充 南江 南溪 双流 叙州 叙永 古蔺 名山 嘉陵 大安 大竹 大英 大邑 天全 夹江 威远 安居 安岳 安州 宜宾 宝兴 宣汉 富顺 射洪 屏山 岳池 峨眉山 峨边 崇州 巴中 巴州 平昌 平武 "
        "广元 广安 广汉 开江 彭山 彭州 德阳 恩阳 成华 成都 攀枝花 新津 新都 旌阳 旺苍 昭化 朝天 梓潼 武侯 武胜 汉源 江安 江油 江阳 沐川 沙湾 沿滩 泸县 泸州 洪雅 涪城 渠县 温江 游仙 犍为 珙县 甘孜 盐亭 "
        "盐边 眉山 石棉 筠连 简阳 米易 纳溪 绵竹 绵阳 罗江 翠屏 自流井 自贡 船山 芦山 苍溪 荣县 荥经 营山 蒲江 蓬安 蓬溪 西充 贡井 资中 资阳 达川 达州 通川 通江 遂宁 邛崃 邻水 郫县 郫都 都江堰 金口河 "
        "金堂 金牛 锦江 长宁 阆中 阿坝 隆昌 雁江 雅安 雨城 青川 青白江 青神 青羊 顺庆 马边 高县 高坪 龙泉驿 龙马潭 *合江 #贵州 七星关 万山 三穗 三都 丹寨 乌当 习水 仁怀 从江 余庆 修文 六盘水 关岭 兴义 "
        "兴仁 册亨 凤冈 凯里 剑河 务川 南明 印江 台江 天柱 威宁 安顺 安龙 岑巩 平坝 平塘 德江 思南 息烽 惠水 播州 施秉 普安 普定 晴隆 望谟 松桃 桐梓 榕江 正安 毕节 水城 汇川 江口 沿河 清镇 湄潭 独山 "
        "玉屏 瓮安 盘州 石阡 碧江 福泉 紫云 红花岗 纳雍 织金 绥阳 罗甸 荔波 西秀 观山湖 贞丰 贵定 贵阳 赤水 赫章 道真 遵义 都匀 金沙 钟山 铜仁 锦屏 镇宁 镇远 长顺 雷山 麻江 黄平 黎平 黔东南 黔南 黔西 "
        "黔西南 龙里 *云岩 *大方 *开阳 *白云 *花溪 #云南 丘北 东川 个旧 临沧 临翔 丽江 云县 五华 会泽 保山 元江 元谋 元阳 兰坪 凤庆 剑川 勐海 勐腊 华坪 华宁 南华 南涧 双柏 双江 呈贡 墨江 大姚 大理 "
        "姚安 威信 孟连 宁洱 宁蒗 官渡 宜良 宣威 宾川 富宁 富源 寻甸 屏边 峨山 嵩明 巍山 巧家 师宗 广南 建水 开远 弥勒 弥渡 彝良 德宏 德钦 怒江 思茅 文山 新平 施甸 昆明 昌宁 易门 昭通 昭阳 晋宁 普洱 "
        "景东 景洪 景谷 曲靖 梁河 楚雄 武定 水富 永仁 永善 永平 永德 永胜 江川 沧源 河口 沾益 泸水 泸西 洱源 漾濞 澄江 澜沧 牟定 玉溪 玉龙 瑞丽 盈江 盐津 盘龙 石屏 砚山 祥云 禄丰 禄劝 福贡 红塔 红河 "
        "绥江 维西 绿春 罗平 耿马 腾冲 蒙自 西双版纳 西畴 西盟 贡山 迪庆 通海 金平 镇康 镇沅 镇雄 陆良 陇川 隆阳 香格里拉 马关 马龙 鲁甸 鹤庆 麒麟 麻栗坡 龙陵 *云龙 *古城 *大关 *安宁 *富民 *江城 "
        "*石林 *西山 #陕西 三原 临渭 临潼 丹凤 乾县 佛坪 佳县 兴平 凤县 凤翔 勉县 千阳 华州 华阴 南郑 印台 合阳 吴堡 吴起 周至 咸阳 商南 商州 商洛 城固 大荔 太白 子洲 子长 宁强 宁陕 安塞 定边 宜君 "
        "宜川 宝塔 宝鸡 富县 富平 山阳 岐山 岚皋 平利 府谷 延安 延川 延长 彬州 志丹 户县 扶风 旬邑 旬阳 未央 杨凌 杨陵 柞水 榆林 榆阳 横山 武功 永寿 汉中 汉台 汉滨 汉阴 泾阳 洋县 洛南 洛川 淳化 清涧 "
        "渭南 渭城 渭滨 潼关 澄城 灞桥 王益 甘泉 留坝 略阳 白河 眉县 石泉 礼泉 神木 秦都 米脂 紫阳 绥德 耀州 莲湖 蒲城 蓝田 西乡 西安 鄠邑 金台 铜川 镇坪 镇安 镇巴 长安 长武 阎良 陇县 陈仓 雁塔 靖边 "
        "韩城 高陵 麟游 黄陵 黄龙 *安康 *白水 #甘肃 七里河 两当 临夏 临泽 临洮 会宁 兰州 凉州 华亭 华池 古浪 和政 嘉峪关 天水 天祝 宁县 宕昌 定西 山丹 岷县 崆峒 崇信 平凉 平川 广河 庄浪 庆城 庆阳 康乐 "
        "康县 张家川 张掖 徽县 成县 敦煌 文县 景泰 榆中 正宁 武威 武山 武都 民乐 民勤 永昌 永登 永靖 泾川 渭源 漳县 灵台 玉门 环县 瓜州 甘南 甘州 甘谷 白银 皋兰 礼县 秦安 秦州 积石山 红古 肃北 肃南 肃州 "
        "西和 西固 西峰 通渭 酒泉 金塔 金川 金昌 镇原 阿克塞 陇南 陇西 靖远 静宁 高台 麦积 *合水 *城关 *安宁 *安定 *清水 #宁夏 中卫 中宁 兴庆 利通 原州 吴忠 固原 大武口 平罗 彭阳 惠农 永宁 沙坡头 "
        "泾源 海原 灵武 盐池 石嘴山 红寺堡 西吉 西夏 贺兰 金凤 银川 隆德 青铜峡 *同心 ";
    return list;
}
inline string placeName(const string& z) {      // 读音特殊或有生僻字的单列
    static const std::unordered_map<string, string> O = [] { static const char* odd[][2] = {{"东莞", "Dongguan"}, {"东阿", "Dong'e"}, {"中牟", "Zhongmu"}, {"临朐", "Linqu"}, {"临洮", "Lintao"}, {"临潼", "Lintong"}, {"临澧", "Linli"}, {"临猗", "Linyi"}, {"临颍", "Linying"}, {"乐亭", "Laoting"}, {"乐清", "Yueqing"}, {"乐陵", "Laoling"}, {"井陉", "Jingxing"}, {"什邡", "Shifang"}, {"佛山", "Foshan"}, {"儋州", "Danzhou"}, {"兖州", "Yanzhou"}, {"六安", "Lu'an"}, {"勐海", "Menghai"}, {"勐腊", "Mengla"}, {"北碚", "Beibei"}, {"华蓥", "Huaying"}, {"单县", "Shanxian"}, {"南谯", "Nanqiao"}, {"古蔺", "Gulin"}, {"吴堡", "Wubu"}, {"哈尔滨", "Harbin"}, {"埇桥", "Yongqiao"}, {"大埔", "Dabu"}, {"大箐山", "Daqingshan"}, {"婺城", "Wucheng"}, {"婺源", "Wuyuan"}, {"宁蒗", "Ninglang"}, {"宕昌", "Tanchang"}, {"宝坻", "Baodi"}, {"尉氏", "Weishi"}, {"岐山", "Qishan"}, {"岑巩", "Cengong"}, {"岑溪", "Cenxi"}, {"岚县", "Lanxian"}, {"岚山", "Lanshan"}, {"岚皋", "Langao"}, {"岢岚", "Kelan"}, {"岫岩", "Xiuyan"}, {"岱山", "Daishan"}, {"岱岳", "Daiyue"}, {"岷县", "Minxian"}, {"峄城", "Yicheng"}, {"崂山", "Laoshan"}, {"崆峒", "Kongtong"}, {"嵩县", "Songxian"}, {"嵩明", "Songming"}, {"建邺", "Jianye"}, {"弋江", "Yijiang"}, {"弋阳", "Yiyang"}, {"弥勒", "Mile"}, {"攸县", "Youxian"}, {"新绛", "Xinjiang"}, {"旌德", "Jingde"}, {"旌阳", "Jingyang"}, {"无棣", "Wudi"}, {"曹妃甸", "Caofeidian"}, {"望谟", "Wangmo"}, {"枞阳", "Zongyang"}, {"柘城", "Zhecheng"}, {"柘荣", "Zherong"}, {"栾城", "Luancheng"}, {"栾川", "Luanchuan"}, {"桐梓", "Tongzi"}, {"桦南", "Huanan"}, {"桦川", "Huachuan"}, {"桦甸", "Huadian"}, {"梓潼", "Zitong"}, {"歙县", "Shexian"}, {"武陟", "Wuzhi"}, {"汨罗", "Miluo"}, {"汶上", "Wenshang"}, {"沐川", "Muchuan"}, {"泸县", "Luxian"}, {"泸州", "Luzhou"}, {"泸水", "Lushui"}, {"泸溪", "Luxi"}, {"泸西", "Luxi"}, {"洪洞", "Hongtong"}, {"洮北", "Taobei"}, {"洮南", "Taonan"}, {"浈江", "Zhenjiang"}, {"浉河", "Shihe"}, {"浏阳", "Liuyang"}, {"浚县", "Xunxian"}, {"浠水", "Xishui"}, {"涞水", "Laishui"}, {"涞源", "Laiyuan"}, {"涡阳", "Guoyang"}, {"淅川", "Xichuan"}, {"淇县", "Qixian"}, {"淇滨", "Qibin"}, {"深圳", "Shenzhen"}, {"渌口", "Lukou"}, {"渑池", "Mianchi"}, {"湄潭", "Meitan"}, {"湾沚", "Wanzhi"}, {"溆浦", "Xupu"}, {"溧水", "Lishui"}, {"溧阳", "Liyang"}, {"滕州", "Tengzhou"}, {"漾濞", "Yangbi"}, {"潢川", "Huangchuan"}, {"潼关", "Tongguan"}, {"潼南", "Tongnan"}, {"澧县", "Lixian"}, {"濂溪", "Lianxi"}, {"濠江", "Haojiang"}, {"灞桥", "Baqiao"}, {"灵璧", "Lingbi"}, {"牟平", "Muping"}, {"犍为", "Qianwei"}, {"猇亭", "Xiaoting"}, {"珙县", "Gongxian"}, {"珲春", "Hunchun"}, {"琅琊", "Langya"}, {"璧山", "Bishan"}, {"田家庵", "Tianjia'an"}, {"番禺", "Panyu"}, {"盱眙", "Xuyi"}, {"睢县", "Suixian"}, {"睢宁", "Suining"}, {"睢阳", "Suiyang"}, {"石阡", "Shiqian"}, {"砀山", "Dangshan"}, {"硚口", "Qiaokou"}, {"禅城", "Chancheng"}, {"秭归", "Zigui"}, {"穆棱", "Muling"}, {"筠连", "Junlian"}, {"綦江", "Qijiang"}, {"繁峙", "Fanshi"}, {"绛县", "Jiangxian"}, {"缙云", "Jinyun"}, {"耒阳", "Leiyang"}, {"芗城", "Xiangcheng"}, {"芙蓉", "Furong"}, {"芝罘", "Zhifu"}, {"芦淞", "Lusong"}, {"芷江", "Zhijiang"}, {"茄子河", "Qiezihe"}, {"茌平", "Chiping"}, {"荥经", "Yingjing"}, {"荥阳", "Xingyang"}, {"莘县", "Shenxian"}, {"蔚县", "Yuxian"}, {"蕲春", "Qichun"}, {"藁城", "Gaocheng"}, {"蚌埠", "Bengbu"}, {"蛟河", "Jiaohe"}, {"蠡县", "Lixian"}, {"覃塘", "Tantang"}, {"讷河", "Nehe"}, {"诏安", "Zhao'an"}, {"诸暨", "Zhuji"}, {"谯城", "Qiaocheng"}, {"邕宁", "Yongning"}, {"邗江", "Hanjiang"}, {"邛崃", "Qionglai"}, {"郏县", "Jiaxian"}, {"郓城", "Yuncheng"}, {"郫县", "Pixian"}, {"郫都", "Pidu"}, {"郯城", "Tancheng"}, {"郾城", "Yancheng"}, {"鄄城", "Juancheng"}, {"鄞县", "Yinxian"}, {"鄞州", "Yinzhou"}, {"鄠邑", "Huyi"}, {"鄢陵", "Yanling"}, {"醴陵", "Liling"}, {"铅山", "Yanshan"}, {"镇赉", "Zhenlai"}, {"长子", "Zhangzi"}, {"闵行", "Minhang"}, {"阆中", "Langzhong"}, {"陕州", "Shanzhou"}, {"隰县", "Xixian"}, {"颍上", "Yingshang"}, {"颍东", "Yingdong"}, {"颍州", "Yingzhou"}, {"颍泉", "Yingquan"}, {"香格里拉", "Shangri-La"}, {"驿城", "Yicheng"}, {"鲅鱼圈", "Bayuquan"}, {"鸠江", "Jiujiang"}, {"麒麟", "Qilin"}, {"麟游", "Linyou"}, {"黄陂", "Huangpi"}, {"黄骅", "Huanghua"}, {"黟县", "Yixian"}, {"齐齐哈尔", "Qiqihar"}, {"龙圩", "Longxu"}, {"龙泉驿", "Longquanyi"}, {"漯河", "Luohe"}, {"弓长岭", "Gongchangling"}, {"句容", "Jurong"}, {"丽水", "Lishui"}, {"台州", "Taizhou"}, {"阿城", "Acheng"}, {"柏乡", "Baixiang"}, {"天台", "Tiantai"}}; std::unordered_map<string, string> m; for (auto& x : odd) m[x[0]] = x[1]; return m; }();
    auto o = O.find(z); return o != O.end() ? o->second : of(z);
}
inline std::vector<Place> places(const string& s) {
    static const std::unordered_map<string, char> N = [] { std::unordered_map<string, char> m; for (const char* p = placeList(); *p;) { const char* q = strchr(p, ' '); bool w = *p == '*'; if (*p != '#') m[string(p + w, q)] = w; p = q + 1; } return m; }();
    auto han = [&](size_t i) { return i + 3 <= s.size() && (unsigned char)s[i] >= 0xE4 && (unsigned char)s[i] <= 0xE9; };
    auto at = [&](size_t i, std::initializer_list<const char*> l) { for (auto w : l) if (!s.compare(i, strlen(w), w)) return true; return false; };
    auto pre = [&](size_t i, std::initializer_list<const char*> l) { for (auto w : l) if (size_t n = strlen(w); i >= n && !s.compare(i - n, n, w)) return true; return false; };
    auto prov = [&](size_t i) { return pre(i, {"省", "河北", "山西", "辽宁", "吉林", "黑龙江", "江苏", "浙江", "安徽", "福建", "江西", "山东", "河南", "湖北", "湖南", "广东", "海南", "四川", "贵州", "云南", "陕西", "甘肃", "北京", "天津", "上海", "重庆", "广西", "宁夏", "自治区"}); };
    std::vector<Place> r; std::vector<Place> maybe;
    auto make = [&](size_t b, size_t e, size_t end, const char* kind) {
        string z = s.substr(b, e - b), p = placeName(z); if (p.empty()) return Place{0, 0, "", {}};
        if (z == "大兴安岭" || z == "小兴安岭") { bool g = z == "大兴安岭"; string t = string(g ? "Greater" : "Lesser") + " Khingan"; return Place{b, end, t + " Mountains", {t, string(g ? "Greater" : "Lesser") + " Hinggan", g ? "Da Hinggan" : "Xiao Hinggan", g ? "Daxing" : "Xiaoxing"}}; }
        Place x{b, end, p + kind, {p + kind, p}}; string q = p; for (size_t k; (k = q.find('\'')) != string::npos;) q.erase(k, 1); if (q != p) x.ok.push_back(q);
        if (p.size() > 6 && !p.compare(p.size() - 4, 4, "shan")) x.ok.push_back("Mount " + p.substr(0, p.size() - 4));
        if (z.size() == 6 && !z.compare(3, 3, "县") && p.size() > 4) x.to = p + " County", x.ok.push_back(p.substr(0, p.size() - 4) + " County");
        return x;
    };
    for (size_t i = 0; i + 6 <= s.size();) {
        if (!han(i)) { ++i; continue; } bool hit = false;
        for (size_t n : {12, 9, 6}) {
            if (i + n > s.size()) continue; auto it = N.find(s.substr(i, n)); if (it == N.end()) continue; size_t e = i + n; const char* kind = nullptr; size_t end = e; bool cue = prov(i) || pre(i, {"市", "州"});
            if (n == 6 && !s.compare(i + 3, 3, "县")) { if (at(e, {"级", "城", "域", "里", "乡", "内", "长"}) || !(cue || i == 0 || !han(i - 3) || !s.compare(i, 6, "沙县"))) continue; kind = ""; }
            else if (n == 12 && at(i + 3, {"兴安岭"})) kind = "";
            else if (at(e, {"县"}) && !at(e, {"县域"})) kind = " County", end = e + 3;
            else if (at(e, {"市"}) && !at(e, {"市场", "市售", "市面", "市民", "市级"})) kind = " City", end = e + 3;
            else if (at(e, {"区"}) && !at(e, {"区域", "区系", "区组", "区划", "区别", "区间", "区段"})) { bool ok = cue && !it->second; if (!ok && !it->second && !pre(e, {"山", "林", "湖", "城", "海", "地", "矿", "库", "水", "河", "江", "原", "川", "坡", "沙"})) ok = i < 3 || !han(i - 3) || pre(i, {"和", "与", "及", "在", "县", "区"}); if (pre(i, {"市"})) ok = true; if (!ok) continue; kind = " District", end = e + 3; }
            else { size_t z = s.find("自治", e); if (z != string::npos && z - e <= 27 && z > e + 5 && !s.compare(z - 3, 3, "族")) kind = "";
                else if (it->second) continue; else if (prov(i) || at(e, {"地区", "产区", "等地", "等县", "等市", "试验站", "试验基地", "试验区", "试验点", "试验田", "基地"}) || pre(i, {"科学院"})) kind = "";
                else { Place m = make(i, e, e, ""); if (m.end) maybe.push_back(m); hit = true; i = e; break; } }
            Place p = make(i, e, end, kind); if (p.end) { r.push_back(p); hit = true; i = end; break; }
        }
        if (!hit) i += 3;
    }
    // 与已确认的地名并列：河北张北、沽源、赤城
    for (bool more = true; more;) { more = false; for (auto& m : maybe) if (m.end) for (size_t k = 0; k < r.size(); ++k) { size_t a = std::min(m.end, r[k].end), b = std::max(m.beg, r[k].beg); if (b <= a || b - a > 3) continue; string g = s.substr(a, b - a); if (g != "、" && g != "," && g != "和" && g != "与" && g != "及") continue; r.push_back(m); m.end = 0; more = true; break; } }
    return r;
}
// 省份简称加方位：闽北 → northern Fujian
inline std::vector<Place> regions(const string& s) {
    static const char* pv[][2] = {{"冀", "Hebei"}, {"豫", "Henan"}, {"鲁", "Shandong"}, {"苏", "Jiangsu"}, {"皖", "Anhui"}, {"浙", "Zhejiang"}, {"闽", "Fujian"}, {"赣", "Jiangxi"}, {"湘", "Hunan"}, {"鄂", "Hubei"}, {"粤", "Guangdong"}, {"桂", "Guangxi"}, {"川", "Sichuan"}, {"黔", "Guizhou"}, {"滇", "Yunnan"}, {"陕", "Shaanxi"}, {"晋", "Shanxi"}, {"陇", "Gansu"}, {"辽", "Liaoning"}};
    static const char* dr[][2] = {{"东南", "southeast"}, {"东北", "northeast"}, {"西南", "southwest"}, {"西北", "northwest"}, {"中南", "south-central"}, {"中北", "north-central"}, {"北", "north"}, {"南", "south"}, {"东", "east"}, {"西", "west"}, {"中", "central"}};
    std::vector<Place> r; auto at = [&](size_t i, std::initializer_list<const char*> l) { for (auto w : l) if (!s.compare(i, strlen(w), w)) return true; return false; };
    for (size_t i = 0; i + 6 <= s.size(); ++i) for (auto& p : pv) if (!s.compare(i, 3, p[0])) {
        if (at(i, {"晋中", "陇南", "陇西", "辽中", "桂东", "川东北部", "鲁西黄牛", "川西獐牙菜", "滇南美登木", "川南马兜铃"}) && !at(i, {"桂东南", "陇西南"})) break;
        if (i >= 3 && (!s.compare(i - 3, 3, "四") || !s.compare(i - 3, 3, "江") || !s.compare(i - 3, 3, "汶") || !s.compare(i - 3, 3, "银") || !s.compare(i - 3, 3, "伊") || !s.compare(i - 3, 3, "紫") || !s.compare(i - 3, 3, "肉") || !s.compare(i - 3, 3, "临"))) break;
        for (auto& d : dr) if (!s.compare(i + 3, strlen(d[0]), d[0])) {
            size_t e = i + 3 + strlen(d[0]); if (at(e, {"部", "方", "县", "市", "区", "州", "土家", "路", "街", "镇", "乡", "大学", "学院"}) && !at(e, {"地区", "区域", "县区"})) break;
            string x = d[1], y = strchr(d[1], '-') || !strcmp(d[1], "central") ? x : x + "ern"; Place q{i, e, y + " " + p[1], {y + " " + p[1], x + " " + p[1], "the " + x + " of " + p[1], y + " part of " + p[1], y + " region of " + p[1], y + " area of " + p[1]}}; r.push_back(q); break; }
        break; }
    return r;
}
// 英文地名 → 中文：Fengqiu County, Henan → 封丘县。同音的按省份区分，区分不了就不管
inline std::vector<Place> placesEn(const string& s) {
    struct C { string zh; int pv; bool weak; };
    static const char* pn[][2] = {{"河北", "Hebei"}, {"山西", "Shanxi"}, {"辽宁", "Liaoning"}, {"吉林", "Jilin"}, {"黑龙江", "Heilongjiang"}, {"江苏", "Jiangsu"}, {"浙江", "Zhejiang"}, {"安徽", "Anhui"}, {"福建", "Fujian"}, {"江西", "Jiangxi"}, {"山东", "Shandong"}, {"河南", "Henan"}, {"湖北", "Hubei"}, {"湖南", "Hunan"}, {"广东", "Guangdong"}, {"广西", "Guangxi"}, {"海南", "Hainan"}, {"重庆", "Chongqing"}, {"四川", "Sichuan"}, {"贵州", "Guizhou"}, {"云南", "Yunnan"}, {"陕西", "Shaanxi"}, {"甘肃", "Gansu"}, {"宁夏", "Ningxia"}, {"北京", "Beijing"}, {"天津", "Tianjin"}, {"上海", "Shanghai"}};
    static const std::unordered_map<string, std::vector<C>> R = [] { std::unordered_map<string, std::vector<C>> m; int pv = -1; for (const char* p = placeList(); *p;) { const char* q = strchr(p, ' '); bool w = *p == '*'; string z(p + (w || *p == '#'), q); if (*p == '#') { pv = -1; for (int k = 0; k < (int)(sizeof pn / sizeof *pn); ++k) if (z == pn[k][0]) pv = k; } else { string t = placeName(z), l; for (char c : t) if (c != '\'') l += (char)(c | 32); if (l.size() > 3) m[l].push_back({z, pv, w}); if (z.size() == 6 && !z.compare(3, 3, "县") && l.size() > 6) m[l.substr(0, l.size() - 4)].push_back({z, pv, true}); } p = q + 1; } return m; }();
    std::vector<Place> r; auto al = [&](size_t i) { return i < s.size() && ((s[i] | 32) >= 'a' && (s[i] | 32) <= 'z'); }; auto up = [&](size_t i) { return i < s.size() && s[i] >= 'A' && s[i] <= 'Z'; };
    std::vector<std::pair<size_t, int>> pv; for (int k = 0; k < (int)(sizeof pn / sizeof *pn); ++k) for (size_t i = 0, n = strlen(pn[k][1]); (i = s.find(pn[k][1], i)) != string::npos; i += n) if (!(i && al(i - 1)) && !al(i + n)) pv.push_back({i, k});
    for (size_t i = 0; i < s.size();) {
        if (!up(i) || (i && (al(i - 1) || s[i - 1] == '-'))) { ++i; continue; } size_t j = i + 1; while (al(j) || (j < s.size() && s[j] == '\'' && al(j + 1) && al(j + 2))) ++j; size_t b = i; string l; bool ok = true; for (size_t k = b; k < j; ++k) { if (k > b && up(k)) ok = false; if (s[k] != '\'') l += (char)(s[k] | 32); } i = j; if (!ok) continue;
        auto it = R.find(l); if (it == R.end()) continue; static const char* sf[][2] = {{" County", "县"}, {" county", "县"}, {" City", "市"}, {" city", "市"}, {" District", "区"}, {" district", "区"}}; const char* z = nullptr; size_t e = j; for (auto& x : sf) if (size_t n = strlen(x[0]); !s.compare(j, n, x[0]) && !al(j + n)) { z = x[1]; e = j + n; break; }
        int prov = -1; size_t best = 90; for (auto& x : pv) { if (x.first == b) { prov = -2; break; } size_t d = x.first > b ? x.first - b : (b - x.first) + 30; if (d < best) best = d, prov = x.second; } if (prov == -2 || (prov < 0 && !z)) continue;
        string hit; int n = 0; for (auto& c : it->second) if ((prov < 0 || c.pv == prov) && (z || !c.weak) && c.zh != hit) hit = c.zh, ++n; if (n != 1) continue;
        string to = hit; if (z && hit.compare(hit.size() - 3, 3, "县")) to += z; r.push_back({b, e, to, {to, hit}});
    }
    return r;
}
} // namespace pinyin
