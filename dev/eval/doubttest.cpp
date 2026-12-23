// doubttest zh|en 术语库 原文(每行一篇) 译文(== i 分篇, 每行一句)
#include "dict.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace std; static string rd(const string& p){ ifstream f(p,ios::binary); return string(istreambuf_iterator<char>(f),{}); }
int main(int c,char**v){ bool zh=string(v[1])=="zh"; text::Glossary g; g.load(rd(v[2]),false); static string db=rd("/home/user/MycoTrans/out/raw/dict.bin"); static Dict D; if(D.load((const uint8_t*)db.data(),db.size()))g.dict=[](const string&w){int k=D.find(w);return k>=0?string(D.get(k).zh):string();};
 ifstream a(v[3]),b(v[4]); string s,o; size_t n=0,k=0; vector<string> S,O; vector<int> D0; int d=-1; while(getline(a,s)&&getline(b,o)){ if(s.rfind("== ",0)==0){ ++d; continue; } S.push_back(s); O.push_back(o); D0.push_back(d); }
 vector<text::Doc> K(d+1); { vector<string> t(d+1); for(size_t i=0;i<S.size();++i)t[D0[i]]+=S[i]+(zh?"":" "); for(int i=0;i<=d;++i){ if(zh)text::learnZh(t[i],K[i]); else text::learnGenera(t[i],K[i]); } }
 for(size_t i=0;i<S.size();++i){ ++n; auto r=text::doubts(g,S[i],O[i],zh,K[D0[i]]); if(r.empty())continue; ++k; cout<<"#"<<n; for(auto&x:r)cout<<" "<<x.kind<<x.text<<";"; cout<<"\n  "<<S[i]<<"\n  "<<O[i]<<"\n"; } cerr<<n<<" 句，提示 "<<k<<" 句\n"; }
