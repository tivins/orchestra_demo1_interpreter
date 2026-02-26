#include "lexer/lexer.hpp"
#include "lexer/token.hpp"
#include <cctype>
#include <unordered_map>

namespace lexer {

namespace {

const std::unordered_map<std::string, TokenKind> keywords = {
    {"int", TokenKind::Int},
    {"string", TokenKind::String},
    {"bool", TokenKind::Bool},
    {"return", TokenKind::Return},
    {"print", TokenKind::Print},
    {"true", TokenKind::True},
    {"false", TokenKind::False},
};

TokenKind keyword_or_identifier(std::string_view s) {
    auto it = keywords.find(std::string(s));
    if (it != keywords.end())
        return it->second;
    return TokenKind::Identifier;
}

}  // namespace

std::vector<Token> tokenize(std::string_view source) {
    std::vector<Token> tokens;
    const char* p = source.data();
    const char* const end = source.data() + source.size();
    int line = 1;
    int column = 1;

    auto at = [&]() { return p < end ? *p : '\0'; };
    auto advance = [&]() {
        if (p < end) {
            if (*p == '\n') {
                line++;
                column = 1;
            } else {
                column++;
            }
            p++;
        }
    };
    auto start_col = [&]() { return column; };
    auto start_line = [&]() { return line; };

    while (p < end) {
        while (p < end && (at() == ' ' || at() == '\t' || at() == '\n' || at() == '\r')) {
            advance();
        }
        if (p >= end)
            break;

        const int tok_line = start_line();
        const int tok_col = start_col();

        if (at() == '"') {
            advance();
            std::string lit;
            while (p < end && at() != '"') {
                if (at() == '\n') {
                    advance();
                    continue;
                }
                lit.push_back(at());
                advance();
            }
            if (p < end)
                advance();  // closing "
            tokens.push_back({TokenKind::StringLiteral, std::move(lit), tok_line, tok_col});
            continue;
        }

        if (std::isdigit(static_cast<unsigned char>(at()))) {
            std::string lit;
            while (p < end && std::isdigit(static_cast<unsigned char>(at()))) {
                lit.push_back(at());
                advance();
            }
            tokens.push_back({TokenKind::IntLiteral, std::move(lit), tok_line, tok_col});
            continue;
        }

        if (std::isalpha(static_cast<unsigned char>(at())) || at() == '_') {
            std::string lit;
            while (p < end &&
                   (std::isalnum(static_cast<unsigned char>(at())) || at() == '_')) {
                lit.push_back(at());
                advance();
            }
            TokenKind kind = keyword_or_identifier(lit);
            tokens.push_back({kind, kind == TokenKind::Identifier ? std::optional(lit) : std::nullopt, tok_line, tok_col});
            continue;
        }

        TokenKind kind = TokenKind::Eof;
        switch (at()) {
            case '(': kind = TokenKind::LParen; break;
            case ')': kind = TokenKind::RParen; break;
            case '{': kind = TokenKind::LBrace; break;
            case '}': kind = TokenKind::RBrace; break;
            case ',': kind = TokenKind::Comma; break;
            case ';': kind = TokenKind::Semicolon; break;
            case '=': kind = TokenKind::Assign; break;
            case '+': kind = TokenKind::Plus; break;
            case '-': kind = TokenKind::Minus; break;
            case '*': kind = TokenKind::Star; break;
            case '/': kind = TokenKind::Slash; break;
            default:
                advance();
                continue;
        }
        advance();
        tokens.push_back({kind, std::nullopt, tok_line, tok_col});
    }

    tokens.push_back({TokenKind::Eof, std::nullopt, line, column});
    return tokens;
}

}  // namespace lexer
