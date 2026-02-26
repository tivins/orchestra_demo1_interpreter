#include "ast/ast.hpp"
#include "codegen/codegen.hpp"
#include "types/type_kind.hpp"
#include "vm/vm.hpp"
#include <cassert>
#include <sstream>
#include <iostream>

using namespace ast;
using namespace types;
using namespace codegen;
using namespace vm;

static void test_load_run_return_constant() {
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
    VM vm;
    vm.load(r);
    vm.run();
    assert(vm.pc() >= r.instructions.size());
    assert(vm.stack().empty());
    assert(vm.frames().empty());
}

static void test_add_function_execution() {
    Program prog;
    Function add;
    add.signature.return_type = TypeKind::Int;
    add.signature.name = "add";
    add.signature.params = {{TypeKind::Int, "a"}, {TypeKind::Int, "b"}};
    add.body.push_back(std::make_unique<Stmt>(Stmt{ReturnStmt{
        std::make_unique<Expr>(Expr{BinaryExpr{
            BinaryOp::Add,
            std::make_unique<Expr>(Expr{Identifier{"a"}}),
            std::make_unique<Expr>(Expr{Identifier{"b"}}),
        }})
    }}));
    prog.items.push_back(TopLevel{std::move(add)});

    std::vector<ExprPtr> main_args;
    main_args.push_back(std::make_unique<Expr>(Expr{LiteralInt{2}}));
    main_args.push_back(std::make_unique<Expr>(Expr{LiteralInt{3}}));
    CallExpr call_add;
    call_add.callee = "add";
    call_add.arguments = std::move(main_args);

    Function main_fn;
    main_fn.signature.return_type = TypeKind::Int;
    main_fn.signature.name = "main";
    main_fn.signature.params = {};
    main_fn.body.push_back(std::make_unique<Stmt>(Stmt{
        ReturnStmt{std::make_unique<Expr>(Expr{std::move(call_add)})}
    }));
    prog.items.push_back(TopLevel{std::move(main_fn)});

    CodegenResult r = generate(prog);
    VM vm;
    vm.load(r);
    vm.run();
    assert(vm.stack().empty());
}

static void test_global_var_after_run() {
    Program prog;
    VarDecl v;
    v.type = TypeKind::Int;
    v.name = "x";
    v.initializer = std::make_unique<Expr>(Expr{LiteralInt{10}});
    prog.items.push_back(TopLevel{std::move(v)});

    CodegenResult r = generate(prog);
    VM vm;
    vm.load(r);
    vm.run();
    assert(vm.globals().size() == 1);
    assert(std::get_if<int>(&vm.globals()[0]) != nullptr);
    assert(*std::get_if<int>(&vm.globals()[0]) == 10);
}

static void test_print_output() {
    Program prog;
    Function main_fn;
    main_fn.signature.return_type = TypeKind::Int;
    main_fn.signature.name = "main";
    main_fn.signature.params = {};
    main_fn.body.push_back(std::make_unique<Stmt>(Stmt{
        PrintStmt{std::make_unique<Expr>(Expr{LiteralInt{42}})}
    }));
    main_fn.body.push_back(std::make_unique<Stmt>(Stmt{
        ReturnStmt{std::make_unique<Expr>(Expr{LiteralInt{0}})}
    }));
    prog.items.push_back(TopLevel{std::move(main_fn)});

    CodegenResult r = generate(prog);
    VM vm;
    vm.load(r);

    std::streambuf* old_out = std::cout.rdbuf();
    std::ostringstream capture;
    std::cout.rdbuf(capture.rdbuf());
    vm.run();
    std::cout.rdbuf(old_out);

    assert(capture.str() == "42\n");
}

static void test_string_concat() {
    Program prog;
    Function f;
    f.signature.return_type = TypeKind::String;
    f.signature.name = "main";
    f.signature.params = {};
    f.body.push_back(std::make_unique<Stmt>(Stmt{
        ReturnStmt{std::make_unique<Expr>(Expr{BinaryExpr{
            BinaryOp::Add,
            std::make_unique<Expr>(Expr{LiteralString{"Hello, "}}),
            std::make_unique<Expr>(Expr{LiteralString{"World"}}),
        }})}
    }));
    prog.items.push_back(TopLevel{std::move(f)});

    CodegenResult r = generate(prog);
    VM vm;
    vm.load(r);
    vm.run();
    assert(vm.stack().empty());
}

static void test_call_add_and_print() {
    Program prog;
    Function add;
    add.signature.return_type = TypeKind::Int;
    add.signature.name = "add";
    add.signature.params = {{TypeKind::Int, "a"}, {TypeKind::Int, "b"}};
    add.body.push_back(std::make_unique<Stmt>(Stmt{ReturnStmt{
        std::make_unique<Expr>(Expr{BinaryExpr{
            BinaryOp::Add,
            std::make_unique<Expr>(Expr{Identifier{"a"}}),
            std::make_unique<Expr>(Expr{Identifier{"b"}}),
        }})
    }}));
    prog.items.push_back(TopLevel{std::move(add)});

    std::vector<ExprPtr> main_args;
    main_args.push_back(std::make_unique<Expr>(Expr{LiteralInt{2}}));
    main_args.push_back(std::make_unique<Expr>(Expr{LiteralInt{3}}));
    CallExpr call_add;
    call_add.callee = "add";
    call_add.arguments = std::move(main_args);

    Function main_fn;
    main_fn.signature.return_type = TypeKind::Int;
    main_fn.signature.name = "main";
    main_fn.signature.params = {};
    main_fn.body.push_back(std::make_unique<Stmt>(Stmt{
        PrintStmt{std::make_unique<Expr>(Expr{std::move(call_add)})}
    }));
    main_fn.body.push_back(std::make_unique<Stmt>(Stmt{
        ReturnStmt{std::make_unique<Expr>(Expr{LiteralInt{0}})}
    }));
    prog.items.push_back(TopLevel{std::move(main_fn)});

    CodegenResult r = generate(prog);
    VM vm;
    vm.load(r);

    std::streambuf* old_out = std::cout.rdbuf();
    std::ostringstream capture;
    std::cout.rdbuf(capture.rdbuf());
    vm.run();
    std::cout.rdbuf(old_out);

    assert(capture.str() == "5\n");
}

int main() {
    test_load_run_return_constant();
    test_add_function_execution();
    test_global_var_after_run();
    test_print_output();
    test_string_concat();
    test_call_add_and_print();
    std::cout << "VM tests passed.\n";
    return 0;
}
