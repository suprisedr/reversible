#pragma once
#include "parser.h"

class Backend {
public:
    // print a simple textual "circuit" representation of the program
    static void dumpCircuit(const ASTNodePtr& program);
};
