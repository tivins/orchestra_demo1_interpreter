#pragma once

#include <string>

namespace types {

/// Static type kinds for the source language (AST and symbol table).
/// Runtime values use std::variant<int, bool, std::string> in the VM.
enum class TypeKind {
    Int,
    String,
    Bool,
};

/// Human-readable name for error messages and debugging.
inline std::string to_string(TypeKind k) {
    switch (k) {
        case TypeKind::Int: return "int";
        case TypeKind::String: return "string";
        case TypeKind::Bool: return "bool";
    }
    return "?";
}

}  // namespace types
