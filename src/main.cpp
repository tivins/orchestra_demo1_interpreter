#include "codegen/codegen.hpp"
#include "codegen/instruction.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "typecheck/typecheck.hpp"
#include "vm/vm.hpp"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

std::string read_all(std::istream& in) {
    std::ostringstream buf;
    buf << in.rdbuf();
    return buf.str();
}

void dump_instruction(const codegen::Instruction& i, std::ostream& out) {
    using codegen::Opcode;
    switch (i.op) {
        case Opcode::PUSH_I:
            out << "PUSH_I " << (i.arg_i ? *i.arg_i : 0) << '\n';
            break;
        case Opcode::PUSH_S:
            out << "PUSH_S \"" << (i.arg_s ? *i.arg_s : "") << "\"\n";
            break;
        case Opcode::PUSH_B:
            out << "PUSH_B " << (i.arg_b && *i.arg_b ? "true" : "false") << '\n';
            break;
        case Opcode::ADD:  out << "ADD\n"; break;
        case Opcode::SUB:  out << "SUB\n"; break;
        case Opcode::MUL:  out << "MUL\n"; break;
        case Opcode::DIV:  out << "DIV\n"; break;
        case Opcode::LOAD_G:
            out << "LOAD_G " << (i.arg_i ? *i.arg_i : 0) << '\n';
            break;
        case Opcode::STORE_G:
            out << "STORE_G " << (i.arg_i ? *i.arg_i : 0) << '\n';
            break;
        case Opcode::LOAD_L:
            out << "LOAD_L " << (i.arg_i ? *i.arg_i : 0) << '\n';
            break;
        case Opcode::STORE_L:
            out << "STORE_L " << (i.arg_i ? *i.arg_i : 0) << '\n';
            break;
        case Opcode::CALL:
            out << "CALL " << (i.arg_i ? *i.arg_i : 0) << '\n';
            break;
        case Opcode::RET:  out << "RET\n"; break;
        case Opcode::PRINT: out << "PRINT\n"; break;
    }
}

void dump_bytecode(const codegen::CodegenResult& result, std::ostream& out) {
    for (const auto& inst : result.instructions)
        dump_instruction(inst, out);
}

}  // namespace

int main(int argc, char* argv[]) {
    bool dump_bytecode_flag = false;
    std::string out_path;
    std::string source_path;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--dump-bytecode") {
            dump_bytecode_flag = true;
        } else if (arg == "-o") {
            if (i + 1 >= argc) {
                std::cerr << "error: -o requires an output path\n";
                return EXIT_FAILURE;
            }
            out_path = argv[++i];
        } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "error: unknown option " << arg << '\n';
            return EXIT_FAILURE;
        } else {
            source_path = arg;
        }
    }

    std::string source;
    if (source_path.empty()) {
        source = read_all(std::cin);
    } else {
        std::ifstream f(source_path);
        if (!f) {
            std::cerr << "error: cannot open " << source_path << '\n';
            return EXIT_FAILURE;
        }
        source = read_all(f);
    }

    std::vector<lexer::Token> tokens = lexer::tokenize(source);
    parser::ParseResult parse_result = parser::parse(std::move(tokens));
    if (!parse_result.error.empty()) {
        std::cerr << "parse error: " << parse_result.error << '\n';
        return EXIT_FAILURE;
    }
    if (!parse_result.program) {
        std::cerr << "parse error: no program\n";
        return EXIT_FAILURE;
    }

    std::vector<typecheck::TypeError> type_errors = typecheck::check(*parse_result.program);
    if (!type_errors.empty()) {
        for (const auto& e : type_errors)
            std::cerr << "type error: " << e.message << '\n';
        return EXIT_FAILURE;
    }

    codegen::CodegenResult code = codegen::generate(*parse_result.program);

    if (!out_path.empty()) {
        std::ofstream f(out_path);
        if (!f) {
            std::cerr << "error: cannot write " << out_path << '\n';
            return EXIT_FAILURE;
        }
        dump_bytecode(code, f);
        return EXIT_SUCCESS;
    }
    if (dump_bytecode_flag) {
        dump_bytecode(code, std::cout);
        return EXIT_SUCCESS;
    }

    vm::VM vm;
    vm.load(code);
    try {
        vm.run();
    } catch (const std::exception& e) {
        std::cerr << "runtime error: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
