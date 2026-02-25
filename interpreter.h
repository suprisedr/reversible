#pragma once
#include "parser.h"

class Interpreter {
public:
    void execute(const ASTNodePtr& program);
};