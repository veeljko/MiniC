#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "parser/ast/ast_printer.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <utility>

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
        AstPrinter::print(parser.parse());
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
