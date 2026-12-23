#include "text.hpp"
#include <iostream>
int main(int c,char**v){ std::string l; int d=-1; while(getline(std::cin,l)){ if(c>1)std::cout<<"== "<<++d<<"\n"; for(auto&p:text::paragraphs(l))for(auto&s:text::sentences(p))std::cout<<s<<"\n"; } }
