#include "pinyin.hpp"
#include <iostream>
#include <map>
int main(){ std::string l; std::map<std::string,int> m; while(getline(std::cin,l)) for(auto&c:pinyin::places(l)) { size_t a=c.beg>=6?c.beg-6:0; ++m[l.substr(a,c.beg-a)+"["+l.substr(c.beg,c.end-c.beg)+"]"+l.substr(c.end,3)+"="+c.to]; } for(auto&x:m) std::cout<<x.first<<"×"<<x.second<<"  "; std::cout<<"\n"; }
