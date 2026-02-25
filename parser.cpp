#include "parser.h"
#include <stdexcept>
#include <functional>
#include <set>
#include <string>
#include <fstream>
#include <unordered_map>

using namespace std;

static size_t pos;
static vector<Token> tokens;

// pattern storage
std::unordered_map<std::string, ASTNodePtr> g_patterns;

static Token& peek() {
    return tokens[pos];
}
static Token& consume() {
    return tokens[pos++];
}
static bool match(TokenType t) {
    if (peek().type == t) { consume(); return true; }
    return false;
}

static ASTNodePtr parseExpression();
static ASTNodePtr parsePrimary() {
    if (match(TokenType::Number)) {
        auto num = std::make_shared<NumberExpr>();
        num->value = stoi(tokens[pos-1].text);
        return num;
    }
    if (match(TokenType::Identifier)) {
        auto var = std::make_shared<VarExpr>();
        var->name = tokens[pos-1].text;
        // check for array access
        if (peek().type == TokenType::LBracket) {
            consume();
            auto idx = parseExpression();
            if (!match(TokenType::RBracket)) throw runtime_error("Expected ]");
            auto ae = std::make_shared<ArrayAccessExpr>();
            ae->name = var->name;
            ae->index = idx;
            return ae;
        }
        return var;
    }
    if (match(TokenType::Question)) {
        return std::make_shared<HoleExpr>();
    }
    if (match(TokenType::LParen)) {
        auto expr = parseExpression();
        if (!match(TokenType::RParen)) throw runtime_error("Expected )");
        return expr;
    }
    throw runtime_error("Unexpected token in primary");
}

static ASTNodePtr parseExpression() {
    auto left = parsePrimary();
        while (peek().type == TokenType::Plus || peek().type == TokenType::Minus ||
            peek().type == TokenType::Star || peek().type == TokenType::Slash ||
            peek().type == TokenType::Less || peek().type == TokenType::Greater || peek().type == TokenType::Equal) {
        char op;
        if (match(TokenType::Plus)) op = '+';
        else if (match(TokenType::Minus)) op = '-';
        else if (match(TokenType::Star)) op = '*';
        else if (match(TokenType::Slash)) op = '/';
        else if (match(TokenType::Less)) op = '<';
        else if (match(TokenType::Greater)) op = '>';
        else { match(TokenType::Equal); op = '='; }
        auto right = parsePrimary();
        auto bin = make_shared<BinaryExpr>();
        bin->op = op;
        bin->left = left;
        bin->right = right;
        left = bin;
    }
    return left;
}

// parse an identifier or array access, returning VarExpr or ArrayAccessExpr
static ASTNodePtr parseAccess() {
    if (peek().type != TokenType::Identifier) throw std::runtime_error("Expected identifier");
    std::string name = consume().text;
    if (match(TokenType::LBracket)) {
        auto idx = parseExpression();
        if (!match(TokenType::RBracket)) throw runtime_error("Expected ]");
        auto ae = std::make_shared<ArrayAccessExpr>();
        ae->name = name;
        ae->index = idx;
        return ae;
    }
    auto v = std::make_shared<VarExpr>();
    v->name = name;
    return v;
}

static ASTNodePtr parseStatement() {
    // handle different statement types
    if (peek().type == TokenType::If) {
        consume(); // if
        auto cond = parseExpression();
        if (!match(TokenType::Then)) throw runtime_error("Expected then");
        auto ifstmt = make_shared<IfStmt>();
        ifstmt->cond = cond;
        // parse then branch
        while (peek().type != TokenType::Else && peek().type != TokenType::Fi && peek().type != TokenType::EndOfFile) {
            ifstmt->thenBranch.push_back(parseStatement());
        }
        if (match(TokenType::Else)) {
            while (peek().type != TokenType::Fi && peek().type != TokenType::EndOfFile) {
                ifstmt->elseBranch.push_back(parseStatement());
            }
        }
        if (!match(TokenType::Fi)) throw runtime_error("Expected fi");
        if (!match(TokenType::Semicolon)) throw runtime_error("Expected ; after if");
        return ifstmt;
    }
    if (peek().type == TokenType::While) {
        consume();
        auto cond = parseExpression();
        if (!match(TokenType::Do)) throw runtime_error("Expected do");
        auto wstmt = make_shared<WhileStmt>();
        wstmt->cond = cond;
        while (peek().type != TokenType::Od && peek().type != TokenType::EndOfFile) {
            wstmt->body.push_back(parseStatement());
        }
        if (!match(TokenType::Od)) throw runtime_error("Expected od");
        if (!match(TokenType::Semicolon)) throw runtime_error("Expected ; after while");
        return wstmt;
    }
    if (peek().type == TokenType::Print) {
        consume();
        auto p = make_shared<PrintStmt>();
        p->expr = parseExpression();
        if (!match(TokenType::Semicolon)) throw runtime_error("Expected ; after print");
        return p;
    }
    if (peek().type == TokenType::Array) {
        consume();
        if (peek().type != TokenType::Identifier) throw runtime_error("Expected identifier after array");
        auto decl = make_shared<ArrayDeclStmt>();
        decl->name = consume().text;
        // size expression in brackets or number
        if (match(TokenType::LBracket)) {
            decl->size = parseExpression();
            if (!match(TokenType::RBracket)) throw runtime_error("Expected ] after array size");
        } else {
            throw runtime_error("Expected [size] for array declaration");
        }
        if (!match(TokenType::Semicolon)) throw runtime_error("Expected ; after array declaration");
        return decl;
    }
    if (peek().type == TokenType::Compute) {
        consume();
        auto cs = make_shared<ComputeStmt>();
        while (peek().type != TokenType::Uncompute && peek().type != TokenType::EndOfFile) {
            cs->body.push_back(parseStatement());
        }
        if (!match(TokenType::Uncompute)) throw runtime_error("Expected uncompute");
        if (!match(TokenType::Semicolon)) throw runtime_error("Expected ; after compute");
        return cs;
    }
    if (peek().type == TokenType::Identifier) {
        // could be assignment or pattern invocation
        auto access = parseAccess();
        if (match(TokenType::Assign)) {
            auto stmt = make_shared<AssignStmt>();
            stmt->lhs = access;
            stmt->expr = parseExpression();
            if (!match(TokenType::Semicolon)) throw runtime_error("Expected ;");
            return stmt;
        }
        if (peek().type == TokenType::Semicolon) {
            // pattern invocation?
            if (auto v = std::dynamic_pointer_cast<VarExpr>(access)) {
                auto it = g_patterns.find(v->name);
                if (it != g_patterns.end()) {
                    match(TokenType::Semicolon);
                    auto seq = make_shared<SequenceStmt>();
                    if (auto prog = std::dynamic_pointer_cast<Program>(it->second)) {
                        seq->stmts = prog->stmts;
                    }
                    return seq;
                }
            }
        }
        throw runtime_error("Unexpected token after identifier");
    }
    if (match(TokenType::Swap)) {
        auto stmt = make_shared<SwapStmt>();
        if (peek().type != TokenType::Identifier) throw runtime_error("Expected identifier after swap");
        stmt->a = consume().text;
        if (peek().type != TokenType::Identifier) throw runtime_error("Expected second identifier");
        stmt->b = consume().text;
        if (!match(TokenType::Semicolon)) throw runtime_error("Expected ; after swap");
        return stmt;
    }
    throw runtime_error("Unknown statement");
}

ASTNodePtr Parser::parse(const vector<Token>& toklist) {
    tokens = toklist;
    pos = 0;
    auto p = make_shared<Program>();
    while (peek().type != TokenType::EndOfFile) {
        // check for top-level use declarations
        if (peek().type == TokenType::Use) {
            consume();
            if (!match(TokenType::Pattern)) throw runtime_error("Expected 'pattern'");
            if (peek().type != TokenType::Identifier) throw runtime_error("Expected pattern name");
            std::string name = consume().text;
            if (!match(TokenType::From)) throw runtime_error("Expected 'from'");
            if (peek().type != TokenType::String) throw runtime_error("Expected string literal");
            std::string path = consume().text;
            if (!match(TokenType::Semicolon)) throw runtime_error("Expected ; after use");
            // read file and parse
            std::ifstream f(path);
            if (!f) throw runtime_error("Cannot open pattern file " + path);
            std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            auto toks = Lexer::tokenize(content);
            // parse pattern in isolation, preserving current tokens/pos
            auto savedTokens = tokens;
            auto savedPos = pos;
            ASTNodePtr pat = Parser::parse(toks);
            tokens = savedTokens;
            pos = savedPos;
                g_patterns[name] = pat;
            continue;
        }
        p->stmts.push_back(parseStatement());
    }
    // perform simple reversibility check
    std::function<bool(const ASTNodePtr&, const std::string&)> exprUses =
        [&](const ASTNodePtr& ex, const std::string& var) -> bool {
            if (!ex) return false;
            if (auto v = std::dynamic_pointer_cast<VarExpr>(ex)) {
                return v->name == var;
            }
            if (auto ae = std::dynamic_pointer_cast<ArrayAccessExpr>(ex)) {
                // access counts as use of the array name and index expression
                if (ae->name == var) return true;
                return exprUses(ae->index, var);
            }
            if (auto b = std::dynamic_pointer_cast<BinaryExpr>(ex)) {
                return exprUses(b->left, var) || exprUses(b->right, var);
            }
            return false;
        };
    std::function<void(const ASTNodePtr&, std::set<std::string>&)> checkStmtRec;
    checkStmtRec = [&](const ASTNodePtr& st, std::set<std::string>& defs) {
        if (auto a = std::dynamic_pointer_cast<AssignStmt>(st)) {
            // determine variable being assigned
            if (auto v = std::dynamic_pointer_cast<VarExpr>(a->lhs)) {
                std::string name = v->name;
                if (defs.count(name) && !exprUses(a->expr, name)) {
                    throw runtime_error("Irreversible assignment to variable '" + name + "'");
                }
                defs.insert(name);
            } else if (auto ae = std::dynamic_pointer_cast<ArrayAccessExpr>(a->lhs)) {
                // assignment to array element treated as new information; skip exprUses
                defs.insert(ae->name);
            }
        } else if (auto s = std::dynamic_pointer_cast<SwapStmt>(st)) {
            defs.insert(s->a);
            defs.insert(s->b);
        } else if (auto d = std::dynamic_pointer_cast<ArrayDeclStmt>(st)) {
            // arrays create a new name
            defs.insert(d->name);
        } else if (auto i = std::dynamic_pointer_cast<IfStmt>(st)) {
            // condition may refer to vars but not modifying
            std::set<std::string> defsThen = defs;
            for (auto &sub : i->thenBranch) checkStmtRec(sub, defsThen);
            std::set<std::string> defsElse = defs;
            for (auto &sub : i->elseBranch) checkStmtRec(sub, defsElse);
            // merge defs from both branches
            defs.insert(defsThen.begin(), defsThen.end());
            defs.insert(defsElse.begin(), defsElse.end());
        } else if (auto w = std::dynamic_pointer_cast<WhileStmt>(st)) {
            // body must also satisfy reversible assignment rules
            std::set<std::string> defsBody = defs;
            for (auto &sub : w->body) checkStmtRec(sub, defsBody);
            defs.insert(defsBody.begin(), defsBody.end());
        }
    };
    {
        std::set<std::string> defs;
        for (auto &st : p->stmts) checkStmtRec(st, defs);
    }
    return p;
}
