#include "pinyin.hpp"
#include <iostream>
#include <map>
int main(){ std::string l; std::map<std::string,int> m; while(getline(std::cin,l)) for(auto&c:pinyin::placesEn(l)) { ++m["["+l.substr(c.beg,c.end-c.beg)+"]"+l.substr(c.end,20)+" = "+c.to]; } for(auto&x:m) std::cout<<x.first<<" ×"<<x.second<<"\n"; }
