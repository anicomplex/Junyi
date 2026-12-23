#include "text.hpp"
#include <iostream>
int main(){ std::string l; while(getline(std::cin,l)) std::cout<<text::joinSup(text::tidy(text::symbolFont(l)))<<"\n"; }
