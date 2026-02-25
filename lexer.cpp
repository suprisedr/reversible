#include "lexer.h"
#include <cctype>

std::vector<Token> Lexer::tokenize(const std::string& input) {
    std::vector<Token> tokens;
    size_t i = 0;
    while (i < input.size()) {
        char c = input[i];
        // skip whitespace
        if (std::isspace(c)) {
            ++i;
            continue;
        }
        // string literal
        if (c == '"') {
            std::string str;
            ++i;
            while (i < input.size() && input[i] != '"') {
                str.push_back(input[i]);
                ++i;
            }
            if (i < input.size() && input[i] == '"') ++i;
            tokens.push_back({TokenType::String, str});
            continue;
        }
        // skip comments
        if (c == '/' && i + 1 < input.size()) {
            if (input[i+1] == '/') {
                // line comment
                i += 2;
                while (i < input.size() && input[i] != '\n') ++i;
                continue;
            } else if (input[i+1] == '*') {
                // block comment
                i += 2;
                while (i + 1 < input.size() && !(input[i] == '*' && input[i+1] == '/')) {
                    ++i;
                }
                if (i + 1 < input.size()) i += 2;
                continue;
            }
        }
        if (std::isalpha(c)) {
            std::string ident;
            while (i < input.size() && std::isalnum(input[i])) {
                ident.push_back(input[i]);
                ++i;
            }
            // keywords
            if (ident == "swap") tokens.push_back({TokenType::Swap, ident});
            else if (ident == "if") tokens.push_back({TokenType::If, ident});
            else if (ident == "then") tokens.push_back({TokenType::Then, ident});
            else if (ident == "else") tokens.push_back({TokenType::Else, ident});
            else if (ident == "fi") tokens.push_back({TokenType::Fi, ident});
            else if (ident == "while") tokens.push_back({TokenType::While, ident});
            else if (ident == "do") tokens.push_back({TokenType::Do, ident});
            else if (ident == "od") tokens.push_back({TokenType::Od, ident});
            else if (ident == "print") tokens.push_back({TokenType::Print, ident});
            else if (ident == "compute") tokens.push_back({TokenType::Compute, ident});
            else if (ident == "uncompute") tokens.push_back({TokenType::Uncompute, ident});
            else if (ident == "use") tokens.push_back({TokenType::Use, ident});
            else if (ident == "pattern") tokens.push_back({TokenType::Pattern, ident});
            else if (ident == "from") tokens.push_back({TokenType::From, ident});
            else if (ident == "array") tokens.push_back({TokenType::Array, ident});
            else if (ident == "?" ) tokens.push_back({TokenType::Question, ident});
            else tokens.push_back({TokenType::Identifier, ident});
            continue;
        }
        if (c == '?') {
            tokens.push_back({TokenType::Question, "?"});
            ++i;
            continue;
        }
        if (std::isdigit(c)) {
            std::string num;
            while (i < input.size() && std::isdigit(input[i])) {
                num.push_back(input[i]);
                ++i;
            }
            tokens.push_back({TokenType::Number, num});
            continue;
        }
        switch (c) {
            case '+': tokens.push_back({TokenType::Plus, "+"}); break;
            case '-': tokens.push_back({TokenType::Minus, "-"}); break;
            case '*': tokens.push_back({TokenType::Star, "*"}); break;
            case '/': tokens.push_back({TokenType::Slash, "/"}); break;
            case '=':
                if (i + 1 < input.size() && input[i+1] == '=') {
                    tokens.push_back({TokenType::Equal, "=="});
                    ++i;
                } else {
                    tokens.push_back({TokenType::Assign, "="});
                }
                break;
            case '<': tokens.push_back({TokenType::Less, "<"}); break;
            case '>': tokens.push_back({TokenType::Greater, ">"}); break;
            case ';': tokens.push_back({TokenType::Semicolon, ";"}); break;
            case '(' : tokens.push_back({TokenType::LParen, "("}); break;
            case ')' : tokens.push_back({TokenType::RParen, ")"}); break;
            case '[' : tokens.push_back({TokenType::LBracket, "["}); break;
            case ']' : tokens.push_back({TokenType::RBracket, "]"}); break;
            case ',' : tokens.push_back({TokenType::Comma, ","}); break;
            default:
                // skip unknown for now
                break;
        }
        ++i;
    }
    tokens.push_back({TokenType::EndOfFile, ""});
    return tokens;
}