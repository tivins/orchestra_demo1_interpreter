#include "typecheck/typecheck.hpp"
#include "types/type_kind.hpp"
#include <optional>
#include <unordered_map>
#include <variant>

namespace typecheck {

namespace {

using namespace ast;
using namespace types;

std::string bin_op_name(BinaryOp op) {
    switch (op) {
        case BinaryOp::Add: return "'+'";
        case BinaryOp::Sub: return "'-'";
        case BinaryOp::Mul: return "'*'";
        case BinaryOp::Div: return "'/'";
    }
    return "?";
}

struct Checker {
    std::vector<TypeError>& errors_;
    std::unordered_map<std::string, FunctionSignature> funcs_;
    std::unordered_map<std::string, TypeKind> globals_;
    std::unordered_map<std::string, TypeKind> locals_;
    std::optional<TypeKind> return_type_;  // current function return type

    void error(std::string msg) {
        errors_.push_back(TypeError{std::move(msg)});
    }

    std::optional<TypeKind> type_of(const Expr& expr) {
        return std::visit(
            [this](const auto& node) { return this->type_of_node(node); },
            expr.value);
    }

    std::optional<TypeKind> type_of_node(const LiteralInt&) {
        return TypeKind::Int;
    }
    std::optional<TypeKind> type_of_node(const LiteralString&) {
        return TypeKind::String;
    }
    std::optional<TypeKind> type_of_node(const LiteralBool&) {
        return TypeKind::Bool;
    }
    std::optional<TypeKind> type_of_node(const Identifier& id) {
        auto lit = locals_.find(id.name);
        if (lit != locals_.end()) {
            return lit->second;
        }
        auto git = globals_.find(id.name);
        if (git != globals_.end()) {
            return git->second;
        }
        error("undefined variable '" + id.name + "'");
        return std::nullopt;
    }
    std::optional<TypeKind> type_of_node(const BinaryExpr& bin) {
        std::optional<TypeKind> l = type_of(*bin.left);
        std::optional<TypeKind> r = type_of(*bin.right);
        if (!l.has_value() || !r.has_value()) {
            return std::nullopt;
        }
        switch (bin.op) {
            case BinaryOp::Add:
                if (*l == TypeKind::Int && *r == TypeKind::Int) {
                    return TypeKind::Int;
                }
                if (*l == TypeKind::String && *r == TypeKind::String) {
                    return TypeKind::String;
                }
                error("operator '+' requires two int or two string operands, got " +
                      to_string(*l) + " and " + to_string(*r));
                return std::nullopt;
            case BinaryOp::Sub:
            case BinaryOp::Mul:
            case BinaryOp::Div:
                if (*l == TypeKind::Int && *r == TypeKind::Int) {
                    return TypeKind::Int;
                }
                error("operator " + bin_op_name(bin.op) + " requires two int operands, got " +
                      to_string(*l) + " and " + to_string(*r));
                return std::nullopt;
            default:
                error("unknown binary operator");
                return std::nullopt;
        }
    }
    std::optional<TypeKind> type_of_node(const CallExpr& call) {
        auto it = funcs_.find(call.callee);
        if (it == funcs_.end()) {
            error("undefined function '" + call.callee + "'");
            return std::nullopt;
        }
        const FunctionSignature& sig = it->second;
        if (call.arguments.size() != sig.params.size()) {
            error("call to '" + call.callee + "': expected " +
                  std::to_string(sig.params.size()) + " argument(s), got " +
                  std::to_string(call.arguments.size()));
            return std::nullopt;
        }
        for (size_t i = 0; i < call.arguments.size(); ++i) {
            std::optional<TypeKind> arg_type = type_of(*call.arguments[i]);
            if (arg_type.has_value() && *arg_type != sig.params[i].type) {
                error("call to '" + call.callee + "': argument " + std::to_string(i + 1) +
                      " expected " + to_string(sig.params[i].type) + ", got " +
                      to_string(*arg_type));
            }
        }
        return sig.return_type;
    }

    void check_stmt(const Stmt& stmt) {
        std::visit([this](const auto& node) { this->check_stmt_node(node); }, stmt.value);
    }
    void check_stmt_node(const ReturnStmt& s) {
        if (!return_type_.has_value()) {
            return;  // not inside a function (shouldn't happen if AST is well-formed)
        }
        std::optional<TypeKind> t = type_of(*s.expr);
        if (t.has_value() && *t != *return_type_) {
            error("return type mismatch: function returns " + to_string(*return_type_) +
                  ", expression has type " + to_string(*t));
        }
    }
    void check_stmt_node(const PrintStmt& s) {
        type_of(*s.expr);
    }
    void check_stmt_node(const ExprStmt& s) {
        type_of(*s.expr);
    }
    void check_stmt_node(const VarDecl& v) {
        if (v.initializer.has_value()) {
            std::optional<TypeKind> t = type_of(**v.initializer);
            if (t.has_value() && *t != v.type) {
                error("variable '" + v.name + "' declared as " + to_string(v.type) +
                      ", initializer has type " + to_string(*t));
            }
        }
        auto [it, inserted] = locals_.emplace(v.name, v.type);
        if (!inserted) {
            error("redefinition of variable '" + v.name + "'");
        }
    }

    void check_global_var(const VarDecl& v) {
        // Clear so global initializers don't see previous function's locals.
        locals_.clear();
        if (v.initializer.has_value()) {
            std::optional<TypeKind> t = type_of(**v.initializer);
            if (t.has_value() && *t != v.type) {
                error("variable '" + v.name + "' declared as " + to_string(v.type) +
                      ", initializer has type " + to_string(*t));
            }
        }
    }
    void check_function(const Function& fn) {
        return_type_ = fn.signature.return_type;
        locals_.clear();
        for (const TypedParam& p : fn.signature.params) {
            locals_[p.name] = p.type;
        }
        for (const StmtPtr& s : fn.body) {
            check_stmt(*s);
        }
        return_type_ = std::nullopt;
    }
};

}  // namespace

std::vector<TypeError> check(const ast::Program& program) {
    std::vector<TypeError> errors;
    Checker ch{errors, {}, {}, {}, std::nullopt};

    // Pass 1: collect function signatures and global variables
    for (const TopLevel& top : program.items) {
        std::visit(
            [&ch](const auto& node) {
                if constexpr (std::is_same_v<std::decay_t<decltype(node)>, Function>) {
                    const std::string& name = node.signature.name;
                    if (ch.funcs_.count(name)) {
                        ch.error("redefinition of function '" + name + "'");
                    } else {
                        ch.funcs_.emplace(name, node.signature);
                    }
                } else if constexpr (std::is_same_v<std::decay_t<decltype(node)>, VarDecl>) {
                    if (ch.globals_.count(node.name)) {
                        ch.error("redefinition of global variable '" + node.name + "'");
                    } else {
                        ch.globals_.emplace(node.name, node.type);
                    }
                }
            },
            top.value);
    }

    // Pass 2: check global initializers and function bodies
    for (const TopLevel& top : program.items) {
        std::visit(
            [&ch](const auto& node) {
                if constexpr (std::is_same_v<std::decay_t<decltype(node)>, Function>) {
                    ch.check_function(node);
                } else if constexpr (std::is_same_v<std::decay_t<decltype(node)>, VarDecl>) {
                    ch.check_global_var(node);
                }
            },
            top.value);
    }

    return errors;
}

}  // namespace typecheck
