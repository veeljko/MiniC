#include "token.hpp"
#include <utility>

Token::Token(Kind kind, std::string lexeme, int line, int column)
    : kind(kind), lexeme(std::move(lexeme)), line(line), column(column) {}
