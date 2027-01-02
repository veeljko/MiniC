#include "analysis/auto_resolver/auto_resolver.hpp"
#include "analysis/type_resolver/type_resolver.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <sstream>

namespace {
struct Analysis {
    ast::Program program;
    std::ostringstream report;
    NameResolver::Variables variables;

    explicit Analysis(const std::string& source)
        : program(RecursiveParser(Lexer::consume(source)).parse()),
          variables(NameResolver(report).analyze(program)) {
        report.str("");
    }

    void infer() {
        AutoResolver(report).analyze(program, variables);
    }

    TypeResolver::Result check() {
        auto functions = FunctionResolver().analyze(program);
        return TypeResolver().analyze(program, variables, functions);
    }
};
}

TEST_CASE("main requires an explicit int return type before inference", "[auto]") {
    for (auto source : {"auto main(){return 0;}", "auto main(){return false;}",
                        "auto main(){return f();} auto f(){return 1;}"}) {
        CAPTURE(source);
        Analysis analysis(source);
        REQUIRE_THROWS_WITH(analysis.infer(),
            "Semanticka greska 1:6 kod 'main': main mora imati potpis int main()");
        CHECK(analysis.program.functions[0].returnType.kind == AUTO);
    }
}

TEST_CASE("auto follows dependencies across forward calls before checking main", "[auto]") {
    Analysis analysis(R"(
        int main() { auto var = f(5); return var; }
        auto f(int x) { auto y = twice(x); return y; }
        int twice(int x) { return x + x; }
    )");
    auto& functions = analysis.program.functions;
    const auto& var = std::get<ast::VarDeclaration>(functions[0].body.statements[0].node);
    auto column = var.type.column;
    analysis.infer();
    CHECK(var.type.kind == INT);
    CHECK(var.type.lexeme == "int");
    CHECK(var.type.column == column);
    CHECK(functions[0].returnType.kind == INT);
    CHECK(functions[1].returnType.lexeme == "int");
    for (const auto& [token, variable] : analysis.variables) CHECK(variable.type == INT);
    auto output = analysis.report.str();
    CHECK(output.find("y @") < output.find("f @"));
    CHECK(output.find("f @") < output.find("var @"));
    CHECK(output.find("var @") != std::string::npos);
    CHECK(output.find("main @") == std::string::npos);
    REQUIRE_NOTHROW(analysis.check());
}

TEST_CASE("Only the selected overload supplies the result of an auto call", "[auto]") {
    Analysis analysis(R"(
        int main() {
            auto n = 2;
            auto flag = choose(choose(n + n));
            if (flag) return n;
            return 0;
        }
        auto choose(bool b) { return !b; }
        auto choose(int i) { return choose(-i < 0); }
    )");
    analysis.infer();
    const auto& functions = analysis.program.functions;
    const auto& flag = std::get<ast::VarDeclaration>(functions[0].body.statements[1].node);
    CHECK(flag.type.kind == BOOL);
    auto result = analysis.check();
    const auto& outer = std::get<ast::FunctionCall>(flag.initializer.node);
    const auto& inner = std::get<ast::FunctionCall>(outer.arguments[0].node);
    CHECK(result.calls.at(&outer) == &functions[1]);
    CHECK(result.calls.at(&inner) == &functions[2]);
}

TEST_CASE("auto infers float from literals and calls", "[auto]") {
    Analysis analysis("auto half(){return 0.5;} int main(){auto x=half(); auto y=x; return 0;}");
    analysis.infer();
    CHECK(analysis.program.functions[0].returnType.kind == FLOAT);
    for (const auto& [token, variable] : analysis.variables) CHECK(variable.type == FLOAT);
    REQUIRE_NOTHROW(analysis.check());
}

TEST_CASE("auto uses the overload selected with int to float conversion", "[auto]") {
    Analysis analysis("auto f(float a){return a;} int main(){auto x=f(1); return 0;}");
    analysis.infer();
    for (const auto& [token, variable] : analysis.variables) CHECK(variable.type == FLOAT);
    REQUIRE_NOTHROW(analysis.check());
}

TEST_CASE("auto tracks shadowed names, branches, loop returns and strings", "[auto]") {
    Analysis analysis(R"(
        auto message(bool b) {
            while (b) { auto text = "yes"; return text; }
            if (!b) return "no"; else { return "maybe"; }
        }
        int main() {
            auto x = 1;
            { auto x = x == 1; auto text = message(x); print(text); }
            if (true) auto x = false; else auto x = "ok";
            x = x + 1;
            return x;
        }
    )");
    analysis.infer();
    CHECK(analysis.program.functions[0].returnType.kind == STRING);
    for (const auto& [token, variable] : analysis.variables) CHECK(variable.type != AUTO);
    REQUIRE_NOTHROW(analysis.check());
}

TEST_CASE("auto reports cycles without partially replacing types", "[auto]") {
    for (auto source : {
        "auto f(){return f();}",
        "auto f(){auto x = g(); return x;} auto g(){return f();}",
        "auto f(){return 1 + f();}",
        "auto f(){if(true) return 1; else return f();}"
    }) {
        CAPTURE(source);
        Analysis analysis(std::string("int main(){auto a=1; auto b=f(); return a;} ") + source);
        REQUIRE_THROWS_WITH(analysis.infer(), Catch::Matchers::ContainsSubstring("ciklicna zavisnost"));
        const auto& first = analysis.program.functions[0].body.statements[0];
        CHECK(std::get<ast::VarDeclaration>(first.node).type.kind == AUTO);
        for (const auto& [token, variable] : analysis.variables) CHECK(variable.type == AUTO);
    }
}

TEST_CASE("An explicit return type breaks an inference cycle", "[auto]") {
    Analysis analysis("auto f(){return g();} int g(){return f();} int main(){return 0;}");
    analysis.infer();
    CHECK(analysis.program.functions[0].returnType.kind == INT);
    REQUIRE_NOTHROW(analysis.check());
}

TEST_CASE("A cast gives auto its type and breaks an inference cycle", "[auto]") {
    Analysis analysis("auto f(){return (float) f();} int main(){auto x=(int) 2.5; return x;}");
    analysis.infer();
    CHECK(analysis.program.functions[0].returnType.kind == FLOAT);
    for (const auto& [token, variable] : analysis.variables) CHECK(variable.type == INT);
    REQUIRE_NOTHROW(analysis.check());
}

TEST_CASE("auto rejects missing and inconsistent return types and invalid expressions", "[auto]") {
    for (auto source : {
        "auto f(){print(1);}",
        "auto f(){while(true){return 2;} return false;}",
        "auto f(){if(true) return 1; else return true;}",
        "int f(){auto x=1+true; return 0;}",
        "int f(){auto x=!2; return 0;}",
        "auto f(){return f(true);}"
    }) {
        CAPTURE(source);
        Analysis analysis(source);
        REQUIRE_THROWS_AS(analysis.infer(), std::invalid_argument);
    }
}

TEST_CASE("Function and type checks still apply after auto inference", "[auto]") {
    for (auto source : {
        "int main(){auto b=false; return b;}",
        "auto f(){if (true) return 0;} int main(){return f();}",
        "int main(){auto b=false; b=1; return 0;}",
        "auto f(){return 1;} int f(){return 0;} int main(){return 0;}"
    }) {
        CAPTURE(source);
        Analysis analysis(source);
        REQUIRE_NOTHROW(analysis.infer());
        REQUIRE_THROWS_AS(analysis.check(), std::invalid_argument);
    }
}
