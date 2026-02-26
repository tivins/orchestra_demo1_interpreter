#include "ast/ast.hpp"
#include "types/type_kind.hpp"
#include <cassert>
#include <iostream>

using namespace ast;
using namespace types;

static void test_type_kind() {
    assert(to_string(TypeKind::Int) == "int");
    assert(to_string(TypeKind::String) == "string");
    assert(to_string(TypeKind::Bool) == "bool");
}

static void test_typed_signature_and_declarations() {
    FunctionSignature sig;
    sig.return_type = TypeKind::Int;
    sig.name = "add";
    sig.params = {{TypeKind::Int, "a"}, {TypeKind::Int, "b"}};
    assert(sig.params.size() == 2);
    assert(sig.params[0].type == TypeKind::Int && sig.params[0].name == "a");

    VarDecl global;
    global.type = TypeKind::Int;
    global.name = "x";
    global.initializer = std::make_unique<Expr>(Expr{LiteralInt{42}});
    assert(global.initializer.has_value());

    ExprPtr ret_expr = std::make_unique<Expr>(Expr{BinaryExpr{
        BinaryOp::Add,
        std::make_unique<Expr>(Expr{Identifier{"a"}}),
        std::make_unique<Expr>(Expr{Identifier{"b"}}),
    }});
    StmtPtr ret = std::make_unique<Stmt>(Stmt{ReturnStmt{std::move(ret_expr)}});
    Function fn;
    fn.signature = std::move(sig);
    fn.body.push_back(std::move(ret));

    Program prog;
    prog.items.push_back(TopLevel{std::variant<Function, VarDecl>(std::move(fn))});
    prog.items.push_back(TopLevel{std::variant<Function, VarDecl>(std::move(global))});
    assert(prog.items.size() == 2);
}

int main() {
    test_type_kind();
    test_typed_signature_and_declarations();
    std::cout << "AST/types tests passed.\n";
    return 0;
}
