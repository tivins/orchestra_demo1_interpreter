#pragma once

#include "lexer/token.hpp"
#include <string>
#include <vector>

namespace lexer {

std::vector<Token> tokenize(std::string_view source);

}
