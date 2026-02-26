#include "vm/vm.hpp"
#include "codegen/instruction.hpp"
#include <format>
#include <iostream>
#include <optional>
#include <string>
#include <variant>

namespace vm {

void VM::runtime_error(const std::string& message) {
    throw std::runtime_error(
        std::format("VM error at PC {}: {}", pc_, message));
}

void VM::load(const codegen::CodegenResult& result) {
    code_ = result.instructions;
    globals_.clear();
    globals_.resize(result.globals.size(), Value{0});
    pc_to_arity_.clear();
    pc_to_num_locals_.clear();
    for (const auto& [name, fe] : result.functions) {
        (void)name;
        pc_to_arity_[fe.pc] = fe.signature.params.size();
        pc_to_num_locals_[fe.pc] = fe.num_locals;
    }
    stack_.clear();
    frames_.clear();
    pc_ = 0;
}

void VM::run() {
    while (pc_ < code_.size()) {
        execute_one();
    }
}

void VM::execute_one() {
    const codegen::Instruction& inst = code_[pc_];
    using Op = codegen::Opcode;

    auto pop = [this]() -> Value {
        if (stack_.empty())
            runtime_error("stack underflow");
        Value v = std::move(stack_.back());
        stack_.pop_back();
        return v;
    };

    auto pop_int = [&pop, this]() -> int {
        Value v = pop();
        if (auto* p = std::get_if<int>(&v))
            return *p;
        runtime_error("expected int on stack");
    };

    switch (inst.op) {
    case Op::PUSH_I: {
        if (!inst.arg_i.has_value())
            runtime_error("PUSH_I missing arg_i");
        stack_.push_back(Value{*inst.arg_i});
        ++pc_;
        break;
    }
    case Op::PUSH_S: {
        if (!inst.arg_s.has_value())
            runtime_error("PUSH_S missing arg_s");
        stack_.push_back(Value{*inst.arg_s});
        ++pc_;
        break;
    }
    case Op::PUSH_B: {
        if (!inst.arg_b.has_value())
            runtime_error("PUSH_B missing arg_b");
        stack_.push_back(Value{*inst.arg_b});
        ++pc_;
        break;
    }
    case Op::ADD: {
        Value b = pop();
        Value a = pop();
        if (auto* pi = std::get_if<int>(&a)) {
            if (auto* pj = std::get_if<int>(&b)) {
                stack_.push_back(Value{*pi + *pj});
                ++pc_;
                break;
            }
        }
        if (auto* ps = std::get_if<std::string>(&a)) {
            if (auto* pt = std::get_if<std::string>(&b)) {
                stack_.push_back(Value{*ps + *pt});
                ++pc_;
                break;
            }
        }
        runtime_error("ADD requires two ints or two strings");
    }
    case Op::SUB: {
        int j = pop_int();
        int i = pop_int();
        stack_.push_back(Value{i - j});
        ++pc_;
        break;
    }
    case Op::MUL: {
        int j = pop_int();
        int i = pop_int();
        stack_.push_back(Value{i * j});
        ++pc_;
        break;
    }
    case Op::DIV: {
        int j = pop_int();
        int i = pop_int();
        if (j == 0)
            runtime_error("division by zero");
        stack_.push_back(Value{i / j});
        ++pc_;
        break;
    }
    case Op::LOAD_G: {
        if (!inst.arg_i.has_value())
            runtime_error("LOAD_G missing arg_i");
        int slot = *inst.arg_i;
        if (slot < 0 || static_cast<std::size_t>(slot) >= globals_.size())
            runtime_error(std::format("LOAD_G invalid slot {}", slot));
        stack_.push_back(globals_[static_cast<std::size_t>(slot)]);
        ++pc_;
        break;
    }
    case Op::STORE_G: {
        if (!inst.arg_i.has_value())
            runtime_error("STORE_G missing arg_i");
        int slot = *inst.arg_i;
        if (slot < 0 || static_cast<std::size_t>(slot) >= globals_.size())
            runtime_error(std::format("STORE_G invalid slot {}", slot));
        globals_[static_cast<std::size_t>(slot)] = pop();
        ++pc_;
        break;
    }
    case Op::LOAD_L: {
        if (frames_.empty())
            runtime_error("LOAD_L without frame");
        if (!inst.arg_i.has_value())
            runtime_error("LOAD_L missing arg_i");
        int slot = *inst.arg_i;
        std::vector<Value>& locs = frames_.back().locals;
        if (slot < 0 || static_cast<std::size_t>(slot) >= locs.size())
            runtime_error(std::format("LOAD_L invalid slot {}", slot));
        stack_.push_back(locs[static_cast<std::size_t>(slot)]);
        ++pc_;
        break;
    }
    case Op::STORE_L: {
        if (frames_.empty())
            runtime_error("STORE_L without frame");
        if (!inst.arg_i.has_value())
            runtime_error("STORE_L missing arg_i");
        int slot = *inst.arg_i;
        std::vector<Value>& locs = frames_.back().locals;
        if (slot < 0 || static_cast<std::size_t>(slot) >= locs.size())
            runtime_error(std::format("STORE_L invalid slot {}", slot));
        locs[static_cast<std::size_t>(slot)] = pop();
        ++pc_;
        break;
    }
    case Op::CALL: {
        if (!inst.arg_i.has_value())
            runtime_error("CALL missing arg_i");
        std::size_t target = static_cast<std::size_t>(*inst.arg_i);
        if (target >= code_.size())
            runtime_error(std::format("CALL invalid target PC {}", target));
        auto it = pc_to_arity_.find(target);
        if (it == pc_to_arity_.end())
            runtime_error(std::format("CALL unknown function at PC {}", target));
        std::size_t arity = it->second;
        auto it_locals = pc_to_num_locals_.find(target);
        std::size_t num_locals = (it_locals != pc_to_num_locals_.end()) ? it_locals->second : arity;
        if (stack_.size() < arity)
            runtime_error("CALL stack has fewer values than arity");
        Frame frame;
        frame.return_pc = pc_ + 1;
        frame.locals.resize(num_locals);
        for (std::size_t i = 0; i < arity; ++i)
            frame.locals[arity - 1 - i] = std::move(stack_.back()), stack_.pop_back();
        frames_.push_back(std::move(frame));
        pc_ = target;
        break;
    }
    case Op::RET: {
        if (frames_.empty())
            runtime_error("RET without frame");
        Value result = pop();
        std::size_t return_pc = frames_.back().return_pc;
        frames_.pop_back();
        stack_.push_back(std::move(result));
        pc_ = frames_.empty() ? code_.size() : return_pc;
        break;
    }
    case Op::PRINT: {
        Value v = pop();
        std::visit(
            [](const auto& x) {
                if constexpr (std::is_same_v<std::decay_t<decltype(x)>, int>)
                    std::cout << x;
                else if constexpr (std::is_same_v<std::decay_t<decltype(x)>, bool>)
                    std::cout << (x ? "true" : "false");
                else if constexpr (std::is_same_v<std::decay_t<decltype(x)>, std::string>)
                    std::cout << x;
            },
            v);
        std::cout << '\n';
        ++pc_;
        break;
    }
    }
}

}  // namespace vm
