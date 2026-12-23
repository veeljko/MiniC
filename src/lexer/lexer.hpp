#pragma once
#include "token/token.hpp"
#include <string>
#include <string_view>
#include <vector>

class Lexer final {
public:
    static std::vector<Token> consume(std::string source);
    static std::vector<Token> forHighlight(std::string source, std::string_view lexerId);

private:
    Lexer() = delete;
    friend class Consume;

    static std::string normalize(std::string source);
    static Kind keywordOrIdent(std::string_view text);
    static Kind symbol(std::string_view text);
    static void checkNumber(std::string_view text, int line, int column);
    static void checkString(std::string_view text, int line, int column);
};
