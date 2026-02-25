#include "interpreter.h"
#include <iostream>
#include <unordered_map>
#include <stdexcept>

class InterpreterImpl : public Interpreter {
public:
    std::unordered_map<std::string,int> vars;
    std::vector<std::pair<std::string,int>> history;
    std::unordered_map<std::string, std::vector<int>> arrays;

    void execute(const ASTNodePtr& program) {
            // program should be a Parser::Program
            auto p = std::dynamic_pointer_cast<Program>(program);
        if (!p) throw std::runtime_error("Invalid program node");
        for (auto &stmt : p->stmts) {
            execStmt(stmt);
        }
        // print final state for now
        for (auto &kv : vars) {
            std::cout << kv.first << " = " << kv.second << "\n";
        }
        // demonstrate reversal
        std::cout << "-- reversing --\n";
        reverseAll();
        for (auto &kv : vars) {
            std::cout << kv.first << " = " << kv.second << "\n";
        }
    }
    int evalExpr(const ASTNodePtr& expr) {
        if (auto n = std::dynamic_pointer_cast<NumberExpr>(expr)) {
            return n->value;
        }
        if (auto v = std::dynamic_pointer_cast<VarExpr>(expr)) {
            return vars[v->name];
        }
        if (std::dynamic_pointer_cast<HoleExpr>(expr)) {
            // hole defaults to zero; could be extended with synthesis logic
            return 0;
        }
        if (auto ae = std::dynamic_pointer_cast<ArrayAccessExpr>(expr)) {
            int idx = evalExpr(ae->index);
            auto &arr = arrays[ae->name];
            if (idx < 0 || idx >= (int)arr.size()) throw std::runtime_error("Array index out of bounds");
            return arr[idx];
        }
        if (auto b = std::dynamic_pointer_cast<BinaryExpr>(expr)) {
            int l = evalExpr(b->left);
            int r = evalExpr(b->right);
            switch (b->op) {
                case '+': return l + r;
                case '-': return l - r;
                case '*': return l * r;
                case '/': return l / r;
                case '<': return l < r;
                case '>': return l > r;
                case '=': return l == r;
            }
        }
        throw std::runtime_error("Unknown expr");
    }
    void execStmt(const ASTNodePtr& stmt) {
        if (auto d = std::dynamic_pointer_cast<ArrayDeclStmt>(stmt)) {
            int sz = evalExpr(d->size);
            if (sz < 0) throw std::runtime_error("Negative array size");
            arrays[d->name] = std::vector<int>(sz, 0);
            return;
        }
        if (auto a = std::dynamic_pointer_cast<AssignStmt>(stmt)) {
            // left side may be variable or array element
            if (auto v = std::dynamic_pointer_cast<VarExpr>(a->lhs)) {
                int old = vars[v->name];
                history.emplace_back(v->name, old);
                int val = evalExpr(a->expr);
                vars[v->name] = val;
            } else if (auto ae = std::dynamic_pointer_cast<ArrayAccessExpr>(a->lhs)) {
                int idx = evalExpr(ae->index);
                auto &arr = arrays[ae->name];
                if (idx < 0 || idx >= (int)arr.size()) throw std::runtime_error("Array index out of bounds");
                int old = arr[idx];
                history.emplace_back(ae->name + "[" + std::to_string(idx) + "]", old);
                int val = evalExpr(a->expr);
                arr[idx] = val;
            } else {
                throw std::runtime_error("Unsupported assignment lhs");
            }
        } else if (auto s = std::dynamic_pointer_cast<SwapStmt>(stmt)) {
            int olda = vars[s->a];
            int oldb = vars[s->b];
            history.emplace_back(s->a, olda);
            history.emplace_back(s->b, oldb);
            std::swap(vars[s->a], vars[s->b]);
        } else if (auto i = std::dynamic_pointer_cast<IfStmt>(stmt)) {
            int cond = evalExpr(i->cond);
            if (cond) {
                for (auto &st : i->thenBranch) execStmt(st);
            } else {
                for (auto &st : i->elseBranch) execStmt(st);
            }
        } else if (auto w = std::dynamic_pointer_cast<WhileStmt>(stmt)) {
            while (evalExpr(w->cond)) {
                for (auto &st : w->body) execStmt(st);
            }
        } else if (auto p = std::dynamic_pointer_cast<PrintStmt>(stmt)) {
            int v = evalExpr(p->expr);
            std::cout << "[print] " << v << "\n";
        } else if (auto s = std::dynamic_pointer_cast<SequenceStmt>(stmt)) {
            for (auto &sub : s->stmts) execStmt(sub);
        } else if (auto c = std::dynamic_pointer_cast<ComputeStmt>(stmt)) {
            size_t save = history.size();
            for (auto &sub : c->body) execStmt(sub);
            // uncompute: revert to saved
            while (history.size() > save) {
                auto pr = history.back();
                history.pop_back();
                vars[pr.first] = pr.second;
            }
        } else {
            throw std::runtime_error("Unknown statement type in interpreter");
        }
    }
    void reverseAll() {
        // history contains pairs var, old_value in forward order
        for (auto it = history.rbegin(); it != history.rend(); ++it) {
            vars[it->first] = it->second;
        }
    }
};

void Interpreter::execute(const ASTNodePtr& program) {
    InterpreterImpl impl;
    impl.execute(program);
}
