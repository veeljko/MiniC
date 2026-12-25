#include "token.hpp"
#include <tuple>
#include <utility>

Token::Token(Kind kind, std::string lexeme, int line, int column)
    : kind(kind), lexeme(std::move(lexeme)), line(line), column(column) {}

bool Token::operator<(const Token& other) const {
    return std::tie(line, column, kind, lexeme)
         < std::tie(other.line, other.column, other.kind, other.lexeme);
}
