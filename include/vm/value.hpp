#pragma once

#include <string>
#include <variant>

namespace vm {

/// Runtime value: int | bool | string (as in 314).
using Value = std::variant<int, bool, std::string>;

}  // namespace vm
