#pragma once

#include "ast/ast.hpp"
#include <string>
#include <vector>

namespace typecheck {

/// A single type-check error (type mismatch, undefined symbol, wrong arity, etc.).
struct TypeError {
    std::string message;
};

/// Runs type-checking on the program. Returns an empty vector on success;
/// otherwise returns one or more errors with clear messages.
std::vector<TypeError> check(const ast::Program& program);

}  // namespace typecheck
