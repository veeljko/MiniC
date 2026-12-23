#include "lexer.hpp"
#include "consume/consume.hpp"
#include <charconv>
#include <cstdint>
#include <stdexcept>
#include <utility>

std::vector<Token> Lexer::consume(std::string source) {
    return Consume(std::move(source), false).scan();
}

std::vector<Token> Lexer::forHighlight(std::string source, std::string_view /*lexerId*/) {
    return Consume(std::move(source), true).scan();
}

std::string Lexer::normalize(std::string source) {
    std::size_t write = 0;
    for (std::size_t read = 0; read < source.size(); ++read) {
        char c = source[read];
        if (c == '\r') {
            if (read + 1 < source.size() && source[read + 1] == '\n') ++read;
            c = '\n';
        }
        source[write++] = c;
    }
    source.resize(write);
    return source;
}

Kind Lexer::keywordOrIdent(std::string_view text) {
    if (text == "int") return INT;
    if (text == "bool") return BOOL;
    if (text == "string") return STRING;
    if (text == "true") return TRUE;
    if (text == "false") return FALSE;
    if (text == "if") return IF;
    if (text == "else") return ELSE;
    if (text == "while") return WHILE;
    if (text == "print") return PRINT;
    if (text == "return") return RETURN;
    return IDENT;
}

Kind Lexer::symbol(std::string_view text) {
    if (text == "(") return LPAREN;
    if (text == ")") return RPAREN;
    if (text == "{") return LBRACE;
    if (text == "}") return RBRACE;
    if (text == ",") return COMMA;
    if (text == ";") return SEMICOLON;
    if (text == "=") return ASSIGN;
    if (text == "==") return EQUAL_EQUAL;
    if (text == "!") return BANG;
    if (text == "!=") return BANG_EQUAL;
    if (text == "<") return LESS;
    if (text == "<=") return LESS_EQUAL;
    if (text == ">") return GREATER;
    if (text == ">=") return GREATER_EQUAL;
    if (text == "+") return PLUS;
    if (text == "-") return MINUS;
    if (text == "*") return STAR;
    if (text == "/") return SLASH;
    throw std::invalid_argument("Nepoznat simbol: " + std::string(text));
}

void Lexer::checkNumber(std::string_view text, int line, int column) {
    auto digits = text;
    if (digits.starts_with('+')) digits.remove_prefix(1);
    std::int32_t value;
    const auto end = digits.data() + digits.size();
    const auto result = std::from_chars(digits.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end || text.starts_with("+-")) {
        throw std::runtime_error("Leksicka greska " + std::to_string(line) + ":"
            + std::to_string(column) + ": ceo broj je van opsega int: " + std::string(text));
    }
}

void Lexer::checkString(std::string_view text, int line, int column) {
    for (std::size_t i = 1; i + 1 < text.size(); ++i) {
        const unsigned char c = text[i];
        if (c < 32 || c > 126) {
            throw std::runtime_error("Leksicka greska " + std::to_string(line) + ":"
                + std::to_string(column + i) + ": string literal podrzava samo vidljive ASCII znakove");
        }
    }
}
