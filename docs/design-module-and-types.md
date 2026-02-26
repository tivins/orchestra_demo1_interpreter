# Design decision: module layout and type representation

**Status:** Confirmed  
**Scope:** C++20 typed interpreter (parser + AST + VM)

## 1. Module layout

Six modules/namespaces, aligned with the mission pipeline:

| Module   | Responsibility |
|----------|----------------|
| **lexer**  | Tokenization; tokens include type keywords (`int`, `string`, `bool`) |
| **parser** | Grammar with types in function signatures and variable declarations |
| **ast**    | Typed AST nodes (parameter types, return types, variable types) |
| **types**  | Type representation and type-checking (see §2) |
| **codegen**| Validated AST → `std::vector<Instruction>`; symbol table with types |
| **vm**     | As in 314: Value, stack, frames, load, run |

Dependencies: lexer ← parser ← ast ← types ← codegen; vm consumed by codegen/main. No circular dependencies.

## 2. Type representation

Source-level type kinds: **enum** with three discriminants: `Int`, `String`, `Bool` (at least `int` and `string` required).

- Use an **enum class** (e.g. `TypeKind` or `ValueType`) for these three; no polymorphism or overloading.
- VM **runtime values** stay as in 314: `std::variant<int, bool, std::string>` (Value); the enum is for **static** (AST/symbol-table) typing only.

So: **static types** = enum (Int, String, Bool); **runtime values** = existing variant. This matches “types représentés par enum ou variant” by using enum for type annotations and variant for values.

---

*No ADRs present; this document records the confirmed layout and type representation for the greenfield project.*
