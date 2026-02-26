#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace codegen {

/// Opcodes compatible with 310/314 VM: stack-based, Value = int | bool | string.
enum class Opcode {
    PUSH_I,   ///< Push integer immediate (arg_i)
    PUSH_S,   ///< Push string immediate (arg_s)
    PUSH_B,   ///< Push bool immediate (arg_b)
    ADD,      ///< int+int or string+string (concat)
    SUB,
    MUL,
    DIV,
    LOAD_G,   ///< Load global slot (arg_i = slot index)
    STORE_G,  ///< Store to global slot (arg_i)
    LOAD_L,   ///< Load local slot (arg_i)
    STORE_L,  ///< Store to local slot (arg_i)
    CALL,     ///< Call function at PC (arg_i = target instruction index)
    RET,
    PRINT,
};

/// A single VM instruction. Payload depends on opcode.
struct Instruction {
    Opcode op{Opcode::RET};
    std::optional<int> arg_i;           ///< PUSH_I value, LOAD_/STORE_ slot, CALL target PC
    std::optional<std::string> arg_s;   ///< PUSH_S literal
    std::optional<bool> arg_b;         ///< PUSH_B literal
};

}  // namespace codegen
