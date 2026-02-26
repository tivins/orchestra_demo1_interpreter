#include "parser/parser.hpp"
#include "types/type_kind.hpp"
#include <sstream>

namespace parser {

namespace {

using namespace lexer;
using types::TypeKind;

class Parser {
public:
    explicit Parser(std::vector<Token> tokens)
        : tokens_(std::move(tokens)), pos_(0) {}

    ParseResult parse_program() {
        ParseResult out;
        out.program = ast::Program{};
        while (!at_eof() && peek().kind != TokenKind::Eof) {
            if (peek().kind == TokenKind::Int || peek().kind == TokenKind::String ||
                peek().kind == TokenKind::Bool) {
                size_t start = pos_;
                TypeKind type = consume_type();
                if (!expect(TokenKind::Identifier, "identifier")) {
                    return set_error(out, "expected identifier after type");
                }
                std::string name = tokens_[pos_ - 1].value.value_or("");
                if (peek().kind == TokenKind::LParen) {
                    pos_ = start;
                    ast::Function fn = parse_function(out);
                    if (!out.error.empty()) return out;
                    out.program->items.push_back(ast::TopLevel{std::move(fn)});
                } else {
                    pos_ = start;
                    ast::VarDecl decl = parse_global_var(out);
                    if (!out.error.empty()) return out;
                    out.program->items.push_back(ast::TopLevel{std::move(decl)});
                }
                continue;
            }
            return set_error(out, "expected type (int/string/bool) for top-level declaration");
        }
        return std::move(out);
    }

private:
    std::vector<Token> tokens_;
    size_t pos_{0};

    const Token& peek() const {
        static const Token eof_token{TokenKind::Eof, std::nullopt, 1, 1};
        if (pos_ >= tokens_.size()) return eof_token;
        return tokens_[pos_];
    }
    void advance() { if (pos_ < tokens_.size()) ++pos_; }
    bool at_eof() const { return pos_ >= tokens_.size() || peek().kind == TokenKind::Eof; }

    ParseResult set_error(ParseResult& out, const std::string& msg) {
        out.error = msg;
        if (pos_ < tokens_.size()) {
            const Token& t = tokens_[pos_];
            out.error += " at line " + std::to_string(t.line) + " column " + std::to_string(t.column);
        }
        return std::move(out);
    }

    TypeKind consume_type() {
        TypeKind t = TypeKind::Int;
        if (peek().kind == TokenKind::Int) t = TypeKind::Int;
        else if (peek().kind == TokenKind::String) t = TypeKind::String;
        else if (peek().kind == TokenKind::Bool) t = TypeKind::Bool;
        if (peek().kind == TokenKind::Int || peek().kind == TokenKind::String || peek().kind == TokenKind::Bool)
            advance();
        return t;
    }

    bool expect(TokenKind kind, const char*) {
        if (peek().kind != kind) return false;
        advance();
        return true;
    }

    ast::Function parse_function(ParseResult& out) {
        ast::Function fn;
        fn.signature.return_type = consume_type();
        if (!expect(TokenKind::Identifier, "function name")) {
            set_error(out, "expected function name");
            return fn;
        }
        fn.signature.name = tokens_[pos_ - 1].value.value_or("");
        if (!expect(TokenKind::LParen, "'('")) {
            set_error(out, "expected '(' after function name");
            return fn;
        }
        while (peek().kind == TokenKind::Int || peek().kind == TokenKind::String || peek().kind == TokenKind::Bool) {
            ast::TypedParam p;
            p.type = consume_type();
            if (!expect(TokenKind::Identifier, "parameter name")) {
                set_error(out, "expected parameter name");
                return fn;
            }
            p.name = tokens_[pos_ - 1].value.value_or("");
            fn.signature.params.push_back(std::move(p));
            if (peek().kind != TokenKind::Comma) break;
            advance();
        }
        if (!expect(TokenKind::RParen, "')'")) {
            set_error(out, "expected ')' after parameters");
            return fn;
        }
        if (!expect(TokenKind::LBrace, "'{'")) {
            set_error(out, "expected '{' before function body");
            return fn;
        }
        while (peek().kind != TokenKind::RBrace && !at_eof()) {
            ast::StmtPtr s = parse_stmt(out);
            if (!out.error.empty()) return fn;
            fn.body.push_back(std::move(s));
        }
        if (!expect(TokenKind::RBrace, "'}'")) {
            set_error(out, "expected '}' after function body");
            return fn;
        }
        return fn;
    }

    ast::VarDecl parse_global_var(ParseResult& out) {
        ast::VarDecl decl;
        decl.type = consume_type();
        if (!expect(TokenKind::Identifier, "variable name")) {
            set_error(out, "expected variable name");
            return decl;
        }
        decl.name = tokens_[pos_ - 1].value.value_or("");
        if (peek().kind == TokenKind::Assign) {
            advance();
            auto e = parse_expr(out);
            if (!out.error.empty()) return decl;
            decl.initializer = std::move(e);
        }
        if (!expect(TokenKind::Semicolon, "';'")) {
            set_error(out, "expected ';' after declaration");
            return decl;
        }
        return decl;
    }

    ast::StmtPtr parse_stmt(ParseResult& out) {
        if (peek().kind == TokenKind::Return) {
            advance();
            auto e = parse_expr(out);
            if (!out.error.empty()) return nullptr;
            if (!expect(TokenKind::Semicolon, "';'")) {
                set_error(out, "expected ';' after return");
                return nullptr;
            }
            return std::make_unique<ast::Stmt>(ast::Stmt{ast::ReturnStmt{std::move(e)}});
        }
        if (peek().kind == TokenKind::Print) {
            advance();
            auto e = parse_expr(out);
            if (!out.error.empty()) return nullptr;
            if (!expect(TokenKind::Semicolon, "';'")) {
                set_error(out, "expected ';' after print");
                return nullptr;
            }
            return std::make_unique<ast::Stmt>(ast::Stmt{ast::PrintStmt{std::move(e)}});
        }
        if (peek().kind == TokenKind::Int || peek().kind == TokenKind::String || peek().kind == TokenKind::Bool) {
            ast::VarDecl decl;
            decl.type = consume_type();
            if (!expect(TokenKind::Identifier, "variable name")) {
                set_error(out, "expected variable name");
                return nullptr;
            }
            decl.name = tokens_[pos_ - 1].value.value_or("");
            if (peek().kind == TokenKind::Assign) {
                advance();
                auto e = parse_expr(out);
                if (!out.error.empty()) return nullptr;
                decl.initializer = std::move(e);
            }
            if (!expect(TokenKind::Semicolon, "';'")) {
                set_error(out, "expected ';' after declaration");
                return nullptr;
            }
            return std::make_unique<ast::Stmt>(ast::Stmt{std::move(decl)});
        }
        auto e = parse_expr(out);
        if (!out.error.empty()) return nullptr;
        if (!expect(TokenKind::Semicolon, "';'")) {
            set_error(out, "expected ';' after expression");
            return nullptr;
        }
        return std::make_unique<ast::Stmt>(ast::Stmt{ast::ExprStmt{std::move(e)}});
    }

    ast::ExprPtr parse_expr(ParseResult& out) {
        return parse_additive(out);
    }

    ast::ExprPtr parse_additive(ParseResult& out) {
        auto left = parse_term(out);
        if (!left || !out.error.empty()) return left;
        while (peek().kind == TokenKind::Plus || peek().kind == TokenKind::Minus) {
            ast::BinaryOp op = peek().kind == TokenKind::Plus ? ast::BinaryOp::Add : ast::BinaryOp::Sub;
            advance();
            auto right = parse_term(out);
            if (!right || !out.error.empty()) return nullptr;
            left = std::make_unique<ast::Expr>(ast::Expr{ast::BinaryExpr{op, std::move(left), std::move(right)}});
        }
        return left;
    }

    ast::ExprPtr parse_term(ParseResult& out) {
        auto left = parse_factor(out);
        if (!left || !out.error.empty()) return left;
        while (peek().kind == TokenKind::Star || peek().kind == TokenKind::Slash) {
            ast::BinaryOp op = peek().kind == TokenKind::Star ? ast::BinaryOp::Mul : ast::BinaryOp::Div;
            advance();
            auto right = parse_factor(out);
            if (!right || !out.error.empty()) return nullptr;
            left = std::make_unique<ast::Expr>(ast::Expr{ast::BinaryExpr{op, std::move(left), std::move(right)}});
        }
        return left;
    }

    ast::ExprPtr parse_factor(ParseResult& out) {
        if (peek().kind == TokenKind::IntLiteral) {
            std::string v = peek().value.value_or("0");
            advance();
            int val = 0;
            try { val = std::stoi(v); } catch (...) {}
            return std::make_unique<ast::Expr>(ast::Expr{ast::LiteralInt{val}});
        }
        if (peek().kind == TokenKind::StringLiteral) {
            std::string v = peek().value.value_or("");
            advance();
            return std::make_unique<ast::Expr>(ast::Expr{ast::LiteralString{std::move(v)}});
        }
        if (peek().kind == TokenKind::True) {
            advance();
            return std::make_unique<ast::Expr>(ast::Expr{ast::LiteralBool{true}});
        }
        if (peek().kind == TokenKind::False) {
            advance();
            return std::make_unique<ast::Expr>(ast::Expr{ast::LiteralBool{false}});
        }
        if (peek().kind == TokenKind::Identifier) {
            std::string name = peek().value.value_or("");
            advance();
            if (peek().kind == TokenKind::LParen) {
                advance();
                ast::CallExpr call;
                call.callee = name;
                while (peek().kind != TokenKind::RParen && !at_eof()) {
                    auto arg = parse_expr(out);
                    if (!arg || !out.error.empty()) return nullptr;
                    call.arguments.push_back(std::move(arg));
                    if (peek().kind != TokenKind::Comma) break;
                    advance();
                }
                if (!expect(TokenKind::RParen, "')'")) {
                    set_error(out, "expected ')' after arguments");
                    return nullptr;
                }
                return std::make_unique<ast::Expr>(ast::Expr{std::move(call)});
            }
            return std::make_unique<ast::Expr>(ast::Expr{ast::Identifier{std::move(name)}});
        }
        if (peek().kind == TokenKind::LParen) {
            advance();
            auto e = parse_expr(out);
            if (!e || !out.error.empty()) return nullptr;
            if (!expect(TokenKind::RParen, "')'")) {
                set_error(out, "expected ')'");
                return nullptr;
            }
            return e;
        }
        set_error(out, "expected expression (number, string, identifier, or call)");
        return nullptr;
    }
};

}  // namespace

ParseResult parse(std::vector<lexer::Token> tokens) {
    Parser p(std::move(tokens));
    return p.parse_program();
}

}  // namespace parser
