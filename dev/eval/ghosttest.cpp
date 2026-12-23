#include "dict.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace std; static string rd(const string& p){ ifstream f(p,ios::binary); return string(istreambuf_iterator<char>(f),{}); }
int main(int c,char**v){ text::Glossary g; g.load(rd(v[1]),false); static string db=rd("/home/user/MycoTrans/out/raw/dict.bin"); static Dict D; if(D.load((const uint8_t*)db.data(),db.size()))g.dict=[](const string&w){int k=D.find(w);return k>=0?string(D.get(k).zh):string();}; string l; size_t n=0,k=0; while(getline(cin,l)){ size_t t=l.find('\t'),t2=l.find('\t',t+1); string s=text::zhNorm(l.substr(0,t)),o=l.substr(t+1,t2-t-1); text::Doc d; text::learnZh(s,d); static_cast<unordered_map<string,int>&>(d).insert(g.genera.begin(),g.genera.end()); vector<text::Glossary::Fix> fx; auto it=g.items(s,true,d,&fx); auto r=text::ghostNames(s,o,it,&d,&g); ++n; if(r.size()){ ++k; cout<<"["; for(auto&x:r)cout<<x.name<<(x.half?"(种名无据)":"")<<"; "; cout<<"] "<<s.substr(0,150)<<"\n"; } } cerr<<n<<" 句, 有无依据学名 "<<k<<"\n"; }
