#include "analysis/type_resolver/type_resolver.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <sstream>

namespace {
ast::Program parse(const std::string& source) {
    return RecursiveParser(Lexer::consume(source)).parse();
}

TypeResolver::Result analyze(const ast::Program& program, const TypeResolver& resolver) {
    std::ostringstream names;
    auto variables = NameResolver(names).analyze(program);
    auto functions = FunctionResolver().analyze(program);
    return resolver.analyze(program, variables, functions);
}
}

TEST_CASE("Type resolution records each expression and the selected overload", "[types]") {
    auto program = parse("int main(){ f(true); return f(2); }"
                         "bool f(bool x){return !x;} int f(int x){return -x;}");
    auto result = analyze(program, TypeResolver{});
    const auto& body = program.functions[0].body.statements;
    const auto& first = std::get<ast::CallStatement>(body[0].node).call;
    const auto& value = std::get<ast::Return>(body[1].node).value;
    const auto& second = std::get<ast::FunctionCall>(value.node);
    CHECK(result.calls.size() == 2);
    CHECK(result.calls.at(&first) == &program.functions[1]);
    CHECK(result.calls.at(&second) == &program.functions[2]);
    CHECK(result.expressionTypes.size() == 7);
    CHECK(result.expressionTypes.at(&first.arguments[0]) == BOOL);
    CHECK(result.expressionTypes.at(&value) == INT);
}

TEST_CASE("Type report includes operators and return paths", "[types]") {
    auto program = parse("int main(){return 1+1;}");
    std::ostringstream report;
    auto result = analyze(program, TypeResolver(report));
    CHECK(result.expressionTypes.size() == 3);
    CHECK(report.str() == "  main# -> int\n"
                          "    int + int -> int\n"
                          "    return: int -> int\n"
                          "    sve putanje vracaju vrednost: da\n");
}

TEST_CASE("Branches, blocks and loops check types and return paths", "[types]") {
    auto program = parse(R"(
        int main(){
            string s="ok";
            int x=3;
            while(x>0){print(s); x=x-1;}
            if ((x==0)!=false) {return 1;} else return 2;
        }
    )");
    auto result = analyze(program, TypeResolver{});
    const auto& decl = std::get<ast::VarDeclaration>(program.functions[0].body.statements[0].node);
    CHECK(result.expressionTypes.at(&decl.initializer) == STRING);
    for (auto source : {"int main(){}", "int main(){if(true)return 1;}",
                        "int main(){while(true){return 1;}}"}) {
        CAPTURE(source);
        auto invalid = parse(source);
        REQUIRE_THROWS_WITH(analyze(invalid, TypeResolver{}),
            "Semanticka greska 1:5 kod 'main': ne vracaju sve putanje vrednost");
    }
}

TEST_CASE("Type errors are detected even after return and inside else", "[types]") {
    for (auto body : {"int x=true;", "bool b=false; b=1;", "if(1)return 2;",
                      "while(1){}", "print(1+false);", "print(true<2);",
                      "print(1==true);", "print(\"a\"!=\"b\");", "print(-true);",
                      "print(!1);", "return false;", "return 0; print(!2);",
                      "if(true)print(1); else return false;"}) {
        CAPTURE(body);
        auto program = parse(std::string("int main(){") + body + "return 0;}");
        REQUIRE_THROWS_AS(analyze(program, TypeResolver{}), std::invalid_argument);
    }
}

TEST_CASE("A missing overload reports the call position and argument types", "[types]") {
    auto program = parse("int main(){\n  main(1,true,\"x\"); return 0;}");
    REQUIRE_THROWS_WITH(analyze(program, TypeResolver{}),
        "Semanticka greska 2:3 kod 'main': ne postoji potpis main#IBS");
}

TEST_CASE("Float values keep their type through variables and calls", "[types]") {
    auto program = parse("float f(float a){return a;} bool f(int a){return true;}"
                         "int main(){float x=2.5; x=f(x); print(x); return 0;}");
    auto result = analyze(program, TypeResolver{});
    const auto& body = program.functions[2].body.statements;
    CHECK(result.expressionTypes.at(&std::get<ast::VarDeclaration>(body[0].node).initializer) == FLOAT);
    CHECK(result.expressionTypes.at(&std::get<ast::Assign>(body[1].node).value) == FLOAT);

    auto invalid = parse("int main(){int x=2.5; return 0;}");
    REQUIRE_THROWS_WITH(analyze(invalid, TypeResolver{}),
        "Semanticka greska 1:16 kod 'x': inicijalizator: ocekuje se int, dobijen float");
}

TEST_CASE("Arithmetic is float when at least one operand is float", "[types]") {
    for (auto [expression, type] : {std::pair{"1+2", INT}, {"7/2", INT}, {"1+2.5", FLOAT},
                                    {"2.5*2", FLOAT}, {"1.5-0.5", FLOAT}, {"7/2.0", FLOAT},
                                    {"-2.5", FLOAT}, {"-2", INT}, {"1<2.5", BOOL},
                                    {"2.5>=1.5", BOOL}, {"1==1.0", BOOL}, {"1.5!=2", BOOL}}) {
        CAPTURE(expression);
        auto program = parse(std::string("int main(){print(") + expression + "); return 0;}");
        auto result = analyze(program, TypeResolver{});
        const auto& print = std::get<ast::Print>(program.functions[0].body.statements[0].node);
        CHECK(result.expressionTypes.at(&print.value) == type);
    }
    for (auto expression : {"1.5+true", "\"a\"*2.5", "true<1.5", "1.5==true", "!1.5"}) {
        CAPTURE(expression);
        auto program = parse(std::string("int main(){print(") + expression + "); return 0;}");
        REQUIRE_THROWS_AS(analyze(program, TypeResolver{}), std::invalid_argument);
    }
}

TEST_CASE("Int converts to float implicitly, but not the other way", "[types]") {
    for (auto source : {"int main(){float x=1; return 0;}",
                        "int main(){float x=1.5; x=2; return 0;}",
                        "float f(){return 1;} int main(){return 0;}"}) {
        CAPTURE(source);
        auto program = parse(source);
        REQUIRE_NOTHROW(analyze(program, TypeResolver{}));
    }
    for (auto source : {"int main(){int x=1.5; return 0;}",
                        "int main(){int x=1; x=2.5; return 0;}",
                        "int main(){return 1.5;}",
                        "int main(){float x=true; return 0;}",
                        "int main(){bool b=1; return 0;}",
                        "int main(){if(1.5) return 1; return 0;}",
                        "int main(){while(1){} return 0;}"}) {
        CAPTURE(source);
        auto program = parse(source);
        REQUIRE_THROWS_AS(analyze(program, TypeResolver{}), std::invalid_argument);
    }
}

TEST_CASE("Explicit casts convert between int and float only", "[types]") {
    for (auto source : {"int main(){int x=(int) 2.5; return x;}",
                        "int main(){return (int) (1.5+2);}",
                        "int main(){float x=(float) 1/2; return (int) x;}",
                        "int f(int a){return a;} int main(){return f((int) 2.5);}"}) {
        CAPTURE(source);
        auto program = parse(source);
        REQUIRE_NOTHROW(analyze(program, TypeResolver{}));
    }
    for (auto source : {"int main(){return (int) true;}",
                        "int main(){return (int) \"a\";}",
                        "int main(){return (int) y;}",
                        "int main(){int x=(float) 1; return x;}",
                        "int main(){int x=(int) 2.5+1.5; return x;}"}) {
        CAPTURE(source);
        auto program = parse(source);
        REQUIRE_THROWS_AS(analyze(program, TypeResolver{}), std::invalid_argument);
    }
}

TEST_CASE("Calls prefer an exact overload, then a single int to float match", "[types]") {
    auto program = parse("int f(int a){return a;} float f(float a){return a;}"
                         "float g(float a, int b){return a;}"
                         "int main(){f(1); f(1.5); g(1,2); return 0;}");
    auto result = analyze(program, TypeResolver{});
    const auto& body = program.functions[3].body.statements;
    for (int i = 0; i < 3; ++i) {
        CAPTURE(i);
        const auto& call = std::get<ast::CallStatement>(body[i].node).call;
        CHECK(result.calls.at(&call) == &program.functions[i]);
    }

    auto narrowing = parse("int f(int a){return a;} int main(){f(2.5); return 0;}");
    REQUIRE_THROWS_WITH(analyze(narrowing, TypeResolver{}),
        "Semanticka greska 1:36 kod 'f': ne postoji potpis f#F");
    auto ambiguous = parse("int f(int a, float b){return a;} int f(float a, int b){return b;}"
                           "int main(){f(1,2); return 0;}");
    REQUIRE_THROWS_WITH(analyze(ambiguous, TypeResolver{}),
        "Semanticka greska 1:77 kod 'f': poziv f#II je dvosmislen: f#FI ili f#IF");
    auto names = parse("int fF(int a){return a;} int main(){fI(1); return 0;}");
    REQUIRE_THROWS_AS(analyze(names, TypeResolver{}), std::invalid_argument);
}

TEST_CASE("Division by a constant zero is rejected", "[types]") {
    for (auto expression : {"10/0", "10/-0", "10/(1-1)", "10/(2-(1+1))", "10/(0*5)",
                            "10/(1/2)", "1+10/0", "10/(int) 0", "10/(int) 0.5"}) {
        CAPTURE(expression);
        auto program = parse(std::string("int main(){return ") + expression + ";}");
        REQUIRE_THROWS_AS(analyze(program, TypeResolver{}), std::invalid_argument);
    }
    auto program = parse("int main(){return 10/0;}");
    REQUIRE_THROWS_WITH(analyze(program, TypeResolver{}),
        "Semanticka greska 1:21 kod '/': nije dozvoljeno deliti nulom");
}

TEST_CASE("Division by a nonzero or unknown value is allowed", "[types]") {
    for (auto expression : {"10/2", "0/10", "10/-5", "10/(3-1)", "10/x", "10/(x-x)",
                            "10/f(0)", "10/(2147483647+1)", "1.5/0",
                            "10/(int) 1.5", "10/(float) 0", "10/(int) ((float) 1/2*2)"}) {
        CAPTURE(expression);
        auto program = parse(std::string("int f(int n){return n;} int main(){int x=5; print(")
                             + expression + "); return 0;}");
        REQUIRE_NOTHROW(analyze(program, TypeResolver{}));
    }
}
