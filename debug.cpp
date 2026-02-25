#include <iostream>
#include "lexer.h"
#include <fstream>
#include <iterator>
int main(){
    std::ifstream f("pattern_test.rev");
    std::string code((std::istreambuf_iterator<char>(f)),{});
    auto tokens = Lexer::tokenize(code);
    for(auto &t: tokens){
        std::cout<<"Token("<<int(t.type)<<","<<t.text<<")\n";
    }
    return 0;
}