#include "analysis/name_resolver/name_resolver.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include <catch2/catch_test_macros.hpp>
#include <sstream>

namespace {
ast::Program parse(const std::string& source) {
    return RecursiveParser(Lexer::consume(source)).parse();
}
}

TEST_CASE("Initializers see the outer name before shadowing it", "[resolver]") {
    std::ostringstream report;
    NameResolver resolver(report);
    auto variables = resolver.analyze(parse(
        "int f(int x) {\n"
        "  { int x = x; print(x); }\n"
        "  return x;\n"
        "}"));
    REQUIRE(variables.size() == 5);
    CHECK(variables.at(Token(IDENT, "x", 2, 13)).name.line == 1);
    CHECK(variables.at(Token(IDENT, "x", 2, 22)).name.line == 2);
    CHECK(variables.at(Token(IDENT, "x", 3, 10)).name.line == 1);
    CHECK(variables.at(Token(IDENT, "x", 3, 10)).type == INT);
    CHECK(report.str() ==
        "> funkcija f\n"
        "  parametar x: int @1:11\n"
        "  > blok\n"
        "    upotreba x @2:13 -> deklaracija @1:11\n"
        "    deklaracija x: int @2:9\n"
        "    upotreba x @2:22 -> deklaracija @2:9\n"
        "  upotreba x @3:10 -> deklaracija @1:11\n");
}

TEST_CASE("Parameters and local declarations share the function scope", "[resolver]") {
    std::ostringstream report;
    NameResolver resolver(report);
    for (auto source : {"int f(int x, bool x){}", "int f(int x){int x=0;}",
                        "int f(){int x=0; bool x=true;}"}) {
        CAPTURE(source);
        auto program = parse(source);
        try {
            resolver.analyze(program);
            FAIL("Expected duplicate declaration");
        } catch (const std::invalid_argument& error) {
            CHECK(std::string_view(error.what()).find("prvi put 1:") != std::string_view::npos);
        }
    }
}

TEST_CASE("Undeclared names fail in every scope and expression context", "[resolver]") {
    std::ostringstream report;
    NameResolver resolver(report);
    for (auto source : {
        "int f(){int x=x;}", "int f(){x=1;}", "int f(){int a=1; a=x;}",
        "int f(){if(true) int x=1; else print(x);}",
        "int f(){if(true) {} else int x=1; return x;}",
        "int f(){while(true){int x=1;} return x;}",
        "int f(){int x=1;} int g(){return x;}",
        "int f(){g(1,x);}", "int f(){return g(1,-x+1);}",
        "int f(){if(!x) return 1;}", "int f(){while(1<x){}}"}) {
        CAPTURE(source);
        auto program = parse(source);
        REQUIRE_THROWS_AS(resolver.analyze(program), std::invalid_argument);
    }
    CHECK(resolver.analyze(parse("int f(){return 0;}")).empty());
}

TEST_CASE("Resolver tracks assignments and call arguments across branches", "[resolver]") {
    std::ostringstream report;
    NameResolver resolver(report);
    auto vars = resolver.analyze(parse(
        "int f(bool b){ int x=0; while(b){ x=x+1; } "
        "if(b) g(x); else { print(x); } return g(x); }"));
    REQUIRE(vars.size() == 9);
    for (const auto& [token, variable] : vars) {
        CHECK(variable.name.lexeme == token.lexeme);
        CHECK(variable.type == (token.lexeme == "b" ? BOOL : INT));
    }
}
