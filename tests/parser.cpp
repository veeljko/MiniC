#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "parser/ast/ast_printer.hpp"
#include <catch2/catch_test_macros.hpp>

namespace {
ast::Program parse(std::string source) {
    return RecursiveParser(Lexer::consume(std::move(source))).parse();
}
}

TEST_CASE("Integer literals use the base specified by their prefix", "[parser]") {
    auto program = parse("int f(){return 0xAf + 0o17 * 010;}");
    CHECK(AstPrinter::format(program) == R"(Program
  Function int f()
    Block
      Return
        Binary +
          IntLiteral 175
          Binary *
            IntLiteral 15
            IntLiteral 10
)");
}

TEST_CASE("Hexadecimal and octal literals respect the int range", "[parser]") {
    REQUIRE_NOTHROW(parse("int f(){return 0x7fffffff == 0o17777777777;}"));
    REQUIRE_THROWS_AS(parse("int f(){return 0x80000000;}"), std::invalid_argument);
    REQUIRE_THROWS_AS(parse("int f(){return 0o20000000000;}"), std::invalid_argument);
}

TEST_CASE("Float is a variable, parameter and return type", "[parser]") {
    auto program = parse("float f(float a){float b=2.5; return 1e3;} float g(){return 0.1;}");
    CHECK(AstPrinter::format(program) == R"(Program
  Function float f(float a)
    Block
      VarDeclaration float b
        FloatLiteral 2.5
      Return
        FloatLiteral 1000
  Function float g()
    Block
      Return
        FloatLiteral 0.1
)");
    REQUIRE_THROWS_AS(parse("float f(){return 1e50;}"), std::invalid_argument);
}

TEST_CASE("AST preserves precedence, associativity, grouping and unary operators", "[parser]") {
    auto program = parse("bool f(int a, bool b) { return a - 2 - 3 * -(4 + 5) < 0 == !b; }");
    CHECK(AstPrinter::format(program) == R"(Program
  Function bool f(int a, bool b)
    Block
      Return
        Binary ==
          Binary <
            Binary -
              Binary -
                VarReference a
                IntLiteral 2
              Binary *
                IntLiteral 3
                Unary -
                  Binary +
                    IntLiteral 4
                    IntLiteral 5
            IntLiteral 0
          Unary !
            VarReference b
)");
}

TEST_CASE("A cast binds tighter than binary operators", "[parser]") {
    auto program = parse("int f(){return (int) 2.5 * 2 + (x) - -(float) -1;}");
    CHECK(AstPrinter::format(program) == R"(Program
  Function int f()
    Block
      Return
        Binary -
          Binary +
            Binary *
              Cast int
                FloatLiteral 2.5
              IntLiteral 2
            VarReference x
          Unary -
            Cast float
              Unary -
                IntLiteral 1
)");
    for (auto expression : {"(int)", "(int 2.5", "(bool) 1", "(string) 1", "int 2.5"}) {
        CAPTURE(expression);
        REQUIRE_THROWS_AS(parse(std::string("int f(){return ") + expression + ";}"), std::invalid_argument);
    }
}

TEST_CASE("Functions, loops and calls retain source order", "[parser]") {
    auto program = parse(R"(
        int f() {}
        int main() {
            string s = "ok";
            while (true) { x = x / 2; print(s); }
            g(f(), false);
            return 0;
        }
    )");
    CHECK(AstPrinter::format(program) == R"(Program
  Function int f()
    Block
  Function int main()
    Block
      VarDeclaration string s
        StringLiteral "ok"
      While
        BoolLiteral true
        Block
          Assign x
            Binary /
              VarReference x
              IntLiteral 2
          Print
            VarReference s
      CallStatement
        FunctionCall g
          FunctionCall f
          BoolLiteral false
      Return
        IntLiteral 0
)");
}

TEST_CASE("Else belongs to the closest unmatched if", "[parser]") {
    auto program = parse("int f(){ if (a) if (b) return 1; else return 2; }");
    const auto& outer = std::get<ast::If>(program.functions.at(0).body.statements.at(0).node);
    CHECK_FALSE(outer.elseBranch);
    const auto& inner = std::get<ast::If>(outer.thenBranch->node);
    REQUIRE(inner.elseBranch);
    CHECK(std::holds_alternative<ast::Return>(inner.elseBranch->node));
}

TEST_CASE("auto is a local type or a function return type", "[parser]") {
    auto program = parse("auto f(int x){auto y=x; return y;} auto g(){return f(1);}");
    CHECK(program.functions.at(0).returnType.kind == AUTO);
    CHECK(program.functions.at(1).returnType.kind == AUTO);
    const auto& body = program.functions.at(0).body.statements;
    CHECK(std::get<ast::VarDeclaration>(body.at(0).node).type.kind == AUTO);
    REQUIRE_THROWS_AS(parse("int f(auto x){return x;}"), std::invalid_argument);
    REQUIRE_THROWS_AS(parse("int f(){auto x;}"), std::invalid_argument);
    REQUIRE_THROWS_AS(parse("int auto(){}"), std::invalid_argument);
}

TEST_CASE("Parser rejects invalid functions, statements and expressions", "[parser]") {
    for (auto input : {"", "string f(){}", "int f(string x){}", "int f(){int x;}",
                       "int f(){while(true) print(1);}", "int f(){return ;}",
                       "int f(){g(1,);}", "int f(){return 2147483648;}",
                       "int f(){return (1+2;}", "int f(){} x", "int f(){"}) {
        CAPTURE(input);
        REQUIRE_THROWS_AS(parse(input), std::invalid_argument);
    }
    REQUIRE_THROWS_AS(RecursiveParser(std::vector<Token>{}), std::invalid_argument);
}

TEST_CASE("Syntax error reports line, column and unexpected token", "[parser]") {
    try {
        parse("int f(){\n  return 1\n}");
        FAIL("Expected a missing semicolon");
    } catch (const std::invalid_argument& error) {
        CHECK(std::string_view(error.what()).find("3:1 kod '}'") != std::string_view::npos);
    }
}
