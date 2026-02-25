#pragma once
#include <vector>
#include "lexer.h"
#include <memory>
#include <unordered_map>

struct ASTNode;
using ASTNodePtr = std::shared_ptr<ASTNode>;

struct ASTNode {
    virtual ~ASTNode() = default;
};

struct Statement : ASTNode {};
struct Expression : ASTNode {};

struct AssignStmt : Statement {
    // lhs can be VarExpr or ArrayAccessExpr
    ASTNodePtr lhs;
    ASTNodePtr expr;
};

struct SwapStmt : Statement {
    std::string a, b;
};

struct ArrayDeclStmt : Statement {
    std::string name;
    ASTNodePtr size;
};

struct ArrayAccessExpr : Expression {
    std::string name;
    ASTNodePtr index;
};

struct PrintStmt : Statement {
    ASTNodePtr expr;
};


struct SequenceStmt : Statement {
    std::vector<ASTNodePtr> stmts;
};

struct ComputeStmt : Statement {
    std::vector<ASTNodePtr> body;
};

struct IfStmt : Statement {
    ASTNodePtr cond;
    std::vector<ASTNodePtr> thenBranch;
    std::vector<ASTNodePtr> elseBranch;
};

struct WhileStmt : Statement {
    ASTNodePtr cond;
    std::vector<ASTNodePtr> body;
};


struct NumberExpr : Expression {
    int value;
};

struct VarExpr : Expression {
    std::string name;
};

struct HoleExpr : Expression {
};

struct BinaryExpr : Expression {
    char op;
    ASTNodePtr left, right;
};

// root node for a sequence of statements
struct Program : ASTNode {
    std::vector<ASTNodePtr> stmts;
};

// global pattern registry
extern std::unordered_map<std::string, ASTNodePtr> g_patterns;

class Parser {
public:
    static ASTNodePtr parse(const std::vector<Token>& tokens);
private:
    static ASTNodePtr parseStatementInternal();
};