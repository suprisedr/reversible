#include "backend.h"
#include <iostream>

static void dumpExpr(const ASTNodePtr& expr) {
    if (!expr) return;
    if (auto n = std::dynamic_pointer_cast<NumberExpr>(expr)) {
        std::cout << n->value;
    } else if (auto v = std::dynamic_pointer_cast<VarExpr>(expr)) {
        std::cout << v->name;
    } else if (auto ae = std::dynamic_pointer_cast<ArrayAccessExpr>(expr)) {
        std::cout << ae->name << "[";
        dumpExpr(ae->index);
        std::cout << "]";
    } else if (auto b = std::dynamic_pointer_cast<BinaryExpr>(expr)) {
        std::cout << "(";
        dumpExpr(b->left);
        std::cout << " " << b->op << " ";
        dumpExpr(b->right);
        std::cout << ")";
    }
}

static void dumpStmt(const ASTNodePtr& stmt, int indent = 0) {
    std::string pad(indent, ' ');
    if (auto a = std::dynamic_pointer_cast<AssignStmt>(stmt)) {
        std::cout << pad << "ASSIGN ";
        // lhs may be var or array access
        if (auto v = std::dynamic_pointer_cast<VarExpr>(a->lhs)) {
            std::cout << v->name;
        } else if (auto ae = std::dynamic_pointer_cast<ArrayAccessExpr>(a->lhs)) {
            std::cout << ae->name << "[";
            dumpExpr(ae->index);
            std::cout << "]";
        }
        std::cout << " = ";
        dumpExpr(a->expr);
        std::cout << "\n";
    } else if (auto s = std::dynamic_pointer_cast<SwapStmt>(stmt)) {
        std::cout << pad << "SWAP " << s->a << " " << s->b << "\n";
    } else if (auto seq = std::dynamic_pointer_cast<SequenceStmt>(stmt)) {
        for (auto &sub : seq->stmts) dumpStmt(sub, indent);
    } else if (auto i = std::dynamic_pointer_cast<IfStmt>(stmt)) {
        std::cout << pad << "IF "; dumpExpr(i->cond); std::cout << " THEN\n";
        for (auto &st : i->thenBranch) dumpStmt(st, indent+2);
        if (!i->elseBranch.empty()) {
            std::cout << pad << "ELSE\n";
            for (auto &st : i->elseBranch) dumpStmt(st, indent+2);
        }
        std::cout << pad << "FI\n";
    } else if (auto w = std::dynamic_pointer_cast<WhileStmt>(stmt)) {
        std::cout << pad << "WHILE "; dumpExpr(w->cond); std::cout << " DO\n";
        for (auto &st : w->body) dumpStmt(st, indent+2);
        std::cout << pad << "OD\n";
    }
}

void Backend::dumpCircuit(const ASTNodePtr& program) {
    auto p = std::dynamic_pointer_cast<Program>(program);
    if (!p) {
        std::cerr << "Backend: invalid program node\n";
        return;
    }
    std::cout << "-- circuit dump --\n";
    for (auto &st : p->stmts) dumpStmt(st);
}
