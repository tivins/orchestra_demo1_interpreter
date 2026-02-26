#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace lexer {

enum class TokenKind {
    // Type keywords
    Int,
    String,
    Bool,
    // Other keywords
    Return,
    Print,
    True,
    False,
    Identifier,
    IntLiteral,
    StringLiteral,
    // Punctuation
    LParen,
    RParen,
    LBrace,
    RBrace,
    Comma,
    Semicolon,
    Assign,
    // Operators
    Plus,
    Minus,
    Star,
    Slash,
    // End of input
    Eof,
};

struct Token {
    TokenKind kind{TokenKind::Eof};
    std::optional<std::string> value;  // identifier or literal text
    int line{1};
    int column{1};
};

}  // namespace lexer
