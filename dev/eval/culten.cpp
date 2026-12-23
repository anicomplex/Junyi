#include "pinyin.hpp"
#include <iostream>
#include <map>
int main(){ std::string l; std::map<std::string,int> m; while(getline(std::cin,l)) for(auto&c:pinyin::cultivarsEn(l)) ++m["["+l.substr(c.beg,c.end-c.beg)+"]"+l.substr(c.end,16)+" = "+c.to]; for(auto&x:m) std::cout<<x.first<<" ×"<<x.second<<"\n"; }
