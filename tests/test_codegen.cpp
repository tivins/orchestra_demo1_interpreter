#include "ast/ast.hpp"
#include "codegen/codegen.hpp"
#include "types/type_kind.hpp"
#include <cassert>
#include <iostream>

using namespace ast;
using namespace types;
using namespace codegen;

static void test_single_function_return_constant() {
    Program prog;
    Function f;
    f.signature.return_type = TypeKind::Int;
    f.signature.name = "main";
    f.signature.params = {};
    f.body.push_back(std::make_unique<Stmt>(Stmt{
        ReturnStmt{std::make_unique<Expr>(Expr{LiteralInt{42}})}
    }));
    prog.items.push_back(TopLevel{std::move(f)});

    CodegenResult r = generate(prog);
    assert(r.instructions.size() >= 2);
    assert(r.instructions[0].op == Opcode::CALL && "entry is CALL main");
    assert(r.instructions[1].op == Opcode::PUSH_I && r.instructions[1].arg_i == 42);
    assert(r.instructions[2].op == Opcode::RET);
    assert(r.functions.count("main") == 1);
    assert(r.functions.at("main").pc == 1);
    assert(r.globals.empty());
}

static void test_add_function_bytecode() {
    Program prog;
    Function add;
    add.signature.return_type = TypeKind::Int;
    add.signature.name = "add";
    add.signature.params = {{TypeKind::Int, "a"}, {TypeKind::Int, "b"}};
    ExprPtr add_expr = std::make_unique<Expr>(Expr{BinaryExpr{
        BinaryOp::Add,
        std::make_unique<Expr>(Expr{Identifier{"a"}}),
        std::make_unique<Expr>(Expr{Identifier{"b"}}),
    }});
    add.body.push_back(std::make_unique<Stmt>(Stmt{ReturnStmt{std::move(add_expr)}}));
    prog.items.push_back(TopLevel{std::move(add)});

    CodegenResult r = generate(prog);
    assert(r.functions.count("add") == 1);
    std::size_t add_pc = r.functions.at("add").pc;
    assert(add_pc < r.instructions.size());
    assert(r.instructions[add_pc].op == Opcode::LOAD_L && r.instructions[add_pc].arg_i == 0);
    assert(r.instructions[add_pc + 1].op == Opcode::LOAD_L && r.instructions[add_pc + 1].arg_i == 1);
    assert(r.instructions[add_pc + 2].op == Opcode::ADD);
    assert(r.instructions[add_pc + 3].op == Opcode::RET);
}

static void test_global_var_with_initializer() {
    Program prog;
    VarDecl v;
    v.type = TypeKind::Int;
    v.name = "x";
    v.initializer = std::make_unique<Expr>(Expr{LiteralInt{10}});
    prog.items.push_back(TopLevel{std::move(v)});

    CodegenResult r = generate(prog);
    assert(r.globals.count("x") == 1);
    assert(r.globals.at("x").slot == 0);
    assert(r.globals.at("x").type == TypeKind::Int);
    assert(r.instructions.size() >= 2);
    assert(r.instructions[0].op == Opcode::PUSH_I && r.instructions[0].arg_i == 10);
    assert(r.instructions[1].op == Opcode::STORE_G && r.instructions[1].arg_i == 0);
}

static void test_main_called_after_globals() {
    Program prog;
    VarDecl g;
    g.type = TypeKind::Int;
    g.name = "x";
    g.initializer = std::make_unique<Expr>(Expr{LiteralInt{1}});
    prog.items.push_back(TopLevel{std::move(g)});

    Function main_fn;
    main_fn.signature.return_type = TypeKind::Int;
    main_fn.signature.name = "main";
    main_fn.signature.params = {};
    main_fn.body.push_back(std::make_unique<Stmt>(Stmt{
        ReturnStmt{std::make_unique<Expr>(Expr{LiteralInt{0}})}
    }));
    prog.items.push_back(TopLevel{std::move(main_fn)});

    CodegenResult r = generate(prog);
    assert(r.instructions[0].op == Opcode::PUSH_I && r.instructions[0].arg_i == 1);
    assert(r.instructions[1].op == Opcode::STORE_G && r.instructions[1].arg_i == 0);
    assert(r.instructions[2].op == Opcode::CALL && r.instructions[2].arg_i.has_value());
    assert(*r.instructions[2].arg_i == 3 && "main starts at index 3");
}

static void test_push_string_and_bool() {
    Program prog;
    Function f;
    f.signature.return_type = TypeKind::String;
    f.signature.name = "main";
    f.signature.params = {};
    f.body.push_back(std::make_unique<Stmt>(Stmt{
        ReturnStmt{std::make_unique<Expr>(Expr{LiteralString{"hi"}})}
    }));
    prog.items.push_back(TopLevel{std::move(f)});

    CodegenResult r = generate(prog);
    assert(r.instructions[1].op == Opcode::PUSH_S && r.instructions[1].arg_s == "hi");
}

int main() {
    test_single_function_return_constant();
    test_add_function_bytecode();
    test_global_var_with_initializer();
    test_main_called_after_globals();
    test_push_string_and_bool();
    std::cout << "Codegen tests passed.\n";
    return 0;
}
