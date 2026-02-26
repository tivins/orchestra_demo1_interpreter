#pragma once

#include "codegen/codegen.hpp"
#include "vm/value.hpp"
#include <cstddef>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace vm {

/// Single call frame: return address and local slots.
struct Frame {
    std::size_t return_pc{0};
    std::vector<Value> locals;
};

/// VM state: bytecode, globals, stack, call frames.
/// Compatible with 310/314 opcodes; Value is variant<int, bool, string>.
class VM {
public:
    /// Load bytecode from codegen result. Builds PC→arity map from functions.
    void load(const codegen::CodegenResult& result);

    /// Execute from PC 0 until past end of program. Uses stdout for PRINT.
    /// Throws std::runtime_error on type/stack errors (e.g. ADD with wrong types).
    void run();

    /// Accessors for tests / debugging.
    const std::vector<codegen::Instruction>& instructions() const { return code_; }
    std::size_t pc() const { return pc_; }
    const std::vector<Value>& stack() const { return stack_; }
    const std::vector<Frame>& frames() const { return frames_; }
    const std::vector<Value>& globals() const { return globals_; }

private:
    std::vector<codegen::Instruction> code_;
    std::vector<Value> globals_;
    std::unordered_map<std::size_t, std::size_t> pc_to_arity_;
    std::unordered_map<std::size_t, std::size_t> pc_to_num_locals_;
    std::vector<Value> stack_;
    std::vector<Frame> frames_;
    std::size_t pc_{0};

    void execute_one();
    [[noreturn]] void runtime_error(const std::string& message);
};

}  // namespace vm
