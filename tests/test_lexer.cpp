#include "lexer/lexer.hpp"
#include "lexer/token.hpp"
#include <cassert>
#include <iostream>

using namespace lexer;

static void expect(const Token& t, TokenKind kind, int line, int col) {
    assert(t.kind == kind && "unexpected token kind");
    assert(t.line == line && "unexpected line");
    assert(t.column == col && "unexpected column");
}

static void expect_value(const Token& t, const std::string& v) {
    assert(t.value.has_value() && t.value == v && "unexpected token value");
}

int main() {
    auto tokens = tokenize("int add(int a, int b) { return a + b; }");
    size_t i = 0;
    expect(tokens[i], TokenKind::Int, 1, 1);
    i++;
    expect(tokens[i], TokenKind::Identifier, 1, 5);
    expect_value(tokens[i], "add");
    i++;
    expect(tokens[i], TokenKind::LParen, 1, 8);
    i++;
    expect(tokens[i], TokenKind::Int, 1, 9);
    i++;
    expect(tokens[i], TokenKind::Identifier, 1, 13);
    expect_value(tokens[i], "a");
    i++;
    expect(tokens[i], TokenKind::Comma, 1, 14);
    i++;
    expect(tokens[i], TokenKind::Int, 1, 16);
    i++;
    expect(tokens[i], TokenKind::Identifier, 1, 20);
    expect_value(tokens[i], "b");
    i++;
    expect(tokens[i], TokenKind::RParen, 1, 21);
    i++;
    expect(tokens[i], TokenKind::LBrace, 1, 23);
    i++;
    expect(tokens[i], TokenKind::Return, 1, 25);
    i++;
    expect(tokens[i], TokenKind::Identifier, 1, 32);
    expect_value(tokens[i], "a");
    i++;
    expect(tokens[i], TokenKind::Plus, 1, 34);
    i++;
    expect(tokens[i], TokenKind::Identifier, 1, 36);
    expect_value(tokens[i], "b");
    i++;
    expect(tokens[i], TokenKind::Semicolon, 1, 37);
    i++;
    expect(tokens[i], TokenKind::RBrace, 1, 39);
    i++;
    expect(tokens[i], TokenKind::Eof, 1, 40);
    assert(i + 1 == tokens.size());

    auto t2 = tokenize("string greet(string name) { return \"Hello, \" + name; }");
    assert(t2[0].kind == TokenKind::String);
    assert(t2[1].kind == TokenKind::Identifier && t2[1].value == "greet");
    assert(t2[3].kind == TokenKind::String);
    assert(t2[4].kind == TokenKind::Identifier && t2[4].value == "name");
    assert(t2[8].kind == TokenKind::StringLiteral && t2[8].value == "Hello, ");

    auto t3 = tokenize("bool x = true;");
    assert(t3[0].kind == TokenKind::Bool);
    assert(t3[1].kind == TokenKind::Identifier && t3[1].value == "x");
    assert(t3[2].kind == TokenKind::Assign);

    auto t4 = tokenize("42");
    assert(t4[0].kind == TokenKind::IntLiteral && t4[0].value == "42");

    std::cout << "Lexer tests passed.\n";
    return 0;
}
