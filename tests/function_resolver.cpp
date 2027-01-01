#include "analysis/function_resolver/function_resolver.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <sstream>

TEST_CASE("Function signatures encode parameter types in order", "[functions]") {
    CHECK(FunctionResolver::signature("f", {INT, BOOL, STRING}) == "f#IBS");
    CHECK(FunctionResolver::signature("fI", {}) == "fI#");
    CHECK(FunctionResolver::signature("f", {INT}) == "f#I");
}

TEST_CASE("Function overloads resolve to their original declarations", "[functions]") {
    auto program = RecursiveParser(Lexer::consume(
        "int f(int x){}\nbool f(bool x){}\nint main(){}")).parse();
    std::ostringstream report;
    FunctionResolver resolver(report);
    const auto functions = resolver.analyze(program);
    REQUIRE(functions.size() == 3);
    CHECK(functions.at("f#I") == &program.functions[0]);
    CHECK(functions.at("f#B") == &program.functions[1]);
    CHECK(functions.at("main#") == &program.functions[2]);
    CHECK(report.str() == "  Tabela potpisa:\n"
                          "    f#I -> int @1:5\n"
                          "    f#B -> bool @2:6\n"
                          "    main# -> int @3:5\n");
}

TEST_CASE("Return types and parameter names do not distinguish overloads", "[functions]") {
    auto program = RecursiveParser(Lexer::consume(
        "int f(int x){}\nbool f(int y){} int main(){}")).parse();
    REQUIRE_THROWS_WITH(FunctionResolver().analyze(program),
        "Semanticka greska 2:6 kod 'f': potpis f#I je vec definisan (prvi put 1:5)");
}

TEST_CASE("Each program requires its own int main without parameters", "[functions]") {
    FunctionResolver resolver;
    auto valid = RecursiveParser(Lexer::consume("int main(int x){} int main(){}")).parse();
    CHECK(resolver.analyze(valid).size() == 2);
    for (auto source : {"int f(){}", "int main(int x){}", "bool main(){}"}) {
        CAPTURE(source);
        auto program = RecursiveParser(Lexer::consume(source)).parse();
        REQUIRE_THROWS_AS(resolver.analyze(program), std::invalid_argument);
    }
    ast::Program empty;
    REQUIRE_THROWS_AS(resolver.analyze(empty), std::invalid_argument);
}
