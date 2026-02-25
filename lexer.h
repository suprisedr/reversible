#pragma once
#include <string>
#include <vector>

enum class TokenType {
    Identifier,
    Number,
    Plus,
    Minus,
    Star,
    Slash,
    Assign,
    Semicolon,
    LParen,
    RParen,
    LBracket,
    RBracket,
    Comma,
    Swap,
    If,
    Array,
    Then,
    Compute,
    Uncompute,
    Use,
    Pattern,
    Less,
    Greater,
    Equal,
    From,
    String,
    Question,
    Else,
    Fi,
    While,
    Do,
    Od,
    Print,
    EndOfFile,
};

struct Token {
    TokenType type;
    std::string text;
};

class Lexer {
public:
    static std::vector<Token> tokenize(const std::string&);
};