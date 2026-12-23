// 输入每行一句中文；输出词库没有覆盖的连续汉字片段（遇到已收条目断开）
#include "dict.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace std; static string rd(const string& p){ ifstream f(p,ios::binary); return string(istreambuf_iterator<char>(f),{}); }
int main(int c,char**v){ text::Glossary g; g.load(rd(v[1]),false); string l; while(getline(cin,l)){ string s=text::zhNorm(l); auto h=g.scan(s,true); size_t at=0; string o; for(auto&x:h){ if(x.beg>at)o+=s.substr(at,x.beg-at); o+="|"; at=x.end; } o+=s.substr(at); cout<<o<<"\n"; } }
