// mk en|zh 源词表 词库 直译文件 阶段 ：1 输出“= 整理好的直译”或“M 占位原文”；2 读取占位译文还原
#include "/home/user/MycoTrans/src/dict.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace std;
static string rd(const string& p){ ifstream f(p,ios::binary); return string(istreambuf_iterator<char>(f),{}); }
int main(int c,char**v){
  bool zh=string(v[1])=="zh"; static string sp=rd(v[2]); static nmt::Spm s; s.load((const uint8_t*)sp.data(),sp.size()); text::Glossary g; g.load(rd(v[3]),false);
  static Dict D; static string db=rd("/home/user/MycoTrans/out/raw/dict.bin"); if(D.load((const uint8_t*)db.data(),db.size()))g.dict=[](const string&w){int k=D.find(w);return k>=0?string(D.get(k).zh):string();};
  ifstream src(v[4]),dir(v[5]),mt; bool two=c>6; if(two)mt.open(v[6]); string l,d,m;
  while(getline(src,l)&&getline(dir,d)){ if(two)getline(mt,m); text::Doc k; if(zh)text::learnZh(l,k); else text::learnGenera(l,k); string n=text::trim(s.normalize(l)); vector<text::Glossary::Fix> fx; auto it=g.items(n,zh,k,&fx);
    bool pl=k.count("#plant")>0,fu=k.count("#fungi")>0; string p=text::polish(n,d,zh,fx,pl,fu),lp=text::lower(p); vector<char> use(it.size(),0); bool any=false; for(size_t i=0;i<it.size();++i)if(!text::satisfied(it[i],p,zh?lp:string(),zh))use[i]=any=true;
    if(!any){ cout<<(two?"":"= ")<<p<<"\n"; continue; } auto mk=text::mask(n,it,use,zh,"X%d"); if(!two){ cout<<"M "<<mk.text<<"\n"; continue; }
    string r=text::unmask(mk,m,true); if(!r.empty())r=text::polish(n,r,zh,fx,pl,fu); cout<<r<<"\n"; } }
