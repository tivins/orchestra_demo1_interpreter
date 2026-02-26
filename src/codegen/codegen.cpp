#include "codegen/codegen.hpp"
#include "types/type_kind.hpp"
#include <cassert>
#include <optional>
#include <unordered_map>
#include <vector>

namespace codegen {

namespace {

using namespace ast;
using namespace types;

struct Generator {
    std::vector<Instruction> fn_instructions;
    std::unordered_map<std::string, std::size_t> func_offset;  // name -> offset in fn_instructions
    std::unordered_map<std::string, std::size_t> func_num_locals;  // name -> total local slots
    std::vector<std::pair<std::string, VarSlot>> globals_ordered;
    std::unordered_map<std::string, ast::FunctionSignature> func_sigs;

    std::unordered_map<std::string, std::size_t> locals_;
    std::size_t next_slot_{0};

    void emit(Instruction i) {
        fn_instructions.push_back(std::move(i));
    }

    void emit_expr(const Expr& expr, std::vector<Instruction>& out) {
        std::visit(
            [this, &out](const auto& node) { this->emit_expr_node(node, out); },
            expr.value);
    }

    void emit_expr_node(const LiteralInt& lit, std::vector<Instruction>& out) {
        Instruction i;
        i.op = Opcode::PUSH_I;
        i.arg_i = lit.value;
        out.push_back(std::move(i));
    }
    void emit_expr_node(const LiteralString& lit, std::vector<Instruction>& out) {
        Instruction i;
        i.op = Opcode::PUSH_S;
        i.arg_s = lit.value;
        out.push_back(std::move(i));
    }
    void emit_expr_node(const LiteralBool& lit, std::vector<Instruction>& out) {
        Instruction i;
        i.op = Opcode::PUSH_B;
        i.arg_b = lit.value;
        out.push_back(std::move(i));
    }
    void emit_expr_node(const Identifier& id, std::vector<Instruction>& out) {
        auto lit = locals_.find(id.name);
        if (lit != locals_.end()) {
            Instruction i;
            i.op = Opcode::LOAD_L;
            i.arg_i = static_cast<int>(lit->second);
            out.push_back(std::move(i));
            return;
        }
        for (std::size_t g = 0; g < globals_ordered.size(); ++g) {
            if (globals_ordered[g].first == id.name) {
                Instruction i;
                i.op = Opcode::LOAD_G;
                i.arg_i = static_cast<int>(g);
                out.push_back(std::move(i));
                return;
            }
        }
        assert(false && "undefined variable in codegen (should have been type-checked)");
    }
    void emit_expr_node(const BinaryExpr& bin, std::vector<Instruction>& out) {
        emit_expr(*bin.left, out);
        emit_expr(*bin.right, out);
        Instruction i;
        switch (bin.op) {
            case BinaryOp::Add: i.op = Opcode::ADD; break;
            case BinaryOp::Sub: i.op = Opcode::SUB; break;
            case BinaryOp::Mul: i.op = Opcode::MUL; break;
            case BinaryOp::Div: i.op = Opcode::DIV; break;
        }
        out.push_back(std::move(i));
    }
    void emit_expr_node(const CallExpr& call, std::vector<Instruction>& out) {
        for (const ExprPtr& arg : call.arguments) {
            emit_expr(*arg, out);
        }
        Instruction i;
        i.op = Opcode::CALL;
        auto it = func_offset.find(call.callee);
        assert(it != func_offset.end() && "undefined function in codegen");
        i.arg_i = static_cast<int>(it->second);
        out.push_back(std::move(i));
    }

    void emit_expr_into_fn(const Expr& expr) {
        emit_expr(expr, fn_instructions);
    }

    void emit_stmt(const Stmt& stmt) {
        std::visit([this](const auto& node) { this->emit_stmt_node(node); }, stmt.value);
    }
    void emit_stmt_node(const ReturnStmt& s) {
        emit_expr_into_fn(*s.expr);
        Instruction i;
        i.op = Opcode::RET;
        fn_instructions.push_back(std::move(i));
    }
    void emit_stmt_node(const PrintStmt& s) {
        emit_expr_into_fn(*s.expr);
        Instruction i;
        i.op = Opcode::PRINT;
        fn_instructions.push_back(std::move(i));
    }
    void emit_stmt_node(const ExprStmt& s) {
        emit_expr_into_fn(*s.expr);
    }
    void emit_stmt_node(const VarDecl& v) {
        if (v.initializer.has_value()) {
            emit_expr_into_fn(**v.initializer);
        } else {
            Instruction i;
            i.op = Opcode::PUSH_I;
            i.arg_i = 0;
            fn_instructions.push_back(std::move(i));
        }
        Instruction i;
        i.op = Opcode::STORE_L;
        i.arg_i = static_cast<int>(next_slot_);
        fn_instructions.push_back(std::move(i));
        locals_[v.name] = next_slot_++;
    }

    void emit_function(const Function& fn) {
        func_offset[fn.signature.name] = fn_instructions.size();
        func_sigs[fn.signature.name] = fn.signature;
        locals_.clear();
        next_slot_ = 0;
        for (const TypedParam& p : fn.signature.params) {
            locals_[p.name] = next_slot_++;
        }
        for (const StmtPtr& s : fn.body) {
            emit_stmt(*s);
        }
        func_num_locals[fn.signature.name] = next_slot_;
    }
};

}  // namespace

CodegenResult generate(const ast::Program& program) {
    Generator gen;

    // Collect globals (order) and function signatures
    for (const TopLevel& top : program.items) {
        std::visit(
            [&gen](const auto& node) {
                if constexpr (std::is_same_v<std::decay_t<decltype(node)>, Function>) {
                    gen.func_sigs[node.signature.name] = node.signature;
                } else if constexpr (std::is_same_v<std::decay_t<decltype(node)>, VarDecl>) {
                    std::size_t slot = gen.globals_ordered.size();
                    gen.globals_ordered.push_back({node.name, VarSlot{slot, node.type}});
                }
            },
            top.value);
    }

    // Emit all function bodies into fn_instructions (offsets recorded in func_offset)
    for (const TopLevel& top : program.items) {
        std::visit(
            [&gen](const auto& node) {
                if constexpr (std::is_same_v<std::decay_t<decltype(node)>, Function>) {
                    gen.emit_function(node);
                }
            },
            top.value);
    }

    std::vector<Instruction> result;

    // Build global initializers (CALL targets are still offsets into fn_instructions)
    std::vector<Instruction> global_inits;
    for (std::size_t g = 0; g < gen.globals_ordered.size(); ++g) {
        const std::string& name = gen.globals_ordered[g].first;
        const TopLevel* item = nullptr;
        for (const TopLevel& top : program.items) {
            const VarDecl* v = std::get_if<VarDecl>(&top.value);
            if (v && v->name == name) {
                item = &top;
                break;
            }
        }
        assert(item);
        const VarDecl& v = std::get<VarDecl>(item->value);
        if (v.initializer.has_value()) {
            Generator g2;
            g2.globals_ordered = gen.globals_ordered;
            g2.func_offset = gen.func_offset;
            g2.emit_expr(**v.initializer, global_inits);
        } else {
            Instruction i;
            i.op = Opcode::PUSH_I;
            i.arg_i = 0;
            global_inits.push_back(std::move(i));
        }
        Instruction store;
        store.op = Opcode::STORE_G;
        store.arg_i = static_cast<int>(g);
        global_inits.push_back(std::move(store));
    }
    const std::size_t fn_block_start = global_inits.size() + 1;
    for (Instruction& inst : global_inits) {
        if (inst.op == Opcode::CALL && inst.arg_i.has_value()) {
            inst.arg_i = static_cast<int>(fn_block_start + static_cast<std::size_t>(*inst.arg_i));
        }
    }
    result = std::move(global_inits);

    const std::size_t main_pc = result.size() + 1;
    auto it_main = gen.func_offset.find("main");
    if (it_main != gen.func_offset.end()) {
        Instruction call_main;
        call_main.op = Opcode::CALL;
        call_main.arg_i = static_cast<int>(main_pc + it_main->second);
        result.push_back(std::move(call_main));
    }

    for (Instruction& inst : gen.fn_instructions) {
        if (inst.op == Opcode::CALL && inst.arg_i.has_value()) {
            inst.arg_i = static_cast<int>(main_pc + static_cast<std::size_t>(*inst.arg_i));
        }
        result.push_back(std::move(inst));
    }

    CodegenResult cr;
    cr.instructions = std::move(result);
    for (const auto& [name, vs] : gen.globals_ordered) {
        cr.globals[name] = vs;
    }
    for (const auto& [name, sig] : gen.func_sigs) {
        auto it = gen.func_offset.find(name);
        if (it != gen.func_offset.end()) {
            std::size_t num_locals = 0;
            auto it_n = gen.func_num_locals.find(name);
            if (it_n != gen.func_num_locals.end())
                num_locals = it_n->second;
            cr.functions[name] = FuncEntry{main_pc + it->second, num_locals, sig};
        }
    }
    return cr;
}

}  // namespace codegen
