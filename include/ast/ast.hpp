#pragma once

#include "types/type_kind.hpp"
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace ast {

// --- Forward declarations for recursive node types ---
struct Expr;
struct Stmt;
using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

// --- Typed function signature ---
struct TypedParam {
    types::TypeKind type{types::TypeKind::Int};
    std::string name;
};

struct FunctionSignature {
    types::TypeKind return_type{types::TypeKind::Int};
    std::string name;
    std::vector<TypedParam> params;
};

// --- Expression nodes ---
struct LiteralInt {
    int value{0};
};
struct LiteralString {
    std::string value;
};
struct LiteralBool {
    bool value{false};
};
struct Identifier {
    std::string name;
};
enum class BinaryOp { Add, Sub, Mul, Div };
struct BinaryExpr {
    BinaryOp op{BinaryOp::Add};
    ExprPtr left;
    ExprPtr right;
};
struct CallExpr {
    std::string callee;
    std::vector<ExprPtr> arguments;
};

struct Expr {
    std::variant<
        LiteralInt,
        LiteralString,
        LiteralBool,
        Identifier,
        BinaryExpr,
        CallExpr
    > value;
};

// --- Statement nodes ---
struct ReturnStmt {
    ExprPtr expr;
};
struct PrintStmt {
    ExprPtr expr;
};
struct ExprStmt {
    ExprPtr expr;
};
/// Typed variable declaration (local or global).
struct VarDecl {
    types::TypeKind type{types::TypeKind::Int};
    std::string name;
    std::optional<ExprPtr> initializer;
};

struct Stmt {
    std::variant<
        ReturnStmt,
        PrintStmt,
        ExprStmt,
        VarDecl
    > value;
};

// --- Function and program ---
struct Function {
    FunctionSignature signature;
    std::vector<StmtPtr> body;
};
/// Top-level item: either a function or a global variable declaration.
struct TopLevel {
    std::variant<Function, VarDecl> value;
};
struct Program {
    std::vector<TopLevel> items;
};

}  // namespace ast
