// 整段翻译命令行：textcli en|zh 模型 源词表 目标词表 术语库|- [反向模型 源词表 目标词表]  < 每行一段
// 环境变量 TH=线程 B=每批句数 DBG=1 显示候选 RAW=1 每行一句不再断句 W=fw,rev,flaw 权重
#include "../src/dict.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <chrono>
#include <array>
using namespace std;
static string rd(const string& p){ ifstream f(p,ios::binary); return string(istreambuf_iterator<char>(f),{}); }
struct M { string m,s,t; nmt::Translator tr; bool load(char**v){ m=rd(v[0]);s=rd(v[1]);t=rd(v[2]); return tr.model.load((const uint8_t*)m.data(),m.size())&&tr.src.load((const uint8_t*)s.data(),s.size())&&tr.trg.load((const uint8_t*)t.data(),t.size()); } };
int main(int c,char**v){
  static M a,b; bool zh=string(v[1])=="zh"; if(!a.load(v+2)||(c>6&&!b.load(v+6))){cerr<<"load fail\n";return 1;}
  text::Glossary g; bool G=string(v[5])!="-"; if(G)g.load(rd(v[5]),false); static Dict D; static string db; if(getenv("DICT")){db=rd(getenv("DICT")); if(D.load((const uint8_t*)db.data(),db.size()))g.dict=[](const string&w){int k=D.find(w);return k>=0?string(D.get(k).zh):string();};} text::Engine E{&a.tr,c>6&&!getenv("NOREV")?&b.tr:nullptr,!getenv("SMALL")};
  if(getenv("W"))sscanf(getenv("W"),"%lf,%lf,%lf",&text::weights().fw,&text::weights().rev,&text::weights().flaw);
  nmt::Team team(getenv("TH")?atoi(getenv("TH")):4); nmt::Team::cur()=&team; size_t B=getenv("B")?atoi(getenv("B")):6; auto t0=chrono::steady_clock::now(); size_t n=0; string l;
  if(getenv("AUDIT")){                        // 考核术语（不调用模型）：输入 原文\t直译；输出 F 术语 应译 改正后仍不对的直译 原文 | K 本来就对 | X 靠改正表改对
    while(getline(cin,l)){ size_t t=l.find('\t'); string s=text::trim(a.tr.src.normalize(l.substr(0,t))),d=text::fixZh(l.substr(t+1)); text::Doc kn; text::learnGenera(s,kn); vector<text::Glossary::Fix> fx; auto it=g.items(s,false,kn,&fx); string p=text::polish(s,l.substr(t+1),false,fx,kn.count("#plant"));
      for(auto&q:it){ string w=s.substr(q.beg,q.end-q.beg); bool k0=text::satisfied(q,d,"",false),k1=text::satisfied(q,p,"",false); string m; if(!k1){ vector<text::Item> one{q}; m=text::mask(s,one,{1},false,"X%d").text; } cout<<(k0?'K':k1?'X':'F')<<"\t"<<(q.name?1:0)<<"\t"<<w<<"\t"<<q.target<<"\t"<<(k0?"":p)<<"\t"<<(k0?"":s)<<"\t"<<m<<"\n"; } }
    return 0; }
  while(getline(cin,l)){ text::Doc known; if(zh)text::learnZh(l,known); else text::learnGenera(l,known); if(getenv("DBG"))for(auto&x:known.gloss)cerr<<"<"<<x.first<<" = "<<x.second<<">\n"; vector<string> s; if(getenv("RAW"))s.push_back(l); else for(auto&p:text::paragraphs(l))for(auto&x:text::sentences(p))s.push_back(x); n+=s.size();
   for(size_t i=0;i<s.size();i+=B)for(auto&x:text::translate(E,G?&g:nullptr,vector<string>(s.begin()+i,s.begin()+min(s.size(),i+B)),zh,known,getenv("DBG")?&cerr:nullptr))cout<<x<<"\n"; }
  cerr<<n<<" sentences "<<chrono::duration<double>(chrono::steady_clock::now()-t0).count()<<" s\n"; }
