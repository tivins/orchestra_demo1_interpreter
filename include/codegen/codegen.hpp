#pragma once

#include "ast/ast.hpp"
#include "codegen/instruction.hpp"
#include "types/type_kind.hpp"
#include <cstddef>
#include <unordered_map>
#include <vector>

namespace codegen {

/// Symbol table entry for a variable (global or local slot + type).
struct VarSlot {
    std::size_t slot{0};
    types::TypeKind type{types::TypeKind::Int};
};

/// Symbol table entry for a function (start PC + signature for arity/type).
struct FuncEntry {
    std::size_t pc{0};
    std::size_t num_locals{0};  ///< Total local slots (params + local vars)
    ast::FunctionSignature signature;
};

/// Result of code generation: bytecode and symbol table (for tests / debug).
struct CodegenResult {
    std::vector<Instruction> instructions;
    std::unordered_map<std::string, VarSlot> globals;
    std::unordered_map<std::string, FuncEntry> functions;
};

/// Generate bytecode from a type-checked program. Entry point is 0:
/// global initializers run first, then CALL main (if present).
/// Assumes program has already passed typecheck::check().
CodegenResult generate(const ast::Program& program);

}  // namespace codegen
