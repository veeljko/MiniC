#include "analysis/auto_resolver/auto_resolver.hpp"
#include "analysis/function_resolver/function_resolver.hpp"
#include "analysis/name_resolver/name_resolver.hpp"
#include "analysis/type_resolver/type_resolver.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "parser/ast/ast_printer.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <utility>

static void analyze(ast::Program& program) {
    const auto path = std::filesystem::path(MINIC_SOURCE_DIR) / "out" / "analysis_output.txt";
    std::filesystem::create_directories(path.parent_path());
    std::ofstream report(path);
    if (!report) throw std::runtime_error("Ne mogu da otvorim " + path.string());

    try {
        report << "1. Opsezi i promenljive\n";
        auto variables = NameResolver(report).analyze(program);

        report << "\n2. Zakljucivanje tipova za auto\n";
        AutoResolver(report).analyze(program, variables);

        report << "\n3. Potpisi funkcija\n";
        auto functions = FunctionResolver(report).analyze(program);

        report << "\n4. Tipovi izraza i povratne vrednosti\n";
        TypeResolver(report).analyze(program, variables, functions);
        report << "\nSemanticka analiza je uspesna.\n";
    } catch (const std::invalid_argument& error) {
        report << '\n' << error.what() << '\n';
        throw;
    }
    report.close();
    if (!report) throw std::runtime_error("Neuspesan upis u " + path.string());
}

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Upotreba: minic [putanja do MiniC fajla]\n";
        return 1;
    }

    std::ifstream file;
    if (argc == 2) {
        file.open(argv[1]);
        if (!file) {
            std::cerr << "Ne mogu da otvorim " << argv[1] << '\n';
            return 1;
        }
    }

    try {
        std::istream& input = argc == 2 ? file : std::cin;
        std::string source(std::istreambuf_iterator<char>{input}, {});
        auto tokens = Lexer::consume(std::move(source));
        Lexer::printTokens(tokens);

        RecursiveParser parser(std::move(tokens));
        auto program = parser.parse();
        AstPrinter::print(program);
        analyze(program);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
