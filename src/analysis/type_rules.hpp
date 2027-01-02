#pragma once
#include "lexer/token/token.hpp"
#include <stdexcept>

namespace type_rules {
std::string typeName(Kind type);
std::string position(const Token& token);
std::invalid_argument error(const Token& token, const std::string& message);
void requireType(Kind actual, Kind expected, const Token& at, const std::string& context);
void requireConvertible(Kind actual, Kind expected, const Token& at, const std::string& context);
Kind unaryType(const Token& op, Kind operand);
Kind castType(const Token& type, Kind operand);
Kind binaryType(const Token& op, Kind left, Kind right);
}
