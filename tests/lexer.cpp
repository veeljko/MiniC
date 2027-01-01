#include "lexer/lexer.hpp"
#include "lexer/consume/consume.hpp"
#include <catch2/catch_test_macros.hpp>
#include <initializer_list>
#include <stdexcept>
#include <utility>

namespace {
void checkTokens(const std::vector<Token>& tokens,
                 std::initializer_list<std::pair<Kind, std::string_view>> expected) {
    REQUIRE(tokens.size() == expected.size() + 1);
    std::size_t i = 0;
    for (const auto& [kind, text] : expected) {
        CAPTURE(i);
        CHECK(tokens[i].kind == kind);
        CHECK(tokens[i].lexeme == text);
        ++i;
    }
    CHECK(tokens.back().kind == EF);
    CHECK(tokens.back().lexeme.empty());
}
}

TEST_CASE("Empty input produces only EOF at 1:1", "[lexer]") {
    const auto tokens = Lexer::consume("");
    checkTokens(tokens, {});
    CHECK(tokens.back().line == 1);
    CHECK(tokens.back().column == 1);
}

TEST_CASE("Keywords must match a whole identifier with exact case", "[lexer]") {
    checkTokens(Lexer::consume("auto Auto automatic auto_"), {
        {AUTO, "auto"}, {IDENT, "Auto"}, {IDENT, "automatic"}, {IDENT, "auto_"}
    });
    checkTokens(Lexer::consume("int bool string true false if else while print return Int if2 _a9 return_"), {
        {INT, "int"}, {BOOL, "bool"}, {STRING, "string"}, {TRUE, "true"}, {FALSE, "false"},
        {IF, "if"}, {ELSE, "else"}, {WHILE, "while"}, {PRINT, "print"}, {RETURN, "return"},
        {IDENT, "Int"}, {IDENT, "if2"}, {IDENT, "_a9"}, {IDENT, "return_"}
    });
}

TEST_CASE("Float declarations use the keyword and a real literal", "[lexer]") {
    checkTokens(Lexer::consume("float x = 3.14; Float floats"), {
        {FLOAT, "float"}, {IDENT, "x"}, {ASSIGN, "="}, {REAL_LITERAL, "3.14"}, {SEMICOLON, ";"},
        {IDENT, "Float"}, {IDENT, "floats"}
    });
}

TEST_CASE("Adjacent symbols use the longest matching operator", "[lexer]") {
    checkTokens(Lexer::consume("(){},;===!!=<<=>>=+-*/"), {
        {LPAREN, "("}, {RPAREN, ")"}, {LBRACE, "{"}, {RBRACE, "}"},
        {COMMA, ","}, {SEMICOLON, ";"}, {EQUAL_EQUAL, "=="}, {ASSIGN, "="},
        {BANG, "!"}, {BANG_EQUAL, "!="}, {LESS, "<"}, {LESS_EQUAL, "<="},
        {GREATER, ">"}, {GREATER_EQUAL, ">="}, {PLUS, "+"}, {MINUS, "-"},
        {STAR, "*"}, {SLASH, "/"}
    });
}

TEST_CASE("Octal literals require the 0o prefix and digits 0 through 7", "[lexer]") {
    checkTokens(Lexer::consume("0o0+0o1234567 007 0o077"), {
        {OCT_LITERAL, "0o0"}, {PLUS, "+"}, {OCT_LITERAL, "0o1234567"},
        {NUMBER, "007"}, {OCT_LITERAL, "0o077"}
    });
    for (const auto* input : {"0o", "0oA", "0o8", "0o79", "0o187"}) {
        CAPTURE(input);
        REQUIRE_THROWS_AS(Lexer::consume(input), std::runtime_error);
    }
    checkTokens(Consume("0o187;0o7", true).scan(), {{SEMICOLON, ";"}, {OCT_LITERAL, "0o7"}});
}

TEST_CASE("Numeric literals retain their spelling and exponent signs", "[lexer]") {
    checkTokens(Lexer::consume("-42 0 0xAf09 0.25 1e3 2E+5 3.14e-2"), {
        {MINUS, "-"}, {NUMBER, "42"}, {NUMBER, "0"}, {HEX_LITERAL, "0xAf09"},
        {REAL_LITERAL, "0.25"}, {REAL_LITERAL, "1e3"}, {REAL_LITERAL, "2E+5"},
        {REAL_LITERAL, "3.14e-2"}
    });
}

TEST_CASE("Quoted literals preserve quotes, comments and escape sequences", "[lexer]") {
    checkTokens(Lexer::consume(R"("" "a // b" 'x' '\n' '\t' '\r' '\0' '\\' '\'' '\"')"), {
        {STRING_LITERAL, "\"\""}, {STRING_LITERAL, "\"a // b\""}, {CHAR_LITERAL, "'x'"},
        {CHAR_LITERAL, R"('\n')"}, {CHAR_LITERAL, R"('\t')"}, {CHAR_LITERAL, R"('\r')"},
        {CHAR_LITERAL, R"('\0')"}, {CHAR_LITERAL, R"('\\')"}, {CHAR_LITERAL, R"('\'')"},
        {CHAR_LITERAL, R"('\"')"}
    });
}

TEST_CASE("Comments and mixed line endings preserve token positions", "[lexer]") {
    const auto tokens = Lexer::consume("// skip\r\n\tint x\r  = 2;\n//end");
    checkTokens(tokens, {{INT, "int"}, {IDENT, "x"}, {ASSIGN, "="}, {NUMBER, "2"}, {SEMICOLON, ";"}});
    CHECK(tokens[0].line == 2);
    CHECK(tokens[0].column == 2);
    CHECK(tokens[1].column == 6);
    CHECK(tokens[2].line == 3);
    CHECK(tokens[2].column == 3);
    CHECK(tokens.back().line == 4);
    CHECK(tokens.back().column == 6);
}

TEST_CASE("Strict scanning rejects malformed literals and unknown characters", "[lexer]") {
    for (const auto* input : {"@", "0x", "0xG", "1.", "1e", "1E+", "2.3e-",
                              "'", "''", "'ab'", "'\\q'", "'\\b'", "\"open", "\"a\\b\""}) {
        CAPTURE(input);
        REQUIRE_THROWS_AS(Lexer::consume(input), std::runtime_error);
    }
}

TEST_CASE("Strict errors point to the start of the invalid token", "[lexer]") {
    try {
        Lexer::consume("int x;\r\n  1e+");
        FAIL("Expected a lexical error");
    } catch (const std::runtime_error& error) {
        CHECK(std::string_view(error.what()).find("2:3") != std::string_view::npos);
    }
}

TEST_CASE("Highlighting recovers after errors and tolerates incomplete input", "[lexer]") {
    const auto tokens = Consume("int @x = 0x; 1e+ print \"open", true).scan();
    checkTokens(tokens, {{INT, "int"}, {IDENT, "x"}, {ASSIGN, "="}, {SEMICOLON, ";"}, {PRINT, "print"}});
    CHECK(tokens[1].column == 6);
    CHECK(tokens[4].column == 18);
}
