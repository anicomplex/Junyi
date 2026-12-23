import json,re
S='/tmp/claude-0/s/338965445000/scratchpad/'
G=json.load(open(S+'geo.json',encoding='utf8'))
drop='中沙群岛的岛礁及其海域 南沙群岛 五台山风景名胜 吉林中国新加坡食品 豫东综合物流产业聚集 郑州航空港经济综合实验 前郭尔罗斯 梅里斯达斡尔族 鹰手营子矿 峰峰矿 井陉矿 喀喇沁左翼 六枝特 瀍河回族 东部 南部 中部 工农 新区 天然 友谊 复兴 前锋 东方 二道 宏伟 公安 长江 国有 全国 光山 大观 大学 建设 中站 新市'.split()
names=[n for n in G['names'] if n not in drop]; weak=[n for n in G['weak'] if n not in drop]
odd=dict(G['odd'])
# 两边都有读音时以常规读音为准，只留确实特殊的
t=open(S+'pinyin.txt',encoding='utf8').read(); T={}; cur=''; han=False
for ch in t:
    if ch.isascii():
        if han: cur=''; han=False
        cur+=ch
    else: han=True; T[ch]=cur
real={'东莞','东阿','中牟','乐亭','乐清','乐陵','六安','单县','哈尔滨','大埔','尉氏','洪洞','浚县','涡阳','牟平','穆棱','繁峙','蔚县','蚌埠','铅山','长子','香格里拉','齐齐哈尔','吴堡','陕州','弥勒','佛山','茄子河'}
for n in list(odd):
    if all(c in T for c in n) and n not in real: del odd[n]
odd.update({'珲春':'Hunchun','崆峒':'Kongtong','宕昌':'Tanchang','漯河':'Luohe','龙圩':'Longxu','闵行':'Minhang','陕州':'Shanzhou','佛山':'Foshan','桂':'Gui','弓长岭':'Gongchangling','临潼':'Lintong','潼关':'Tongguan','犍为':'Qianwei','句容':'Jurong','丽水':'Lishui','台州':'Taizhou','番禺':'Panyu','阿城':'Acheng','盱眙':'Xuyi','柏乡':'Baixiang','天台':'Tiantai'}); odd.pop('桂')
odd={k:v for k,v in odd.items() if k in names or k in weak}
print(len(names),len(weak),len(odd)); print(' '.join(f'{k}={v}' for k,v in odd.items()))
PN={'11':'北京','12':'天津','13':'河北','14':'山西','21':'辽宁','22':'吉林','23':'黑龙江','31':'上海','32':'江苏','33':'浙江','34':'安徽','35':'福建','36':'江西','37':'山东','41':'河南','42':'湖北','43':'湖南','44':'广东','45':'广西','46':'海南','50':'重庆','51':'四川','52':'贵州','53':'云南','61':'陕西','62':'甘肃','64':'宁夏'}
names=[n for n in names if n not in ('连山',)]+['大兴安岭','小兴安岭','梅列','巴县']; PV=G['prov']; PV.update({'鸡公山':['41'],'大兴安岭':['23'],'小兴安岭':['23'],'梅列':['35'],'巴县':['50'],'浦口':PV.get('浦口',['32']),'六合':PV.get('六合',['32'])})
W=set(weak); g={}
for n in names+weak:
    for c in PV[n]: g.setdefault(c,[]).append(('*' if n in W else '')+n)
s=' '.join('#'+PN[c]+' '+' '.join(g[c]) for c in sorted(g)); print(len(s.encode()),len(g))
L=[]; w=''
for x in s.split(' '):
    if len(w)+len(x)>115: L.append(w); w=''
    w+=x+' '
L.append(w)
p='/home/user/MycoTrans/src/pinyin.hpp'; h=open(p,encoding='utf8').read()
k=h.index('// 省份简称加方位'); reg=h[k:h.rindex('} // namespace pinyin')]; reg=reg[:reg.index('// 英文地名')] if '// 英文地名' in reg else reg
if '// 地名' in h: h=h[:h.index('// 地名')]+'} // namespace pinyin\n'
code='''// 地名：县、市、区按拼音译（封丘县 → Fengqiu County），名单取自 Administrative-divisions-of-China（WTFPL）；带 * 的也是普通词，后面有“县/市”才算
struct Place { size_t beg, end; string to; std::vector<string> ok; };
inline const char* placeList() {
    static const char list[] =
NAMES;
    return list;
}
inline string placeName(const string& z) {      // 读音特殊或有生僻字的单列
    static const std::unordered_map<string, string> O = [] { static const char* odd[][2] = {ODD}; std::unordered_map<string, string> m; for (auto& x : odd) m[x[0]] = x[1]; return m; }();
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
        Place x{b, end, p + kind, {p + kind, p}}; string q = p; for (size_t k; (k = q.find('\\'')) != string::npos;) q.erase(k, 1); if (q != p) x.ok.push_back(q);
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
REGIONS// 英文地名 → 中文：Fengqiu County, Henan → 封丘县。同音的按省份区分，区分不了就不管
inline std::vector<Place> placesEn(const string& s) {
    struct C { string zh; int pv; bool weak; };
    static const char* pn[][2] = {{"河北", "Hebei"}, {"山西", "Shanxi"}, {"辽宁", "Liaoning"}, {"吉林", "Jilin"}, {"黑龙江", "Heilongjiang"}, {"江苏", "Jiangsu"}, {"浙江", "Zhejiang"}, {"安徽", "Anhui"}, {"福建", "Fujian"}, {"江西", "Jiangxi"}, {"山东", "Shandong"}, {"河南", "Henan"}, {"湖北", "Hubei"}, {"湖南", "Hunan"}, {"广东", "Guangdong"}, {"广西", "Guangxi"}, {"海南", "Hainan"}, {"重庆", "Chongqing"}, {"四川", "Sichuan"}, {"贵州", "Guizhou"}, {"云南", "Yunnan"}, {"陕西", "Shaanxi"}, {"甘肃", "Gansu"}, {"宁夏", "Ningxia"}, {"北京", "Beijing"}, {"天津", "Tianjin"}, {"上海", "Shanghai"}};
    static const std::unordered_map<string, std::vector<C>> R = [] { std::unordered_map<string, std::vector<C>> m; int pv = -1; for (const char* p = placeList(); *p;) { const char* q = strchr(p, ' '); bool w = *p == '*'; string z(p + (w || *p == '#'), q); if (*p == '#') { pv = -1; for (int k = 0; k < (int)(sizeof pn / sizeof *pn); ++k) if (z == pn[k][0]) pv = k; } else { string t = placeName(z), l; for (char c : t) if (c != '\\'') l += (char)(c | 32); if (l.size() > 3) m[l].push_back({z, pv, w}); if (z.size() == 6 && !z.compare(3, 3, "县") && l.size() > 6) m[l.substr(0, l.size() - 4)].push_back({z, pv, true}); } p = q + 1; } return m; }();
    std::vector<Place> r; auto al = [&](size_t i) { return i < s.size() && ((s[i] | 32) >= 'a' && (s[i] | 32) <= 'z'); }; auto up = [&](size_t i) { return i < s.size() && s[i] >= 'A' && s[i] <= 'Z'; };
    std::vector<std::pair<size_t, int>> pv; for (int k = 0; k < (int)(sizeof pn / sizeof *pn); ++k) for (size_t i = 0, n = strlen(pn[k][1]); (i = s.find(pn[k][1], i)) != string::npos; i += n) if (!(i && al(i - 1)) && !al(i + n)) pv.push_back({i, k});
    for (size_t i = 0; i < s.size();) {
        if (!up(i) || (i && (al(i - 1) || s[i - 1] == '-'))) { ++i; continue; } size_t j = i + 1; while (al(j) || (j < s.size() && s[j] == '\\'' && al(j + 1) && al(j + 2))) ++j; size_t b = i; string l; bool ok = true; for (size_t k = b; k < j; ++k) { if (k > b && up(k)) ok = false; if (s[k] != '\\'') l += (char)(s[k] | 32); } i = j; if (!ok) continue;
        auto it = R.find(l); if (it == R.end()) continue; static const char* sf[][2] = {{" County", "县"}, {" county", "县"}, {" City", "市"}, {" city", "市"}, {" District", "区"}, {" district", "区"}}; const char* z = nullptr; size_t e = j; for (auto& x : sf) if (size_t n = strlen(x[0]); !s.compare(j, n, x[0]) && !al(j + n)) { z = x[1]; e = j + n; break; }
        int prov = -1; size_t best = 90; for (auto& x : pv) { if (x.first == b) { prov = -2; break; } size_t d = x.first > b ? x.first - b : (b - x.first) + 30; if (d < best) best = d, prov = x.second; } if (prov == -2 || (prov < 0 && !z)) continue;
        string hit; int n = 0; for (auto& c : it->second) if ((prov < 0 || c.pv == prov) && (z || !c.weak) && c.zh != hit) hit = c.zh, ++n; if (n != 1) continue;
        string to = hit; if (z && hit.compare(hit.size() - 3, 3, "县")) to += z; r.push_back({b, e, to, {to, hit}});
    }
    return r;
}
} // namespace pinyin
'''.replace('ODD',', '.join('{"%s", "%s"}'%kv for kv in odd.items())).replace('NAMES','\n'.join('        "%s"'%x for x in L))
code=code.replace('REGIONS',reg); i=h.rindex('} // namespace pinyin'); h=h[:i]+code
if '#include <algorithm>' not in h: h=h.replace('#include <string>','#include <string>\n#include <algorithm>',1)
open(p,'w',encoding='utf8').write(h)
