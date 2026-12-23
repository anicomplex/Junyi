// itemtest zh|en 术语库 < 每行一篇；打印条目
#include "dict.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace std; static string rd(const string& p){ ifstream f(p,ios::binary); return string(istreambuf_iterator<char>(f),{}); }
int main(int c,char**v){ bool zh=string(v[1])=="zh"; text::Glossary g; g.load(rd(v[2]),false); static string db=rd("/home/user/MycoTrans/out/raw/dict.bin"); static Dict D; if(D.load((const uint8_t*)db.data(),db.size()))g.dict=[](const string&w){int k=D.find(w);return k>=0?string(D.get(k).zh):string();};
 string l; while(getline(cin,l)){ text::Doc d; if(zh)text::learnZh(l,d); else text::learnGenera(l,d); for(auto&x:d.gloss)cout<<"<"<<x.first<<" = "<<x.second<<"> "; d.insert(g.genera.begin(),g.genera.end()); cout<<"\n"; for(auto&p:text::paragraphs(l))for(auto&s0:text::sentences(p)){ string s=text::joinSup(zh?text::zhNorm(s0):text::tidy(s0)); vector<text::Glossary::Fix> fx; cout<<s<<"\n   "; for(auto&x:g.items(s,zh,d,&fx)){ cout<<"["<<s.substr(x.beg,x.end-x.beg)<<(x.name?"!":"")<<" → "<<x.target; if(x.ok.size()>1){ cout<<" |"; int k=0; for(auto&o:x.ok)if(o!=x.target&&k++<5)cout<<" "<<o<<";"; } cout<<"] "; } cout<<"\n"; } } }
