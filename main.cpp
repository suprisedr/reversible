#include <iostream>
#include "lexer.h"
#include "parser.h"
#include "interpreter.h"
// backend output is optional
#include "backend.h"
#include <fstream>

int main(int argc, char* argv[]) {
    bool dump = false;
    if (argc < 2) {
        std::cerr << "Usage: reversible <source file>\n";
        return 1;
    }
    std::string filename;
    if (argc >= 2) {
        filename = argv[1];
    }
    if (argc >= 3 && std::string(argv[2]) == "--dump") {
        dump = true;
    }
    std::string code;
    {
        std::ifstream f(filename);
        if (!f) {
            std::cerr << "Cannot open " << filename << "\n";
            return 1;
        }
        code.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    }

    auto tokens = Lexer::tokenize(code);
    ASTNodePtr ast = Parser::parse(tokens);
    if (dump) {
        #include "backend.h" // include locally to call
        Backend::dumpCircuit(ast);
    } else {
        Interpreter interp;
        interp.execute(ast);
    }
    return 0;
}