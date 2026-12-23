// 引擎命令行：nmtcli 模型 源词表 目标词表 < 每行一句    环境变量 TH=线程数 DOT=sse2|avx2|vnni512|vnni N=候选数 B=每批句数
#include "../src/nmt.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <chrono>
using namespace std;
static string rd(const string& p){ ifstream f(p,ios::binary); return string(istreambuf_iterator<char>(f),{}); }
int main(int,char**v){
  static string m=rd(v[1]),s=rd(v[2]),t=rd(v[3]); nmt::Translator tr;
  if(!tr.model.load((const uint8_t*)m.data(),m.size())||!tr.src.load((const uint8_t*)s.data(),s.size())||!tr.trg.load((const uint8_t*)t.data(),t.size())){cerr<<"load fail\n";return 1;}
  if(getenv("DOT"))nmt::kern()=nmt::pick(getenv("DOT")); cerr<<nmt::kern().name<<" ";
  int n=getenv("N")?atoi(getenv("N")):1; nmt::Team team(getenv("TH")?atoi(getenv("TH")):1); nmt::Team::cur()=&team;
  int B=getenv("B")?atoi(getenv("B")):1; vector<string> L; string l; while(getline(cin,l))L.push_back(l); auto a=chrono::steady_clock::now();
  for(size_t i=0;i<L.size();i+=B) for(auto&r:tr.batch(vector<string>(L.begin()+i,L.begin()+min(L.size(),i+B)),n)){ for(auto&x:r){ if(n>1)cout<<x.score<<"\t"; cout<<x.text<<"\n"; } if(n>1)cout<<"\n"; }
  cerr<<"total "<<chrono::duration<double>(chrono::steady_clock::now()-a).count()<<" s\n"; }
