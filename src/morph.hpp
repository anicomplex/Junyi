// 形态描述直译：分类学论文里的描述是“电报体”（没有谓语、逗号罗列特征），通用模型译不好，
// 但句式固定、用词有限，适合按规则逐段直译。整段都认得才用规则；认不全的分段仍交给翻译模型。
#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <cstring>
#include <functional>
namespace morph {
using std::string; using std::vector;
// 写法：英文=中文；多词用下划线连接。N 名词  A 形容词  C 颜色  D 副词/修饰  V 不带宾语的动词  O 带宾语的动词（^ 处填宾语）  P 介词  E 状语  Q 数量
static const char* const LEX[] = {
"N conidium=分生孢子 conidia=分生孢子 macroconidium=大型分生孢子 macroconidia=大型分生孢子 microconidium=小型分生孢子 microconidia=小型分生孢子 mesoconidia=中型分生孢子 ramoconidia=枝分生孢子 arthroconidia=节分生孢子 blastoconidia=芽生分生孢子 conidiophore=分生孢子梗 conidiogenous_cell=产孢细胞 conidiogenous_loci=产孢点 conidiogenous_locus=产孢点 hypha=菌丝 hyphae=菌丝 vegetative_hyphae=营养菌丝 aerial_hyphae=气生菌丝 generative_hyphae=生殖菌丝 skeletal_hyphae=骨架菌丝 mycelium=菌丝体 aerial_mycelium=气生菌丝体 ascospore=子囊孢子 basidiospore=担孢子 ascus=子囊 asci=子囊 basidium=担子 basidia=担子 basidiole=幼担子 chlamydospore=厚垣孢子 spore=孢子 apex=顶端 apices=顶端 base=基部 tip=尖端 end=末端 ends=两端 both_ends=两端 one_end=一端 middle=中部 middle_part=中部 upper_part=上部 lower_part=下部 basal_part=基部 centre=中央 center=中央 central_part=中央 edge=边缘 margin=边缘 surface=表面 side=侧面 sides=两侧 part=部分 region=区域 cell=细胞 basal_cell=基部细胞 apical_cell=顶端细胞 median_cell=中部细胞 terminal_cell=顶端细胞 wall=壁 wall_layer=壁层 walls=壁 cell_wall=细胞壁 layer=层 septum=隔膜 septa=隔膜 colony=菌落 colonies=菌落 reverse=背面 obverse=正面 culture=培养物 collarette=囊领 phialide=瓶梗 monophialide=单瓶梗 polyphialide=复瓶梗 annellide=环痕梗 hilum=脐 hila=脐 scar=痕 scars=痕 guttule=油滴 guttules=油滴 oil_droplet=油滴 droplet=液滴 exudate=渗出液 conidioma=分生孢子体 conidiomata=分生孢子体 pycnidium=分生孢子器 pycnidia=分生孢子器 acervuli=分生孢子盘 sporodochium=分生孢子座 sporodochia=分生孢子座 synnemata=孢梗束 ascoma=子囊果 ascomata=子囊果 perithecium=子囊壳 perithecia=子囊壳 apothecia=子囊盘 pseudothecia=假囊壳 cleistothecia=闭囊壳 basidiomata=担子果 basidioma=担子果 stroma=子座 stromata=子座 sclerotium=菌核 sclerotia=菌核 microsclerotia=微菌核 ostiole=孔口 peridium=包被 excipulum=囊盘被 hymenium=子实层 paraphysis=侧丝 paraphyses=侧丝 pseudoparaphyses=拟侧丝 periphyses=缘丝 hamathecium=囊间丝组织 cystidia=囊状体 cheilocystidia=褶缘囊状体 pleurocystidia=褶侧囊状体 caulocystidia=柄生囊状体 pileipellis=菌盖皮层 stipitipellis=菌柄皮层 pileus=菌盖 stipe=菌柄 lamellae=菌褶 context=菌肉 hymenophore=子实层体 sterigma=担子小梗 sterigmata=担子小梗 clamp_connection=锁状联合 clamp=锁状联合 seta=刚毛 setae=刚毛 hair=毛 hairs=毛 appendage=附属丝 appendages=附属丝 sheath=鞘 gelatinous_sheath=胶质鞘 mucilaginous_sheath=黏质鞘 stalk=柄 pedicel=小柄 foot_cell=足细胞 papilla=乳突 neck=颈部 pore=孔 germ_pore=芽孔 germ_slit=芽缝 chain=链 fascicle=簇 cluster=簇 clump=团 head=头状体 mass=团块 masses=团块 row=列 whorl=轮 group=群 bundle=束 coil=螺旋圈 patch=斑块 branch=分枝 branches=分枝 branching=分枝 pigment=色素 diffusible_pigment=可溶性色素 odour=气味 odor=气味 taste=味道 texture=质地 shape=形状 size=大小 colour=颜色 color=颜色 length=长度 width=宽度 warts=疣突 wart=疣突 spines=小刺 ridges=脊 ornamentation=纹饰 crystal=晶体 content=内含物 contents=内含物 periclinal_wall=平周壁 periclinal_thickening=平周加厚 apical_ring=顶环 ring=环 apical_chamber=顶室 ocular_chamber=眼室 frill=领状残片 denticle=小齿 denticles=小齿 substrate=基质 agar=琼脂 agar_surface=琼脂表面 leaf=叶片 leaves=叶片 host=寄主 host_tissue=寄主组织 rachis=产孢轴 germ_tube=芽管 appressorium=附着胞 appressoria=附着胞 haustoria=吸器 anastomoses=菌丝融合 pseudoparenchyma=拟薄壁组织 textura_angularis=角胞组织 textura_intricata=交错丝组织 textura_globulosa=球胞组织 textura_prismatica=矩胞组织 textura_epidermoidea=表层组织 textura_oblita=厚壁丝组织 cutis=平伏型皮层 trichoderm=毛皮型皮层 sporulation=产孢 sexual_morph=有性型 asexual_morph=无性型 holomorph=全型 teleomorph=有性型 anamorph=无性型 culture_characteristics=培养特征 diagnostic_features=识别特征 description=描述 etymology=词源 typus=模式 epidermis=表皮 cuticle=角质层 mouth_opening=开口 opening=开口 cavity=腔 locule=腔室 trama=菌髓 hymenophoral_trama=菌褶菌髓 species=种 malt_extract_agar=麦芽提取物琼脂 potato_dextrose_agar=马铃薯葡萄糖琼脂 oatmeal_agar=燕麦琼脂 potato_carrot_agar=马铃薯胡萝卜琼脂 water_agar=水琼脂 cornmeal_agar=玉米粉琼脂 synthetic_nutrient-poor_agar=合成低营养琼脂 iodine=碘液",
"N somatic_hyphae=营养菌丝 cushion=垫状体 pad=垫 papillae=乳突 stipes=菌柄 structure=结构 element=菌丝成分 extension=延伸部 proliferation=层出 septation=分隔 spore_print=孢子印 spore_mass=孢子团 conidial_mass=分生孢子团 conidial_masses=分生孢子团 slimy_mass=黏质团 slimy_heads=黏质头 slimy_head=黏质头 false_heads=假头状体 false_head=假头状体 parallel_rows=平行的行 daylight=日光 darkness=黑暗 light=光照 tissue=组织 bark=树皮 wood=木材 twig=小枝 stem=茎 root=根 axis=轴 tuft=丛 tufts=丛 ascus_apex=子囊顶端 basal_septum=基部隔膜 crystals=晶体 droplets=液滴 clusters=簇 conidiophores=分生孢子梗",
"A hyaline=无色透明 subhyaline=近无色 smooth=光滑 smooth-walled=壁光滑 rough=粗糙 rough-walled=壁粗糙 thin-walled=薄壁 thick-walled=厚壁 slightly_thick-walled=壁稍厚 septate=有隔膜 aseptate=无隔膜 non-septate=无隔膜 multiseptate=多隔膜 multi-septate=多隔膜 euseptate=具真隔膜 distoseptate=具离壁隔膜 unicellular=单细胞 one-celled=单细胞 cylindrical=圆柱形 cylindric=圆柱形 subcylindrical=近圆柱形 branched=分枝 unbranched=不分枝 solitary=单生 straight=直 curved=弯曲 flexuous=弯曲 sinuous=波状弯曲 geniculate=屈膝状 geniculate-sinuous=屈膝状弯曲 erect=直立 decumbent=匍匐 prostrate=平卧 terminal=顶生 intercalary=间生 lateral=侧生 apical=顶生 basal=基部 rounded=圆 round=圆形 truncate=平截 truncated=平截 subtruncate=近平截 obtuse=钝 subobtuse=近钝 acute=尖 subacute=近尖 blunt=钝 pointed=尖 clavate=棍棒形 subclavate=近棍棒形 obclavate=倒棍棒形 ellipsoid=椭圆形 ellipsoidal=椭圆形 elliptical=椭圆形 fusoid-ellipsoid=梭状椭圆形 fusoid-ellipsoidal=梭状椭圆形 globose=球形 spherical=球形 subglobose=近球形 ovoid=卵形 ovate=卵形 oval=卵圆形 obovoid=倒卵形 oblong=长圆形 pyriform=梨形 obpyriform=倒梨形 fusoid=梭形 fusiform=梭形 falcate=镰刀形 lunate=新月形 allantoid=腊肠形 reniform=肾形 filiform=丝状 filamentous=丝状 acicular=针形 subulate=锥形 conical=圆锥形 obconical=倒圆锥形 doliiform=桶形 ampulliform=安瓿形 lageniform=烧瓶形 flask-shaped=烧瓶形 cylindrical-clavate=圆柱状棍棒形 cylindro-clavate=圆柱状棍棒形 naviculate=舟形 navicular=舟形 limoniform=柠檬形 cuneiform=楔形 spathulate=匙形 capitate=头状 discoid=盘状 cupulate=杯状 pulvinate=垫状 setiform=刚毛状 foot-shaped=足形 foot-like=足状 hooked=钩状 papillate=具乳突 epapillate=无乳突 ostiolate=具孔口 stipitate=具柄 sessile=无柄 pedicellate=具小柄 guttulate=具油滴 multiguttulate=具多个油滴 eguttulate=无油滴 biguttulate=具两个油滴 uniguttulate=具一个油滴 verruculose=具细疣 verrucose=具疣 echinulate=具小刺 spinulose=具细刺 striate=具条纹 granular=颗粒状 reticulate=网状 roughened=粗糙 encrusted=具结壳 superficial=表生 immersed=埋生 semi-immersed=半埋生 erumpent=突破表皮 submerged=基内 internal=内生 external=外生 epiphyllous=叶面生 hypophyllous=叶背生 amphigenous=叶两面生 gregarious=群生 scattered=散生 confluent=汇合 aggregated=聚集 clustered=簇生 crowded=密集 discrete=离生 integrated=合生 separate=分离 caespitose=丛生 fasciculate=簇生 loose=疏松 dense=密集 sparse=稀疏 moderate=中等 abundant=丰富 numerous=多数 absent=缺 present=存在 inconspicuous=不明显 conspicuous=明显 distinct=明显 indistinct=不明显 prominent=突出 visible=可见 flat=平展 raised=隆起 folded=具皱褶 spreading=扩展 lobate=浅裂 lobed=浅裂 undulate=波状 entire=全缘 even=整齐 regular=规则 irregular=不规则 smooth_and_even=光滑整齐 circular=圆形 concentric=同心 zonate=具轮纹 dry=干燥 moist=湿润 slimy=黏滑 mucoid=黏液状 gelatinous=胶质 velvety=绒状 cottony=棉絮状 floccose=絮状 woolly=羊毛状 fluffy=蓬松 powdery=粉状 felty=毡状 thickened=加厚 unthickened=不加厚 darkened=变暗 not_darkened=不变暗 thick=厚 thin=薄 wide=宽 narrow=狭窄 broad=宽 long=长 short=短 large=大 small=小 minute=微小 simple=简单 swollen=膨大 inflated=膨大 constricted=缢缩 flattened=扁平 elongated=伸长 elongate=伸长 tapered=渐细 attenuated=渐细 narrowed=变窄 flared=外展 refractive=折光 pigmented=有色 unpigmented=无色 phialidic=瓶梗式 monophialidic=单瓶梗式 polyphialidic=多瓶梗式 annellidic=环痕式 enteroblastic=内壁芽生式 holoblastic=全壁芽生式 monoblastic=单芽生式 polyblastic=多芽生式 sympodial=合轴式 percurrent=及顶层出 determinate=有限生长 indeterminate=无限生长 rhexolytic=断裂式 schizolytic=分裂式 catenate=链生 catenulate=链生 acropetal=向顶 basipetal=向基 verticillate=轮生 penicillate=帚状 mononematous=单生 synnematous=束状 macronematous=粗大 semi-macronematous=半粗大 micronematous=细小 dimorphic=二型 denticulate=具小齿 subdenticulate=近具小齿 lenticular=透镜形 isodiametric=等径 pseudoparenchymatous=拟薄壁组织状 multiloculate=多腔室 multilocular=多腔室 unilocular=单腔室 uniloculate=单腔室 bitunicate=双囊壁 unitunicate=单囊壁 fissitunicate=裂囊壁 evanescent=易消解 persistent=宿存 uniseriate=单列 biseriate=双列 multiseriate=多列 fasciculate=成束 overlapping=重叠 overlapping_uniseriate=重叠单列 partially_overlapping=部分重叠 amyloid=淀粉质 inamyloid=非淀粉质 non-amyloid=非淀粉质 dextrinoid=类糊精质 cyanophilous=嗜蓝 fertile=可育 sterile=不育 mature=成熟 immature=未成熟 young=幼嫩 old=老熟 single=单个 aerial=气生 vegetative=营养 central=中央 median=中部 marginal=边缘 basal=基部 outer=外侧 inner=内侧 upper=上部 lower=下部 primary=初生 secondary=次生 variable=多变 similar=相似 conidial=分生孢子 sparsely_branched=稀疏分枝 dichotomously_branched=二叉分枝 profusely_branched=大量分枝 parallel=平行 interwoven=交织 intertwined=交织 compact=致密 persistent=宿存 asymmetrical=不对称 symmetrical=对称 inequilateral=不等边 dorsiventrally_curved=背腹弯曲 equilateral=等边 oblique=偏斜 obliquely_uniseriate=斜单列 transverse=横向 longitudinal=纵向 well-developed=发育良好 poorly_developed=发育不良 undeveloped=未发育 smooth-_and_thin-walled=壁光滑且薄 multicellular=多细胞 sympodially_proliferating=合轴式层出 percurrently_proliferating=及顶层出 transversely_septate=具横隔膜 umbilicate=脐状 umbonate=脐突状 convex=凸 concave=凹 depressed=凹陷 plano-convex=平凸 free=离生 adnate=直生 sulcate=具沟纹 fibrillose=具纤毛 squamulose=具小鳞片 glabrous=光滑无毛 indistinct=不明显 homogeneous=均匀 uniform=一致 fertile=可育 mild=温和 indistinctive=不明显",
"C brown=褐色 white=白色 whitish=白色 off-white=灰白色 black=黑色 blackish=黑色 grey=灰色 gray=灰色 greyish=淡灰色 grayish=淡灰色 yellow=黄色 yellowish=淡黄色 orange=橙色 red=红色 reddish=淡红色 pink=粉红色 pinkish=淡粉色 purple=紫色 violet=紫罗兰色 green=绿色 greenish=淡绿色 blue=蓝色 bluish=淡蓝色 brownish=淡褐色 olivaceous=橄榄色 olive=橄榄色 cream=乳白色 creamy=乳白色 buff=浅黄褐色 luteous=深黄色 saffron=藏红花色 sienna=赭黄色 umber=棕土色 ochreous=赭色 ochraceous=赭色 cinnamon=肉桂色 chestnut=栗色 rust=锈色 vinaceous=葡萄酒色 isabelline=灰黄褐色 hazel=榛色 fuscous=暗褐色 salmon=鲑肉色 golden=金黄色 rosy=玫瑰色 dirty_white=污白色 pale_brown=浅褐色 dark_brown=深褐色 medium_brown=中等褐色 mouse_grey=鼠灰色 smoke_grey=烟灰色 iron-grey=铁灰色 iron_grey=铁灰色 yellow-brown=黄褐色 red-brown=红褐色 grey-brown=灰褐色 olive-brown=橄榄褐色 golden-brown=金褐色 fawn=浅黄褐色 colourless=无色 colorless=无色 concolorous=同色 concolourous=同色 transparent=透明 translucent=半透明",
"D slightly=稍 pale=浅 light=浅 dark=深 bright=鲜 deep=深 medium=中等 very=极 more_or_less=大体 somewhat=稍 almost=几乎 nearly=近 not=不 rarely=很少 seldom=很少 sometimes=有时 occasionally=偶 often=常 frequently=常 usually=通常 mostly=大多 commonly=通常 generally=一般 typically=典型地 mainly=主要 predominantly=主要 always=总是 initially=初期 at_first=初期 first=初 later=后 finally=最终 broadly=宽 narrowly=狭 finely=细 densely=密 sparsely=稀疏 loosely=疏松 strongly=强烈 weakly=弱 distinctly=明显 clearly=明显 conspicuously=明显 inconspicuously=不明显 irregularly=不规则 regularly=规则 gently=轻微 minutely=微细 moderately=中度 poorly=不良 well=良好 abruptly=骤然 gradually=逐渐 bluntly=钝 acutely=尖锐 obtusely=钝 laterally=侧面 apically=顶端 basally=基部 medianly=中部 centrally=中央 terminally=顶端 directly=直接 singly=单个 closely=紧密 thinly=薄 thickly=厚 partly=部分 partially=部分 prominently=显著 obconically=倒圆锥状 sympodially=合轴式 percurrently=及顶 verticillately=轮状 dichotomously=二叉状 dorsiventrally=背腹 widely=宽 less=较少 only=仅 also=也 then=随后 sub=近 radially=辐射状 abundantly=大量 profusely=大量 copiously=大量 asymmetrically=不对称 obliquely=斜 uniformly=均匀 evenly=均匀 readily=易 easily=易 markedly=显著 still=仍",
"V arising=产生 formed=形成 produced=产生 borne=着生 developing=发育 developed=发育 arranged=排列 emerging=伸出 occurring=出现 growing=生长 tapering=渐细 originating=发生 attached=附着 grouped=聚集 aggregating=聚集 proliferating=层出 terminating=终止 connected=相连 embedded=埋生 fused=融合 widening=变宽 narrowing=变窄 anastomosing=相互融合 collapsing=塌陷 sporulating=产孢 cohering=黏聚 packed=排列 found=见 widest=最宽 staining=染色 seceding=脱离",
"O consisting_of=由^组成 composed_of=由^组成 made_up_of=由^组成 comprised_of=由^组成 comprising=包含^ including=包括^ producing=产生^ bearing=着生^ forming=形成^ becoming=变为^ turning=变为^ remaining=保持^ giving_rise_to=产生^ reaching=达^ covering=覆盖^ reduced_to=退化为^ covered_with=被^覆盖 covered_by=被^覆盖 surrounded_by=被^包围 enclosed_by=被^包裹 enclosed_in=被^包裹 lined_with=内衬^ lined_by=内衬^ containing=含^ filled_with=充满^ lacking=无^ having=具^ showing=显示^ exuding=渗出^ intermingled_with=与^混生 separated_by=被^隔开 delimited_by=以^为界 terminating_in=末端为^ ending_in=末端为^ aggregating_in=聚集成^ aggregated_in=聚集成^ clustered_in=聚集成^ arranged_in=排列成^ cohering_in=黏聚成^ formed_in=形成^ grouped_in=聚集成^ borne_in=着生成^ similar_to=与^相似 excluding=不含^ merging_into=并入^",
"P with=with without=without at=at near=near in=in on=on from=from towards=towards toward=towards by=by above=above below=below beneath=below under=below among=among between=between within=within inside=within along=along through=through around=around throughout=throughout via=through over=above into=into per=per",
"E when_mature=成熟时 at_maturity=成熟时 when_young=幼时 when_immature=未成熟时 when_old=老熟时 with_age=老熟后 in_age=老熟后 when_dry=干燥时 when_fresh=新鲜时 in_culture=培养时 in_vitro=离体培养时 in_vivo=在活体上 in_section=切面观 in_surface_view=表面观 in_side_view=侧面观 in_front_view=正面观 in_face_view=正面观 from_above=俯视 in_the_dark=黑暗下 in_darkness=黑暗下 in_part=部分 in_Melzer's_reagent=在Melzer试剂中 in_KOH=在KOH中 in_water=在水中 at_both_ends=两端 at_each_end=两端 on_both_ends=两端 at_one_end=一端 at_the_base=基部 at_base=基部 at_the_apex=顶端 at_apex=顶端 at_septa=隔膜处 at_the_septa=隔膜处 at_septum=隔膜处 at_the_septum=隔膜处 at_the_tip=尖端 at_the_middle=中部 in_the_middle=中部 at_the_centre=中央 in_the_centre=中央 at_the_center=中央 in_the_center=中央 at_the_margin=边缘 overnight=过夜",
"N loci=产孢点 locus=产孢点 scars=痕 tips=尖端 lumen=腔 inner_cavity=内腔 conidiomatal_cavity=分生孢子体腔 conidiomatal_wall=分生孢子体壁 pycnidial_wall=分生孢子器壁 ascomatal_wall=子囊果壁 perithecial_wall=子囊壳壁 peridial_wall=包被壁 conidial_body=分生孢子体部 swelling=膨大部 propagules=繁殖体 spermatia=性孢子 crozier=产囊丝钩 apiculus=小尖 rhizoids=假根 vesicles=顶囊 vesicle=顶囊 metulae=梗基 bottom=底部 top=顶部 outline=轮廓 body=体部 apical_beak=顶喙 beak=喙 ectal_excipulum=外囊盘被 medullary_excipulum=盘下层 subhymenium=亚子实层 gleba=产孢组织 transition=过渡 Melzer's_reagent=Melzer试剂 stromatic_tissue=子座组织 patches=斑块 pairs=对 tufts=丛 areas=区域 angles=角 crystals=晶体 annellations=环痕 basal_appendage=基部附属丝 apical_appendage=顶端附属丝 central_cell=中央细胞 apical_cells=顶端细胞 basal_cells=基部细胞 types=类型 presence=存在 branchlet=小枝 stipe_extension=柄延伸部 clavate_vesicle=棍棒形顶囊 malt=麦芽 yeast=酵母 yeast_cells=酵母状细胞 conidiogenous_apparatus=产孢结构 suprapellis=上表皮层 subpellis=下表皮层 honey=蜂蜜 production=产量 formation=形成 levels=层 level=层 projections=突起 lobes=裂片 lobe=裂片 warts=疣突 epispore=外孢壁 perispore=周壁 ornament=纹饰 stipe_base=菌柄基部 cap=菌盖 gills=菌褶 volva=菌托 annulus=菌环 flesh=菌肉",
"A hyphal=菌丝状 sporodochial=座生 pycnidial=器生 perithecial=子囊壳状 penicillate=帚状 sigmoid=S形 paler=较浅 darker=较深 wider=较宽 narrower=较窄 shorter=较短 longer=较长 larger=较大 smaller=较小 thinner=较薄 tuberculate=具瘤突 warty=具疣 polar=极生 bipolar=两极生 angular=具角 slender=细长 slight=轻微 vertical=垂直 muriform=砖格状 muriformly_septate=具砖格状隔膜 subcapitate=近头状 subcircular=近圆形 roundish=近圆形 subspherical=近球形 obovate=倒卵形 cylindric-clavate=圆柱状棍棒形 oblong-elliptic=长圆椭圆形 oblong-ellipsoid=长圆椭圆形 wedge-shaped=楔形 claviform=棍棒形 bulbous=球茎状 saccate=囊状 subfusoid=近梭形 amygdaliform=杏仁形 subamygdaliform=近杏仁形 urniform=坛形 ventricose=腹鼓状 utriform=囊状 plane=平展 diffuse=弥散 elevated=隆起 ascending=上升 divergent=叉开 shiny=有光泽 dull=无光泽 fragile=脆 solid=实心 hollow=中空 open=开口 crystalline=晶体状 coloured=有色 colored=有色 ornamented=具纹饰 twisted=扭曲 stromatic=子座状 non-stromatic=无子座 non-papillate=无乳突 non-flared=不外展 flaring=外展 differentiated=分化 undifferentiated=未分化 intercalary_and_terminal=间生和顶生 monomitic=单系菌丝 dimitic=二系菌丝 trimitic=三系菌丝 intracellular=胞内 intercellular=胞间 extracellular=胞外 gelatinised=胶质化 gelatinized=胶质化 enlarged=膨大 rare=罕见 weak=弱 faint=模糊 pronounced=显著 slightly_constricted=稍缢缩 apiculate=具小尖 mucronate=具短尖 rostrate=具喙 crenulate=具细圆齿 crenate=具圆齿 fimbriate=流苏状 filamentous=丝状 rhizoid=假根状 radially_folded=具辐射状皱褶 sectored=具扇区 continuous=连续 flat-tipped=平顶 euamyloid=淀粉质 hemiamyloid=半淀粉质 funnel-shaped=漏斗形 cup-shaped=杯形 ring-shaped=环形 bell-shaped=钟形 barrel-shaped=桶形 pear-shaped=梨形 club-shaped=棍棒形 spindle-shaped=梭形 kidney-shaped=肾形 lemon-shaped=柠檬形 sickle-shaped=镰刀形 egg-shaped=卵形 thread-like=线状 spine-like=刺状 finger-like=指状 yeast-like=酵母状 subhymenial=亚子实层 dome-shaped=穹顶形 tapering=渐细 undulating=波状 septated=有隔膜 biconic=双锥形 bicellular=双细胞 bi-celled=双细胞 two-celled=双细胞 smooth-edged=边缘光滑 fluffy_to_cottony=蓬松至棉絮状 cotton-like=棉絮状 cottony-white=棉白色 colony-forming=形成菌落",
"C sepia=乌贼墨色 purplish=淡紫色 purplish-brown=紫褐色 orange-brown=橙褐色 yellowish-brown=黄褐色 greyish-brown=灰褐色 reddish-brown=红褐色 greenish-brown=绿褐色 grey-green=灰绿色 greyish-green=灰绿色 greyish-white=灰白色 grey-white=灰白色 yellowish-white=黄白色 creamy-white=乳白色 white-grey=灰白色 ivory=象牙白色 lilac=淡紫色 lavender=淡紫色 honey-coloured=蜜色 straw-coloured=稻草色 beige=米色 tan=棕褐色 apricot=杏黄色 rose=玫瑰色 coral=珊瑚色 blood-red=血红色 scarlet=猩红色 mouse-grey=鼠灰色 pale_yellow=浅黄色",
"D nor=也不 tightly=紧密 sparingly=稀疏 mildly=轻微 faintly=轻微 externally=外侧 internally=内侧 morphologically=形态上 coarsely=粗 spirally=螺旋状 half=半 exceptionally=极少 predominantly=主要 constantly=始终 randomly=随机 both=均 equally=同等 heavily=重度 simply=简单 freely=自由 rapidly=迅速 slowly=缓慢 vertically=垂直 horizontally=水平 longitudinally=纵向 transversely=横向 rather=较 deeply=深 shallowly=浅 at_times=有时 at_first=初期 in_part=部分 becoming_later=后变为",
"V protruding=突出 dissolving=溶解 appearing=出现 released=释放 germinating=萌发 enclosed=包被 intermingled=混生 intermixed=混生 detached=脱落 present=存在 deliquescing=消解",
"O lining=衬于^内侧 becoming=变为^ derived_from=来自^ encased_in=被^包裹 embedded_in=埋于^中 surrounding=包围^ supporting=支撑^ ending_with=末端具^ characterised_by=特征为^ characterized_by=特征为^ covering_entire=覆盖整个^ giving_off=产生^ extending_to=延伸至^ extending_above=伸出^之上 extending_beyond=伸出^之外 increasing=增加^ exceeding=超过^ tapering_to=渐细至^ tapering_towards=向^渐细 narrowing_towards=向^变窄 widening_towards=向^变宽 growing_on=生于^上 differing_from=不同于^",
"E in_mass=成堆时 en_masse=成堆时 in_outline=轮廓 in_transverse_section=横切面 in_vertical_section=纵切面 in_cross_section=横切面 in_squash_mount=压片中 at_first=初期 at_centre=中央 at_the_ends=两端 at_ends=两端 at_the_apices=顶端 at_tip=尖端 at_the_edge=边缘 at_the_basal_septum=基部隔膜处 at_the_top=顶部 at_the_bottom=底部 when_viewed_from_above=俯视 in_length=长 under_near-ultraviolet_light=近紫外光下 at_the_junction=连接处",
"Q one=一个 two=两个 three=三个 four=四个 five=五个 six=六个 eight=八个 several=几个 many=许多 few=少数 a_few=几个 some=一些 numerous=众多 multiple=多个 each=每个 all=所有 both=两个 most=大多数 various=各种 more=更多",
"A biverticillate=双轮生 monoverticillate=单轮生 terverticillate=三轮生 quaterverticillate=四轮生 asymmetric=不对称 symmetric=对称 acervular=分生孢子盘状 pseudothecial=假囊壳状 apothecial=子囊盘状 monochasial=单歧分枝 sunken=凹陷 wavy=波状 setose=具刚毛 rugulose=微皱 moniliform=念珠状 nodulose=具小瘤 pruinose=被粉霜 repent=匍匐 creeping=匍匐 clamped=具锁状联合 obclavate-cylindrical=倒棍棒状圆柱形 oblong-ellipsoidal=长圆状椭圆形 elongate-ampulliform=长安瓿形 cymbiform=舟形 non-dextrinoid=非糊精质 acrogenous=顶生 agglutinated=胶着 protuberant=突出 diverticulate=具叉状突起 hyphae-like=菌丝状 chlamydospore-like=厚垣孢子状 T-shaped=T形 t-shaped=T形 broad-cylindric=宽圆柱形 sinuous-geniculate=屈膝状弯曲 cellular=细胞状 interascal=子囊间 pimple-like=丘疹状 wing-like=翅状 cylindrocarpon-like=柱孢霉状 acremonium-like=枝顶孢状 bent=弯曲 stellate=星状 verruculose-reticulate=具疣网状",
"C brownish-yellow=褐黄色 green-brown=绿褐色 olive-green=橄榄绿色 pale-brown=浅褐色 dark-brown=深褐色",
"N squamules=小鳞片 gemmae=芽孢 paracystidia=侧生小囊状体 basidiocarps=担子果 basidiocarp=担子果 sphaerocytes=球状胞 lactiferous_hyphae=乳汁菌丝 secession=脱离 centrum=中心组织 chlamydoconidia=厚垣分生孢子 striations=条纹 lipid_droplets=脂滴 oil_droplets=油滴 oil_drops=油滴 ostiolar_neck=孔口颈 pegs=小梗 parietal_cells=壁细胞 apothecium=子囊盘",
"D conically=圆锥形 holoblastically=全壁芽生式 enteroblastically=内壁芽生式 relatively=较 double=双",
"V disarticulating=断裂 darkening=变深 breaking=断开"};
struct Lex { std::unordered_map<string, std::pair<char, string>> m; Lex() { for (auto l : LEX) { string s = l; char t = s[0]; size_t i = 2; while (i < s.size()) { size_t e = s.find(' ', i); if (e == string::npos) e = s.size(); size_t q = s.find('=', i); string k = s.substr(i, q - i); for (auto& c : k) if (c == '_') c = ' '; m.emplace(k, std::make_pair(t, s.substr(q + 1, e - q - 1))); i = e + 1; } } } };
inline const Lex& lex() { static Lex l; return l; }

struct Tok { char t; string zh, en; size_t b, e; };
inline bool dg(char c) { return c >= '0' && c <= '9'; }
inline bool al(char c) { return (c | 32) >= 'a' && (c | 32) <= 'z'; }
inline bool starts(const string& s, size_t i, const char* p) { return s.compare(i, strlen(p), p) == 0; }
inline bool endsWith(const string& s, const char* p) { size_t n = strlen(p); return s.size() >= n && !s.compare(s.size() - n, n, p); }

// noun(片段) 供外部补充名词（学名、培养基代号、术语库），认得就给出译名和长度
using Noun = std::function<size_t(const string&, size_t, string&)>;
struct Desc {
    const string& s; const Noun& noun; vector<Tok> t; size_t p = 0; bool finite = false;
    Desc(const string& s, const Noun& n) : s(s), noun(n) {}
    // 数字串：(8–)10–12(–13) × 1–1.5
    size_t num(size_t i) const {
        size_t j = i, last = i; int d = 0; bool any = false;
        while (j < s.size()) {
            char c = s[j]; if (dg(c)) { any = true; ++j; if (!d) last = j; continue; }
            if (c == '(') { size_t q = j + 1; while (q < s.size() && (s[q] == '-' || starts(s, q, "–") || starts(s, q, "−") || s[q] == ' ' || s[q] == '~')) q += s[q] == '-' || s[q] == ' ' || s[q] == '~' ? 1 : 3; if (q >= s.size() || !dg(s[q])) break; ++d; ++j; continue; }
            if (c == ')') { if (!d) break; --d; ++j; if (!d) last = j; continue; }
            if (c == '.' && j + 1 < s.size() && dg(s[j + 1])) { ++j; continue; }
            if (c == '-' || c == ' ' || c == '/' || c == '~') { ++j; continue; }
            if (starts(s, j, "–") || starts(s, j, "−")) { j += 3; continue; } if (starts(s, j, "×") || starts(s, j, "±")) { j += 2; continue; }
            if (c == 'x' && j && s[j - 1] == ' ' && j + 1 < s.size() && s[j + 1] == ' ') { ++j; continue; }
            // 数字中间夹着单位：10–12 µm × 3 µm
            if (any && !d && (starts(s, j, "μm ×") || starts(s, j, "µm ×"))) { j += 3; continue; }
            break;
        }
        return any && !d ? last : any ? last : i;
    }
    bool eat(size_t& j, const char* w) const { size_t q = j; while (q < s.size() && s[q] == ' ') ++q; size_t n = strlen(w); if (s.compare(q, n, w)) return false; if (al(w[n - 1]) && q + n < s.size() && al(s[q + n])) return false; j = q + n; return true; }
    void add(char k, const string& zh, size_t b, size_t e) { t.push_back({k, zh, s.substr(b, e - b), b, e}); }
    static string low(string x) { for (auto& c : x) if (c >= 'A' && c <= 'Z') c |= 32; return x; }
    const std::pair<char, string>* find(const string& w) const {
        auto& m = lex().m; auto i = m.find(w); if (i != m.end()) return &i->second; string l = low(w); i = m.find(l); if (i != m.end()) return &i->second;
        if (l.size() > 4 && l.back() == 's') { i = m.find(l.substr(0, l.size() - 1)); if (i != m.end() && (i->second.first == 'N')) return &i->second; }
        return nullptr;
    }
    void lexAll() {
        for (size_t i = 0; i < s.size();) {
            char c = s[i]; if (c == ' ') { ++i; continue; }
            if (c == ',' || c == ';' || c == ':') { add(c == ',' ? ',' : ';', c == ',' ? "，" : c == ';' ? "；" : "：", i, i + 1); ++i; continue; }
            if (c == '.' ) { bool end = i + 1 >= s.size() || s[i + 1] == ' '; if (end) { add('.', "。", i, i + 1); ++i; continue; } }
            if (starts(s, i, "av. ")) { size_t j = i + 4; bool sd = starts(s, j, "± SD "); if (sd) j += 6; if (starts(s, j, "= ")) j += 2; if (j < s.size() && dg(s[j])) { size_t k = num(j); string n = s.substr(j, k - j); if (eat(k, "μm")) n += " μm"; add('M', (sd ? "平均值±标准差 " : "平均 ") + n, i, k); i = k; continue; } }
            if (dg(c) || (c == '(' && num(i) > i)) {
                size_t j = num(i), b = i; string n = s.substr(i, j - i); 
                // 3-septate / 0–3-septate / 0- or 1-septate / 8-spored
                size_t k = j; if (k < s.size() && s[k] == '-') { ++k; string pre = n; size_t q = k; if (starts(s, q, " or ") || starts(s, q, " to ")) { size_t a = q + 4, e = num(a); if (e > a && e < s.size() && s[e] == '-') pre += (s[q + 1] == 'o' ? "或" : "至") + s.substr(a, e - a), k = e + 1; }
                    static const char* suf[][2] = {{"septate", "个隔膜"}, {"spored", "个孢子"}, {"celled", "个细胞"}, {"guttulate", "个油滴"}, {"layered", "层"}, {"seriate", "列"}, {"loculate", "个腔室"}, {"walled", "层壁"}, {"branched", "个分枝"}};
                    bool hit = false; for (auto& x : suf) if (starts(s, k, x[0]) && !(k + strlen(x[0]) < s.size() && al(s[k + strlen(x[0])]))) { add('A', "具" + pre + x[1], b, k + strlen(x[0])); i = k + strlen(x[0]); hit = true; break; } if (hit) continue; }
                string u; k = j; static const char* us[] = {"μm", "µm", "mm", "cm", "nm", "%"}; for (auto x : us) if (eat(k, x)) { u = strcmp(x, "%") ? string(" ") + x : x; if (starts(u, 0, " µ")) u = " μm"; break; }
                if (u.empty()) {
                    if (eat(k, "°C") || eat(k, "℃")) { add('E', n + " °C下", b, k); if (t.size() > 1 && t[t.size() - 2].t == 'P' && t[t.size() - 2].en == "at") { t.erase(t.end() - 2); } i = k; continue; }
                    const char* tm = eat(k, "wks") || eat(k, "wk") || eat(k, "weeks") || eat(k, "week") ? "周" : eat(k, "days") || eat(k, "day") || eat(k, "d") ? "天" : eat(k, "months") || eat(k, "month") || eat(k, "mo") ? "个月" : eat(k, "hours") || eat(k, "h") ? "小时" : nullptr;
                    if (tm) { if (t.size() && t.back().en == "after") { size_t bb = t.back().b; t.pop_back(); add('E', n + tm + "后", bb, k); } else if (t.size() && t.back().en == "in") { size_t bb = t.back().b; t.pop_back(); add('E', n + tm + "内", bb, k); } else add('?', "", b, k); i = k; continue; }
                }
                string dim; if (!u.empty()) { if (k + 1 < s.size() && s[k] == '.') ++k; static const char* ds[][2] = {{"in diameter", "直径"}, {"in diam", "直径"}, {"diameter", "直径"}, {"diam", "直径"}, {"in length", "长"}, {"in width", "宽"}, {"in height", "高"}, {"wide", "宽"}, {"broad", "宽"}, {"long", "长"}, {"thick", "厚"}, {"tall", "高"}, {"high", "高"}, {"deep", "深"}}; for (auto& x : ds) if (eat(k, x[0])) { dim = x[1]; if (dim == "直径" && k < s.size() && s[k] == '.' && k + 1 < s.size()) ++k; break; } }
                bool up = t.size() && t.back().t == 'U'; size_t bb = b; if (up) bb = t.back().b, t.pop_back();
                string sp = dim.empty() ? "" : dim; add('M', sp + (up ? (dim.empty() ? "可达" : "达") : "") + n + u, bb, k); i = k; continue;
            }
            if (c == '(' || c == '[') {
                size_t e = s.find(c == '(' ? ')' : ']', i); int d = 0; for (size_t q = i; q < s.size(); ++q) { if (s[q] == c) ++d; if (s[q] == (c == '(' ? ')' : ']') && !--d) { e = q; break; } }
                if (e == string::npos) { add('?', "", i, s.size()); return; }
                string in = s.substr(i + 1, e - i - 1), o; bool plain = in.size() < 60 && in.find(' ') == string::npos;
                size_t w = 0; if (starts(in, 0, "av. ± SD = ") || starts(in, 0, "av. ± SD ")) o = "平均值±标准差 = " + in.substr(starts(in, 0, "av. ± SD = ") ? 12 : 10), w = 1; else if (starts(in, 0, "av. = ")) o = "平均 " + in.substr(6), w = 1; else if (starts(in, 0, "av. ")) o = "平均 " + in.substr(4), w = 1; else if (starts(in, 0, "mean = ")) o = "平均 " + in.substr(7), w = 1; else if (starts(in, 0, "average ")) o = "平均 " + in.substr(8), w = 1; else if (starts(in, 0, "n = ") || plain) o = in, w = 1;
                if (w) for (size_t q = 0; q < o.size(); ++q) if (al(o[q]) && (q + 3 < o.size()) && al(o[q + 1]) && al(o[q + 2]) && al(o[q + 3]) && !plain) { w = 0; break; }
                if (!w) { Desc sub(in, noun); o = sub.all(); w = !o.empty(); if (o.size() > 3 && endsWith(o, "。")) o.erase(o.size() - 3); }
                add(w ? 'L' : '?', "（" + o + "）", i, e + 1); i = e + 1; continue;
            }
            if (starts(s, i, "—") || (starts(s, i, "–") && i && s[i - 1] == ' ')) { add(';', "：", i, i + 3); i += 3; continue; }
            if (!al(c)) { size_t j = i + 1; while (j < s.size() && (s[j] & 0xC0) == 0x80) ++j; add('?', "", i, j); i = j; continue; }
            // 词组（最长 4 词）→ 单词
            auto wend = [&](size_t a) { while (a < s.size() && (al(s[a]) || dg(s[a]) || s[a] == '\'' || (s[a] == '-' && a + 1 < s.size() && al(s[a + 1])) || (s[a] & 0x80 && !starts(s, a, "–") && !starts(s, a, "×")))) ++a; return a; };
            size_t e1 = wend(i), be = 0; const std::pair<char, string>* best = nullptr; size_t e = e1;
            for (int w = 0; w < 4 && e > i; ++w) { auto f = find(s.substr(i, e - i)); if (f) best = f, be = e; if (e >= s.size() || s[e] != ' ' || e + 1 >= s.size() || !al(s[e + 1])) break; e = wend(e + 1); }
            string w = low(s.substr(i, e1 - i));
            if (!best && w.compare(0, 4, "sub-") == 0) { best = find(w.substr(4)); if (best && best->first == 'A') { add('A', "近" + best->second, i, e1); i = e1; continue; } best = nullptr; }
            if (w == "a" || w == "an" || w == "the" || w == "its" || w == "their" || w == "itself") { if (!best || be == e1) { i = e1; continue; } }
            if (w == "up" && starts(s, e1, " to ")) { size_t j = e1 + 4; if (j < s.size() && (dg(s[j]) || s[j] == '(')) { add('U', "", i, j); i = j; continue; } }
            string z; size_t nl = noun(s, i, z); if (nl && i + nl > be) { add('N', z, i, i + nl); i += nl; continue; }
            if (best) { if (best->first == 'A' && be == e1 && t.size() && t.back().t == 'D' && t.back().zh == "不" && best->second.compare(0, 6, "具") == 0) {} add(best->first, best->second, i, be); if (best->first == 'P') t.back().en = best->second; i = be; continue; }
            char k = w == "and" || w == "&" ? '&' : w == "or" ? '|' : w == "to" ? 'T' : w == "of" ? 'G' : w == "but" ? 'B' : w == "is" || w == "are" || w == "was" || w == "were" ? 'S' : w == "after" ? 'P' : 0;
            if (k == 'S') finite = true; if (!k && (w == "has" || w == "have" || w == "had" || w == "which" || w == "that" || w == "be" || w == "been" || w == "can" || w == "may" || w == "we" || w == "this" || w == "these")) finite = true;
            add(k ? k : '?', "", i, e1); i = e1;
        }
    }
    bool is(char c, size_t k = 0) const { return p + k < t.size() && t[p + k].t == c; }
    bool isA(size_t k = 0) const { return is('A', k) || is('C', k); }
    static void chop(string& a, const char* z) { size_t n = strlen(z); if (a.size() > n && !a.compare(a.size() - n, n, z)) a.erase(a.size() - n); }
    string unit(bool* col = nullptr) {
        size_t b = p; string d; while (is('D')) d += t[p++].zh;
        if (isA()) {
            bool c = is('C'); string a = t[p++].zh; while (c && is('C')) { chop(a, "色"); if (starts(a, 0, "淡")) a.erase(0, 3); a += t[p++].zh; } if (col) *col = c;
            if (d == "不" && starts(a, 0, "具")) d = "不"; if (d == "中等" && !c) { p = b; return ""; }
            if (a == "直" && is('T')) a = "笔直"; if (starts(d, 0, "很少") && a.size() <= 6 && a != "分枝") return d + a; return d + a;
        }
        if (p == b + 1 && !is('V') && !is('O')) { const string& e = t[b].en; string l = low(e); if (l == "pale" || l == "light") return "浅色"; if (l == "dark") return "深色"; }
        p = b; return "";
    }
    string ap() {
        bool c = false; string a = unit(&c); if (a.empty()) return a;
        while (true) {
            size_t b = p; const char* j; if (is(',') && (is('|', 1) || is('&', 1))) ++p; if (is('T')) j = "至"; else if (is('|')) j = "或"; else if (is('&')) j = "且"; else if (is('B')) j = "但"; else { p = b; break; }
            ++p; bool c2 = false; string x = unit(&c2); if (x.empty() || is('N') || ((is('D') || isA()) && !is(','))) { if (x.empty() || !(is('N') && !strcmp(j, "至"))) { if (x.empty() || is('N')) { p = b; break; } } }
            if (c && c2 && !strcmp(j, "且")) j = "和"; a += j + x;
        }
        return a;
    }
    // 名词短语；cross 为真时修饰语可以跨逗号（hyaline, smooth, septate hyphae）
    string np(bool cross) {
        size_t b = p; vector<string> mod; string q;
        while (true) {
            if (is('Q')) { q += t[p++].zh; if (is('|') && is('Q', 1)) { chop(q, "个"); q += "或" + t[p + 1].zh; p += 2; } continue; }
            string a; if (is('M')) a = t[p++].zh; else a = ap(); if (a.empty()) break; mod.push_back(a); if (is('N')) break;
            if (cross && is(',')) { size_t k = p; ++p; if (is('&')) ++p; if (isA() || is('D') || is('M')) continue; p = k; break; }
            if (is('&') && (isA(1) || is('D', 1) || is('M', 1))) { ++p; continue; }
        }
        if (!is('N')) { p = b; return ""; }
        string n; while (is('N') && !(n.size() > 1 && al(n.back()) && (t[p].zh == "表面" || t[p].zh == "背面" || t[p].zh == "菌落"))) { string z = t[p++].zh; if (!n.empty() && al(n.back()) && al(z[0])) n += ' '; n += z; }
        string m; for (size_t i = 0; i < mod.size(); ++i) m += (i ? "、" : "") + mod[i]; if (!m.empty() && !(mod.size() == 1 && endsWith(m, "生"))) m += "的"; n = q + m + n;
        while (n.size() < 6 && al(n[0]) && is(',') && is('N', 1) && al(t[p + 1].zh[0])) n += "、" + t[p + 1].zh, p += 2;      // MEA, PDA and OA
        while (is('G')) { size_t k = p++; string x = np(false); if (x.empty()) { p = k; break; } n = x + "的" + n; }
        if (is('L')) n += t[p++].zh;
        if (n.size() < 24 && al(n.back()) && is('&') && is('N', 1) && al(t[p + 1].zh[0])) { n += "和" + t[p + 1].zh; p += 2; }
        if (is('&') || is('|')) { size_t k = p; const char* j = is('&') ? "和" : "或"; ++p; string x = np(cross); if (x.empty()) x = np(false); if (x.empty()) p = k; else n += j + x; }
        return n;
    }
    string anyNp() { size_t b = p; string n = np(true); if (n.empty()) { p = b; n = np(false); } return n; }
    // 介词短语：pre 放在谓语前，post 放在谓语后
    bool pp(string& pre, string& post) {
        if (!is('P')) return false; size_t b = p; string e = t[p++].en; string n;
        if (e == "in" && is('N')) { static const char* g[] = {"链", "簇", "团", "头状体", "团块", "列", "轮", "群", "束", "丛", "黏质头", "假头状体", "黏质团", "行"}; (void)g; }
        n = anyNp(); if (n.empty()) { p = b; return false; }
        if (e == "with") post += "具" + n; else if (e == "without") post += "无" + n;
        else if (e == "in") { static const char* g[] = {"链", "簇", "团", "头状体", "团块", "列", "轮", "群", "束", "丛", "黏质头", "行"}; bool h = false; for (auto x : g) h = h || endsWith(n, x); if (h) post += "成" + n; else pre += "在" + n + "中"; }
        else if (e == "on") pre += "在" + n + (endsWith(n, "上") || endsWith(n, "面") ? "" : "上"); else if (e == "at") pre += "在" + n + "处"; else if (e == "near") pre += "近" + n + "处"; else if (e == "from") pre += "从" + n; else if (e == "towards") pre += "向" + n;
        else if (e == "by") pre += "由" + n; else if (e == "above") pre += "在" + n + "上方"; else if (e == "below") pre += "在" + n + "下方"; else if (e == "among" || e == "between") pre += "在" + n + "之间"; else if (e == "within") pre += "在" + n + "内"; else if (e == "along") pre += "沿" + n; else if (e == "through") pre += "通过" + n; else if (e == "around") pre += "在" + n + "周围"; else if (e == "throughout") pre += "在整个" + n + "中"; else { p = b; return false; }
        return true;
    }
    bool stop() const { return p >= t.size() || is(',') || is(';') || is('.'); }
    // 一个分段；不能整段认出来时返回空串
    string clause() {
        string o = np(false); bool subj = !o.empty(), be = false; if (!subj && is('T')) return ""; string pend;
        if (!subj && is('P')) { size_t b = p; string pre, post; if (pp(pre, post) && post.empty() && is('N')) { o = pre + "，" + np(false); subj = true; } else p = b; }      // On MEA surface …
        while (!stop()) {
            string pre, post, h; if (is('S')) { ++p; be = true; continue; }
            if (is('L')) { o += t[p++].zh; continue; } if (is('&') && (is('P', 1) || is('O', 1) || is('V', 1) || is('D', 1) || isA(1) || is('M', 1))) { ++p; if (!o.empty() && !endsWith(o, "，")) o += "，"; continue; } if (is('B')) { ++p; o += "，但"; continue; }
            if (is('E')) { pend += t[p++].zh; if (stop()) { o += pend; pend.clear(); } continue; }
            if (is('P')) { size_t b = p; if (!pp(pre, post)) { p = b; return ""; } if (!pre.empty() && stop()) { o += pre; continue; } pend += pre; o += post; continue; }
            size_t b = p; string d; while (is('D')) d += t[p++].zh;
            if (is('O')) {
                string v = t[p++].zh; size_t c = p; bool list = v.find("组成") != string::npos; string x; if (is('M')) { x = t[p++].zh; if (!stop() && !is('E') && !is('P') && !is('L')) p = c, x = ""; } if (x.empty()) { x = list ? anyNp() : np(false); } if (x.empty()) { p = c; x = anyNp(); } if (x.empty()) { p = c; x = ap(); } if (x.empty()) return "";
                size_t k = v.find('^'); if (starts(v, 0, "达") && (starts(x, 0, "直径") || starts(x, 0, "长") || starts(x, 0, "宽"))) { size_t n = starts(x, 0, "直径") ? 6 : 3; v = x.substr(0, n) + (starts(x, n, "达") ? "" : "达") + x.substr(n); } else v = v.substr(0, k) + x + v.substr(k + 1); h = d + v;
            } else if (is('V')) { string v = t[p++].zh; while (is('D')) d += t[p++].zh; h = d + v; }
            else { p = b; if (is('M')) h = (be || (subj && o.size() && b == 1) ? (starts(t[p].zh, 0, "直径") || starts(t[p].zh, 0, "长") || starts(t[p].zh, 0, "宽") || starts(t[p].zh, 0, "高") || starts(t[p].zh, 0, "厚") ? "" : "大小") : string()) + t[p].zh, ++p; else { h = ap(); if (h.empty()) return ""; if (is('N')) return ""; } }
            while (is('P') || is('E')) { if (is('E')) { pre += t[p++].zh; continue; } if (!pp(pre, post)) return ""; }
            if (is('T')) { // 从…到…：tapering to a point 等，认作分段失败
                return ""; }
            if (!o.empty() && !post.empty() && h.empty()) o += post; else o += pend + pre + h + (post.empty() ? "" : (starts(post, 0, "成") ? "" : "，") + post); pend.clear();
            if (!stop() && !is('L') && !is('B') && !is('S') && !is('&') && !is('E') && !is('P')) { if (is('M') || is('V') || is('O') || is('D') || isA()) { o += "，"; continue; } return ""; }
        }
        return o + pend;
    }
    // 全部认得时的整句译文（给括号里的内容用）
    string all() { lexAll(); string o; p = 0; while (p < t.size()) { if (is(',') || is(';') || is('.')) { o += t[p++].zh; if (is('&')) ++p; else if (is('|')) ++p, o += "或"; continue; } string c = clause(); if (c.empty() || !stop()) return ""; o += c; } return o; }
};
struct Part { string zh, en; };                    // zh 为空表示要交给模型翻译的原文片段
inline bool describe(const string& s, const Noun& noun, vector<Part>& out, int minN = 2) {
    if (s.size() < 24 || (s.find(',') == string::npos && s.find(" hyaline") == string::npos)) return false; string norm = s; for (size_t i; (i = norm.find("\xC2\xAD")) != string::npos;) norm.erase(i, 2);
    for (const char* w : {"walled", "shaped"}) for (const char* cj : {"- and ", "- or ", "- to "}) for (size_t i = 0; (i = norm.find(cj, i)) != string::npos; i += 5) { size_t n = strlen(cj), e = i + n; while (e < norm.size() && (al(norm[e]) || norm[e] == '-')) ++e; string tail = string("-") + w; if (endsWith(norm.substr(i + n, e - i - n), tail.c_str())) norm.replace(i, 1, tail); }
    Desc d(norm, noun); d.lexAll(); size_t known = 0, total = 0, fail = 0; int n = 0; for (auto& x : d.t) if (x.t == 'A' || x.t == 'C' || x.t == 'M') ++n; if (n < minN) return false;
    auto text = [&](const string& z) { if (!out.empty() && !out.back().zh.empty()) out.back().zh += z; else out.push_back({z, ""}); };
    while (d.p < d.t.size()) {
        if (d.is(',') || d.is(';') || d.is('.')) { text(d.t[d.p++].zh); if (d.is('&')) ++d.p; else if (d.is('|')) ++d.p, text("或"); continue; }
        size_t b = d.p; string c = d.clause(); if (c.empty() || !d.stop()) {
            d.p = b; while (!d.stop()) ++d.p; if (d.p == b) return false; ++fail; size_t x = d.t[b].b, y = d.t[d.p - 1].e; total += y - x; string en = norm.substr(x, y - x);
            if (out.size() > 1 && out.back().zh == "，" && !out[out.size() - 2].en.empty()) { out.pop_back(); out.back().en += ", " + en; } else out.push_back({"", en});
        } else { size_t l = d.t[d.p - 1].e - d.t[b].b; known += l, total += l; text(c); }
    }
    return total && (d.finite ? !fail : known >= total * 0.5);
}
} // namespace morph
