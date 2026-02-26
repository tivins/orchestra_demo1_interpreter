#pragma once

#include "ast/ast.hpp"
#include "lexer/token.hpp"
#include <optional>
#include <string>
#include <vector>

namespace parser {

/// Result of parsing: program or error message.
struct ParseResult {
    std::optional<ast::Program> program;
    std::string error;  // non-empty on parse error (message, optionally with line/column)
};

/// Parse tokens into an AST. Consumes the token list (can use a view in the future).
ParseResult parse(std::vector<lexer::Token> tokens);

}  // namespace parser
