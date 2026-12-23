#include "../src/dict.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <chrono>
using namespace std; static string rd(const string& p){ ifstream f(p,ios::binary); return string(istreambuf_iterator<char>(f),{}); }
int main(int c,char**v){ static string b=rd(v[1]); Dict d; if(!d.load((const uint8_t*)b.data(),b.size()))return 1; text::Glossary g; g.load(rd(v[2]),false);
 for(int i=3;i<c;++i){ auto t0=chrono::steady_clock::now(); string w=v[i]; cout<<"== "<<w<<"\n";
  if(text::isChinese(w)){ for(auto x:d.zhFind(w))cout<<d.word(x)<<", "; cout<<"\n~ "; for(auto&x:d.zhPrefix(w,8))cout<<x<<" "; }
  else { int k=d.find(w),l=d.lemma(w),q=g.find(w); if(k>=0)cout<<d.get(k).zh<<"\n"; if(l>=0)cout<<"lemma "<<d.word(l)<<"\n"; if(q>=0)cout<<"★"<<g.e[q].zh<<"\n"; for(auto x:d.prefix(w,8))cout<<d.word(x)<<", "; if(k<0&&l<0&&q<0){cout<<"\nfuzzy: ";for(auto&x:d.fuzzy(w,g,6))cout<<x<<", ";} }
  cout<<"\n"<<chrono::duration<double,milli>(chrono::steady_clock::now()-t0).count()<<" ms\n"; } }
