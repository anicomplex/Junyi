#include "text.hpp"
#include <iostream>
int main(){ std::string a,b; while(getline(std::cin,a)&&getline(std::cin,b)) std::cout<<b<<"\n → "<<text::polish(a,b,true)<<"\n"; }
