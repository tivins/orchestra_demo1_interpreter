#include "ast/ast.hpp"
#include "typecheck/typecheck.hpp"
#include "types/type_kind.hpp"
#include <cassert>
#include <iostream>

using namespace ast;
using namespace types;
using namespace typecheck;

static Program make_valid_program() {
    Program prog;
    Function add;
    add.signature.return_type = TypeKind::Int;
    add.signature.name = "add";
    add.signature.params = {{TypeKind::Int, "a"}, {TypeKind::Int, "b"}};
    ExprPtr ret_expr = std::make_unique<Expr>(Expr{BinaryExpr{
        BinaryOp::Add,
        std::make_unique<Expr>(Expr{Identifier{"a"}}),
        std::make_unique<Expr>(Expr{Identifier{"b"}}),
    }});
    add.body.push_back(std::make_unique<Stmt>(Stmt{ReturnStmt{std::move(ret_expr)}}));
    prog.items.push_back(TopLevel{std::variant<Function, VarDecl>(std::move(add))});

    VarDecl x_decl;
    x_decl.type = TypeKind::Int;
    x_decl.name = "x";
    x_decl.initializer = std::make_unique<Expr>(Expr{LiteralInt{2}});
    prog.items.push_back(TopLevel{std::variant<Function, VarDecl>(VarDecl{std::move(x_decl)})});

    VarDecl y_decl;
    y_decl.type = TypeKind::Int;
    y_decl.name = "y";
    y_decl.initializer = std::make_unique<Expr>(Expr{LiteralInt{3}});
    prog.items.push_back(TopLevel{std::variant<Function, VarDecl>(VarDecl{std::move(y_decl)})});

    VarDecl who_decl;
    who_decl.type = TypeKind::String;
    who_decl.name = "who";
    who_decl.initializer = std::make_unique<Expr>(Expr{LiteralString{"World"}});
    prog.items.push_back(TopLevel{std::variant<Function, VarDecl>(VarDecl{std::move(who_decl)})});

    return prog;
}

static void test_valid_program_passes() {
    Program prog = make_valid_program();
    std::vector<TypeError> err = check(prog);
    assert(err.empty() && "valid program must pass type check");
}

static void test_int_var_string_init_rejected() {
    Program prog;
    VarDecl v;
    v.type = TypeKind::Int;
    v.name = "x";
    v.initializer = std::make_unique<Expr>(Expr{LiteralString{"hello"}});
    prog.items.push_back(TopLevel{std::variant<Function, VarDecl>(VarDecl{std::move(v)})});
    std::vector<TypeError> err = check(prog);
    assert(!err.empty());
    assert(err[0].message.find("declared as int") != std::string::npos);
    assert(err[0].message.find("initializer") != std::string::npos);
}

static void test_call_wrong_arg_type_rejected() {
    Program prog = make_valid_program();
    Function f;
    f.signature.return_type = TypeKind::Int;
    f.signature.name = "main";
    f.signature.params = {};
    std::vector<ExprPtr> args;
    args.push_back(std::make_unique<Expr>(Expr{LiteralString{"a"}}));
    args.push_back(std::make_unique<Expr>(Expr{LiteralString{"b"}}));
    ExprPtr call_expr = std::make_unique<Expr>(Expr{CallExpr{"add", std::move(args)}});
    f.body.push_back(std::make_unique<Stmt>(Stmt{PrintStmt{std::move(call_expr)}}));
    prog.items.insert(prog.items.begin(), TopLevel{std::move(f)});
    std::vector<TypeError> err = check(prog);
    assert(!err.empty());
    assert(err[0].message.find("add") != std::string::npos);
    assert(err[0].message.find("expected int") != std::string::npos || err[0].message.find("argument") != std::string::npos);
}

static void test_string_var_int_init_rejected() {
    Program prog;
    VarDecl v;
    v.type = TypeKind::String;
    v.name = "z";
    v.initializer = std::make_unique<Expr>(Expr{LiteralInt{42}});
    prog.items.push_back(TopLevel{std::variant<Function, VarDecl>(VarDecl{std::move(v)})});
    std::vector<TypeError> err = check(prog);
    assert(!err.empty());
    assert(err[0].message.find("declared as string") != std::string::npos);
    assert(err[0].message.find("initializer") != std::string::npos);
}

static void test_return_type_mismatch_rejected() {
    Program prog;
    Function f;
    f.signature.return_type = TypeKind::Int;
    f.signature.name = "bad";
    f.signature.params = {};
    ExprPtr ret_val = std::make_unique<Expr>(Expr{LiteralString{"oops"}});
    f.body.push_back(std::make_unique<Stmt>(Stmt{ReturnStmt{std::move(ret_val)}}));
    prog.items.push_back(TopLevel{std::move(f)});
    std::vector<TypeError> err = check(prog);
    assert(!err.empty());
    assert(err[0].message.find("return") != std::string::npos);
}

static void test_undefined_variable_rejected() {
    Program prog;
    Function f;
    f.signature.return_type = TypeKind::Int;
    f.signature.name = "f";
    f.signature.params = {};
    ExprPtr id_expr = std::make_unique<Expr>(Expr{Identifier{"nonexistent"}});
    f.body.push_back(std::make_unique<Stmt>(Stmt{ReturnStmt{std::move(id_expr)}}));
    prog.items.push_back(TopLevel{std::move(f)});
    std::vector<TypeError> err = check(prog);
    assert(!err.empty());
    assert(err[0].message.find("undefined variable") != std::string::npos);
}

static void test_undefined_function_rejected() {
    Program prog;
    Function f;
    f.signature.return_type = TypeKind::Int;
    f.signature.name = "f";
    f.signature.params = {};
    ExprPtr call_expr = std::make_unique<Expr>(Expr{CallExpr{"no_such_func", {}}});
    f.body.push_back(std::make_unique<Stmt>(Stmt{ReturnStmt{std::move(call_expr)}}));
    prog.items.push_back(TopLevel{std::move(f)});
    std::vector<TypeError> err = check(prog);
    assert(!err.empty());
    assert(err[0].message.find("undefined function") != std::string::npos);
}

static void test_binary_op_string_plus_int_rejected() {
    Program prog;
    Function f;
    f.signature.return_type = TypeKind::String;
    f.signature.name = "f";
    f.signature.params = {};
    ExprPtr bin_expr = std::make_unique<Expr>(Expr{BinaryExpr{
        BinaryOp::Add,
        std::make_unique<Expr>(Expr{LiteralString{"a"}}),
        std::make_unique<Expr>(Expr{LiteralInt{1}}),
    }});
    f.body.push_back(std::make_unique<Stmt>(Stmt{ReturnStmt{std::move(bin_expr)}}));
    prog.items.push_back(TopLevel{std::move(f)});
    std::vector<TypeError> err = check(prog);
    assert(!err.empty());
    assert(err[0].message.find("'+'") != std::string::npos || err[0].message.find("operands") != std::string::npos);
}

int main() {
    test_valid_program_passes();
    test_int_var_string_init_rejected();
    test_call_wrong_arg_type_rejected();
    test_string_var_int_init_rejected();
    test_return_type_mismatch_rejected();
    test_undefined_variable_rejected();
    test_undefined_function_rejected();
    test_binary_op_string_plus_int_rejected();
    std::cout << "Typecheck tests passed.\n";
    return 0;
}
