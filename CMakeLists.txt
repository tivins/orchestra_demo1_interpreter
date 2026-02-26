cmake_minimum_required(VERSION 3.16)
project(interpreter_typed LANGUAGES CXX VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(lexer_lib
  src/lexer/lexer.cpp
)
target_include_directories(lexer_lib PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(test_lexer tests/test_lexer.cpp)
target_link_libraries(test_lexer PRIVATE lexer_lib)

add_executable(test_ast tests/test_ast.cpp)
target_include_directories(test_ast PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(typecheck_lib src/typecheck/typecheck.cpp)
target_include_directories(typecheck_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(parser_lib src/parser/parser.cpp)
target_include_directories(parser_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(parser_lib PUBLIC lexer_lib)

add_executable(test_typecheck tests/test_typecheck.cpp)
target_link_libraries(test_typecheck PRIVATE typecheck_lib)

add_library(codegen_lib src/codegen/codegen.cpp)
target_include_directories(codegen_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(test_codegen tests/test_codegen.cpp)
target_link_libraries(test_codegen PRIVATE codegen_lib)

add_library(vm_lib src/vm/vm.cpp)
target_include_directories(vm_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(vm_lib PUBLIC codegen_lib)

add_executable(test_vm tests/test_vm.cpp)
target_link_libraries(test_vm PRIVATE vm_lib)

add_executable(interpreter src/main.cpp)
target_link_libraries(interpreter PRIVATE lexer_lib parser_lib typecheck_lib codegen_lib vm_lib)

include(CTest)
add_test(NAME LexerTests COMMAND test_lexer)
add_test(NAME AstTypesTests COMMAND test_ast)
add_test(NAME TypecheckTests COMMAND test_typecheck)
add_test(NAME CodegenTests COMMAND test_codegen)
add_test(NAME VMTests COMMAND test_vm)
